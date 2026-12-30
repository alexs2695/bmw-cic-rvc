"""Use a separate QEMU unit with the local E91 image and the 1019C lab plugin."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import select
import struct
import subprocess
import sys
import tempfile
import time

from cic.control import Client, most
from cic.screen import rdiff, read_ppm
from picture import Video

LAB = Path(__file__).resolve().parent
EMU = LAB.parents[1] / "bmw-cic-emulator"
BASE = Path(os.environ["CIC_VAR"])
KIT = BASE / "E91-K10185A"
UNIT = "e91park"
HMI = "5514d06f6b6896d0cefa91755b89fd4d30fcd65eae237e3cf6a6d39891156fab"
LOG = "/bin/cat /mnt/hbdebug/parkmenu/plugin.log"
NORMAL = (90, 45, 24, 65, 56, 94, 135, 75)
NEAR = (90, 120, 110, 60, 55, 18, 35, 90)


def build_image(work: Path) -> Path:
    spec = json.loads((KIT / "unit-e91.json").read_text())
    for entry in [*spec["files"], *spec["bootstrap"], spec["startup"]]:
        key = "elf" if "elf" in entry else "src"
        entry[key] = str(KIT / entry[key])
    files = {f["path"]: f for f in spec["files"]}
    hmi = Path(files["usr/Hmi/bin/HmiMain"]["src"])
    if hashlib.sha256(hmi.read_bytes()).hexdigest() != HMI:
        raise RuntimeError("Das Parkmenü benötigt deine 1019C Build 91. Start abgebrochen.")

    exbox = files["etc/coding/ExBox"]
    coding = bytearray(Path(exbox["src"]).read_bytes())
    if len(coding) != 120:
        raise RuntimeError("Unerwartete Größe des ExBox-Codierblocks.")
    coding[0] = (coding[0] & ~0x08) | 0x24  # PDC, L6 Parkmenü, kein Top View
    coding[6] = 11                         # RVC_CIC, simulierter Eingang
    coding[22] |= 0x10                     # MACRO_REARVIEW
    coding[24] = (coding[24] & 0x07) | 0x28  # 4 vorne, 4 hinten, vertikal
    (work / "ExBox").write_bytes(coding)
    exbox["src"] = str(work / "ExBox")
    # 1019C copies the vehicle database to a fixed path despite the -rw argument.
    spec["links"].append({"path": "usr/Hmi/data/rw", "target": "/mnt/hbuser/e91-hmi/rw"})
    marker = work / "lab"
    marker.write_text("QEMU only\n")
    spec["files"].append({"path": "etc/parkmenu-e91-lab", "src": str(marker), "mode": "0o444"})
    spec["files"].append({"path": "usr/bin/e91-video", "src": str(LAB / "out/e91-video"),
                          "mode": "0o555"})
    for suffix in ("manifest", "xml", "so"):
        src = LAB / "out" / "PRK" / ("ParkingMenu." + suffix)
        if not src.is_file():
            raise RuntimeError(f"{src.name} fehlt. Zuerst lab/build.sh ausführen.")
        entry = {"path": "mnt/EFS_RO/Hmi/data/ro/Plugins/PRK/" + src.name,
                 "src": str(src), "mode": "0o444"}
        if suffix == "so":
            entry.update(mode="0o555", align=4096)
        spec["files"].append(entry)
    plan = work / "lab.json"
    plan.write_text(json.dumps(spec))
    image = work / "lab.ifs"
    subprocess.run([sys.executable, "-I", EMU / "emulator/image/mkifs.py", plan, image], check=True)
    return image


def wait_for_boot(proc: subprocess.Popen, unit: str) -> Client:
    # Only ever use the control socket created by our own child.
    sock = BASE / "ctl" / f"{unit}-{proc.pid}.sock"
    client = Client(str(sock))
    deadline = time.monotonic() + 150
    while proc.poll() is None and time.monotonic() < deadline:
        time.sleep(0.5)
        if sock.exists():
            status = client.status()
            if status["hmi_ready"] and status["unit"] == unit and status["ephemeral"]:
                return client
    raise RuntimeError("Der E91-Parktest konnte die HMI nicht starten.")


def setup_video(client: Client) -> None:
    boot = client.sh("/bin/cat /dev/shmem/nmboot", timeout=10)
    registry = bytearray.fromhex(boot.splitlines()[0].removeprefix("hex "))
    if len(registry) != 64 or registry[:12] != bytes.fromhex("00 40 02 00 01 00 02 00 0A 01 0C 00"):
        raise RuntimeError("Die simulierte MOST-Geräteliste hat sich geändert.")
    # Keep all 13 emulated devices and append the video router and display sink.
    registry.extend(bytes.fromhex("01 0E D7 01 01 0F D8 01"))
    registry[1] = len(registry)
    client.inj("hex " + registry.hex(" "))
    time.sleep(0.4)
    client.inj(most(2, 0, 0xA00, [2]))
    time.sleep(0.7)
    client.inj(most(0xD7, 1, 0x062, [0] * 5))
    client.inj(most(0xD8, 1, 0xC05, [0, 0]))
    time.sleep(0.4)


def drive(client: Client, action: str) -> None:
    # CPxyVehicle inputs only. The plugin and BMW HMI process all parking events.
    def vehicle(function, *values):
        client.inj(most(5, 0, function, list(values)))

    if action == "aus":
        vehicle(0x230, 0)
        vehicle(0x22C, 1)
    elif action in ("p", "r"):
        vehicle(0x22C, 2 if action == "r" else 1)
        vehicle(0x231, 0, 8, *NORMAL)
        vehicle(0x230, 1)
    elif action in ("nah", "normal"):
        vehicle(0x231, 0, 8, *(NEAR if action == "nah" else NORMAL))
    else:
        print("Befehle im Terminal mit Enter bestätigen.  p  ·  r  ·  nah  ·  normal  ·  aus  ·  ende")


class Steering:
    """Simulated sensor. No coordinates or rendered lines leave the guest."""
    def __init__(self, client, video):
        self.client, self.video = client, video
        self.number = self.angle = 0
        self.valid = False
        self.sent = 0.0

    def set(self, angle, valid=True):
        if not -540 <= angle <= 540:
            raise ValueError("Bitte einen Winkel von −540 bis +540 Grad eingeben.")
        self.number = self.number % 32767 + 1
        data = struct.pack(">HhBh", 0x9191, angle, valid, self.number)
        self.client.inj(most(5, 0, 0x505, list(data)))
        self.angle, self.valid = angle, valid
        self.sent = time.monotonic()

    def refresh(self):
        if self.valid and time.monotonic() - self.sent >= 0.5:
            self.set(self.angle)


def expect_layer(client, steering, valid, video=True):
    expected = f"GF1 {steering.number} {steering.angle} {int(valid)} {int(valid and video)} {int(video)}"
    deadline = time.monotonic() + 4
    while True:
        reply = client.sh("/bin/cat /dev/shmem/e91-gfx", timeout=3).strip()
        if reply == expected:
            print(reply)
            return
        if time.monotonic() >= deadline:
            raise RuntimeError(f"Grafikstatus {reply!r}, erwartet {expected!r}")
        time.sleep(0.10)


def check_guides(path, angle):
    # A status bit alone cannot show whether BMW graphics obscure the layer.
    width, height, rgb = read_ppm(path)
    if (width, height) != (1280, 480):
        raise RuntimeError("Unerwartete Bildschirmgröße.")
    colors = [bytes.fromhex(c) for c in ("ff493d", "ffce32", "55fb7e")]
    rows = [rgb[(y*width+222)*3:(y*width+942)*3] for y in range(180, 460)]
    counts = [sum(row.count(c) for row in rows) for c in colors]
    if angle is None:
        if any(counts):
            raise RuntimeError("Hilfslinien trotz fehlendem Signal.")
        return
    if min(counts) < 800:
        raise RuntimeError(f"Hilfslinien im Kamerafenster unvollständig {counts}")
    # Locate the green ends in the far part of the view.
    xs = [x for row in rows[:75] for x in range(720) if row[x*3:x*3+3] == colors[2]]
    if not xs:
        raise RuntimeError("Keine grünen Linien im Fernbereich.")
    shift = sum(xs)/len(xs) - 360
    if (angle == 0 and abs(shift) > 2) or (angle and shift*angle <= 0):
        raise RuntimeError("Falsche Richtung der Hilfslinien.")
    print(f"Winkel {angle:+d}°, Pixel je Farbe {counts}, Versatz {shift:+.1f} px")


def check(client: Client, steering: Steering) -> None:
    shots = {}

    def shot(key, name):
        png = Path(client.ok(f"shot {name}", 30))
        shots[key] = str(png.with_suffix(".ppm"))
        print(png)

    drive(client, "r")
    time.sleep(2)
    for angle in (-360, 0, 360, 540, None, -540):
        steering.set(angle or 0, angle is not None)
        expect_layer(client, steering, angle is not None)
        time.sleep(0.25)
        shot(angle, f"lenkung-{angle}")
        check_guides(shots[angle], angle)

    # Stop sending angle messages. The unaltered video must remain visible.
    expect_layer(client, steering, False)
    shot("timeout", "winkel-timeout")
    check_guides(shots["timeout"], None)
    if rdiff(shots[None], shots["timeout"], (222, 0, 942, 480)) != 0:
        raise RuntimeError("Zeitüberschreitung und ungültiger Winkel zeigen verschiedene Bilder.")
    if steering.video.payload is not steering.video.plate:
        raise RuntimeError("Der Sender hat das Parkplatzbild verändert.")
    for a, b in ((-360, 0), (0, 360), (360, None), (540, -540)):
        if rdiff(shots[a], shots[b], (222, 180, 942, 460)) < 1000:
            raise RuntimeError("Die Spuren sind im Kamerafenster nicht sichtbar.")
        if not 0 <= rdiff(shots[a], shots[b], (950, 0, 1220, 480)) <= 100:
            raise RuntimeError("Die Lenkung hat die PDC-Ansicht verändert.")

    # Compare automatic fallback with the BMW view selected via iDrive.
    for enabled in (False, True):
        client.key("enter")
        time.sleep(1.3)
        steering.set(180)
        expect_layer(client, steering, True, video=enabled)
        time.sleep(0.25)
        key = "toggle-on" if enabled else "toggle-off"
        shot(key, key)
        check_guides(shots[key], 180 if enabled else None)

    # Keep steering fresh while the video producer alone stops.
    steering.video.paused.set()
    deadline = time.monotonic() + 7
    while time.monotonic() < deadline:
        steering.set(180)
        if client.sh("/bin/cat /dev/shmem/e91-video", timeout=3).strip() == "0":
            break
        time.sleep(0.45)
    else:
        raise RuntimeError("Die Kamera blieb trotz Videoausfall aktiv.")
    expect_layer(client, steering, True, video=False)
    time.sleep(1)
    shot("loss", "bildausfall")
    check_guides(shots["loss"], None)
    if rdiff(shots["loss"], shots[None], (450, 120, 700, 460)) < 10000:
        raise RuntimeError("Die BMW-Heckansicht fehlt nach dem Videoausfall.")

    if not 0 <= rdiff(shots["loss"], shots["toggle-off"], (350, 50, 900, 460)) < 100:
        raise RuntimeError("Die automatische Heckansicht unterscheidet sich von der iDrive-Auswahl.")

    steering.video.paused.clear()
    drive(client, "p")
    time.sleep(1)
    for action in ("r", "p", "nah", "aus"):
        drive(client, action)
        time.sleep(2.5)
        steering.set(0)
        expect_layer(client, steering, True, video=action == "r")
        time.sleep(0.2)
        shot(action, "park-" + action)
        check_guides(shots[action], 0 if action == "r" else None)
    if rdiff(shots["r"], shots["p"], (450, 120, 700, 460)) < 10000:
        raise RuntimeError("Die Kameraansicht hat die große PDC-Ansicht nicht abgelöst.")
    if rdiff(shots["p"], shots["nah"], (1000, 25, 1170, 459)) < 500:
        raise RuntimeError("Die Abstandsgrafik rechts hat sich nicht geändert.")
    home = str(Path(shots["aus"]).with_name("shot-boot.ppm"))
    if not 0 <= rdiff(home, shots["aus"], (300, 0, 1000, 480)) < 2000:
        raise RuntimeError("Das Startmenü ist nach dem Ausschalten der PDC nicht wieder sichtbar.")
    mtp = client.ok("logs mtp 600", 30)
    log = client.sh(LOG, timeout=10)
    for expected in ("fb=D7 inst=01 fkt=0060 op=6", "fb=D8 inst=01 fkt=0C01 op=6"):
        if expected not in mtp:
            raise RuntimeError("Videoanforderung fehlt. " + expected)
    if "E91 video timeout, PDC fallback" not in log:
        raise RuntimeError("Der Rückfall auf PDC fehlt im Plugin-Protokoll.")
    if "the camera comes on" not in log or "PDC off: the menu closes" not in log:
        raise RuntimeError("Der Wechsel im Plugin konnte nicht bestätigt werden.")
    if client.status()["resets"]:
        raise RuntimeError("Die HMI wurde während des Tests neu gestartet.")
    print("GF1, Lenkwinkel, Signalausfälle, Wiederanlauf, 8-fach-PDC und Menü geprüft. 0 Resets.")


def interactive(proc, client, steering):
    drive(client, "r")
    steering.set(0)
    print("Rückwärtsgang aktiv. Der Parkplatz ist simuliert, die Linien sind unkalibriert.")
    print("p = PDC vorwärts   r = rückwärts   nah / normal = Abstände   aus = PDC aus   ende = schließen")
    print("links / mitte / rechts   winkel -270   demo   keinwinkel   kamera = MacBook für 15 Sekunden")
    print("bildaus = Videoausfall   bildan = Testbild zurück und Rückfahransicht neu öffnen")
    print("Im Terminal eingeben und Enter drücken. Im QEMU-Fenster bedient Enter den iDrive-Knopf.")
    while proc.poll() is None:
        steering.refresh()
        if select.select([sys.stdin], [], [], 0.25)[0]:
            line = sys.stdin.readline()
            if not line or line.strip().lower() == "ende":
                return
            command = line.strip().lower()
            turns = {"links": -360, "mitte": 0, "rechts": 360}
            try:
                if command in turns:
                    steering.set(turns[command])
                elif command.startswith("winkel "):
                    steering.set(int(command.split(maxsplit=1)[1]))
                elif command == "keinwinkel":
                    steering.set(0, False)
                elif command == "bildaus":
                    steering.video.paused.set()
                elif command == "bildan":
                    steering.video.paused.clear()
                    drive(client, "p")
                    time.sleep(0.6)
                    drive(client, "r")
                elif command == "kamera":
                    from mac_preview import preview
                    try:
                        preview(steering, proc)
                    except (OSError, subprocess.SubprocessError) as exc:
                        print("Kamera-Vorschau nicht verfügbar.", exc)
                elif command == "demo":
                    drive(client, "r")
                    for angle in [*range(0, -361, -60), *range(-300, 361, 60), *range(300, -1, -60)]:
                        steering.set(angle)
                        time.sleep(0.12)
                else:
                    drive(client, command)
            except ValueError as exc:
                print(exc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true", help="Testlauf ohne Fenster")
    args = parser.parse_args()
    print("BMW E91 · CIC 1019C · Parkmenü 0.4 mit QNX-Hilfslinien")
    with tempfile.TemporaryDirectory(prefix="park-", dir=BASE) as folder, Video(Path(folder)/"frames") as video:
        image = build_image(Path(folder))
        unit = "e91gfx" if args.test else UNIT
        cmd = [sys.executable, "-m", "cic", "run", unit, "--profile", "e91",
               "--image", str(image), "--snapshot", "off", "--ephemeral"]
        if args.test:
            cmd.append("--headless")
        env = dict(os.environ, CIC_QEMU=str(LAB / "qemu-video.sh"),
                   PARK_QEMU=os.environ["CIC_QEMU"], PARK_FRAMES=str(video.path))
        proc = subprocess.Popen(cmd, cwd=EMU, stdin=subprocess.DEVNULL, env=env)
        client = None
        try:
            client = wait_for_boot(proc, unit)
            log = client.sh(LOG, timeout=10)
            required = ("create 0.4-e91-1019c-gf", "the camera comes on in reverse and with its button",
                        "E91 steering listener ready")
            if not all(message in log for message in required):
                raise RuntimeError("Das Parkmenü-Plugin ist nicht bereit.")
            setup_video(client)
            client.sh("/usr/bin/e91-video </dev/null >/dev/null 2>&1 & echo ok", timeout=10)
            steering = Steering(client, video)
            if args.test:
                check(client, steering)
            else:
                interactive(proc, client, steering)
        finally:
            if proc.poll() is None:
                if client is None:
                    proc.terminate()
                else:
                    try:
                        client.ok("quit", 5)
                    except OSError:
                        proc.terminate()
            proc.wait(timeout=45)
        if proc.returncode:
            raise SystemExit(proc.returncode)


if __name__ == "__main__":
    main()
