"""Review local UE packages and generated caches before committing."""
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import sys
import tempfile


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
ENGINE = Path(sys.executable).parents[4]
KEEP = HERE / "Keep.txt"
LIMIT = 4 * 1024**3
CACHES = ("DerivedDataCache", "Intermediate/Build", "Intermediate/Shaders",
          "Saved/DerivedDataCache", "Saved/Cooked", "Saved/ShaderDebugInfo")
SIDECARS = (".uexp", ".ubulk", ".uptnl", ".m.ubulk")


def safe_path(path):
    """Reject links, junctions and paths outside this checkout before traversing."""
    relative = path.relative_to(ROOT)
    current = ROOT
    for name in relative.parts:
        current /= name
        try:
            info = current.lstat()
        except FileNotFoundError:
            break
        if info.st_file_attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT:
            raise RuntimeError("Refusing to follow a link or junction: " + str(current))
    return path


def files(folder):
    if safe_path(folder).is_dir():
        for path in folder.iterdir():
            if safe_path(path).is_dir():
                yield from files(path)
            elif path.is_file():
                yield path


def root_references():
    roots = set()
    for folder in ("Source", "Config"):
        for path in files(ROOT / folder):
            if path.suffix.lower() in (".h", ".hpp", ".c", ".cpp", ".cs", ".inl", ".ini", ".json"):
                data = path.read_bytes()
                encoding = "utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig"
                text = data.decode(encoding, errors="replace")
                roots.update(re.findall(r"/game(?:/[\w-]+)+", text.casefold()))
    for line in safe_path(KEEP).read_text(encoding="utf-8-sig").splitlines():
        entry = line.partition("#")[0].strip().rstrip("/").casefold()
        if entry:
            if not entry.startswith("/game/"):
                raise RuntimeError("Expected a /Game/ package or directory in " + str(KEEP))
            roots.add(entry.split(".")[0])
    return roots


def registry_graph():
    print("Inspecting hard and soft dependencies with UE4's Asset Registry...", flush=True)
    scratch = safe_path(ROOT / ".hygiene")
    scratch.mkdir(exist_ok=True)
    editor = ENGINE / "Binaries/Win64/UE4Editor-Cmd.exe"
    with tempfile.TemporaryDirectory(dir=scratch) as work:
        output = Path(work) / "graph.json"
        env = dict(os.environ, FALLOUCH_REGISTRY_OUTPUT=str(output))
        # UE's commandlet interprets backslashes and splits script paths at spaces.
        env["FALLOUCH_REGISTRY_SCRIPT"] = str(HERE / "registry.py")
        env["UE-LocalDataCachePath"] = str(safe_path(ROOT / "DerivedDataCache"))
        args = [editor, ROOT / "Fallouch.uproject", "-EnablePlugins=PythonScriptPlugin",
                "-run=pythonscript", "-script=import runpy,os; runpy.run_path(os.environ['FALLOUCH_REGISTRY_SCRIPT'])",
                "-ddc=NoShared", "-NullRHI", "-NoSound", "-NoSplash", "-NoP4",
                "-NoShaderCompile", "-Unattended", "-NoAssetRegistryCache",
                "-NoCrashDialog", "-NoCompile", "-NoCompileEditor"]
        result = subprocess.run(list(map(str, args)), env=env, stdout=subprocess.DEVNULL,
                                timeout=240, cwd=str(ROOT))
        if result.returncode or not output.is_file():
            raise RuntimeError("Registry scan failed. Build FallouchEditor and check Saved/Logs.")
        return json.loads(output.read_text(encoding="utf-8"))


def unused(packages, roots):
    pending = [name for name, path in packages.items()
               if path.suffix.lower() == ".umap" or name in roots
               or any(name.startswith(root + "/") for root in roots)]
    if len(pending) == len(packages):
        return []
    graph = registry_graph()
    missing = packages.keys() - graph.keys()
    if missing:
        raise RuntimeError("Unrecognized packages. Check in the Editor: " + ", ".join(sorted(missing)))
    seen = set()
    while pending:
        key = pending.pop()
        if key in packages and key not in seen:
            seen.add(key)
            pending.extend(graph[key])
    return [packages[key] for key in sorted(packages.keys() - seen)]


