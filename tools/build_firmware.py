#!/usr/bin/env python3
"""Build the Cardputer Music firmware and merge a web-flasher image.

The merged image contains bootloader, partition table, OTA data and the
application, so it can be flashed in one write at offset 0x0.

Usage:
    python tools/build_firmware.py
    python tools/build_firmware.py --version 1.1.1
    python tools/build_firmware.py --no-build
"""
from __future__ import annotations

import argparse
import glob
import json
import os
import subprocess
import sys
from pathlib import Path

from device import PROJECT_ROOT, VENV_BIN, esptool_command

FIRMWARE_DIR = PROJECT_ROOT / "firmware" / "cardputer-music"
BUILD_DIR = FIRMWARE_DIR / ".pio" / "build" / "cardputer-adv"
OUTPUT = PROJECT_ROOT / "web-flasher" / "cardputer-music-player.bin"
MANIFEST = PROJECT_ROOT / "web-flasher" / "manifest.json"


def pio_command() -> str:
    candidate = VENV_BIN / ("pio.exe" if os.name == "nt" else "pio")
    return str(candidate) if candidate.exists() else "pio"


def find_boot_app0() -> Path:
    pattern = str(
        Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
        / "packages"
        / "framework-arduinoespressif32*"
        / "tools"
        / "partitions"
        / "boot_app0.bin"
    )
    matches = sorted(glob.glob(pattern), reverse=True)
    if not matches:
        sys.exit("Could not find boot_app0.bin in the PlatformIO framework package.")
    return Path(matches[0])


def build() -> None:
    jobs = str(os.cpu_count() or 4)
    subprocess.run(
        [pio_command(), "run", "-d", str(FIRMWARE_DIR), "-j", jobs],
        check=True,
    )


def merge() -> None:
    artifacts = {
        "bootloader": BUILD_DIR / "bootloader.bin",
        "partitions": BUILD_DIR / "partitions.bin",
        "firmware": BUILD_DIR / "firmware.bin",
    }
    missing = [name for name, path in artifacts.items() if not path.exists()]
    if missing:
        sys.exit(f"Missing build artifacts: {', '.join(missing)}. Run a build first.")

    boot_app0 = find_boot_app0()
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    command = [
        *esptool_command(),
        "--chip", "esp32s3",
        "merge-bin",
        "-o", str(OUTPUT),
        "0x0", str(artifacts["bootloader"]),
        "0x8000", str(artifacts["partitions"]),
        "0xe000", str(boot_app0),
        "0x10000", str(artifacts["firmware"]),
    ]
    print("Merging:", " ".join(command))
    subprocess.run(command, check=True)

    expected = 0x10000 + artifacts["firmware"].stat().st_size
    actual = OUTPUT.stat().st_size
    print(f"Wrote {OUTPUT} ({actual} bytes)")
    if actual != expected:
        sys.exit(f"Unexpected image size: expected {expected}, got {actual}")


def update_manifest(version: str) -> None:
    data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    data["version"] = version
    MANIFEST.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Manifest version set to {version}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", help="Also set this version in web-flasher/manifest.json")
    parser.add_argument("--no-build", action="store_true", help="Reuse existing PlatformIO artifacts")
    args = parser.parse_args()

    if not args.no_build:
        build()
    merge()
    if args.version:
        update_manifest(args.version)


if __name__ == "__main__":
    main()
