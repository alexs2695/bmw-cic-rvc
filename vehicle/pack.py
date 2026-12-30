"""Generate matched, single-operation CIC media. No customer data in ZIPs."""
from pathlib import Path
import hashlib
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
MODES = {"01-Backup": "backup", "02-Installation": "install",
         "03-Diagnose": "logs", "04-Rueckbau": "remove"}


def package():
    out = HERE / "out"
    helper = (out / "MAINT").read_bytes()
    if not helper.startswith(b"\x7fELF") or b"1019C-car 0.5" not in helper or b"E91_FAULT" in helper:
        raise ValueError("Wrong USB program")
    template = (HERE / "launcher.sh").read_text()
    target = out / "media"
    target.mkdir(exist_ok=True)
    lines = []
    for label, action in MODES.items():
        name = f"{label}-{action}.zip"
        token = hashlib.sha256(action.encode() + helper).hexdigest()
        launcher = template.replace("@TOKEN@", token).replace("@SHORT@", token[:12])
        launcher = launcher.replace("@ACTION@", action)
        with tempfile.TemporaryDirectory() as work:
            plain = Path(work) / "launcher.sh"
            encoded = Path(work) / "copie_scr.sh"
            plain.write_text(launcher)
            subprocess.run([sys.executable, "-I", HERE.parent / "tools/copiescr.py",
                            plain, encoded], check=True)
            entries = {"copie_scr.sh": encoded.read_bytes(), "E91/MAINT": helper,
                       "E91/READY.TXT": (token + "\n").encode()}
            with zipfile.ZipFile(target / name, "w") as archive:
                for key, data in entries.items():
                    info = zipfile.ZipInfo(key)
                    info.external_attr = 0o100755 << 16
                    archive.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED)
        lines.append(hashlib.sha256((target / name).read_bytes()).hexdigest() + "  " + name)
    (target / "SHA256SUMS.txt").write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    package()
