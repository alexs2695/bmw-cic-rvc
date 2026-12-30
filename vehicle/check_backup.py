#!/usr/bin/env python3
"""Read one completed backup folder. No files are modified or sent."""
import hashlib
from pathlib import Path
import re
import sys
import zlib

HMI_SHA256 = "5514d06f6b6896d0cefa91755b89fd4d30fcd65eae237e3cf6a6d39891156fab"


def check(folder, size=134217728, start=0x2AD3000, length=16556032, expected=HMI_SHA256):
    for name in ("HMI.BIN", "EXBOX.BIN", "OK.TXT", "FS0.IMG"):
        path = folder / name
        if not path.is_file() or path.is_symlink():
            raise ValueError(f"{name} fehlt oder ist keine normale Datei.")
        n = path.stat().st_size
        if name.endswith(".BIN") and n != 120 or name == "OK.TXT" and n > 1024:
            raise ValueError(f"{name} hat eine unerwartete Größe.")
    receipt = (folder / "OK.TXT").read_text(encoding="ascii")
    match = re.search(r"^1019C Build 91\nFS0\.IMG bytes=(\d+) crc32=([0-9a-f]{8})$", receipt, re.M)
    if not match or int(match[1]) != size:
        raise ValueError("Sicherungsprotokoll fehlt oder ist ungültig.")
    for name in ("HMI.BIN", "EXBOX.BIN"):
        crc = zlib.crc32((folder / name).read_bytes())
        if f"{name} crc32={crc:08x}" not in receipt.splitlines():
            raise ValueError(f"{name} stimmt nicht mit dem Backup überein.")
    image = folder / "FS0.IMG"
    if image.stat().st_size != size:
        raise ValueError("Größe des Flash-Abbilds stimmt nicht.")
    crc = 0
    sha = hashlib.sha256()
    with image.open("rb") as stream:
        while True:
            block = stream.read(1024 * 1024)
            if not block:
                break
            sha.update(block)
            crc = zlib.crc32(block, crc)
        if stream.tell() != size or crc != int(match[2], 16):
            raise ValueError("Flash-Abbild weicht vom geprüften Backup ab.")
        stream.seek(start)
        if hashlib.sha256(stream.read(length)).hexdigest() != expected:
            raise ValueError("HmiMain entspricht nicht deiner 1019C.")
    return sha.hexdigest()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Bitte genau einen Sicherungsordner angeben.")
    try:
        fingerprint = check(Path(sys.argv[1]))
    except (OSError, ValueError) as exc:
        sys.exit(f"STOPP – {exc}")
    print("OK – Abbild, Prüfsumme und 1019C stimmen. Beide Codierdateien stimmen mit dem Protokoll überein.")
    print("SHA-256 für deine private Kopie", fingerprint)
