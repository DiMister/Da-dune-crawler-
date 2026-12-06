# Walk cycles and kinematics

Sesame does not solve kinematics. There is no link length, foot position, or inverse-kinematics step anywhere in the firmware. Each leg is two hobby servos, and a walk is a short list of absolute joint angles played in order.

All of that lives in `sesame-firmware-main/movement-sequences.h` (`runWalkPose`, `runWalkBackward`, `runTurnLeft`, `runTurnRight`). `loop()` in `sesame-firmware-main.ino` only decides which function to call.

## What a “cycle” is

A cycle is four keyframes. The gait is a diagonal trot: one diagonal pair is in the air and the other is on the ground, then they swap.

| Pair | On the body | Sweep servos (stride) | Lift servos |
| --- | --- | --- | --- |
| A | front-right and rear-left | `R1`, `L2` | `R3`, `L4` |
| B | front-left and rear-right | `L1`, `R2` | `L3`, `R4` |

`R1`/`L1` are the front sweep joints. `R2`/`L2` are the rear sweep joints. The front pair is given a longer stride than the rear pair (about 68° of travel versus about 58°). `R3`/`R4`/`L3`/`L4` only raise and plant the feet. The `1`/`2` index is the sweep joint of that leg; the `3`/`4` index is its lift joint (`R1` with `R3`, `R2` with `R4`, `L1` with `L3`, `L2` with `L4`).

Left and right servos are mirrored around 90°. A higher angle swings a right leg forward and a left leg backward.

The function does not return to the stand pose between cycles. The last keyframe leaves pair A lifted, which is also how the next cycle starts. `runStandPose()` runs only after the loop exits.

`walkCycles` (default 10) is stored, shown in the controller, and accepted by `GET /setSettings`. Nothing in the gait reads it. Duration is “while the command is still this direction,” not a cycle count.

## Forward

`runWalkPose()` runs while `currentCommand == "forward"`.

It first lifts pair A (`R3 = 143`, `L4 = 148`), waits one frame, then repeats these four frames:

| Frame | What the comments describe | Sweep targets | Lift targets |
| --- | --- | --- | --- |
| 1 | A swings forward in the air. Grounded B pushes the body forward. | `R1 170`, `L2 106`, `L1 78`, `R2 18` | (unchanged: A still up) |
| 2 | A plants and B lifts in the same frame. | (unchanged) | `R3 171`, `L4 176`, `L3 38`, `R4 42` |
| 3 | B swings forward. Grounded A pushes the body forward. | `L1 10`, `R2 76`, `R1 102`, `L2 164` | (unchanged: B still up) |
| 4 | B plants and A lifts. This is the start pose of the next cycle. | (unchanged) | `L3 10`, `R4 14`, `R3 143`, `L4 148` |

Sweep angles, measured from the stand pose (`R1 135`, `L1 45`, `R2 45`, `L2 135`):

| Joint | Stand | Rear end of stride | Front end of stride | Travel |
| --- | --- | --- | --- | --- |
| `R1` front-right | 135 | 102 | 170 | 68° |
| `L1` front-left | 45 | 78 | 10 | 68° |
| `R2` rear-right | 45 | 18 | 76 | 58° |
| `L2` rear-left | 135 | 164 | 106 | 58° |

Planted lift angles sit near the stand extremes (`R3`/`L4` near 180, `L3`/`R4` near 0). Lifted angles sit inward from those extremes (`R3 143`, `L4 148`, `L3 38`, `R4 42`). Stand itself is the fully planted pose: `R1 135`, `R2 45`, `L1 45`, `L2 135`, `R4 0`, `R3 180`, `L3 0`, `L4 180`. Rest is every servo at 90.

## Backward and turns

Backward is the same trot with the sweep targets swapped. Frame 1 puts the lifted pair at the rear end of the stride, and frame 3 puts the other pair there. The lift keyframes are identical to forward, so the feet still rise and plant on the same diagonal rhythm. The body travels the other way because the grounded legs push toward the front of the stride instead of the rear.

Turns stay in place and use the same lift sequence. The sweep targets are no longer “both grounded feet push the same direction.” On a left turn the grounded right leg is driven toward its forward angle and the grounded left leg toward its backward angle, so the two sides yaw the body left. The lifted diagonal is posed for the same yaw before it lands, and the next frame does that yaw with the other diagonal. Right is those sweep angles exchanged; the lift frames are unchanged.

## Timing

There is no interpolation in software. `setServoAngle()` writes the degree target immediately. The servo’s own motion is the only blend between keyframes.

Every write then waits `motorCurrentDelay` milliseconds (default 20) inside `delayServicing()`, which still polls HTTP and DNS. A keyframe that touches four servos therefore spends about 80 ms just in those gaps. After the keyframe, `pressingCheck()` waits `frameDelay` milliseconds (default 100) and polls the same way.

At the defaults, one cycle is four keyframes of four writes each:

`4 × (4 × 20 ms + 100 ms) = 720 ms`

plus a one-time lead-in of two lift writes and one `frameDelay` (about 140 ms) before the loop. Raising `frameDelay` slows the gait. Raising `motorCurrentDelay` staggers the current spike when several servos start together; that is the brownout knob, and it also lengthens every keyframe.

`pressingCheck()` is why a held D-pad walks and a release stops. If `currentCommand` is no longer the direction this function was started with, it calls `runStandPose()` and returns. `loop()` will then run whatever command replaced it.

## How a walk gets started

| Path | What happens |
| --- | --- |
| Hold a D-pad arrow | `GET /cmd?go=forward\|backward\|left\|right` sets `currentCommand`. `loop()` calls the matching gait. The gait loops until `stop` or another command arrives between frames. |
| Release or STOP ALL | `GET /cmd?stop=1` clears `currentCommand`. The next `pressingCheck` stands and returns. |
| `POST /api/command` | Same `currentCommand` slot as `/cmd`. |
| Serial `rn wf`, `rn wb`, `rn tl`, `rn tr` | Sets the direction and calls the gait directly. The gait still loops until some other request changes `currentCommand` during `pressingCheck`. The serial line is not read again until the gait returns, so these commands do not stop themselves after one cycle. |

`handleCommandWeb` answers `200` before the gait runs, so the phone is not blocked for the length of the walk.

## Joint output

`setServoAngle(channel, angle)` adds `servoSubtrim[channel]`, clamps to 0–180, and calls `Servo.write`. Setup attaches all eight channels at 50 Hz and maps 0–180° to about 732–2929 µs. Subtrim is an offset in RAM (−90 to +90). It shifts every pose, including the gait, and it is lost on reset unless the `subtrim save` line is pasted back into the firmware.

Channel order is `R1 R2 L1 L2 R4 R3 L3 L4` (indices 0–7). On the Lolin S2 Mini build those are GPIOs 1, 2, 4, 6, 8, 10, 13, 14.

Other poses in the same file (`wave`, `dance`, `swim`, and the rest) are separate keyframe scripts. They are not built from the trot, and they clear `currentCommand` when they finish so `loop()` does not repeat them.
