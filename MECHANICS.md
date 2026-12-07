# Hot Wheels Turbo Racing (N64) Mechanics

Values read from the code and game files, not estimated. **The build already uses all of these values**, because the code and files reconstruct the ROM byte-for-byte. This sheet documents them; changing any one would break the SHA-1.

Sources:
- `Tuning.prm` and `.CWH`/`.DUP` files, in `assets/files/`.
- Ghidra pseudocode in `ghidra_work/decomp.jsonl`, exported from your project, because the Craft Anything tool does not decode MIPS.
- Assembly in `asm/`, where there were doubts.

Items marked *interpretation* are my reading of how the value is used; the number and address are verified.

`mechanics.json` collects only constants written in code: `tools/match/gen_mechanics.py` verifies that each one appears as an `f32` immediate in its function. Values from `Tuning.prm`, `.CWH`, and `.DUP` are data the game reads from its files, listed in the tables below.

## Units

| Item | Value | Source |
|---|---|---|
| Length | inches (*interpretation*: gravity in inches/s²) | `func_80095970` |
| Gravity | 386 | `func_80095970`, `func_800949E4` |
| Inches/s per mph | 17.6 | `func_8008D060`, `func_800946DC` |
| Inches to feet | 0.083333 | `func_800946DC` |
| Air density | 2.377 / 1000 | `func_800946DC` |

## Tuning.prm

256 bytes in the ROM at `0xBAF620`. Loaded into `D_80138D38` (`func_800C9E70`), and the file is only accepted if its size is 0x100. `D` is the difficulty, from 0 to 255, read at `+0x9C` of the race setup. A pair is interpolated as: `(D/255) * (end - start) + start`.

| Bytes | Values | Usage | Function |
|---|---|---|---|
| 0x00–0x01 | 85 → 121 | AI speed multiplier: value / 100 | `func_800853F4`, `func_800858F0` |
| 0x02–0x03 | 82 → 97 | AI correction minimum: value / 100 | `func_800853F4` |
| 0x0C–0x0D | 122 → 112 | AI correction maximum: value / 100 | `func_800853F4` |
| 0x04–0x05 | 15 → 5 | AI target gap: value / 10 | `func_800853F4` |
| 0x2E–0x2F | 15 → 9 | Margin around that gap: value / 10 | `func_800853F4` |
| 0x34 | 10 → 0 | Gap adjustment on final lap: value / 10 | `func_800853F4` |
| 0x06–0x07 | 18 → 1 | Per-AI-car value (`D_80114AD0`); usage unread | `func_800858F0` |
| 0x08 | 30 mph | Speed threshold where steering reduction starts | `func_8008D060` |
| 0x09, 0x3A | 30, 50 | Steering percentage at max speed and at reduction start | `func_8008D060` |
| 0x0A | 40 mph | Wind added to aerodynamic calculation with flag `+0x3E7` | `func_800946DC` |
| 0x0B | 40 mph | Speed limit in a check; context unread | `func_8008EA6C` |
| 0x0E–0x0F | 90 → 100 | AI crash resistance (`+0x53C`), in % | `func_80091210` |
| 0x10–0x11 | 190 → 110 | Player crash resistance (`+0x53C`), in % | `func_80091210` |
| 0x12 | 100 | AI steering step on reaction, clamped to ±80 | `func_80084B9C` |
| 0x13, 0x14 | 105, 60 | AI throttle: max, and min = value − 100 (−40) | `func_80084B9C` |
| 0x15–0x18 | 1, 7, 1, 4 | Throttle steps by contact side | `func_80084B9C` |
| 0x1A | 36 | Minimum AI steering correction | `func_80081840` |
| 0x1B | 20 | AI correction period: value × 10 ms from `func_800A76D8` (*interpretation*: 200 ms) | `func_80081840` |
| 0x1C–0x1F | 2, 4, 2, 3 | AI correction steps, / 100 | `func_80081840` |
| 0x33 | 18 | % of `mass × normal` applied on surface type 6 | `func_800949E4` |
| 0x35–0x37 | 35, 35, 10 | Delays before self-righting a rollover, per axis | `func_80096954` |
| 0x38, 0x39 | 25, 100 | Recovery probability and wait time | `func_80096954` |

