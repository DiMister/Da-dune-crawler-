# Servo calibration

`servo-calibration/` is a separate sketch for finding `servoSubtrim[8]` in `sesame-firmware-main.ino`. It drives the eight servos from a web page. Like the main firmware, the board starts its own Wi-Fi access point with a captive portal, so a phone or laptop joins the network and the page opens.

The zero is the stand pose from `runStandPose()`. For each servo, you line the leg up with the mechanical stand pose and record how far that is from the stand angle. That difference is the subtrim:

```
subtrim = jogged angle − stand angle
```

| File | Role |
| --- | --- |
| `servo-calibration.ino` | Access point, DNS captive portal, HTTP endpoints, servo control, sweep |
| `calibration-page.h` | The calibration page (HTML and JavaScript) |

## Before you start

- Power the servos from the robot's supply. If USB-C is also connected while the board is powered through VBUS, put a Schottky diode in the external 5V line, or unplug the external supply. The S2 Mini ties VBUS directly to the USB connector.
- Clock each horn as close to stand as you can before calibrating. One horn tooth is about 14°, so subtrim only needs to cover what is left over.
- The pins and pulse range in the sketch match `sesame-firmware-main.ino` (`servoPins = {3, 5, 7, 9, 11, 12, 16, 18}`, 732–2929 µs). If you change one file, change the other, or the offsets will not carry over.

## Flash

From the repository root, with the board on USB:

```powershell
arduino-cli compile --fqbn esp32:esp32:lolin_s2_mini servo-calibration.ino
arduino-cli upload -p COMx --fqbn esp32:esp32:lolin_s2_mini servo-calibration.ino
```

If `arduino-cli` is not on PATH, use the copy bundled with the Arduino IDE: `"$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"`. The project scripts in `scripts/` only build the main firmware. See `docs/arduino-cli-setup.md` for the toolchain.

Press RESET after the upload. On boot every servo moves to its stand angle.

## Connect

| Setting | Value |
| --- | --- |
| Network | `Sesame-Calibration` |
| Password | `12345678` |
| Address | `http://192.168.4.1` |

Join the network from a phone or laptop. The captive portal usually opens the page by itself. If it does not, browse to `192.168.4.1`. Any other address also lands on the page, because the DNS server answers every name with the board's address.

The network name is different from the main firmware's `Sesame-Controller`, so you can tell which program is running. To see the address over USB, open a serial monitor at 115200. The sketch prints the network name and IP at boot.

## The page

The page has two tabs: **Calibration** and **Pin Mapping**.

### Calibration tab

The top bar has **Stand all** and the sweep settings. Below it is one card per servo, and at the bottom is the subtrim line.

Each servo card shows:

- The servo name (`R1`, `L3`, and so on), its joint, and its index.
- The angle, which is the last angle the sketch sent. It is not measured, because these servos have no position feedback. When the leg looks right, this is the number you want.
- `stand`, the servo's stand angle.
- `offset`, which is `angle − stand`. It is green when positive and red when negative, and it updates every time the servo moves.
- `saved`, the value recorded by the last **Zero**.

The controls on each card:

| Control | What it does |
| --- | --- |
| Slider | Move to an absolute angle from 0 to 180. The servo moves when you let go. |
| `-10` `-1` `+1` `+10` | Jog by that many degrees |
| **Zero** | Record the current offset as this servo's subtrim |
| **Sweep** / **Stop** | Start a repeating range-of-motion sweep with the settings in the top bar, or stop it |
| **Detach** / **Attach** | Stop sending pulses so the leg goes limp and can be moved by hand, or resume at the last angle |

A card that is sweeping has a blue border. A detached card is dimmed. Angles are clamped to 0–180.

Messages appear under the top bar. Errors and warnings are orange. Confirmations are green.

The page polls the board twice a second, so it stays current while a sweep runs and if more than one device has the page open.

### Servo names

| Index | Name | Joint | Stand angle |
| --- | --- | --- | --- |
| 0 | `R1` | Front-right sweep | 135 |
| 1 | `R2` | Rear-right sweep | 45 |
| 2 | `L1` | Front-left sweep | 45 |
| 3 | `L2` | Rear-left sweep | 135 |
| 4 | `R4` | Rear-right lift | 0 |
| 5 | `R3` | Front-right lift | 180 |
| 6 | `L3` | Front-left lift | 0 |
| 7 | `L4` | Rear-left lift | 180 |

### Sweep

Set **Sweep min**, **Sweep max**, **Step°**, and **Step ms** in the top bar, then press **Sweep** on a card. The defaults are 0, 180, 2°, and 30 ms.

The servo ramps to `min` at the sweep speed, then sweeps `min` to `max` and back until you press **Stop**. The servo then returns to its stand angle. Only one servo sweeps at a time. Starting a sweep on another card stops the first one. Moving, jogging, or detaching the sweeping servo also stops its sweep. **Stand all** stops any sweep.

