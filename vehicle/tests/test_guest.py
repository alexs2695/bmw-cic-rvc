"""Exercise both USB menus and the active park view on ephemeral E91 images."""
from pathlib import Path
import json
import zipfile
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lab"))
import park
from cic.control import most
from cic.screen import rdiff, read_ppm


def rehearsal(client):
    # All paths are inside a throwaway guest HDD, except immutable IFS inputs.
    # This SH-4 build cannot mount anything. Its test flash is just HmiMain.
    root = "/mnt/hbdebug/e91fixture"
    cmd = f"/bin/mkdir -p {root} && cd {root} && "
    setup = ("/bin/mkdir -p usb dev/shmem dev/eeprom/Coding/Cod_Master mnt/hbdebug "
             "mnt/EFS_RO/Hmi/data/ro/Plugins && "
             "/bin/ln -s /usr/bin/vfixture dev/fs0 && "
             "/bin/cp /etc/coding/HMI dev/eeprom/Coding/Cod_Master/HMI && "
             "/bin/cp /etc/coding/ExBox dev/eeprom/Coding/Cod_Master/ExBox && "
             "/bin/cp /dev/shmem/e91prk.log dev/shmem/e91prk.log && "
             "/bin/cp /usr/bin/vrehearse /tmp/vrehearse && "
             "/mnt/EFS_RO/opt/bin/cmp -s /usr/bin/vrehearse /tmp/vrehearse && "
             "/mnt/EFS_RO/opt/bin/chmod 500 /tmp/vrehearse && echo staged")
    result = client.sh(cmd + setup, timeout=30)
    assert 'staged' in result, result
    for action, expected in (("install", "INSTALLED 1019C-car"), ("install", "ALREADY INSTALLED"),
                             ("activate", "CAMERA ACTIVE"), ("activate", "ALREADY ACTIVE"),
                             ("logs", "LOG usb/LOG"), ("remove", "REMOVED PRK"),
                             ("remove", "ALREADY ABSENT")):
        if action == "activate" and expected == "CAMERA ACTIVE":
            live = client.sh(cmd + "/bin/cp /dev/shmem/e91prk.ready dev/shmem/e91prk.ready && echo OK")
            assert "OK" in live, live
        result = client.sh(cmd + f"/tmp/vrehearse usb {action}", timeout=110)
        print("Rehearsal", action, result)
        assert expected in result, result
        if action == "activate":
            verified = client.sh(cmd + "/mnt/EFS_RO/opt/bin/cmp -s dev/eeprom/Coding/Cod_Master/ExBox "
                                 "/usr/bin/vactive && echo verified")
            assert "verified" in verified, verified
    done = client.sh(cmd + "/mnt/EFS_RO/opt/bin/cmp -s dev/fs0 usb/SAVE/B0001/FS0.IMG && "
                     "test ! -d mnt/EFS_RO/Hmi/data/ro/Plugins/PRK && "
                     "/mnt/EFS_RO/opt/bin/cmp -s /etc/coding/ExBox dev/eeprom/Coding/Cod_Master/ExBox && "
                     "echo verified", timeout=60)
    assert 'verified' in done, done
    # Run the decoded ZIP launcher with the same SH-4 menu, against the
    # disposable fixture. The input goes through QEMU's iDrive controller.
    setup = ("/bin/mkdir -p usb/E91 && /bin/cp /usr/bin/vrehearse usb/E91/MAINT && "
             "/bin/cp /usr/bin/vtoken usb/E91/START.TXT && echo staged")
    assert "staged" in client.sh(cmd + setup)
    compare = "/mnt/EFS_RO/opt/bin/cmp -s "
    original = compare + "/etc/coding/ExBox dev/eeprom/Coding/Cod_Master/ExBox"
    plugin = "mnt/EFS_RO/Hmi/data/ro/Plugins/PRK"

    def wait_for(needle, allow_failure=False):
        deadline = time.monotonic() + 100
        while time.monotonic() < deadline:
            report = client.sh(cmd + "/bin/cat usb/RESULT.TXT", timeout=30)
            if needle in report:
                return report
            if not allow_failure and ("MENU error" in report or "ERROR " in report or "STOP " in report):
                break
            time.sleep(0.35)
        raise AssertionError(report)

    def shot(name, row=None):
        for _ in range(5):
            time.sleep(0.6)
            path = client.shot("usb-" + name)
            width, height, image = read_ppm(path)
            assert (width, height) == (1280, 480)
            pos = (((row or 0) + 24) * width + 590) * 3
            if row is None or image[pos:pos + 3] == bytes.fromhex("69e5ce"):
                print(path)
                return path
        raise AssertionError((name, image[pos:pos+3]))

    def start(fault=""):
        # iDrive also reaches HmiMain in this emulator. Start each simulated
        # insertion from the BMW home screen, as after a normal startup.
        client.key("MENU")
        time.sleep(0.7)
        env = f"E91_FAULT={fault} " if fault else ""
        result = client.sh(cmd + "/usr/bin/rm -f usb/RESULT.TXT && "
                           f"{env}/bin/ksh /usr/bin/vscript </dev/null >/dev/null 2>&1 & echo started")
        assert "started" in result, result
        wait_for("1019C USB MENU ready")
        print("Menu displayed")
        # The first absolute report sets the reference for this USB session.
        client.rot(-1)

    def close():
        client.key("BACK")
        result = wait_for("MENU closed")
        print(result.splitlines()[-3:])
        assert "ERROR" not in result, result

    def check_bar(path, value, failed=False):
        width, _, pixels = read_ppm(path)
        offset = (235 * width + 44) * 3
        color = bytes.fromhex("ffb05e" if failed else "69e5ce")
        expected = color * (value * 10) + bytes.fromhex("1c2b38") * (1000 - value * 10)
        assert pixels[offset:offset + 3000] == expected, (path, value)
        # The percentage is rendered separately from the bar.
        region = b"".join(pixels[(y * width + 1090) * 3:(y * width + 1210) * 3]
                          for y in range(218, 253))
        assert color in region, path

    def choose(action, step, fault=""):
        start(fault)
        if step:
            client.rot(step)
        shot(action, 106 + step * 54)
        client.key("enter")
        shot(action + "-confirm", 212)
        client.rot(1)
        shot(action + "-accept", 266)
        client.key("enter")
        if fault:
            result = wait_for("FAILED 45", allow_failure=True)
            assert "ERROR install" in result and "PROGRESS 100" not in result, result
            check_bar(shot("install-failed"), 45, failed=True)
            client.key("BACK")
            wait_for("MENU error", allow_failure=True)
            return result
        if action == "install":
            # Wait for the first successful preflight before sampling the display.
            wait_for("PROGRESS 5")
            # A frame during the copy must show a partially filled bar.
            for attempt in range(12):
                path = client.shot(f"usb-progress-{attempt}")
                width, _, pixels = read_ppm(path)
                offset = (235 * width + 44) * 3
                filled = pixels[offset:offset + 3000].count(bytes.fromhex("69e5ce"))
                if 0 < filled < 1000:
                    check_bar(path, filled // 10)
                    print("Progress frame", filled // 10, path)
                    break
                time.sleep(0.3)
            else:
                raise AssertionError("Missing intermediate progress frame")
        result = wait_for("DONE " + action)
        print("QNX menu", action, result.splitlines()[-4:])
        done = shot(action + "-done")
        if action == "install":
            result = wait_for("PROGRESS 100")
            values = [int(line.split()[1]) for line in result.splitlines()
                      if line.startswith("PROGRESS ")]
            assert values == list(range(0, 101, 5)), values
            assert result.index("DONE install") < result.index("PROGRESS 100")
            check_bar(done, 100)
            print("PASS progress", values)
        close()
        return result

    start()
    first = shot("start", 106)
    client.rot(1)
    shot("select", 160)
    client.key("enter")
    shot("cancel", 212)
    client.key("enter")
    shot("back", 160)
    close()
    assert "clean" in client.sh(cmd + original + " && test ! -d " + plugin + " && echo clean")
    assert rdiff(first, shot("closed"), (44, 106, 604, 424), tol=15) > 100000
    assert "VERIFIED" in choose("backup", 0)
    assert "Backup failed verification" in choose("install", 1, fault="readback")
    assert "clean" in client.sh(cmd + original + " && test ! -d " + plugin + " && echo clean")
    assert "INSTALLED 1019C-car" in choose("install", 1)
    assert "verified" in client.sh(cmd + original + " && " + compare +
                                   "dev/fs0 usb/SAVE/B0004/FS0.IMG && echo verified", timeout=60)
    start()
    client.rot(2)
    client.key("enter")
    shot("locked", 214)
    close()
    assert "verified" in client.sh(cmd + original + " && echo verified")
    # Use the readiness signal from the live stock-PDC test above.
    assert "OK" in client.sh(cmd + "/bin/cp /dev/shmem/e91prk.ready dev/shmem/e91prk.ready && echo OK")
    assert "CAMERA ACTIVE" in choose("activate", 2)
    assert "verified" in client.sh(cmd + compare + "dev/eeprom/Coding/Cod_Master/ExBox "
                                   "/usr/bin/vactive && echo verified")
    assert "LOG usb/LOG" in choose("logs", 3)
    assert "ROLLBACK OK" in choose("remove", 4)
    result = client.sh(cmd + original + " && test ! -d " + plugin +
                       " && test ! -e mnt/hbdebug/e91prk-06.orig && echo verified")
    assert "verified" in result, result
    print("PASS menu rollback, original coding verified")


def run(active, language="DE"):
    with tempfile.TemporaryDirectory(prefix="vtest-", dir=park.BASE) as directory:
        work = Path(directory)
        plan = work / "lab.json"
        park.LAB = work
        (work / "out").mkdir()
        (work / "out/PRK").symlink_to(ROOT / "vehicle/out/PRK")
        (work / "out/e91-video").touch()
        image = park.build_image(work)
        spec = json.loads(plan.read_text())
        spec["files"] = [f for f in spec["files"] if f["path"] not in
                         ("etc/parkmenu-e91-lab", "usr/bin/e91-video")]
        if not active:
            coding = park.KIT / "inputs/etc/coding/ExBox"
            (work / "vactive").write_bytes((work / "ExBox").read_bytes())
            spec["files"].append({"path": "usr/bin/vactive", "mode": "0o444",
                                  "src": str(work / "vactive")})
            stock = bytearray(coding.read_bytes())
            stock[24] = 0xa8
            (work / "ExBox").write_bytes(stock)
            archive, = (ROOT / "vehicle/out/media").glob(f"*-{language}.zip")
            with zipfile.ZipFile(archive) as z:
                (work / "encoded").write_bytes(z.read("copie_scr.sh"))
                (work / "vtoken").write_bytes(z.read("E91/START.TXT"))
            subprocess.run([sys.executable, "-I", ROOT / "tools/copiescr.py",
                            work / "encoded", work / "vscript"], check=True)
            launcher = (work / "vscript").read_text()
            (work / "vscript").write_text(launcher.replace("/fs/usb0", "usb"))
            spec["files"].append({"path": "usr/bin/vtoken", "mode": "0o444",
                                  "src": str(work / "vtoken")})
            spec["files"].append({"path": "usr/bin/vscript", "mode": "0o555",
                                  "src": str(work / "vscript")})
            # The normal /usr/Hmi path is hidden by the guest's data mount.
            spec["files"].append({"path": "usr/bin/vfixture", "mode": "0o444",
                                  "src": str(park.KIT / "inputs/usr/Hmi/bin/HmiMain")})
            helper = "REHEARSE-EN" if language == "EN" else "REHEARSE"
            spec["files"].append({"path": "usr/bin/vrehearse", "mode": "0o555",
                                  "src": str(ROOT / "vehicle/out" / helper)})
        plan.write_text(json.dumps(spec))
        subprocess.run([sys.executable, "-I", park.EMU / "emulator/image/mkifs.py",
                        plan, image], check=True)
        unit = "e91car" if active else "e91obs"
        proc = subprocess.Popen([sys.executable, "-m", "cic", "run", unit, "--profile", "e91",
                                 "--image", image, "--snapshot", "off", "--ephemeral", "--headless"],
                                cwd=park.EMU, stdin=subprocess.DEVNULL)
        client = None
        try:
            client = park.wait_for_boot(proc, unit)
            if active:
                park.setup_video(client)
            park.drive(client, "r")
            client.inj(most(5, 0, 0x505, [0x12, 0x34, 0, 90, 1, 0, 3]))
            time.sleep(2)
            shot = client.shot("vehicle-r")
            print(shot)
            park.drive(client, "p")
            time.sleep(2)
            front = client.shot("vehicle-p")
            park.drive(client, "nah")
            time.sleep(2)
            near = client.shot("vehicle-near")
            park.drive(client, "aus")
            time.sleep(2)
            print(client.shot("vehicle-off"))
            report = client.sh("/bin/cat /dev/shmem/e91prk.log", timeout=10)
            print(report)
            for tag in ("1019C-car", "pdc=1", "pdc=0", "rear=90,45,24,65", "front=56,94,135,75",
                        "front=55,18,35,90", "steerRaw=4660,90,1,3", "3B0=2"):
                assert tag in report, tag
            assert ("the camera comes on\n" in report) == active
            if active:
                assert "the camera goes off" in report
                assert rdiff(shot, front, (450, 120, 700, 460)) >= 10000
                assert rdiff(front, near, (1000, 25, 1170, 459)) >= 500
                assert "fb=D8 inst=01 fkt=0C01 op=6" in client.ok("logs mtp 600", 30)
            else:
                assert "observe only" in report and "the menu opens" not in report
                assert "Stock PDC observer ready for activation" in report
                rehearsal(client)
            assert client.status()["resets"] == 0
            print("PASS", unit, language if not active else "park view")
        finally:
            if proc.poll() is None:
                if client:
                    client.ok("quit", 5)
                else:
                    proc.terminate()
            proc.wait(timeout=45)
        assert not proc.returncode


if __name__ == "__main__":
    for language in ("EN", "DE"):
        print("Testing USB menu", language)
        run(False, language)
    run(True)
