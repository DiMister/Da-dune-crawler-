# Battery life estimate

Estimate from the Sesame bill of materials, not a measured run on this robot. This build is the Lolin S2 Mini: one buck makes 5 V from the [Bambu Lab 14500 pack](https://github.com/dorianborian/sesame-robot/blob/main/hardware/bom/README.md), and that 5 V rail feeds both the eight MG90S servos and the ESP32 board. The OLED is not fitted.

**About 30–40 minutes of walking, and about 1–1.5 hours standing.**

## Parts

| Part | What matters |
| --- | --- |
| Bambu Lab 14500 (PC003) | 7.4 V nominal, 800 mAh, 3 A continuous, over-discharge cutoff 5.8 V |
| Buck, 5 V / 3 A | 7.4 V pack down to one 5 V rail for the servos and the S2 Mini. About 90% efficient |
| Lolin S2 Mini | Runs from that 5 V rail. Onboard regulator makes 3.3 V for the chip, so the rail carries the chip current |
| MG90S × 8 | 4.8–6 V. Quiescent about 5–10 mA. Moving, no load, about 90–200 mA. Stall about 750 mA at 4.8 V (about 860 mA at 6 V) |

Nameplate energy:

```
7.4 V × 0.80 Ah = 5.92 Wh
```

The 5.8 V cutoff is low enough that most of the 800 mAh is inside the protection window. At walking current (around 1–2 C) treat about **700 mAh** as what actually comes out. At the lighter standing current, use the full **800 mAh**.

## Shared 5 V rail

The ESP32-S2 on Wi-Fi averages about **120 mA**. Because the board is powered at 5 V, that 120 mA is drawn from the same rail as the servos, not from a separate 3.3 V buck on the pack.

```
I_5V = I_servos + 0.12 A
```

The buck is 7.4 V down to 5 V at about **90%**:

```
I_pack = (5 V × I_5V) / (0.90 × 7.4 V)
       = 0.751 × I_5V
       = 0.751 × (I_servos + 0.12 A)
```

The buck is rated 3 A, so the 5 V rail tops out at 3 A for servos and the ESP32 together (about 2.9 A left for the servos). The pack could support a bit more before its own 3 A limit:

```
3.0 A / 0.751 ≈ 4.0 A at 5 V
```

The buck is the tighter limit. Eight servos at stall are about `8 × 0.75 A = 6 A` at 5 V, plus the ESP32, which would ask the pack for about 4.6 A. That is over both the buck and the pack’s 3 A continuous rating. The pack’s protection trip is 20 A, so a brief stall does not open it, but a sustained stall sags the rail and browns the robot out. Sitting on the buck’s full 3 A output asks the pack for `0.751 × 3 A ≈ 2.3 A`, which is inside the pack rating.

## Runtime

```
hours = usable_mAh / (I_pack_A × 1000)
```

Servo currents below are the eight MG90S only. Pack current includes the ESP32’s 0.12 A on the same rail.

| What it is doing | Servo current | 5 V rail | Pack current | Usable capacity | Runtime |
| --- | --- | --- | --- | --- | --- |
| Standing on its feet | 0.6–1.0 A | 0.72–1.12 A | 0.54–0.84 A | 800 mAh | **1.0–1.5 h** |
| Walking | 1.2–2.2 A | 1.32–2.32 A | 0.99–1.74 A | 700 mAh | **24–42 min** (expect **30–40 min**) |
| Hard continuous load, buck at 3 A | 2.9 A | 3.0 A | 2.3 A | 800 mAh nameplate | **~21 min** nameplate, **15–20 min** in practice |

Worked examples:

```
Standing, 0.6 A servos:  0.751 × (0.6 + 0.12) = 0.54 A → 0.80 / 0.54 = 1.5 h
Standing, 1.0 A servos:  0.751 × (1.0 + 0.12) = 0.84 A → 0.80 / 0.84 = 1.0 h
Walking,  1.2 A servos:  0.751 × (1.2 + 0.12) = 0.99 A → 0.70 / 0.99 = 42 min
Walking,  2.2 A servos:  0.751 × (2.2 + 0.12) = 1.74 A → 0.70 / 1.74 = 24 min
Hard,     3.0 A on the rail: 0.751 × 3.0       = 2.25 A → 0.80 / 2.25 = 21 min
```

A walk is not eight servos at stall and not eight servos at no-load. Stance legs hold weight and swing legs move, so the 1.2–2.2 A band is the working guess. A stiffer gait, a heavier shell, or servos driven into their stops lands on the short end. Legs in the air, unloaded, drop back to a few milliamps each and the pack then lasts many hours on the board alone.
