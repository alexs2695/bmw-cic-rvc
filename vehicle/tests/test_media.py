"""Verify the shipped archives and run each launcher against a local test double."""
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import zipfile

HERE = Path(__file__).resolve().parents[1]
OUT = HERE / "out"
TOOL = HERE.parent / "tools/copiescr.py"


class Media(unittest.TestCase):
    def test_media(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            archive, = (OUT / "media").glob("*.zip")
            usb = root / "stick"
            with zipfile.ZipFile(archive) as z:
                self.assertIsNone(z.testzip())
                self.assertEqual(sorted(z.namelist()),
                                 ["E91/MAINT", "E91/START.TXT", "LIESMICH.TXT", "copie_scr.sh"])
                z.extractall(usb)
            payload = usb / "E91/MAINT"
            self.assertEqual(payload.read_bytes(), (OUT / "MAINT").read_bytes())
            manifest = (OUT / "media/SHA256SUMS.txt").read_text()
            self.assertIn(hashlib.sha256(archive.read_bytes()).hexdigest() + "  " + archive.name, manifest)
            plain = root / "plain"
            subprocess.run([sys.executable, "-I", TOOL, usb / "copie_scr.sh", plain],
                           capture_output=True, check=True)
            text = plain.read_text()
            self.assertNotIn("slay ", text)
            for src, dst in (("/fs/usb0", str(usb)), ("/tmp/e91maint", str(root / "ram")),
                             ("/mnt/EFS_RO/opt/bin/cmp", "/usr/bin/cmp"),
                             ("/mnt/EFS_RO/opt/bin/chmod", "/bin/chmod"),
                             ("/bin/sync", "/usr/bin/true"), ("/usr/bin/rm", "/bin/rm")):
                text = text.replace(src, dst)
            plain.write_text(text)
            first = usb / "E91/START.TXT"
            marker = first.read_bytes()
            self.assertEqual(marker, (hashlib.sha256(payload.read_bytes()).hexdigest() + "\n").encode())
            self.assertIn(b"1019C USB MENU", payload.read_bytes())
            payload.write_text('#!/bin/sh\necho "$2" >> "$1/ran"\n')
            first.write_text("wrong\n")
            subprocess.run(["/bin/ksh", plain], check=False)
            self.assertFalse((usb / "ran").exists())
            first.write_bytes(marker)
            for _ in range(2):
                subprocess.run(["/bin/ksh", plain], check=True)
                self.assertEqual(first.read_bytes(), marker)
            self.assertEqual((usb / "ran").read_text(), "menu\nmenu\n")
            self.assertFalse(list(root.glob("ram.*")))


if __name__ == "__main__":
    unittest.main()
