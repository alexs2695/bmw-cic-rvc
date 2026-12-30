"""Pin this car's 1019C release without packaging proprietary BMW files."""
import hashlib
from pathlib import Path
import sys
import zlib

HMI_SHA256 = "5514d06f6b6896d0cefa91755b89fd4d30fcd65eae237e3cf6a6d39891156fab"
HMI_SIZE = 16556032
HMI_START = 0x2AD3000
FLASH_SIZE = 134217728
NAMES = ("ParkingMenu.so", "ParkingMenu.xml", "ParkingMenu.manifest")


def emit(work, hmi):
    data = hmi.read_bytes()
    if len(data) != HMI_SIZE or hashlib.sha256(data).hexdigest() != HMI_SHA256:
        raise ValueError("Wrong 1019C HMI")
    files = {name: (work / "PRK" / name).read_bytes() for name in NAMES}
    if b"1019C-car 0.5" not in files[NAMES[0]] or b"fake-mtp" in files[NAMES[0]]:
        raise ValueError("Vehicle build required")
    version = hashlib.sha256(b"".join(files.values())).hexdigest()
    marker = f"E91 PRK 1019C-car 0.5 {version}\n".encode()
    records = {"E91.OWN": marker, **files}
    with (work / "vehicle/payload.h").open("w") as out:
        print(f"#define IMAGE_SIZE {FLASH_SIZE}u\n#define HMI_START {HMI_START}u", file=out)
        print(f"#define HMI_SIZE {HMI_SIZE}u\n#define HMI_CRC {zlib.crc32(data)}u", file=out)
        assets = []
        for i, (name, blob) in enumerate(records.items()):
            print(f"static const unsigned char asset{i}[] = {{", file=out)
            for pos in range(0, len(blob), 24):
                print(",".join(map(str, blob[pos:pos+24])) + ",", file=out)
            print("};", file=out)
            assets.append(f'{{"{name}", asset{i}, {len(blob)}u, {zlib.crc32(blob)}u}}')
        print("static const struct asset files[] = {" + ",\n".join(assets) + "};", file=out)


if __name__ == "__main__":
    emit(Path(sys.argv[1]), Path(sys.argv[2]))
