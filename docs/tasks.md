# Task list

Current work, in the order it should be done. Later items depend on the earlier ones.

## 1. Offset-finding program, and a zero for later kinematics

The gait is a list of absolute servo angles. There is no joint-zero frame yet. `runRestPose()` sends every servo to 90°, which is servo center, not the stance. `runStandPose()` is the pose the walk is built around:

| Index | Servo | Stand angle | Meaning |
| --- | --- | --- | --- |
| 0 | `R1` front-right sweep | 135 | Neutral fore-aft |
| 1 | `R2` rear-right sweep | 45 | Neutral fore-aft |
| 2 | `L1` front-left sweep | 45 | Neutral fore-aft |
| 3 | `L2` rear-left sweep | 135 | Neutral fore-aft |
| 4 | `R4` rear-right lift | 0 | Foot planted |
| 5 | `R3` front-right lift | 180 | Foot planted |
| 6 | `L3` front-left lift | 0 | Foot planted |
| 7 | `L4` rear-left lift | 180 | Foot planted |

`setServoAngle()` adds `servoSubtrim[channel]` and clamps to 0–180. Subtrim is a shift of −90 to +90 in RAM. `subtrim save` prints a line to paste into `sesame-firmware-main.ino`. It does not reverse a servo.

Build a small program (serial or the existing controller) that:

- Commands each servo to its stand angle with subtrim cleared.
- Lets one channel be jogged until the leg matches the mechanical stand pose.
- Stores `subtrim = jogged angle − stand angle`.
- Writes the result back as the `servoSubtrim[8]` initializer.

Clock the horn to stand first. A horn tooth is about 14°, so subtrim should only cover the leftover. Lift stand angles are already 0° and 180°, and the clamp eats any subtrim past those ends, so those four should stay near 0 unless the foot needs to sit slightly inside the stop.

This stand pose is the zero to use when kinematics are added later. Do not redefine the servo's 0–180 pulse scale.

## 2. New walk cycle for upside-down sweep motors

The sweep servos (`R1`, `R2`, `L1`, `L2`) will be mounted upside down. A higher pulse still turns the horn the same way relative to the servo case, so in the body frame the fore-aft direction reverses. Lift servos stay as they are.

With the current keyframes, forward becomes backward, backward becomes forward, and left and right turns swap. The four-frame diagonal trot and the lift timing still work, as long as all four sweeps are flipped the same way and each horn is re-clocked so stand still looks right.

Subtrim cannot undo the flip. Remake `runWalkPose()`, `runWalkBackward()`, `runTurnLeft()`, and `runTurnRight()` in `movement-sequences.h` so the commanded direction matches the body direction. The equivalent change on a flipped channel is to mirror that channel's angle (`180 − angle`) in every pose that moves it, not only the walk. Other poses in the same file (`wave`, `dance`, `swim`, and the rest) use the same sweep channels and need the same treatment.

Confirm the stride endpoints still fit after the mirror. The angles that sit near the stops today are `L1 10`, `R2 18`, and `L2 164`.

## 3. Can the API work over a phone hotspot?

The board is the server. A phone joins the robot's access point `Sesame-Controller` and calls HTTP on port 80, normally at `192.168.4.1`. See `docs/connection-and-control.md`.

"Hotspot" can mean two different setups, and they need separate answers:

- **Robot access point.** This already works. The phone is a client of the ESP32. The captive portal and `GET /cmd`, `POST /api/command`, and `GET /api/status` are served by the board.
- **Phone hotspot, robot as a client.** The ESP32 would join the phone's network (`ENABLE_NETWORK_MODE`, `NETWORK_SSID`, `NETWORK_PASS`) and the app would call the board's address on that network (`sesame-robot.local` or the DHCP address). This is not the default path. Check whether the phone allows a client to reach another client, whether mDNS works on that hotspot, and whether the app can learn the board's IP from `GET /api/status`.

Write down which of the two is the target, then verify one pose command and one stop from a second device on that network.

## 4. Local app that can become an Android app

The controller today is the captive-portal page in `captive-portal.h`. It talks to the same API an app would use:

| Call | Effect |
| --- | --- |
| `GET /cmd?go=forward\|backward\|left\|right` | Hold-to-walk |
| `GET /cmd?stop=1` | Stand and stop |
| `GET /cmd?pose=<name>` | One-shot pose |
| `POST /api/command` with `{"command":"<name>"}` | Same `currentCommand` slot |
| `GET /api/status` | Current command and IP |
| `GET /getSettings`, `GET /setSettings` | Timing |

Design a small local client against that API first, so the same client can be wrapped as an Android app later. It should not depend on the captive-portal DNS redirect. It needs the robot's base URL, hold-to-walk that sends `stop` on release, and the pose buttons. Host it on the laptop for the first version. The Android step is packaging that client so it can join the robot's access point, or the phone hotspot once task 3 is settled.

## 5. Kinematics, then new walk-cycle animations

The firmware does not solve kinematics. `docs/walk-cycles-and-kinematics.md` describes the current gait: four keyframes of absolute angles, no link lengths, no foot position.

After task 1 has a real zero and task 2 has the flipped sweep direction, add a model that maps joint angles to foot positions and back. Use it to generate new walk cycles instead of hand-writing angle lists. The firmware can keep playing absolute angles. The new work is producing those angles from the model, and previewing the motion before it is flashed.

## 6. IMU feedback for automatic balancing

Once a walk is coming from the kinematic model, close the loop with an IMU. The gait today is open-loop: it plays the keyframes while `currentCommand` stays set, and `pressingCheck()` only watches for a new command. Balancing means adjusting the commanded angles from measured tilt while that loop is running, without giving up the hold-to-stop behavior.
