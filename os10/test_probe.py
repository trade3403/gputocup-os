import hashlib
import pathlib
import tempfile
import unittest
from probe import verify_iso

class TestISO(unittest.TestCase):
    def test_digest(self):
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d) / "test.iso"
            p.write_bytes(b"test")
            digest = hashlib.sha256(b"test").hexdigest()
            self.assertEqual(verify_iso(p, digest), digest)
            with self.assertRaises(ValueError):
                verify_iso(p, "0" * 64)
            with self.assertRaises(ValueError):
                verify_iso(p, "bad")
            with self.assertRaises(ValueError):
                verify_iso(pathlib.Path(d), digest)

if __name__ == "__main__":
    unittest.main()
