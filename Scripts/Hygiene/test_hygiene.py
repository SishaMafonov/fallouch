"""Disposable project tests. No cleanup is performed in the actual checkout."""
from io import StringIO
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import hygiene


class Fixture(unittest.TestCase):
    def setUp(self):
        quiet = patch("sys.stdout", new_callable=StringIO)
        quiet.start()
        self.addCleanup(quiet.stop)
        area = hygiene.safe_path(hygiene.ROOT / ".hygiene")
        area.mkdir(exist_ok=True)
        work = tempfile.TemporaryDirectory(prefix="fixture ", dir=area)
        self.addCleanup(work.cleanup)
        self.root = Path(work.name).resolve()
        self.keep = self.root / "Scripts/Hygiene/Keep.txt"
        self.put("Scripts/Hygiene/Keep.txt")
        self.git("init", "--quiet")
        overrides = patch.multiple(hygiene, ROOT=self.root, KEEP=self.keep, LIMIT=8)
        overrides.start()
        self.addCleanup(overrides.stop)

    def git(self, *args):
        subprocess.check_call(["git", *args], cwd=str(self.root))

    def put(self, name, data=b""):
        path = self.root / name
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_bytes(data)
        return path

    def test_direct_and_dynamic_references_skip_editor(self):
        self.put("Content/Cave/M_Stone.uasset")
        self.put("Source/World.cpp", b'TEXT("/Game/Cave/M_Stone.M_Stone")')
        self.put("Config/DefaultGame.ini", 'Path="/Game/Audio"'.encode("utf-16"))
        self.put("Content/Audio/Drop.uasset")
        self.put("Content/Start.umap")
        self.put("Content/Dynamic.uasset")
        self.put("Content/Developers/Prototype.uasset")
        self.keep.write_text("/Game/Dynamic # Spawned by name\n")
        with patch.object(hygiene, "registry_graph", side_effect=AssertionError):
            self.assertEqual(hygiene.review(False), 0)

    def test_transitive_map_dependency_and_detached_cycle(self):
        paths = {name: self.put("Content/" + name + (".umap" if name == "map" else ".uasset"))
                 for name in ("map", "a", "b", "c", "d")}
        graph = {"/game/map": ["/game/a"], "/game/a": ["/game/b"], "/game/b": [],
                 "/game/c": ["/game/d"], "/game/d": ["/game/c"]}
        with patch.object(hygiene, "registry_graph", return_value=graph):
            self.assertEqual(hygiene.asset_plan(), [paths["c"], paths["d"]])

    def test_unrecognized_assets_block_cleanup(self):
        path = self.put("Content/Broken.uasset")
        with patch.object(hygiene, "registry_graph", return_value={}):
            with self.assertRaisesRegex(RuntimeError, "Unrecognized packages"):
                hygiene.review(True)
        self.assertTrue(path.exists())

    def test_cache_threshold_cancel_and_confirm(self):
        cache = self.put("Intermediate/Build/chunk.bin", b"12345678")
        protected = [self.put(name, b"protected") for name in (
            "Saved/SaveGames/career.sav", "References/sheet.jpg",
            "Intermediate/ProjectFiles/Fallouch.vcxproj", "Source/Gameplay.cpp")]
        self.assertEqual(hygiene.review(False), 0)
        extra = self.put("DerivedDataCache/extra", b"+")
        self.assertEqual(hygiene.review(False), 1)
        with patch("builtins.input", return_value="no"):
            self.assertEqual(hygiene.review(True), 1)
        self.assertTrue(cache.exists() and extra.exists())
        with patch("builtins.input", return_value="CLEAN"):
            self.assertEqual(hygiene.review(True), 0)
        self.assertFalse(cache.exists() or extra.exists())
        for path in protected:
            self.assertEqual(path.read_bytes(), b"protected")

    def test_changed_during_confirmation(self):
        path = self.put("Saved/Cooked/chunk", b"123456789")
        def edit(prompt):
            path.write_bytes(b"edited")
            return "CLEAN"
        with patch("builtins.input", side_effect=edit):
            with self.assertRaisesRegex(RuntimeError, "Files changed"):
                hygiene.review(True)
        self.assertEqual(path.read_bytes(), b"edited")

    def test_tracked_cache_refused(self):
        path = self.put("DerivedDataCache/tracked", b"123456789")
        with patch("subprocess.check_output", side_effect=[b"", b"DerivedDataCache/tracked\0"]):
            with self.assertRaisesRegex(RuntimeError, "Tracked files"):
                hygiene.review(True)
        self.assertTrue(path.exists())

    def test_asset_quarantine_includes_sidecars(self):
        asset = self.put("Content/A.uasset", b"asset")
        bulk = self.put("Content/A.ubulk", b"bulk")
        with patch.object(hygiene, "registry_graph", return_value={"/game/a": []}):
            with patch("builtins.input", return_value="CLEAN"):
                self.assertEqual(hygiene.review(True), 0)
        self.assertFalse(asset.exists() or bulk.exists())
        backup, = (self.root / ".hygiene").glob("quarantine-*")
        self.assertEqual((backup / "Content/A.uasset").read_bytes(), b"asset")
        self.assertEqual((backup / "Content/A.ubulk").read_bytes(), b"bulk")

    def test_real_asset_registry(self):
        self.put("Fallouch.uproject", b'{"FileVersion":3,"EngineAssociation":"4.27"}')
        asset = self.put("Content/Cube.uasset")
        shutil.copyfile(str(hygiene.ENGINE / "Content/BasicShapes/Cube.uasset"), str(asset))
        self.assertEqual(hygiene.asset_plan(), [asset])


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0]], verbosity=2)
