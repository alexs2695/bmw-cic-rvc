"""Exercise the actual car binary twice with the local ephemeral 1019C image."""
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
from cic.screen import rdiff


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
    probe = ("/bin/mkdir -p usb/E91 && /bin/cp /usr/bin/vrehearse usb/E91/MAINT && "
             "/bin/cp /usr/bin/vtoken usb/E91/INSTALL.TXT && /bin/ksh /usr/bin/vscript && "
             "/bin/cat usb/RESULT.TXT")
    result = client.sh(cmd + probe, timeout=110)
    print("QNX launcher", result)
    assert "DONE install" in result and "INSTALLED 1019C-car" in result, result
    for marker, action in (("AKTIV", "activate"), ("LOG", "logs"), ("RUECK", "remove")):
        if action == "activate":
            result = client.sh(cmd + "/bin/cp /dev/shmem/e91prk.ready dev/shmem/e91prk.ready && echo OK")
            assert "OK" in result, result
        probe = (f"/bin/mv usb/E91/FERTIG.TXT usb/E91/{marker}.TXT && "
                 "/bin/ksh /usr/bin/vscript && /bin/cat usb/RESULT.TXT")
        result = client.sh(cmd + probe, timeout=110)
        print("QNX launcher", marker, result.splitlines()[-1:])
        assert f"DONE {action}" in result, result
    result = client.sh(cmd + "/mnt/EFS_RO/opt/bin/cmp -s /etc/coding/ExBox "
                       "dev/eeprom/Coding/Cod_Master/ExBox && "
                       "test ! -d mnt/EFS_RO/Hmi/data/ro/Plugins/PRK && echo verified")
    assert "verified" in result, result


def run(active):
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
        if not active:
            archive, = (ROOT / "vehicle/out/media").glob("*.zip")
            with zipfile.ZipFile(archive) as z:
                (work / "encoded").write_bytes(z.read("copie_scr.sh"))
                (work / "vtoken").write_bytes(z.read("E91/INSTALL.TXT"))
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
            spec["files"].append({"path": "usr/bin/vrehearse", "mode": "0o555",
                                  "src": str(ROOT / "vehicle/out/REHEARSE")})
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
            print("PASS", unit)
        finally:
            if proc.poll() is None:
                if client:
                    client.ok("quit", 5)
                else:
                    proc.terminate()
            proc.wait(timeout=45)
        assert not proc.returncode


if __name__ == "__main__":
    for enabled in (False, True):
        run(enabled)
