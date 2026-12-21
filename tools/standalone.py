"""Package a previously checked K132 build. No port, upload or device access."""
import ast
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

ENV = "m5stack-stamps3"
OFFSETS = (0, 0x8000, 0xe000, 0x10000)


def resolved_layout(root, paths):
    # envdump can include private environment variables. Never print or save it.
    result = subprocess.run(
        [sys.executable, "-m", "platformio", "run", "-e", ENV, "-t", "envdump"],
        cwd=root, capture_output=True, text=True, errors="replace", timeout=120,
    )
    if result.returncode:
        raise SystemExit("Cannot resolve PlatformIO layout. Check the build environment.")

    def field(key, pattern):
        match = re.search(r"^  '" + key + r"': (" + pattern + r"),$",
                          result.stdout, re.MULTILINE | re.DOTALL)
        if not match:
            raise SystemExit(f"Cannot verify PlatformIO {key}")
        return ast.literal_eval(match[1])

    for key in ("BOARD", "PIOENV"):
        if field(key, r"'[^']+'") != ENV:
            raise SystemExit(f"Unexpected PlatformIO {key}")
    images = field("FLASH_EXTRA_IMAGES", r"\[.*?\]")
    actual = [(int(offset, 0), (root / name).resolve()) for offset, name in images]
    actual.append((int(field("ESP32_APP_OFFSET", r"'[^']+'"), 0), paths[-1].resolve()))
    if actual != list(zip(OFFSETS, (p.resolve() for p in paths), strict=True)):
        raise SystemExit("PlatformIO flash layout changed. Review it before packaging.")


def verify(blob, components):
    end = 0
    for offset, (path, data) in zip(OFFSETS, components.items(), strict=True):
        if offset < end or blob[end:offset] != b"\xff" * (offset - end):
            raise ValueError(f"invalid padding before {path.name}")
        end = offset + len(data)
        if blob[offset:end] != data:
            raise ValueError(f"missing or mismatched {path.name}")
    if len(blob) != end:
        raise ValueError("unexpected trailing data")
    return sha256(blob).hexdigest()


def package(root, core, components, candidate):
    paths = list(components)
    resolved_layout(root, paths)
    if candidate is not None:
        print("PASS standalone SHA-256", verify(candidate.read_bytes(), components))
        return

    build = paths[-1].parent
    output = build / "standalone-test.bin"
    metadata = output.with_suffix(".json")
    tool = core / "packages/tool-esptoolpy/esptool.py"
    with TemporaryDirectory(dir=build) as tmp:
        merged = Path(tmp) / output.name
        args = [sys.executable, str(tool), "--chip", "esp32s3", "merge_bin", "-o", str(merged)]
        for offset, path in zip(OFFSETS, paths, strict=True):
            args.extend([hex(offset), str(path)])
        # Avoid displaying the generic flash suggestion from esptool.
        subprocess.run(args, check=True, stdout=subprocess.DEVNULL)
        blob = merged.read_bytes()
        digest = verify(blob, components)
        manifest = {
            "target": "Original Cardputer K132", "environment": ENV,
            "status": "Offline checks only. Replaces bootloader, partitions and NVS.",
            "file": output.name, "bytes": len(blob), "sha256": digest,
            "components": [
                {"file": path.name, "offset": hex(offset), "bytes": len(data),
                 "sha256": sha256(data).hexdigest()}
                for offset, (path, data) in zip(OFFSETS, components.items(), strict=True)
            ],
        }
        info = Path(tmp) / metadata.name
        info.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
        metadata.unlink(missing_ok=True)
        merged.replace(output)
        info.replace(metadata)
    print(output.name, len(blob), digest)
    print("PASS offline merge. Hardware installation and recovery remain untested.")
