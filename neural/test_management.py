"""Management regression tests: use a temporary profile, never the real Worker."""
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from manage_neural import (ACTIVE, PREVIOUS, DISABLED, MARKER, managed_root,
                           registration_root, switch, disable, remove_managed)
from setup_neural import atomic_write, read_registration

class ManagementTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name)
        self.config = self.base / "CMXNeural"
        self.config.mkdir()
        self.installs = self.config / "installations"
        self.installs.mkdir()

    def worker(self, root):
        (root / ".venv" / "Scripts").mkdir(parents=True)
        (root / ".venv" / "Scripts" / "python.exe").touch()
        (root / "bridge_worker.py").touch()
        return root

    def managed(self, name="worker-0.9.4b-abcd1234"):
        root = self.worker(self.installs / name)
        (root / MARKER).write_text(json.dumps({"product":"CMXNeural","directory":name,"version":"0.9.4b"}))
        return root

    def put(self, slot, root):
        data = (str(root)+"\n").encode("utf-8")
        atomic_write(self.config / slot, data)
        return data

    def test_bad_registration(self):
        for value in (None, b"", b"relative\n", b"x\0", b"one\ntwo", b"\xff"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                registration_root(value)

    def test_disable_and_restore_unicode(self):
        root = self.worker(self.base / "Worker ñ with spaces")
        data = self.put(ACTIVE, root)
        disable(self.config, data)
        self.assertIsNone(read_registration(self.config / ACTIVE))
        self.assertEqual(read_registration(self.config / DISABLED), data)
        self.assertEqual(switch(self.config, DISABLED, None), root)
        self.assertEqual(registration_root(read_registration(self.config / ACTIVE)).resolve(), root.resolve())
        self.assertTrue(root.is_dir())

    def test_rollback_swaps_registration(self):
        old = self.worker(self.base / "old")
        new = self.managed()
        self.put(PREVIOUS, old)
        data = self.put(ACTIVE, new)
        self.assertEqual(switch(self.config, PREVIOUS, data), old)
        self.assertEqual(read_registration(self.config / PREVIOUS), data)
        self.assertTrue(new.is_dir())

    def test_disabled_restore_refuses_active(self):
        root = self.managed()
        data = self.put(ACTIVE, root)
        self.put(DISABLED, self.worker(self.base / "old"))
        with self.assertRaises(RuntimeError):
            switch(self.config, DISABLED, data)
        self.assertEqual(read_registration(self.config / ACTIVE), data)

    def test_missing_rollback_preserves_active(self):
        data = self.put(ACTIVE, self.managed())
        self.put(PREVIOUS, self.base / "missing")
        with self.assertRaises(RuntimeError):
            switch(self.config, PREVIOUS, data)
        self.assertEqual(read_registration(self.config / ACTIVE), data)

    def test_concurrent_registration_preserved(self):
        root = self.managed()
        data = self.put(ACTIVE, root)
        new = self.put(ACTIVE, self.worker(self.base / "another"))
        with self.assertRaises(RuntimeError):
            disable(self.config, data)
        with self.assertRaises(RuntimeError):
            remove_managed(self.config, data)
        self.assertEqual(read_registration(self.config / ACTIVE), new)
        self.assertTrue(root.is_dir())

    def test_uninstall_only_managed(self):
        root = self.managed()
        other = self.managed("worker-0.9.4b-zzzz1234")
        self.put(PREVIOUS, other)
        data = self.put(ACTIVE, root)
        self.assertTrue(managed_root(self.config, root))
        self.assertEqual(remove_managed(self.config, data), root)
        self.assertFalse(root.exists())
        self.assertTrue(other.exists())
        self.assertIsNone(read_registration(self.config / ACTIVE))
        self.assertIsNone(read_registration(self.config / DISABLED))
        self.assertEqual(registration_root(read_registration(self.config / PREVIOUS)), other)

    def test_external_never_deleted(self):
        root = self.worker(self.base / "worker-0.9.4b-abcd1234")
        (root / MARKER).write_text(json.dumps({"product":"CMXNeural","directory":root.name,"version":"0.9.4b"}))
        data = self.put(ACTIVE, root)
        self.assertFalse(managed_root(self.config, root))
        with self.assertRaises(RuntimeError):
            remove_managed(self.config, data)
        self.assertTrue(root.exists())
        self.assertEqual(read_registration(self.config / ACTIVE), data)

    def test_unmarked_new_folder_refused(self):
        root = self.worker(self.installs / "worker-0.9.4b-abcd1234")
        self.assertFalse(managed_root(self.config, root))

    def test_legacy_complete_only(self):
        root = self.worker(self.installs / "worker-0.9.4-abcd1234")
        self.assertFalse(managed_root(self.config, root))
        (root / "installed-packages.txt").write_text("example")
        (root / "diagnostic.json").write_text(json.dumps({"mock":False,"models":[{"model":"htdemucs"},{"model":"htdemucs_6s"}]}))
        self.assertTrue(managed_root(self.config, root))

    def test_reparse_refused(self):
        root = self.managed()
        with patch("manage_neural.reparse", side_effect=lambda path: path == root):
            self.assertFalse(managed_root(self.config, root))

    def test_delete_failure_retains_disabled_registration(self):
        root = self.managed()
        data = self.put(ACTIVE, root)
        with patch("manage_neural.shutil.rmtree", side_effect=PermissionError("locked")):
            with self.assertRaises(PermissionError):
                remove_managed(self.config, data)
        self.assertIsNone(read_registration(self.config / ACTIVE))
        self.assertEqual(read_registration(self.config / DISABLED), data)
        self.assertTrue(root.exists())

if __name__ == "__main__":
    unittest.main(verbosity=2)