def asset_plan():
    content = ROOT / "Content"
    packages = {}
    for path in files(content):
        if path.suffix.lower() in (".umap", ".uasset"):
            key = "/game/" + path.relative_to(content).with_suffix("").as_posix().casefold()
            if key in packages:
                raise RuntimeError("Duplicate package name: " + key)
            packages[key] = path
    planned = []
    protected = {"/game/developers", "/game/collections"}
    for path in unused(packages, protected | root_references()):
        planned.append(path)
        planned.extend(s for s in (path.with_suffix(ext) for ext in SIDECARS) if s.is_file())
    return planned


def snapshot(paths):
    result = {}
    for path in paths:
        info = safe_path(path).stat()
        result[path] = (info.st_size, info.st_mtime_ns)
    return result


def review(cleanup):
    # A removed package can still be present in the commit until its deletion is staged.
    changed = subprocess.check_output(["git", "diff", "--name-only", "-z", "--", "Content"],
                                      cwd=str(ROOT)).decode("utf-8").split("\0")
    unstaged = [p for p in changed if p.lower().endswith((".uasset", ".umap") + SIDECARS)]
    if unstaged:
        raise RuntimeError("Review and stage package changes before checking: " + ", ".join(unstaged))

    assets = snapshot(asset_plan())
    caches = {}
    total = 0
    for directory in CACHES:
        items = snapshot(files(ROOT / directory))
        if items:
            size = sum(data[0] for data in items.values())
            total += size
            caches.update(items)
            print("{}  {:.1f} MiB".format(directory, size / 1024**2))
    print("Local generated caches: {:.1f} MiB / {} MiB".format(total / 1024**2, LIMIT // 1024**2))
    if total <= LIMIT:
        caches.clear()
    for path in assets:
        print("Potentially unused: " + str(path.relative_to(ROOT)))
    if caches:
        print("Cache limit exceeded. {} generated files eligible for deletion.".format(len(caches)))
    if not assets and not caches:
        print("Fallouch hygiene check passed.")
        return 0
    if not cleanup:
        print(r"Review dynamic loads in Scripts/Hygiene/Keep.txt. For confirmed cleanup, run:")
        print(r"powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\Hygiene\Cleanup.ps1")
        return 1

    if caches and subprocess.check_output(["git", "ls-files", "-z", "--", *CACHES], cwd=str(ROOT)):
        raise RuntimeError("Tracked files in generated cache directories. Review them before cleanup.")
    print("Close Unreal and stop all builds. Review the paths above.")
    print("Move {} files into .hygiene/ and DELETE {} generated files.".format(len(assets), len(caches)))
    if input("Type CLEAN to confirm: ") != "CLEAN":
        print("Cancelled. No cleanup performed.")
        return 1
    if snapshot(assets) != assets or snapshot(caches) != caches:
        raise RuntimeError("Files changed during review. Re-run cleanup.")
    if assets:
        scratch = safe_path(ROOT / ".hygiene")
        scratch.mkdir(exist_ok=True)
        backup = Path(tempfile.mkdtemp(prefix="quarantine-", dir=scratch))
        print("Backup: " + str(backup))
        for path in assets:
            destination = safe_path(backup / path.relative_to(ROOT))
            destination.parent.mkdir(exist_ok=True, parents=True)
            safe_path(path).rename(destination)
        print("Inspect git status and stage the intended deletions before committing.")
    for path in caches:
        safe_path(path).unlink()
    print("Cleanup completed. The next commit will run all checks again.")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(review(sys.argv[1:] == ["cleanup"]))
    except (RuntimeError, ValueError, OSError, EOFError, subprocess.SubprocessError) as error:
        sys.exit("Fallouch hygiene blocked: " + str(error))
