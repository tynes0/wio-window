import argparse
import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile

SPEC = importlib.util.spec_from_file_location("setup_glfw", Path(__file__).parents[1] / "scripts/SetupGlfw.py")
SETUP = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(SETUP)


class DependencySetup(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="wiowindow-setup-test-")
        self.addCleanup(self.temporary.cleanup)
        # Production ROOT is canonical. Match that invariant in temp fixtures:
        # Windows short paths and macOS /var -> /private/var are aliases.
        self.parent = Path(self.temporary.name).resolve()
        self.root = self.parent / "checkout"
        self.root.mkdir()
        self.target = self.root / "native/include/GLFW/glfw3.h"
        self.member = "include/GLFW/glfw3.h"
        self.files = {self.member: ("native/include/GLFW/glfw3.h", SETUP.digest(b"header"))}
        for name, value in (("ROOT", self.root), ("FILES", self.files)):
            scope = patch.object(SETUP, name, value)
            scope.start()
            self.addCleanup(scope.stop)

    def options(self, **changes):
        values = dict(check=False, replace=False, headers_only=True, archive=None)
        values.update(changes)
        return argparse.Namespace(**values)

    def test_destination_escape_is_rejected(self):
        with patch.object(SETUP, "FILES", {self.member: ("../escape.h", SETUP.digest(b"header"))}):
            with self.assertRaisesRegex(ValueError, "escapes the checkout"):
                SETUP.install(self.options(check=True))
        self.assertFalse((self.parent / "escape.h").exists())

    def archive(self, data=b"header"):
        archive = self.parent / "archive.zip"
        with zipfile.ZipFile(archive, "w") as output:
            output.writestr("glfw-3.4.bin.WIN64/" + self.member, data)
            output.writestr("../../escape.txt", b"must never be extracted")
        return archive

    def test_valid_files_do_not_download(self):
        self.target.parent.mkdir(parents=True)
        self.target.write_bytes(b"header")
        with patch.object(SETUP, "urlopen", side_effect=AssertionError("unexpected network")):
            SETUP.install(self.options(check=True))

    def test_check_preserves_modified_files(self):
        self.target.parent.mkdir(parents=True)
        self.target.write_bytes(b"user edits")
        with self.assertRaisesRegex(ValueError, "Missing or modified"):
            SETUP.install(self.options(check=True))
        self.assertEqual(self.target.read_bytes(), b"user edits")

    def test_install_preserves_modified_files_without_replace(self):
        self.target.parent.mkdir(parents=True)
        self.target.write_bytes(b"user edits")
        with self.assertRaisesRegex(ValueError, "Preserving modified"):
            SETUP.install(self.options())
        self.assertEqual(self.target.read_bytes(), b"user edits")

    def test_bad_archive_hash_writes_nothing(self):
        archive = self.archive()
        with self.assertRaisesRegex(ValueError, "archive SHA-256 mismatch"):
            SETUP.install(self.options(archive=archive))
        self.assertFalse(self.target.exists())

    def test_bad_member_hash_writes_nothing(self):
        archive = self.archive(b"corrupted")
        with patch.object(SETUP, "ARCHIVE_SHA256", SETUP.digest(archive.read_bytes())):
            with self.assertRaisesRegex(ValueError, "member SHA-256 mismatch"):
                SETUP.install(self.options(archive=archive))
        self.assertFalse(self.target.exists())

    def test_install_selects_only_verified_members(self):
        archive = self.archive()
        with patch.object(SETUP, "ARCHIVE_SHA256", SETUP.digest(archive.read_bytes())):
            SETUP.install(self.options(archive=archive))
        self.assertEqual(self.target.read_bytes(), b"header")
        self.assertFalse((self.parent / "escape.txt").exists())
        self.assertEqual(list(self.target.parent.glob(".glfw-*")), [])

    def test_reviewed_replace_is_explicit(self):
        self.target.parent.mkdir(parents=True)
        self.target.write_bytes(b"reviewed edits")
        archive = self.archive()
        with patch.object(SETUP, "ARCHIVE_SHA256", SETUP.digest(archive.read_bytes())):
            SETUP.install(self.options(archive=archive, replace=True))
        self.assertEqual(self.target.read_bytes(), b"header")


if __name__ == "__main__":
    unittest.main()
