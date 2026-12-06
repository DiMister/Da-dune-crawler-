"""Shared Arduino CLI helpers for the Lolin S2 Mini firmware."""

from __future__ import annotations

import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SKETCH = ROOT / "sesame-firmware-main"
FQBN = "esp32:esp32:lolin_s2_mini"

# Native USB ids for a Lolin S2 Mini, including the ROM download-mode id.
S2_MINI_IDS = {("303A", "80C2"), ("303A", "0002")}

# esptool finishes the write, then fails because it cannot hard-reset an
# ESP32-S2 that was put into download mode with GPIO0. The image is on the chip.
DOWNLOAD_MODE_NOTE = "can not exit the download mode"


def arduino_cli() -> str:
    found = shutil.which("arduino-cli")
    if found:
        return found
    print("arduino-cli is not on PATH. Install it with:", file=sys.stderr)
    print("  winget install --id ArduinoSA.CLI -e", file=sys.stderr)
    print("Then open a new terminal. See docs/arduino-cli-setup.md.", file=sys.stderr)
    raise SystemExit(1)


def run(args: list[str]) -> tuple[int, str]:
    command = [arduino_cli(), *args]
    process = subprocess.Popen(
        command,
        cwd=ROOT,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    output: list[str] = []
    assert process.stdout is not None
    for line in process.stdout:
        sys.stdout.write(line)
        output.append(line)
    return process.wait(), "".join(output)


def _usb_id(properties: dict) -> tuple[str, str] | None:
    vid = str(properties.get("vid", "")).upper().removeprefix("0X")
    pid = str(properties.get("pid", "")).upper().removeprefix("0X")
    if vid and pid:
        return vid, pid
    return None


def _port_address(entry: dict) -> str | None:
    port = entry.get("port") or {}
    address = port.get("address") or entry.get("address")
    return str(address) if address else None


def list_ports() -> list[dict]:
    result = subprocess.run(
        [arduino_cli(), "board", "list", "--format", "json"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    if result.returncode != 0:
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        raise SystemExit(result.returncode or 1)
    try:
        payload = json.loads(result.stdout or "{}")
    except json.JSONDecodeError as error:
        print(f"Could not read board list: {error}", file=sys.stderr)
        raise SystemExit(1) from error
    if isinstance(payload, dict):
        return list(payload.get("detected_ports") or [])
    if isinstance(payload, list):
        return payload
    return []


def _is_s2_mini(entry: dict) -> bool:
    for board in entry.get("matching_boards") or []:
        fqbn = str(board.get("fqbn") or "")
        name = str(board.get("name") or "")
        if fqbn == FQBN or "S2 Mini" in name:
            return True
    port = entry.get("port") or {}
    usb_id = _usb_id(port.get("properties") or {})
    return usb_id in S2_MINI_IDS


def find_port(requested: str | None) -> str:
    if requested:
        return requested
    ports = list_ports()
    matches = [address for entry in ports if (address := _port_address(entry)) and _is_s2_mini(entry)]
    if len(matches) == 1:
        return matches[0]
    if len(matches) > 1:
        print("More than one Lolin S2 Mini is connected:", file=sys.stderr)
        for address in matches:
            print(f"  {address}", file=sys.stderr)
        print("Pass the port explicitly: --port COM3", file=sys.stderr)
        raise SystemExit(1)
    print("No Lolin S2 Mini port found.", file=sys.stderr)
    print("Plug the board in over a data cable. If it still does not appear,", file=sys.stderr)
    print("hold BOOT, tap RESET, release BOOT, and run this again.", file=sys.stderr)
    print("Or pass the port from `arduino-cli board list`, for example --port COM3.", file=sys.stderr)
    raise SystemExit(1)


def compile_sketch() -> None:
    print(f"Compiling {SKETCH.name} for {FQBN}")
    code, _ = run(["compile", "--fqbn", FQBN, SKETCH.name])
    if code != 0:
        raise SystemExit(code)


def upload_sketch(port: str) -> None:
    print(f"Uploading to {port}")
    code, output = run(["upload", "-p", port, "--fqbn", FQBN, SKETCH.name])
    verified = "Hash of data verified." in output
    stuck_in_download_mode = DOWNLOAD_MODE_NOTE in output
    if code == 0 or (verified and stuck_in_download_mode):
        print()
        print("Firmware is on the Lolin S2 Mini.")
        print("Press the RESET button on the board so it runs the new image.")
        return
    if code != 0:
        print(file=sys.stderr)
        print("Upload failed. If it stopped at 'chip not in sync', hold BOOT and run this again.", file=sys.stderr)
        print("The S2 Mini upload speed is fixed at 921600. If a second try fails, swap the USB cable.", file=sys.stderr)
        raise SystemExit(code)