### Fixed values on track `tcup`

If flag `0x100` is set and the name is `tcup`, the curves above are ignored (`func_800853F4`): speed 1.0; min 1.0; max 1.04; gap 0.4; margin 2.0; adjustment 0; `D_80115838` = 1.0.

## Driving

**Inputs** (`func_8008D060`, every frame; input code on the left):

| Code | Field | Effect |
|---|---|---|
| 1 − 0 | `+0x10` | Steering, −1 to 1, times max angle `+0x4CC` |
| 2 | `+0x14` | Throttle, 0 to 1 |
| 3 | `+0x18` | Brake, 0 to 1 |
| 4 − 5 | `+0x1C` | Air axis (*interpretation*) |
| 6 − 7 | `+0x20` | Air axis (*interpretation*) |
| 8, 9, 10 | `+0x24`, `+0x25`, `+0x26`/`+0x27` | Buttons |
| 11, 12 | `func_80090550`, `func_800AC7C8` | Unidentified actions |

**Speed-sensitive steering** (`func_8008D060`). `v` is `+0xBC` and `U = byte0x08 * 17.6`, i.e. 528. Above `U`:

```
f = clamp(1 - (v - U) / (2304 - U), 0, 1)
steering *= (f * (50 - 30) + 30) / 100
```

2304 equals 130.9 mph.

**Aerodynamics** (`func_800946DC`), with `v` in ft/s:

```
q = v² * 2.377 * 0.5 / 1000
drag     = q * width_ft * height_ft * Cd(+0x4E4)
downforce = q * area(+0x4F0) * Cl(+0x4E8)     // axle 1
downforce = q * area(+0x4F4) * Cl(+0x4EC)     // axle 2
```

Only computed for `v > 1` inch/s before conversion. `width`/`height` come from `+0x5E8` and `+0x5F0`. With car flags `0x380`, downforce is multiplied by bytes 0x21+ of Tuning.prm, in %.

**Suspension** (`func_80095970`):

```
wheel_load  = mass(+0x4D0) * 386 / wheel_count
stiffness_1 = wheel_load / +0x4F8
stiffness_2 = wheel_load / +0x510
```

**Thrust** (`func_800949E4`): `mass * 386 * +0x4DC * input`, split as: `+0x4E0` to wheels without flag `0x1000000` and `1 - +0x4E0` to those with it. On 6-wheel cars, the latter halve it.

**Car-wrecking impacts** (`func_800A66C0`). `r` is resistance `+0x53C` clamped to [0.25, 4] plus the vertical contact component:

```
r < 1:  limit = (r - 0.25) * 938.6667 - 704 + 2112
r >= 1: limit = (r - 1) * 821.3333 + 2112
```

If speed into the surface exceeds `limit`, `func_800961B0` is called. 2112 equals 120 mph. Final resistance is multiplied by the Tuning.prm % and clamped to 4.0 (`func_80091210`).

## Per-Car Data (.CWH)

There are 41 cars. Each field is a big-endian `f32`, unless noted. Car field `+0x4CC` starts at byte 8 of the file. Bytes 4–7 are integers (`+0x4C8`–`+0x4CB`). Numbers are read from the file, while the "Usage" column names are *interpretations* from the formulas above, as are `width` and `height` in aerodynamics.

