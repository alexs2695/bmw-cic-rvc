"""Create one matched USB package and a separate checksum for the release."""
from pathlib import Path
import hashlib
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
RELEASE = "BMW-CIC-RVC-1019C-0.6.0-rc.2.zip"


def package():
    out = HERE / "out"
    helper = (out / "MAINT").read_bytes()
    if not helper.startswith(b"\x7fELF") or b"1019C-car 0.6" not in helper or b"E91_FAULT" in helper:
        raise ValueError("Wrong USB program")
    if b"1019C USB MENU" not in helper:
        raise ValueError("Menu build required")
    target = out / "media"
    target.mkdir(exist_ok=True)
    if any(p.name != RELEASE for p in target.glob("*.zip")):
        raise ValueError("Archive older media outside out/media before building.")
    token = hashlib.sha256(helper).hexdigest()
    launcher = (HERE / "launcher.sh").read_text()
    launcher = launcher.replace("@TOKEN@", token).replace("@SHORT@", token[:12])
    with tempfile.TemporaryDirectory() as work:
        plain = Path(work) / "launcher.sh"
        encoded = Path(work) / "copie_scr.sh"
        plain.write_text(launcher)
        subprocess.run([sys.executable, "-I", HERE.parent / "tools/copiescr.py",
                        plain, encoded], check=True)
        entries = {"copie_scr.sh": encoded.read_bytes(), "E91/MAINT": helper,
                   "E91/START.TXT": (token + "\n").encode(),
                   "LIESMICH.TXT": (HERE / "LIESMICH.TXT").read_bytes()}
        with zipfile.ZipFile(target / RELEASE, "w") as archive:
            for name, data in entries.items():
                entry = zipfile.ZipInfo(name)
                entry.external_attr = (0o100755 if name == "E91/MAINT" else 0o100644) << 16
                archive.writestr(entry, data, compress_type=zipfile.ZIP_DEFLATED)
    digest = hashlib.sha256((target / RELEASE).read_bytes()).hexdigest()
    (target / "SHA256SUMS.txt").write_text(f"{digest}  {RELEASE}\n")


if __name__ == "__main__":
    package()
