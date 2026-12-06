# Arduino CLI setup

Use this once, before the first compile. It installs the command-line toolchain for `sesame-firmware-main/` and pins the ESP32 core and servo library this sketch was written against. Day-to-day compile and upload commands live in the project skill `.cursor/skills/arduino-cli/SKILL.md`.

The sketch stays an `.ino`. Arduino CLI compiles that file the same way the IDE does. The headers next to it (`movement-sequences.h`, `captive-portal.h`) are part of the sketch and must stay in that folder. The folder name and the `.ino` name must both stay `sesame-firmware-main`.

## What gets installed

| Piece | Version | Why it is pinned |
| --- | --- | --- |
| `arduino-cli` | current | Compiler, uploader, and serial monitor |
| `esp32:esp32` | **2.0.17** | Core 3.x changed the LEDC API that `ESP32Servo` 3.0.9 calls |
| `ESP32Servo` | **3.0.9** | Later releases write one servo channel onto several pins |
| `Adafruit SSD1306` | current | OLED driver; also installs Adafruit GFX and Adafruit BusIO |
| `WiFi`, `WebServer`, `DNSServer`, `ESPmDNS`, `Wire` | inside the core | Do not install these from the library index |

`ESP32Servo` 3.0.9 is required. A plain `lib install ESP32Servo` fetches a newer release and brings back the multi-channel bug ([madhephaestus/ESP32Servo#103](https://github.com/madhephaestus/ESP32Servo/issues/103)).

## 1. Install Arduino CLI

On Windows the package id is `ArduinoSA.CLI` (the command-line tool, not the IDE):

```bash
winget install --id ArduinoSA.CLI -e
```

`Arduino.ArduinoCLI` is not a package, and a search for `arduino-cli` misses it because the winget name is `Arduino CLI`. Close the terminal and open a new one so `arduino-cli` is on `PATH`. Check it:

```bash
arduino-cli version
```

## 2. Add the ESP32 board index

The ESP32 boards are not in the default index. Create a config file only when you do not already have one (`arduino-cli config dump` prints the path; on Windows it is usually `%LOCALAPPDATA%\Arduino15\arduino-cli.yaml`):

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
```

Skip `config init` if a config file already exists. `config init` will not overwrite one. The older URL in the README (`https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`) still resolves; the espressif.github.io URL is the one to add.

## 3. Install the core and libraries

```bash
arduino-cli core install esp32:esp32@2.0.17
arduino-cli lib install "Adafruit SSD1306"
arduino-cli lib install "ESP32Servo@3.0.9"
```

Confirm the pins stuck:

```bash
arduino-cli core list
arduino-cli lib list
```

`core list` should show `esp32:esp32` at `2.0.17`. `lib list` should show `ESP32Servo` at `3.0.9`, plus `Adafruit SSD1306`, `Adafruit GFX Library`, and `Adafruit BusIO`.

The first core install downloads a few hundred megabytes. The first compile after that takes several minutes and prints little while the toolchain unpacks.

## 4. Board

This project flashes a **Lolin S2 Mini**. The FQBN is `esp32:esp32:lolin_s2_mini`.

On core 2.0.17 that FQBN already uses USB CDC on boot, a 921600 upload speed, and the default 4MB SPIFFS partition. Leave it bare. `CDCOnBoot=cdc` is an option on other ESP32 boards and is not valid here. On the S2 Mini, `CDCOnBoot=default` is USB serial enabled, and `CDCOnBoot=dis_cdc` turns it off.

The sketch already matches that board. In `sesame-firmware-main/sesame-firmware-main.ino` the active pins are:

- `I2C_SDA 33`, `I2C_SCL 35`
- `servoPins[] = {1, 2, 4, 6, 8, 10, 13, 14}`

The Distro Board pin arrays in that file stay commented out.

Leave `ENABLE_NETWORK_MODE` false unless you want the board to join a router at boot. Access-point mode still starts either way: SSID `Sesame-Controller`, password `12345678`.

## 5. Compile once

From the repository root:

```bash
arduino-cli compile --fqbn esp32:esp32:lolin_s2_mini sesame-firmware-main
```

A successful compile prints a sketch-size summary. Fix compile errors before plugging in upload flags. Upload uses the same `--fqbn` string.

## 6. See the port

Plug the board in over USB, then:

```bash
arduino-cli board list
```

Use the `COM` port for the S2 Mini. It is native USB and can change number after a flash, because the chip re-enumerates. Run `board list` again before the monitor.

If no port appears, hold the board's BOOT button, tap RESET, release BOOT, and list again. A charge-only cable shows nothing.

## After this setup

Compile, upload, and the serial monitor are covered by `.cursor/skills/arduino-cli/SKILL.md`. Upload looks like this, with the port from `board list`:

```bash
arduino-cli upload -p COM5 --fqbn esp32:esp32:lolin_s2_mini sesame-firmware-main
arduino-cli monitor -p COM5 -c baudrate=115200
```

The monitor baud rate is 115200. Quit it with Ctrl+C. On boot you should see the access-point address, normally `192.168.4.1`.

If upload stops at "chip not in sync", retry while holding BOOT. The S2 Mini upload speed is fixed at 921600 and has no slower menu entry. If a second try fails, swap the USB cable before changing the core or the FQBN.
