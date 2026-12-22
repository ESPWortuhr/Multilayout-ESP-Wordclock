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
output = root / "dist" / "webinstaller"
version = json.loads((root / "package.json").read_text(encoding="utf-8"))["version"]

FLASH_SIZE_4MB = 2
FLASH_SIZE_16MB = 4

ESP8266_FLASH_SIZE_4MB = 4
ESP8266_IRAM = range(0x40100000, 0x40110000)
ESP8266_MAX_APP = 1044464

BOARDS = [
    {"env": "ESP32", "family": "ESP32", "chip_id": 0, "flash_size": FLASH_SIZE_4MB, "bootloader": 0x1000},
    {"env": "ESP32C3", "family": "ESP32-C3", "chip_id": 5, "flash_size": FLASH_SIZE_4MB, "bootloader": 0x0},
    {"env": "ESP32S3", "family": "ESP32-S3", "chip_id": 9, "flash_size": FLASH_SIZE_16MB, "bootloader": 0x0},
    {"env": "ESP8266", "family": "ESP8266"},
]


def read_image(path):
    if not path.is_file() or path.stat().st_size == 0:
        raise SystemExit(f"Missing or empty image: {path}")
    return path.read_bytes()


def load_esp8266(board):
    env = board["env"]
    firmware = read_image(root / ".pio" / "build" / env / "firmware.bin")
    if len(firmware) < 8 or firmware[0] != 0xE9 or int.from_bytes(firmware[4:8], "little") not in ESP8266_IRAM:
        raise SystemExit(f"{env}: unexpected chip in firmware.bin")
    if firmware[3] >> 4 != ESP8266_FLASH_SIZE_4MB:
        raise SystemExit(f"{env}: unexpected flash capacity in firmware.bin")
    if len(firmware) > ESP8266_MAX_APP:
        raise SystemExit(f"{env}: firmware does not fit the sketch area")

    print(f"{env}: {len(firmware):,} of {ESP8266_MAX_APP:,} app bytes")
    return [("firmware.bin", firmware, 0x0)]


def load_esp32(board):
    env = board["env"]
    build = root / ".pio" / "build" / env
    images = [
        ("bootloader.bin", read_image(build / "bootloader.bin"), board["bootloader"]),
        ("partitions.bin", read_image(build / "partitions.bin"), 0x8000),
        ("boot_app0.bin", read_image(boot_app), 0xE000),
        ("firmware.bin", read_image(build / "firmware.bin"), 0x10000),
    ]
    for (name, contents, offset), following in zip(images, images[1:]):
        if offset + len(contents) > following[2]:
            raise SystemExit(f"{env}: flash regions overlap at {name}")

    for name, contents, _ in (images[0], images[-1]):
        if len(contents) < 24 or contents[0] != 0xE9 or int.from_bytes(contents[12:14], "little") != board["chip_id"]:
            raise SystemExit(f"{env}: unexpected chip in {name}")
    if images[0][1][3] >> 4 != board["flash_size"]:
        raise SystemExit(f"{env}: unexpected flash capacity in bootloader")

    table = images[1][1]
    app_slot = None
    for start in range(0, len(table) - 31, 32):
        magic, kind, subtype, offset, size = struct.unpack_from("<HBBII", table, start)
        if magic != 0x50AA:
            break
        if kind == 0 and subtype == 0x10 and offset == images[-1][2]:
            app_slot = size
    if app_slot is None or len(images[-1][1]) > app_slot:
        raise SystemExit(f"{env}: firmware does not fit the OTA app partition")

    print(f"{env}: {len(images[-1][1]):,} of {app_slot:,} app bytes")
    return images


def package():
    packages = [(board, load_esp8266(board) if board["env"] == "ESP8266" else load_esp32(board)) for board in BOARDS]

    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True)

    builds = []
    checksums = []
    for board, images in packages:
        directory = board["env"].lower()
        (output / directory).mkdir()
        parts = []
        for name, contents, offset in images:
            path = f"{directory}/{name}"
            (output / path).write_bytes(contents)
            parts.append({"path": path, "offset": offset})
            checksums.append(f"{hashlib.sha256(contents).hexdigest()}  {path}")
        builds.append({"chipFamily": board["family"], "parts": parts})

    manifest = {
        "name": "Multilayout ESP Wordclock",
        "version": version,
        "new_install_prompt_erase": True,
        "builds": builds,
    }
    manifest_path = output / "manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    checksums.append(f"{hashlib.sha256(manifest_path.read_bytes()).hexdigest()}  manifest.json")
    (output / "SHA256SUMS.txt").write_text("\n".join(checksums) + "\n", encoding="utf-8")
    shutil.copy2(root / "docs/install/index.html", output / "index.html")


package()
