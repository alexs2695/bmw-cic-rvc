"""Render the park test into the emulator's 720 x 480 I420 host-video plane."""
from functools import lru_cache
import math
import mmap
import random
import struct
import threading

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT = 720, 480
FRAME_SIZE = WIDTH * HEIGHT * 3 // 2
FONT = "/System/Library/Fonts/Supplemental/Arial Bold.ttf"


@lru_cache(maxsize=1)
def garage():
    """Fixed reference markings. The parking space and the paths share a projection."""
    scene = Image.new("RGB", (WIDTH, HEIGHT))
    draw = ImageDraw.Draw(scene)
    rand = random.Random(91)
    down, forward = math.sin(math.radians(23)), math.cos(math.radians(23))

    def project(x, z, height=0):
        y = 0.83 - height
        scale = 220 / (z * forward + y * down)
        return (round(360 + x * scale), round(240 + (y * forward - z * down) * scale))

    def panel(x, z, width, lo, hi, color):
        draw.polygon([project(x, z, hi), project(x + width, z, hi),
                      project(x + width, z, lo), project(x, z, lo)], fill=color)

    def ground(x, width, near, far, color):
        draw.polygon([project(x, near), project(x, far), project(x + width, far),
                      project(x + width, near)], fill=color)

    for y in range(HEIGHT):
        shade = 35 + y // 4 if y < 177 else 93 - (y - 177) // 8
        draw.line((0, y, WIDTH, y), fill=(shade, shade + 5, shade + 10))
    for _ in range(26000):
        x, y = rand.randrange(WIDTH), rand.randrange(182, HEIGHT)
        shade = 93 - (y - 177) // 8 + rand.randrange(-12, 12)
        draw.point((x, y), fill=(shade, shade + 5, shade + 10))
    # Concrete back wall, recessed lights, stripe and wheel stops.
    for i in range(-4, 5):
        x = i * 2.6
        panel(x - 1.3, 5.2, 2.6, 0, 2.85, "#838e97")
        panel(x - 1.3, 5.2, 2.6, 1.28, 1.91, "#315875")
        panel(x - 1.3, 5.2, 2.6, 0, 0.28, "#37434b")
        panel(x - 1.3, 5.2, 0.04, 0, 2.85, "#5c6872")
        draw.text(project(x, 5.2, 1.6), f"P {i+12}", font=ImageFont.truetype(FONT, 21),
                  fill="white", anchor="mm")
        panel(x - 0.69, 4.65, 1.38, 2.47, 2.52, "#f5ffff")
        ground(x - 1.31, 0.055, 0.24, 5.2, "#e1e3dc")
        ground(x - 1.25, 2.55, 4.5, 4.56, "#e1e3dc")
        for side in (-1, 1):
            xx = x + side * 0.72 - 0.31
            ground(xx, 0.62, 3.78, 4.05, "#353b3d")
            panel(xx, 3.84, 0.62, 0, 0.12, "#1c2328")
            panel(xx + 0.08, 3.84, 0.46, 0.05, 0.11, "#ffbc40")
    for side in (-1, 1):
        x = side * 1.65
        panel(x - 0.17, 2.62, 0.34, 0, 2.5, "#aab1b4")
        panel(x - 0.17, 2.62, 0.34, 0, 1.13, "#24292e")
        for j in range(3):
            panel(x - 0.17, 2.62, 0.34, 0.16 + j * 0.32, 0.31 + j * 0.32, "#e5aa3a")
    for z in (0.6, 1.2, 2.4, 3.3):
        ground(-0.09, 0.18, z, z + 0.024, "#bac2c8")
    return scene


def picture(source=None):
    """Only provide the scene. The guest draws all steering-dependent pixels."""
    image = (garage() if source is None else source).copy()
    draw = ImageDraw.Draw(image, "RGBA")
    draw.rectangle((196, 18, 332, 51), fill=(9, 15, 23, 218))
    draw.text((264, 35), "SIMULATION" if source is None else "MAC-TEST",
              font=ImageFont.truetype(FONT, 16), fill="#ffc652", anchor="mm")
    return image


def i420(image):
    y, u, v = image.convert("YCbCr").split()
    y = y.point(lambda level: 16 + level * 219 / 255)
    def chroma(channel):
        sub = channel.resize((WIDTH // 2, HEIGHT // 2), Image.Resampling.BOX)
        return sub.point(lambda level: 16 + level * 224 / 255).tobytes()
    return y.tobytes() + chroma(u) + chroma(v)


class Video:
    """Double-buffer QOVL v2. QEMU hides the image if frame updates stop."""
    def __init__(self, path):
        self.path = path
        self.plate = i420(picture())
        self.payload = self.plate
        self.paused = threading.Event()
        self.stop = threading.Event()
        self.worker = threading.Thread(target=self.stream, daemon=True)

    def __enter__(self):
        with self.path.open("w+b") as f:
            f.truncate(4096 + 2 * FRAME_SIZE)
            self.buf = mmap.mmap(f.fileno(), 0)
        struct.pack_into("<10I", self.buf, 0, 0x4C564F51, 2, 0, 0, WIDTH, HEIGHT,
                         WIDTH, 2, 0x30323449, FRAME_SIZE)
        self.worker.start()
        return self

    def stream(self):
        seq = 0
        while not self.stop.is_set():
            if self.paused.is_set():
                self.stop.wait(0.05)
                continue
            seq = (seq + 1) & 0xFFFFFFFF
            slot = seq & 1
            offset = 4096 + slot * FRAME_SIZE
            self.buf[offset:offset + FRAME_SIZE] = self.payload
            struct.pack_into("<I", self.buf, 12, slot)
            struct.pack_into("<I", self.buf, 8, seq)
            self.stop.wait(0.10)

    def __exit__(self, *_):
        self.stop.set()
        self.worker.join()
        self.buf.close()
