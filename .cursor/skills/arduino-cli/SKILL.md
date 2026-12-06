---
name: arduino-cli
description: >-
  Compile, upload, and monitor the Sesame firmware on a Lolin S2 Mini
  with Arduino CLI. Use when the user asks to flash, upload, deploy,
  compile, or build sesame-firmware-main, or mentions arduino-cli,
  FQBN, or the ESP32 board package for this robot.
---

# Arduino CLI for this firmware

Compile and upload `sesame-firmware-main/` with Arduino CLI. First-time install of the CLI, the ESP32 core, and the libraries is in `docs/arduino-cli-setup.md` at the repository root. Read that file when `arduino-cli version`, `core list`, or `lib list` shows the toolchain is missing.

## Versions

Keep these pins. Do not upgrade them to "latest" during a flash.

- Core `esp32:esp32` at **2.0.17**. Core 3.x breaks `ESP32Servo` 3.0.9 (`ledcSetup` / `ledcAttach`).
- Library `ESP32Servo` at **3.0.9**. Install with `arduino-cli lib install "ESP32Servo@3.0.9"`. A bare `lib install ESP32Servo` upgrades it and reintroduces the multi-channel servo bug.
- `Adafruit SSD1306` (pulls in GFX and BusIO). `WiFi`, `WebServer`, `DNSServer`, `ESPmDNS`, and `Wire` come from the core.

Check with `arduino-cli core list` and `arduino-cli lib list` before the first compile in a session.

## Board

Flash a Lolin S2 Mini only. FQBN: `esp32:esp32:lolin_s2_mini`.

On core 2.0.17 that FQBN already enables USB CDC, uploads at 921600, and uses the default 4MB SPIFFS partition. Do not append `CDCOnBoot=cdc`; that option id is invalid on this board (`default` is enabled, `dis_cdc` is disabled).

The active pins in `sesame-firmware-main/sesame-firmware-main.ino` stay the S2 Mini block: `I2C_SDA 33`, `I2C_SCL 35`, and `servoPins[] = {1, 2, 4, 6, 8, 10, 13, 14}`. Leave the Distro Board arrays commented out. Do not switch the FQBN to an S3 or classic ESP32 image.

Run commands from the repository root. The sketch argument is the folder `sesame-firmware-main` (the `.ino` and the headers must stay together, and the folder name must match the `.ino`).

## Compile and deploy

Use the project scripts from the repository root. They call Arduino CLI with the S2 Mini FQBN and find the COM port. Pass `--port COMx` when detection fails.

```bash
python scripts/compile_and_deploy.py
python scripts/deploy.py
```

`compile_and_deploy.py` compiles, then uploads. `deploy.py` uploads the last build and does not compile. Upload only after the user has asked to flash, or the task is explicitly a deploy.

A finished S2 Mini write often exits 1 because esptool cannot leave GPIO0 download mode over USB. The scripts treat "Hash of data verified" plus that warning as success. Tell the user to press RESET so the new image runs.

Open the serial monitor only when the user wants logs. Baud rate is 115200. The port may change after the flash, so run `arduino-cli board list` again first.

The S2 Mini re-enumerates after a flash and may show a new COM number. Run `board list` again before `monitor`.

## When upload fails

- No port: hold BOOT, tap RESET, release BOOT, then `board list` again. A charge-only cable never enumerates.
- "Chip not in sync" or a timeout: retry while holding BOOT. The board entry has no upload-speed menu, so a second failure means swap the USB cable. Do not edit the core or switch FQBN to slow the upload down.
- `Invalid FQBN`: run `arduino-cli board details -b esp32:esp32:lolin_s2_mini` and use the option ids that command prints for the installed core.

## After a good flash

Startup lines at 115200 name the access point. Default SSID is `Sesame-Controller`, password `12345678`, address `192.168.4.1`. Do not change `NETWORK_SSID`, `NETWORK_PASS`, or `ENABLE_NETWORK_MODE` unless the user asked for station mode.