Watch for the leg hitting the body, another leg, or the end of the servo's travel. Note the angle where that happens, then narrow `min` or `max` to stay inside it.

Start with a narrow range near stand on an assembled leg, for example 110 to 160 on `R1`, and widen it once you know the leg is clear. A full 0–180 sweep can drive a mounted leg into the frame.

### Pin Mapping tab

Use this tab when you need to identify which physical servo is plugged into each GPIO pin in `servoPins[8]`.

- Press **Detach all** if you want only the pin being tested to energize.
- On each pin card, press **Attach & Test**. The board attaches that pin (if detached) and runs a short wiggle test so you can see which joint moves.
- Select the matching servo name (`R1`, `R2`, `L1`, `L2`, `R4`, `R3`, `L3`, `L4`) from that pin's dropdown.
- Once all 8 pins have unique servo names assigned, the page automatically generates `const char* const servoNames[8] = {...};` (for `servo-calibration.ino`) and the matching `const int servoPins[8] = {...};` (ordered `R1, R2, L1, L2, R4, R3, L3, L4` for `sesame-firmware-main.ino`).

## Calibration walkthrough

1. Press **Stand all**. Every leg moves to the stand pose with no offsets.
2. Optionally, check each servo's range with **Sweep**.
3. On the `R1` card, jog with the buttons or the slider until the leg matches the mechanical stand pose.
4. Press **Zero**. The message shows the recorded subtrim, and `saved` on the card updates.
5. Repeat steps 3 and 4 for the other seven servos.
6. Check the subtrim line at the bottom, for example `int8_t servoSubtrim[8] = {2, 0, -3, 0, 0, 0, 0, 0};`.
7. Press **Copy**, or select the text by hand.
8. Replace the `servoSubtrim` line in `sesame-firmware-main/sesame-firmware-main.ino` with it and flash the main firmware.

## Warnings from Zero

- **More than one horn tooth.** The offset is over 14°. Pull the horn, move it one tooth toward stand, press **Stand all**, and jog again. Large subtrims eat into the travel at one end.
- **Lift servo.** `R4`, `R3`, `L3`, and `L4` stand at 0° or 180°. The main firmware clamps `angle + subtrim` to 0–180, so any subtrim on a lift costs that many degrees of travel at the opposite end. Keep lift subtrims near 0 unless the foot needs to sit slightly inside the stop.

Jogging is clamped at 0 and 180, so a lift at its stand stop can only be jogged inward.

## HTTP endpoints

The page uses these. They also work from a browser address bar or `curl`. `ch` is `0`–`7` or a servo name. Every endpoint returns the full state as JSON.

| Call | Effect |
| --- | --- |
| `GET /api/state` | Current state only |
| `GET /api/stand` | All servos to stand angle, offsets 0, any sweep stopped |
| `GET /api/set?ch=&angle=` | Move one servo to an absolute angle |
| `GET /api/jog?ch=&d=` | Move one servo by `d` degrees |
| `GET /api/sweep?ch=&min=&max=&step=&ms=` | Start a repeating sweep. `min`, `max`, `step`, and `ms` are optional. |
| `GET /api/sweep/stop` | Stop the sweep and return that servo to stand |
| `GET /api/test?ch=` | Attach the servo on that pin (if detached) and run a short wiggle test |
| `GET /api/zero?ch=` | Record the servo's offset as its subtrim |
| `GET /api/attach?ch=&on=1` | `on=1` attaches, `on=0` detaches |
| `GET /api/attach/all?on=1` | Attach (`on=1`) or detach (`on=0`) all eight servos |

The state looks like this:

```json
{
  "sweep": {"active": false, "ch": -1},
  "test": {"active": false, "ch": -1},
  "subtrim": "int8_t servoSubtrim[8] = {2, 0, 0, 0, 0, 0, 0, 0};",
  "servos": [
    {"name": "R1", "pin": 3, "angle": 137, "stand": 135, "offset": 2, "saved": 2, "attached": true}
  ]
}
```

`servos` always has all eight entries. A response can also carry `message`, `warnings` (an array), or `error`. Bad arguments return HTTP 400 with `error` set. Unknown `/api/` paths return a JSON 404.

## Notes

- Recorded offsets live in RAM. A reset clears them, so copy the subtrim line before you power off.
- Subtrim shifts a servo. It does not reverse one. Mounting the sweep servos upside down (task 2 in `docs/tasks.md`) needs pose changes, not subtrim.
- If a servo does not move, check whether its card is dimmed (detached) and press **Attach**.
- If the page shows "No response from the robot", the device has probably dropped off `Sesame-Calibration`. Phones sometimes leave a network that has no internet. Rejoin it, and tell the phone to stay connected if it asks.