| Field | Deora | Twin Mill | Usage |
|---|---|---|---|
| `+0x4CC` | 0.663 | 0.698 | Max steering (*interpretation*: radians) |
| `+0x4D0` | 4.21 | 4.21 | Mass |
| `+0x4D4`, `+0x4D8` | 0.18, −1.4 | 0.07, −1.35 | Center of mass position |
| `+0x4DC` | 3.8 | 5.0 | Thrust, in multiples of gravity |
| `+0x4E0` | 0.45 | 0.13 | Thrust split between axles |
| `+0x4E4` | 0.7 | 0.2 | Drag coefficient |
| `+0x4E8`, `+0x4EC` | −1.1, −1.8 | −1.9, −1.7 | Lift/downforce coefficients |
| `+0x4F0`, `+0x4F4` | 24, 24 | 21, 15 | Lift/downforce areas |
| `+0x4F8`, `+0x510` | 204, 114 | 408, 108 | Static suspension travel, per axle |
| `+0x4FC`, `+0x514` | 6.3, 10.3 | 8.8, 11.7 | Grip, per axle (*interpretation*: multiplied by Sticky Tires) |
| `+0x534` | 0.95 | 1.015 | AI pace |
| `+0x53C` | 3.0 | 3.825 | Crash resistance |
| `+0x540` | `0x0300014F` | `0x020001FF` | Flags |

## AI Pace

- **Base speed** (`func_800858F0`): `((+0x534 * 100 - 100) + 100) * multiplier - 100`.
- **Estimated finish times** (`func_800A7C8C`): if an AI car hasn't finished, each remaining lap is worth `D_800F3914 / +0x534 + rand(D_800F3914 / 20)`.
- **AI correction** (`func_80081840`): only when `D_80115845 == 1`, and once per period:

```
gap = player_progress - car_progress
if final lap: gap += adjustment
if gap > target + margin:     correction -= 0.02
if gap < target - margin:     correction += 0.03
else if correction > 0:       correction -= 0.02
else:                         correction += 0.04
clamp correction to [min, max]
```

Without that condition, correction is 1.0. Progress starts from `laps * D_8011480C / 1000` (`func_800853F4`, `func_800858F0`).

## Power-ups (.DUP)

Read by `func_80088010`/`func_80088558`. Byte `+0x2C` is an integer (10) whose usage is unread, and `+0x34` is the flag mask.

| File | Mask | Multipliers |
|---|---|---|
| BRAKES | 0x01 | None, flag only |
| TURBO | 0x04 | None, flag only |
| 4X4 | 0x08 | None, flag only |
| STEEL | 0x10 | None, flag only |
| RUBBER | 0x20 | None, flag only |
| GYRO | 0x40 | `+0x60`–`+0x68` × 2.0 |
| STICKY | 0x00 | Grip `+0x4FC` and `+0x514` × 1.8 |
| HANDLING | 0x00 | Mass × 0.9; thrust × 1.3; grip × 1.3; `+0x508` and `+0x520` × 1.2; `+0x60`–`+0x68` × 1.1; `+0x8C` × 1.3; `+0x94` × 1.4 |
| UNCAR1, UNCAR2 | `0x01000000`, `0x02000000` | None; per their text, they unlock a car |

## Race Setup

Fields of the struct passed to `func_800853F4`/`func_80091210`:

| Offset | Usage |
|---|---|
| `+0x00` | Flags; `0x100` enables the track-name comparison |
| `+0x0D` | Track name |
| `+0x18` | Car count |
| `+0x19` | Laps |
| `+0x1C` | Flags |
| `+0x24 + 0x14 * i` | Car `i` name |
| `+0x30 + 0x14 * i` | Type: 0 AI, 1 and 2 player (*interpretation*) |
| `+0x9C` | Difficulty |

## Not Yet Read

I only looked for these values in the functions above and do not have them. They are not estimates; they are simply missing:

- Engine curve and gearbox.
- In-game effect of TURBO, 4X4, STEEL, and RUBBER, which only set a flag.
- Camera and field of view.
- Lap counts per track, scoring, and cup rules.
- The on-screen HUD.
