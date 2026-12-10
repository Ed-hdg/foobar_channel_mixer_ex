"""No GPU, no model downloads, no changes to the real Windows profile."""
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
from setup_neural import register, read_registration, atomic_write
from diagnose import check_model

class RegistrationTests(unittest.TestCase):
    def test_new_registration(self):
        with tempfile.TemporaryDirectory() as directory:
            config = Path(directory)
            root = config / "Worker with spaces ñ"
            root.mkdir()
            path = config / "worker_path.txt"
            self.assertIsNone(read_registration(path))
            register(config, root, None)
            self.assertEqual(path.read_text(encoding="utf-8").strip(), str(root.resolve()))
            self.assertFalse((config / "worker_path.previous.txt").exists())

    def test_preserve_previous(self):
        with tempfile.TemporaryDirectory() as directory:
            config = Path(directory)
            path = config / "worker_path.txt"
            old = b"old-worker\r\n"
            atomic_write(path, old)
            register(config, config / "new-worker", old)
            self.assertEqual((config / "worker_path.previous.txt").read_bytes(), old)
            self.assertNotEqual(path.read_bytes(), old)

    def test_concurrent_change(self):
        with tempfile.TemporaryDirectory() as directory:
            config = Path(directory)
            path = config / "worker_path.txt"
            atomic_write(path, b"someone-else\n")
            with self.assertRaises(RuntimeError):
                register(config, config / "new-worker", b"old\n")
            self.assertEqual(path.read_bytes(), b"someone-else\n")
            self.assertFalse((config / "worker_path.previous.txt").exists())

    def test_atomic_replace_failure_keeps_file(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "worker_path.txt"
            atomic_write(path, b"old")
            with patch("setup_neural.os.replace", side_effect=OSError("simulated failure")):
                with self.assertRaises(OSError):
                    atomic_write(path, b"new")
            self.assertEqual(path.read_bytes(), b"old")
            self.assertEqual(list(root.iterdir()), [path])

class BridgeTests(unittest.TestCase):
    def test_four_stems(self):
        result = check_model("htdemucs", mock=True, timeout=30)
        self.assertEqual(len(result["sources"]), 5)
        self.assertLess(result["max_reconstruction_error"], 1e-5)

    def test_six_stems(self):
        result = check_model("htdemucs_6s", mock=True, timeout=30)
        self.assertEqual(len(result["sources"]), 7)
        self.assertLess(result["max_reconstruction_error"], 1e-5)

if __name__ == "__main__":
    unittest.main(verbosity=2)
