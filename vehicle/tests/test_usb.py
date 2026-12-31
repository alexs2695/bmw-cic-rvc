"""Black-box installer tests on a disposable disk tree, never live mount points."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
import zlib

HERE = Path(__file__).resolve().parents[1]
DATA = bytes(range(256)) * 1024
NAMES = ["E91.OWN", "ParkingMenu.so", "ParkingMenu.xml", "ParkingMenu.manifest"]


class USBTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.build = tempfile.TemporaryDirectory()
        work = Path(cls.build.name)
        cls.exe = work / "installer"
        items = []
        for i, name in enumerate(NAMES):
            blob = ("test%d" % i).encode()
            items.append('{"%s", (const unsigned char *)"%s", 5, %du}' %
                         (name, blob.decode(), zlib.crc32(blob)))
        (work / "payload.h").write_text(
            "#define IMAGE_SIZE 262144u\n#define HMI_START 1024u\n#define HMI_SIZE 8192u\n"
            "#define HMI_CRC %du\nstatic const struct asset files[] = {%s};\n" %
            (zlib.crc32(DATA[1024:9216]), ", ".join(items)))
        subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-std=gnu99",
                        "-DE91_REHEARSAL", "-DE91_MENU", "-I", str(work), str(HERE / "installer.c"),
                        str(HERE / "menu.c"), str(HERE / "tests/screen.c"),
                        "-o", str(cls.exe), "-lz", *os.getenv("TEST_FLAGS", "").split()], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.build.cleanup()

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.base = self.root / "mnt/EFS_RO/Hmi/data/ro/Plugins"
        self.dst = self.base / "PRK"
        self.usb = self.root / "usb"
        self.dev = self.root / "dev/fs0"
        self.ram = self.root / "dev/shmem"
        for directory in (self.base / "CPL", self.usb, self.ram, self.root / "mnt/hbdebug"):
            directory.mkdir(parents=True)
        self.dev.write_bytes(DATA)
        self.coding = self.root / "dev/eeprom/Coding/Cod_Master"
        self.coding.mkdir(parents=True)
        (self.coding / "HMI").write_bytes(b"\x00"*19 + b"\x08" + b"\x00"*100)
        (self.coding / "ExBox").write_bytes(b"\x04" + bytes(5) + b"\xff" + bytes(17) + b"\xa8" + bytes(95))
        self.other = self.base / "CPL/keep"
        self.other.write_text("unchanged")

    def invoke(self, action, ok=True, fault=""):
        result = subprocess.run([self.exe, "usb", action], cwd=self.root, text=True,
                                capture_output=True, env=dict(os.environ, E91_FAULT=fault))
        self.assertEqual(result.returncode == 0, ok, result.stdout + result.stderr)
        self.assertGreaterEqual(result.returncode, 0)
        self.assertEqual(self.other.read_text(), "unchanged")
        self.assertFalse((self.root / "RW").exists())
        return result.stdout

    def menu(self, keys, ok=True, fault=""):
        marker = self.usb / "E91/START.TXT"
        marker.parent.mkdir(exist_ok=True)
        marker.touch()
        channel = self.root / "dev/ipc/ioc/ch4"
        channel.parent.mkdir(parents=True, exist_ok=True)
        stream = bytearray()
        position = 0x8123
        for seq, key in enumerate("-" + keys, 1):
            if key in "+-":
                position += 1 if key == "+" else -1
                msg = bytes([16, 12, 0, 7, 6, 0, 1, 29, seq,
                             position >> 8, position & 255, 30, 0])
            else:
                msg = bytes([32, 12, 0, 7, 6, 0, 1, 29, seq, int(key != "u"),
                             0, 0 if key == "b" else 30, 2 if key == "b" else 1])
            stream.extend(b"\x40\x01\x12\x01\x02\xe5\x01\x0c" + msg + b"\xfa\xde")
        channel.write_bytes(stream)
        return self.invoke("menu", ok, fault)

    def test_install_progress(self):
        result = self.menu("+du+dub")
        progress = [int(line.split()[1]) for line in result.splitlines()
                    if line.startswith("PROGRESS ")]
        self.assertEqual(progress, list(range(0, 101, 5)))
        self.assertLess(result.index("VERIFIED "), result.index("PROGRESS 90"))
        self.assertLess(result.index("DONE install"), result.index("PROGRESS 100"))
        self.assertNotIn("PROGRESS ", self.menu("++++du+dub"))

    def test_progress_stops_at_failure(self):
        for fault, expected in (("backup-write", 5), ("readback", 45), ("verify", 95)):
            with self.subTest(fault=fault):
                result = self.menu("+du+dub", False, fault)
                self.assertIn("ERROR install", result)
                self.assertIn(f"FAILED {expected}", result)
                self.assertNotIn("PROGRESS 100", result)
                self.assertFalse(self.dst.exists())

    def test_menu_requires_two_distinct_presses_and_explicit_choice(self):
        for keys in ("b", "+dudub", "+dudduub", "+dubub", "+du+ubb"):
            self.assertNotIn("DONE install", self.menu(keys))
            self.assertFalse(self.dst.exists())
            self.assertFalse((self.usb / "SAVE").exists())
        self.assertIn("DONE install", self.menu("+du+dub"))
        self.assertTrue(self.dst.exists())
        self.assertIn("DONE remove", self.menu("++++du+dub"))
        self.assertFalse(self.dst.exists())

    def test_menu_checks_compatibility_and_readiness(self):
        self.assertNotIn("DONE activate", self.menu("++dub"))
        self.assertFalse(self.dst.exists())
        self.invoke("install")
        self.assertNotIn("DONE activate", self.menu("++dub"))
        self.ready()
        self.assertIn("DONE activate", self.menu("++du+dub"))
        self.invoke("remove")
        self.dev.write_bytes(bytes(len(DATA)))
        self.assertNotIn("DONE install", self.menu("+dub"))
        self.assertFalse(self.dst.exists())

    def test_menu_fails_closed_on_truncated_input_and_failed_backup(self):
        self.menu("+du+d", False)
        self.assertFalse(self.dst.exists())
        (self.usb / "SAVE").touch()
        self.assertIn("ERROR install", self.menu("+du+dub", False))
        self.assertFalse(self.dst.exists())
        self.assertFalse((self.ram / "e91prk.lock").exists())

    def test_coding_and_crash_history(self):
        (self.coding / "HMI").write_bytes(bytes(120))
        self.invoke("install", False)
        self.assertFalse(self.dst.exists())
        self.invoke("backup")
        path, = self.usb.glob("SAVE/*/HMI.BIN")
        self.assertEqual(path.read_bytes(), bytes(120))
        self.assertEqual((path.parent / "EXBOX.BIN").read_bytes(), (self.coding / "ExBox").read_bytes())
        (self.coding / "HMI").write_bytes(bytes([8])*120)
        strikes = self.root / "mnt/hbdebug/e91prk-06.strikes"
        strikes.write_bytes(b"unrelated")
        self.invoke("install", False)
        self.assertEqual(strikes.read_bytes(), b"unrelated")
        strikes.unlink()
        self.invoke("install")
        strikes.write_bytes(b"xx")
        self.invoke("remove")
        self.assertFalse(strikes.exists())

    def test_reversal_preserves_non_owned_data(self):
        self.invoke("install")
        original = (self.coding / "HMI").read_bytes()
        (self.coding / "ExBox").unlink()
        strikes = self.root / "mnt/hbdebug/e91prk-06.strikes"
        strikes.write_bytes(b"new unrelated records")
        self.invoke("remove", False)
        self.assertTrue(self.dst.exists())
        self.assertEqual((self.coding / "HMI").read_bytes(), original)
        self.assertEqual(strikes.read_bytes(), b"new unrelated records")

    def ready(self):
        (self.ram / "e91prk.ready").write_bytes(b"1019C-car 0.6 stock\n")

    def test_coding_roundtrip(self):
        original = (self.coding / "ExBox").read_bytes()
        self.invoke("install")
        self.assertEqual((self.coding / "ExBox").read_bytes(), original)
        self.invoke("activate", False)
        self.ready()
        self.invoke("activate")
        active = bytearray(original)
        active[0], active[6], active[22], active[24] = 0x24, 11, 0x10, 0x28
        self.assertEqual((self.coding / "ExBox").read_bytes(), active)
        self.invoke("activate")
        self.invoke("remove")
        self.assertEqual((self.coding / "ExBox").read_bytes(), original)
        self.assertFalse(self.dst.exists())
        self.assertFalse((self.root / "mnt/hbdebug/e91prk-06.orig").exists())
        self.assertEqual(len(list(self.usb.glob("SAVE/*/OK.TXT"))), 1)

    def test_missing_or_changed_backup_blocks_activation(self):
        self.invoke("install")
        self.ready()
        original = (self.coding / "ExBox").read_bytes()
        backup, = self.usb.glob("SAVE/*/EXBOX.BIN")
        backup.write_bytes(bytes(120))
        self.invoke("activate", False)
        self.assertEqual((self.coding / "ExBox").read_bytes(), original)
        self.invoke("remove")
        self.assertFalse(self.dst.exists())

    def test_unrelated_coding_change_and_partial_recovery(self):
        self.invoke("install")
        self.ready()
        original = (self.coding / "ExBox").read_bytes()
        self.invoke("activate")
        changed = bytearray((self.coding / "ExBox").read_bytes())
        changed[70] ^= 0x01
        (self.coding / "ExBox").write_bytes(changed)
        self.invoke("remove", False)
        self.assertEqual((self.coding / "ExBox").read_bytes(), changed)
        self.assertTrue(self.dst.exists())
        changed[70] ^= 0x01
        changed[0] = original[0]
        (self.coding / "ExBox").write_bytes(changed)
        self.invoke("remove")
        self.assertEqual((self.coding / "ExBox").read_bytes(), original)
        self.assertFalse(self.dst.exists())

    def test_interrupted_activation(self):
        self.invoke("install")
        self.ready()
        original = (self.coding / "ExBox").read_bytes()
        for fault in ("coding0", "coding1", "coding2", "coding3", "coding-readback"):
            self.ready()
            self.invoke("activate", False, fault)
            self.assertEqual((self.coding / "ExBox").read_bytes(), original)
            self.assertTrue(self.dst.exists())

    def test_interrupted_restoration_keeps_plugin(self):
        self.invoke("install")
        self.ready()
        self.invoke("activate")
        self.invoke("remove", False, "restore1")
        self.assertTrue(self.dst.exists())
        self.assertEqual((self.coding / "ExBox").read_bytes()[0] & 0x20, 0)
        self.invoke("remove")
        self.assertFalse(self.dst.exists())

    def test_other_sensor_layout_and_already_coded(self):
        for byte, value in ((24, 0x30), (0, 0x2c), (6, 14), (22, 16)):
            stock = bytearray((self.coding / "ExBox").read_bytes())
            altered = stock.copy()
            altered[byte] = value
            (self.coding / "ExBox").write_bytes(altered)
            self.invoke("install", False)
            self.assertFalse(self.dst.exists())
            (self.coding / "ExBox").write_bytes(stock)

    def test_missing_journal_blocks_removal(self):
        self.invoke("install")
        self.ready()
        self.invoke("activate")
        (self.root / "mnt/hbdebug/e91prk-06.orig").unlink()
        self.invoke("remove", False)
        self.assertTrue(self.dst.exists())

    def test_reject_damaged_record_and_flash(self):
        self.invoke("install")
        self.ready()
        record = self.root / "mnt/hbdebug/e91prk-06.orig"
        marker = record.read_bytes()
        record.write_bytes(marker[:-1] + bytes([marker[-1] ^ 1]))
        self.invoke("activate", False)
        self.invoke("remove", False)
        record.write_bytes(marker)
        backup, = self.usb.glob("SAVE/*/FS0.IMG")
        backup.write_bytes(DATA[:-1] + b"\x00")
        self.invoke("activate", False)
        self.assertTrue(self.dst.exists())
        self.invoke("remove")

    def test_conflicting_plugin_and_hmi_after_install(self):
        self.invoke("install")
        self.ready()
        marker = self.dst / "extra"
        marker.touch()
        self.invoke("activate", False)
        marker.unlink()
        hmi = self.coding / "HMI"
        stock = hmi.read_bytes()
        hmi.write_bytes(stock[:-1]+b"\x01")
        self.invoke("activate", False)
        self.invoke("remove", False)
        hmi.write_bytes(stock)
        self.invoke("remove")

    def test_roundtrip(self):
        self.invoke("install")
        self.assertEqual(sorted(os.listdir(self.dst)), sorted(NAMES))
        backup, = self.usb.glob("SAVE/*/FS0.IMG")
        self.assertEqual(backup.read_bytes(), DATA)
        self.assertTrue((backup.parent / "OK.TXT").is_file())
        self.invoke("install")
        self.assertEqual(len(list(self.usb.glob("SAVE/*/FS0.IMG"))), 1)
        self.invoke("remove")
        self.invoke("remove")
        self.assertFalse(self.dst.exists())
        self.assertEqual(backup.read_bytes(), DATA)
        self.assertEqual(self.dev.read_bytes(), DATA)
        self.invoke("install")
        self.assertEqual(len(list(self.usb.glob("SAVE/*/FS0.IMG"))), 2)

    def test_preflight_bad_firmware_and_size(self):
        for blob in (DATA[:-1], DATA+b"X", DATA[:4100]+b"z"+DATA[4101:]):
            self.dev.write_bytes(blob)
            self.invoke("install", False)
            self.assertFalse(self.dst.exists())
            self.assertFalse(list(self.usb.glob("SAVE/*/OK.TXT")))

    def test_unrelated_or_modified(self):
        self.dst.mkdir()
        (self.dst / NAMES[1]).write_text("existing")
        for action in ("install", "remove"):
            self.invoke(action, False)
            self.assertEqual((self.dst / NAMES[1]).read_text(), "existing")

    def test_foreign_file_no_delete(self):
        self.invoke("install")
        (self.dst / "extra").write_text("other")
        self.invoke("remove", False)
        self.assertTrue((self.dst / NAMES[-1]).exists())
        (self.dst / "extra").unlink()
        (self.dst / NAMES[1]).chmod(0o600)
        (self.dst / NAMES[1]).write_text("wrong")
        self.invoke("remove", False)
        self.assertTrue((self.dst / NAMES[-1]).exists())

    def test_symlink(self):
        self.dst.symlink_to(self.base / "CPL")
        self.invoke("install", False)
        self.invoke("remove", False)

    def test_backup_only_and_collection(self):
        self.invoke("backup")
        self.assertFalse(self.dst.exists())
        self.assertTrue(list(self.usb.glob("SAVE/*/OK.TXT")))
        self.invoke("logs", False)
        (self.ram / "e91prk.log").write_text("sample")
        self.invoke("logs")
        self.invoke("logs")
        logs = list(self.usb.glob("LOG*/PARK.TXT"))
        self.assertEqual(len(logs), 2)
        self.assertEqual(logs[0].read_text(), "sample")
        self.assertFalse(self.dst.exists())

    def test_abort_before_and_during_writes(self):
        for fault in ("no-space", "readback", "backup-write", "no-flash-space", "mount",
                      "write0", "write1", "write2", "write3", "verify", "remount-once"):
            with self.subTest(fault=fault):
                if fault == "remount-once":
                    self.invoke("install", True, fault)
                    self.invoke("remove")
                else:
                    self.invoke("install", False, fault)
                self.assertFalse(self.dst.exists())
                if fault in ("no-space", "readback", "backup-write"):
                    self.assertFalse(list(self.usb.glob("SAVE/*/OK.TXT")))

    def test_interrupted_removal_and_no_old_backup_required(self):
        self.invoke("install")
        (self.dst / NAMES[-1]).unlink()
        (self.usb / "SAVE").rename(self.root / "saved")
        self.invoke("install", False)
        self.invoke("remove")
        self.assertFalse(self.dst.exists())

    def test_usb_corruption_and_bad_command(self):
        (self.usb / "SAVE").write_text("occupied")
        self.invoke("install", False)
        self.invoke("unknown", False)
        self.assertFalse(self.dst.exists())


if __name__ == "__main__":
    unittest.main()
