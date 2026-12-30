"""Short opt-in preview. Only open a uniquely identified built-in MacBook camera."""
import os
from pathlib import Path
import re
import select
import shutil
import subprocess
import sys
import time

from PIL import Image

from picture import WIDTH, HEIGHT, i420, picture


def macbook_name(listing):
    cameras = listing.partition("AVFoundation video devices:")[2].partition("AVFoundation audio devices:")[0]
    names = re.findall(r"\[\d+\]\s+([^\n\r:]+)", cameras)
    # macOS also advertises Desk View, external USB cameras and Continuity Camera.
    builtin = [name.strip() for name in names if re.fullmatch(
        r'(?:Kamera von [„"]MacBook(?: Pro| Air)?[“"]|MacBook(?: Pro| Air)? Camera)',
        name.strip(), re.IGNORECASE)]
    if len(builtin) != 1:
        raise ValueError("Keine eindeutige MacBook-Kamera gefunden. Es bleibt beim Testbild.")
    return builtin[0]


def frames(program, source, duration, stop):
    """Return local RGB frames, with a deadline even if AVFoundation stops responding."""
    cmd = [program, "-nostdin", "-hide_banner", "-loglevel", "error", *source,
           "-an", "-t", str(duration), "-vf",
           "fps=10,scale=720:480:force_original_aspect_ratio=increase,crop=720:480,hflip",
           "-pix_fmt", "rgb24", "-f", "rawvideo", "pipe:1"]
    proc = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                            stderr=subprocess.DEVNULL, bufsize=0)
    deadline = time.monotonic() + duration
    data = bytearray()
    got_frame = False
    try:
        while time.monotonic() < deadline and not stop():
            if not select.select([proc.stdout], [], [], 0.1)[0]:
                if got_frame and time.monotonic() - last > 0.7:
                    raise ValueError("Kamerabild unterbrochen. Zurück zum Testbild.")
                continue
            chunk = os.read(proc.stdout.fileno(), WIDTH * HEIGHT * 3 - len(data))
            if not chunk:
                break
            data.extend(chunk)
            if len(data) == WIDTH * HEIGHT * 3:
                got_frame = True
                last = time.monotonic()
                yield Image.frombytes("RGB", (WIDTH, HEIGHT), bytes(data))
                data.clear()
        if not got_frame and not stop():
            raise ValueError("Kein Kamerabild. Bitte den macOS-Kamerazugriff für Terminal prüfen.")
    finally:
        proc.stdout.close()
        if proc.poll() is None:
            proc.terminate()
        try:
            proc.wait(timeout=1)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()


def preview(steering, emulator):
    program = shutil.which("ffmpeg") or "/usr/local/bin/ffmpeg"
    if not Path(program).is_file():
        raise ValueError("Für die optionale Kamera-Vorschau fehlt FFmpeg.")
    if steering.client.sh("/bin/cat /dev/shmem/e91-video", timeout=3).strip() != "1":
        raise ValueError("Zuerst mit r die Rückfahransicht öffnen.")
    listing = subprocess.run([program, "-nostdin", "-hide_banner", "-f", "avfoundation",
                              "-list_devices", "true", "-i", ""],
                             capture_output=True, text=True, timeout=10)
    name = macbook_name(listing.stderr)
    source = ["-f", "avfoundation", "-framerate", "30", "-i", name + ":none"]
    print("Lokale MacBook-Vorschau für maximal 15 Sekunden. Enter beendet die Vorschau.")
    cancelled = False

    def stop():
        nonlocal cancelled
        if not cancelled and select.select([sys.stdin], [], [], 0)[0]:
            sys.stdin.readline()
            cancelled = True
        if cancelled or emulator.poll() is not None:
            return True
        steering.refresh()
        return False

    feed = frames(program, source, 15, stop)
    try:
        for frame in feed:
            steering.video.payload = i420(picture(frame))
    finally:
        feed.close()
        steering.video.payload = steering.video.plate
        print("MacBook-Vorschau beendet.")
