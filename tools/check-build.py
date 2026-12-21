"""Offline check of K132 output files only. Never opens a device or invokes an uploader."""
from hashlib import sha256
from pathlib import Path
import argparse
import os
import struct

build_root = Path(__file__).resolve().parents[1] / ".pio/build"
core = Path(os.environ.get("PLATFORMIO_CORE_DIR", "~/.platformio")).expanduser()
parts = core / "packages/framework-arduinoespressif32/tools/partitions"


def require(test, message):
    if not test:
        raise SystemExit(message)


def check_image(name, data):
    require(len(data) > 56 and data[0] == 0xE9, f"{name}: invalid image")
    require(data[12:14] == b"\x09\x00", f"{name}: expected ESP32-S3")
    require(data[2:4] == b"\x02\x3f", f"{name}: expected DIO, 8 MB, 80 MHz")
    require(data[23] == 1 and sha256(data[:-32]).digest() == data[-32:],
            f"{name}: missing or invalid appended digest")


def check_table(data):
    expected = [
        ("nvs", 1, 2, 0x9000, 0x5000),
        ("otadata", 1, 0, 0xe000, 0x2000),
        ("app0", 0, 16, 0x10000, 0x330000),
        ("app1", 0, 17, 0x340000, 0x330000),
        ("spiffs", 1, 130, 0x670000, 0x180000),
        ("coredump", 1, 3, 0x7f0000, 0x10000),
    ]
    require(len(data) == 3072, "Unexpected partition table length")
    for index, (label, kind, subtype, start, size) in enumerate(expected):
        record = struct.pack("<HBBII16sI", 0x50aa, kind, subtype, start, size, label.encode(), 0)
        require(data[index*32:index*32+32] == record, f"Unexpected partition at {label}")
    require(data[192:194] == b"\xeb\xeb" and data[224:] == b"\xff" * (3072-224),
            "Unexpected extra partition or missing checksum record")
    # Match the entire table, including its checksum and padding, to the reviewed build.
    require(sha256(data).hexdigest() == "1d9cca96de0fe07ad7fc0648b9878ddecd9ce565e38b589ad20fea698ed4c80c",
            "Partition table changed since review")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--env", choices=["m5stack-stamps3", "k132-usb-probe"], default="m5stack-stamps3")
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--standalone", action="store_true", help="merge the reviewed default K132 build")
    action.add_argument("--verify-standalone", type=Path, metavar="FILE", help="compare a merged file to this build")
    args = parser.parse_args()
    packaging = args.standalone or args.verify_standalone is not None
    require(not packaging or args.env == "m5stack-stamps3", "Never package the USB probe")
    components = {}
    build = build_root / args.env
    for path, limit in [(build / "bootloader.bin", 0x8000), (build / "partitions.bin", 0x1000),
                        (parts / "boot_app0.bin", 0x2000), (build / "firmware.bin", 0x330000)]:
        data = path.read_bytes()
        require(0 < len(data) <= limit, f"{path.name}: outside region size")
        digest = sha256(data).hexdigest()
        if path.name == "partitions.bin":
            check_table(data)
        elif path.name == "boot_app0.bin":
            require(digest == "f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0",
                    "OTA initialization image changed since review")
        else:
            check_image(path.name, data)
            if packaging and path.name == "bootloader.bin":
                require(digest == "1776e4dd896a69d0a5c2e79957b0e2a88aa4129b1381d6478683515a1f6af343",
                        "Bootloader changed since review")
            if path.name == "firmware.bin":
                require((b"Plug in, then OK" in data) == (args.env == "k132-usb-probe"),
                        "Unexpected USB startup variant")
        components[path] = data
        print(path.name, len(data), digest)
    if packaging:
        from standalone import package
        try:
            package(build_root.parents[1], core, components, args.verify_standalone)
        except ValueError as exc:
            raise SystemExit(f"Invalid standalone package: {exc}")
        return
    print("PASS local files only. Device layout, recovery and upload addresses require separate review.")


if __name__ == "__main__":
    main()
