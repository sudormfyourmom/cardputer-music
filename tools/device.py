#!/usr/bin/env python3
"""Talk to the M5Stack Cardputer ADV over USB.

Thin wrapper around esptool/pyserial for the workflows this project needs:
detecting the device, reading back real chip/flash info, opening a serial
monitor, and dumping a full flash backup before trying new firmware.

Usage:
    device.py ports                 list candidate serial ports
    device.py info [PORT]           print chip/flash/MAC info (source of truth)
    device.py monitor [PORT] [BAUD] open a serial monitor (default 115200)
    device.py backup [PORT] [OUT]   dump the full flash to backups/ (or OUT)
"""
import glob
import os
import re
import subprocess
import sys
import time
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent.parent
VENV_DIR = PROJECT_ROOT / "tools" / "venv"
VENV_BIN = VENV_DIR / ("Scripts" if os.name == "nt" else "bin")
BACKUPS_DIR = PROJECT_ROOT / "backups"

CANDIDATE_GLOBS = [
    "/dev/cu.usbmodem*",
    "/dev/cu.usbserial*",
    "/dev/cu.wchusbserial*",
    "/dev/cu.SLAB_USBtoUART*",
    "/dev/cu.CH9102*",
    "/dev/ttyACM*",
    "/dev/ttyUSB*",
]


def venv_python() -> Path:
    candidate = VENV_BIN / ("python.exe" if os.name == "nt" else "python")
    return candidate if candidate.exists() else Path(sys.executable)


def esptool_command() -> list[str]:
    """Find a usable esptool: env override, venv, PlatformIO package, or module."""
    override = os.environ.get("ESPTOOL")
    if override:
        return [override]

    names = ["esptool.exe", "esptool"] if os.name == "nt" else ["esptool.py", "esptool"]
    roots = [
        VENV_BIN,
        Path.home() / ".platformio" / "packages" / "tool-esptool",
        Path.home() / ".platformio" / "packages" / "tool-esptoolpy",
    ]
    for root in roots:
        for name in names:
            candidate = root / name
            if candidate.exists():
                return [str(candidate)]
    return [sys.executable, "-m", "esptool"]


def windows_ports() -> list[str]:
    try:
        import winreg
    except ImportError:
        return []

    ports = []
    try:
        with winreg.OpenKey(
            winreg.HKEY_LOCAL_MACHINE, r"HARDWARE\DEVICEMAP\SERIALCOMM"
        ) as key:
            index = 0
            while True:
                try:
                    _name, value, _kind = winreg.EnumValue(key, index)
                except OSError:
                    break
                ports.append(value)
                index += 1
    except OSError:
        pass
    return ports


def port_sort_key(port: str):
    match = re.search(r"(\d+)$", port)
    return (port[: match.start()].lower() if match else port.lower(), int(match.group(1)) if match else -1)


def find_ports() -> list[str]:
    if os.name == "nt":
        return sorted(set(windows_ports()), key=port_sort_key)

    ports = []
    for pattern in CANDIDATE_GLOBS:
        ports.extend(glob.glob(pattern))
    return sorted(set(ports))


def pick_port(explicit):
    if explicit:
        return explicit
    ports = find_ports()
    if not ports:
        sys.exit(
            "No candidate serial device found. Plug the Cardputer ADV in over "
            "USB-C and try again, or check `device.py ports` / Device Manager "
            "for what shows up."
        )
    if len(ports) > 1:
        print("Multiple candidate ports found, using the first:", ports)
    return ports[0]


def cmd_ports(_args):
    ports = find_ports()
    if not ports:
        print("No candidate serial ports found.")
    for p in ports:
        print(p)


def cmd_info(args):
    port = pick_port(args[0] if args else None)
    print(f"Querying {port} ...")
    subprocess.run(esptool_command() + ["-p", port, "flash-id"], check=True)


def cmd_monitor(args):
    port = pick_port(args[0] if args else None)
    baud = args[1] if len(args) > 1 else "115200"
    print(f"Opening monitor on {port} @ {baud} (Ctrl+] to exit)")
    subprocess.run(
        [str(venv_python()), "-m", "serial.tools.miniterm", port, baud],
        check=True,
    )


def read_flash_size(port: str) -> tuple[str, int]:
    result = subprocess.run(
        esptool_command() + ["-p", port, "flash-id"],
        check=True,
        capture_output=True,
        text=True,
    )
    print(result.stdout)

    match = re.search(r"Detected flash size:\s*([0-9.]+)\s*([KMGT]?B)", result.stdout)
    if not match:
        sys.exit("Could not detect flash size from esptool output.")

    size_str = f"{match.group(1)}{match.group(2)}"
    units = {"B": 1, "KB": 1024, "MB": 1024**2, "GB": 1024**3}
    size_bytes = int(float(match.group(1)) * units[match.group(2)])
    return size_str, size_bytes


def cmd_backup(args):
    port = pick_port(args[0] if args else None)
    out = args[1] if len(args) > 1 else None
    if out is None:
        BACKUPS_DIR.mkdir(exist_ok=True)
        stamp = time.strftime("%Y%m%d-%H%M%S")
        out = str(BACKUPS_DIR / f"flash-backup-{stamp}.bin")

    size_str, size_bytes = read_flash_size(port)
    print(f"Backing up {size_str} ({size_bytes} bytes) of flash from {port} to {out}")
    subprocess.run(
        [
            *esptool_command(),
            "-p", port,
            "-b", "460800",
            "read-flash", "0", str(size_bytes), out,
        ],
        check=True,
    )
    print(f"Done: {out}")


COMMANDS = {
    "ports": cmd_ports,
    "info": cmd_info,
    "monitor": cmd_monitor,
    "backup": cmd_backup,
}


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in COMMANDS:
        print(__doc__)
        sys.exit(1)
    COMMANDS[sys.argv[1]](sys.argv[2:])


if __name__ == "__main__":
    main()
