import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Scripts"))
import JoinArena as join


class SharedCheckout(unittest.TestCase):
    def test_release_files(self):
        profile = json.loads(join.PROFILE.read_text(encoding="utf-8"))
        join.check_modules(profile)
        self.assertEqual(profile["studio"], join.Studio.INDEX)
        self.assertEqual(len({i["sha"] for i in profile["modules"].values()}), len(profile["modules"]))

    def test_wrong_branch_and_revision(self):
        join.check_revision("a" * 64, "a" * 12)
        for wrong in ("HEAD", "a", "b" * 12, "a" * 65):
            with self.assertRaises(ValueError):
                join.check_revision("a" * 64, wrong)

    def test_engine_and_preserving_work(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            build = root / "Build"
            build.mkdir()
            (build / "Build.version").write_text(json.dumps(dict(
                MajorVersion=5, MinorVersion=9, PatchVersion=0, Changelist=123)))
            self.assertEqual(join.check_engine(root, "5.9"), "5.9.0-123")
            with self.assertRaises(ValueError):
                join.check_engine(root, "5.6")
            fixture = {"sample": {"size": 4, "sha256": hashlib.sha256(b"1234").hexdigest()}}
            self.assertEqual(join.existing(root, fixture), ["sample"])
            (root / "sample").write_bytes(b"1234")
            self.assertEqual(join.existing(root, fixture), [])
            (root / "sample").write_bytes(b"9876")
            with self.assertRaises(ValueError):
                join.existing(root, fixture)
            self.assertEqual((root / "sample").read_bytes(), b"9876")
            with self.assertRaises(ValueError):
                join.existing(root, {"../outside": fixture["sample"]})

    def test_package_includes_cooked_data_and_both_tracks(self):
        h = hashlib.sha256(b"staged").hexdigest()
        profile = {"media": {join.MOVIE: h, join.FOLEY: h}}
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            stem = "BBAEBIUS/Content/Paks/game."
            for name in ("BBAEBIUS.exe", join.BINARY, join.SOUND, "BBAEBIUS/" + join.MOVIE,
                         stem + "pak", stem + "ucas", stem + "utoc"):
                file = root / name
                file.parent.mkdir(parents=True, exist_ok=True)
                file.write_bytes(b"staged")
            files = join.package_files(root, profile)
            self.assertEqual(len(files), 7)
            (root / (stem + "pak")).write_bytes(b"changed")
            self.assertNotEqual(files, join.package_files(root, profile))
            (root / join.SOUND).write_bytes(b"old")
            with self.assertRaisesRegex(ValueError, "Staged media"):
                join.package_files(root, profile)
            (root / (stem + "ucas")).unlink()
            with self.assertRaisesRegex(ValueError, "Missing cooked"):
                join.package_files(root, profile)

    def test_manifest_hash(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder, "index.json")
            path.write_bytes(b'{"files": {}}\r\n')
            expected = hashlib.sha256(b'{"files": {}}\n').hexdigest()
            self.assertEqual(join.manifest(path, expected), {})
            with self.assertRaises(ValueError):
                join.manifest(path, "0" * 64)


if __name__ == "__main__":
    unittest.main()
