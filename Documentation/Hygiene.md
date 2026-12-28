# Pre-commit checks and cleanup

## Contributing to main

Push your changes to a separate branch and open a pull request against `main`.
GitHub requires approval from `@SishaMafonov` for all files. New reviewable
changes dismiss the approval. Only `@SishaMafonov` may push directly to `main`
or bypass review. The same ruleset restricts force pushes and branch deletion.

## Set up each Windows checkout

Git for Windows runs the hook with Windows PowerShell and UE 4.27's bundled Python.
The default installation is under Program Files. Set `UE4_ROOT` to your UE_4.27
directory if you installed it elsewhere. Run these commands from the project root.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\Hygiene\Install.ps1
git hook run pre-commit
```

The installer sets `core.hooksPath` to `.githooks` in this checkout only.
If you already use custom hooks, it stops. Call `.githooks/pre-commit` from your
current hook and propagate a failure status. To run the check directly, use
`Check.ps1` in place of `Install.ps1`. Run `Test.ps1` to exercise isolated fixtures.

## Understand a blocked commit

- The scan reviews the local project, including newly created packages.
  Stage edited or deleted tracked packages before checking so the hook sees
  the same version of those packages that Git would commit.
- All maps, developer and collection packages, literal `/Game/` paths in Source
  or Config, and entries in [Keep.txt](../Scripts/Hygiene/Keep.txt) are protected.
- If other packages exist, a headless Unreal commandlet follows dependencies
  through the Asset Registry, including hard and soft references.
  It enables Python only for that process and may generate logs and cache data.
  Build FallouchEditor first. An incomplete registry scan blocks cleanup.
- Unreachable packages are **candidates**. Check runtime-generated paths,
  plugin-only loads and data-driven lookups. Add each needed package or directory
  to Keep.txt, one per line, for example `/Game/Cave/M_Stone`. Re-run the check.
  A literal path in a comment can also keep a package.
- The default aggregate cache budget is **4 GiB**. A local editor build uses
  roughly 1.3 GiB. Adjust `LIMIT` in [hygiene.py](../Scripts/Hygiene/hygiene.py)
  when the normal build footprint changes.
- The budget covers only DerivedDataCache, Intermediate/Build, Intermediate/Shaders,
  Saved/DerivedDataCache, Saved/Cooked and Saved/ShaderDebugInfo.
  References, saved games, Visual Studio project files and global caches stay outside it.

## Clean after review

Close Unreal and stop all builds. Save any wanted cooked outputs elsewhere.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Scripts\Hygiene\Cleanup.ps1
```

1. Review the asset paths and cache totals. Type **CLEAN** to confirm.
   Any other response cancels. The hook itself never confirms cleanup.
2. Suspect packages and their sidecars move into an ignored
   `.hygiene/quarantine-*/Content/` tree. Restore by copying them back to
   their original paths under Content, then add a keep entry if needed.
   Back up wanted files before clearing ignored files or deleting the checkout.
3. If over budget, cleanup permanently removes the files in all six generated
   cache directories. The next build or cook regenerates them. Tracked cache files
   or junctions block cleanup. The script never stages changes.
4. Inspect `git status`, stage intended changes, and retry the commit.
   Every commit runs a fresh check.
