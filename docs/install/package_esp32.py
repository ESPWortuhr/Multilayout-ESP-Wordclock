#!/usr/bin/env python3
import hashlib
import json
import os
import shutil
import struct
from pathlib import Path

root = Path(__file__).resolve().parents[2]
core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
boot_app = core / "packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
output = root / "dist" / "webinstaller-esp32"
version = json.loads((root / "package.json").read_text(encoding="utf-8"))["version"]

CHIP_ID_ESP32 = 0
FLASH_SIZE_4MB = 2


def read_image(path):
    if not path.is_file() or path.stat().st_size == 0:
        raise SystemExit(f"Missing or empty image: {path}")
    return path.read_bytes()


def package_esp32():
    build = root / ".pio" / "build" / "ESP32"
    images = [
        ("bootloader.bin", read_image(build / "bootloader.bin"), 0x1000),
        ("partitions.bin", read_image(build / "partitions.bin"), 0x8000),
        ("boot_app0.bin", read_image(boot_app), 0xE000),
        ("firmware.bin", read_image(build / "firmware.bin"), 0x10000),
    ]
    for (name, contents, offset), following in zip(images, images[1:]):
        if offset + len(contents) > following[2]:
            raise SystemExit(f"Flash regions overlap at {name}")

    for name, contents, _ in (images[0], images[-1]):
        if len(contents) < 24 or contents[0] != 0xE9 or int.from_bytes(contents[12:14], "little") != CHIP_ID_ESP32:
            raise SystemExit(f"Unexpected chip in {name}")
    if images[0][1][3] >> 4 != FLASH_SIZE_4MB:
        raise SystemExit("Unexpected flash capacity in bootloader")

    table = images[1][1]
    app_slot = None
    for start in range(0, len(table) - 31, 32):
        magic, kind, subtype, offset, size = struct.unpack_from("<HBBII", table, start)
        if magic != 0x50AA:
            break
        if kind == 0 and subtype == 0x10 and offset == images[-1][2]:
            app_slot = size
    if app_slot is None or len(images[-1][1]) > app_slot:
        raise SystemExit("Firmware does not fit the OTA app partition")

    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True)
    for name, contents, _ in images:
        (output / name).write_bytes(contents)
    manifest = {
        "name": "Multilayout ESP Wordclock · ESP32",
        "version": version,
        "new_install_prompt_erase": True,
        "builds": [{
            "chipFamily": "ESP32",
            "parts": [{"path": name, "offset": offset} for name, _, offset in images],
        }],
    }
    manifest_path = output / "manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    checksums = [f"{hashlib.sha256(contents).hexdigest()}  {name}" for name, contents, _ in images]
    checksums.append(f"{hashlib.sha256(manifest_path.read_bytes()).hexdigest()}  manifest.json")
    (output / "SHA256SUMS.txt").write_text("\n".join(checksums) + "\n", encoding="utf-8")
    shutil.copy2(root / "docs/install/index.html", output / "index.html")
    print(f"ESP32: packaged {len(images[-1][1]):,} of {app_slot:,} app bytes")


package_esp32()
