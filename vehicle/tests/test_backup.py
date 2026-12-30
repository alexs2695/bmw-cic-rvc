"""Verify backup verification without using a real CIC dump."""
import hashlib
from pathlib import Path
import tempfile
import unittest
import zlib
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))


class Backup(unittest.TestCase):
    def test_receipt_and_firmware(self):
        from check_backup import check
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            data = b"unitimage"
            digest = hashlib.sha256(data[2:6]).hexdigest()
            for name in ("HMI.BIN", "EXBOX.BIN"):
                (folder / name).write_bytes(bytes(120))
            image = folder / "FS0.IMG"
            image.write_bytes(data)
            with self.assertRaises(ValueError):
                check(folder, 9, 2, 4, digest)
            checksum = zlib.crc32(bytes(120))
            (folder / "OK.TXT").write_text(
                f"1019C Build 91\nFS0.IMG bytes=9 crc32={zlib.crc32(data):08x}\n"
                f"HMI.BIN crc32={checksum:08x}\nEXBOX.BIN crc32={checksum:08x}\n")
            self.assertEqual(check(folder, 9, 2, 4, digest), hashlib.sha256(data).hexdigest())
            with self.assertRaises(ValueError):
                check(folder, 9, 2, 4, "0"*64)
            (folder / "EXBOX.BIN").write_bytes(b"a" * 120)
            with self.assertRaises(ValueError):
                check(folder, 9, 2, 4, digest)
            (folder / "EXBOX.BIN").write_bytes(bytes(120))
            for blob in (data[:-1], data[:-1] + b"m", data + b"x"):
                image.write_bytes(blob)
                with self.assertRaises(ValueError):
                    check(folder, 9, 2, 4, digest)


if __name__ == "__main__":
    unittest.main()
