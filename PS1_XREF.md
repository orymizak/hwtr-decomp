# Cross-Reference with the PS1 Version

The PlayStation version (`CCCPSX.EXE`, Stormfront 1998) shares much of its source code with the N64 version.
Its Ghidra export (`CCCPSX.EXE.c`, `FUN_8xxxxxxx` names, no symbols) serves as a **second opinion** to
understand difficult functions: same logic, different compiler and CPU (PS1 uses fixed-point where N64 uses `f32`).
No code is copied from it; it is used to understand control flow, tables, and fields.

The PS1 files are not in the repo (not redistributable). Regenerate with:

```sh
tools/ps1_xref.py <folder containing CCCPSX.EXE and CCCPSX.EXE.c>          # anchors
tools/ps1_xref.py <folder> 800b0000,800b0d00,80069400,8006a200            # side-by-side window
```

## Confirmed Pairs

| N64 | PS1 | How it was confirmed |
|---|---|---|
| `Password_Encode` | `FUN_80069ae4` | order + same constants (`0x13,0x45,0x25,0x2A,0x0B,0x12`), 18 chars + 2 checksum |
| `Password_Decode` | `FUN_80069d78` | `"TWJM"` string + cheat table |
| password helpers (inlined on N64) | `FUN_80069a18` (charset index), `FUN_80069a60` / `FUN_80069aa0` (rotation with state `D_80123D2C`) | same charset `0123456789BCDFGHJKLMNPQRSTVWXYZ_` |
| `Hud_ShowTrick` | `FUN_80064dec` | strings `"%d %s"`, `"+%d %s"` |
| `Hud_Init` | `FUN_80061e04` | `actnfnt`, `actnovl1` |
| `Bld_Load` | `FUN_8007b19c` | `%s%d.bld`, `%s.bld` |
| `Pickup_TypeFromName` / `Pickup_GetHudIcon` | `FUN_80067dfc` | pickup names |
| `Pickup_PickDef` | `FUN_80067b64` | `random`, `uncar1` |
| `CarNames_Load`, `Keyboard_LoadCharset`, `Lang_Load`, `Tuning_Load` | `FUN_80088204`, `FUN_8007fd44`, `FUN_8007fbcc`, `FUN_800800d0` | extensions `.cdt`, `.chm`, `.hwt`, `Tuning.prm` |

Tentative: `Hud_DrawResults` <-> `FUN_800638ec`–`FUN_80063ab4` area (PS1 separates time formatting into its own function).
The HUD module spans `0x80061e04`–`0x80065400` on PS1 in the same general order as `hud.c` (`unit_49CF0`), with extra functions on PS1.

## Cheat Passwords

PS1 compares input against `"TWJM"` (master: sets profile bit `0x20`) and against a 24-entry table
`{name, unlocks_mask, flags_mask}`. N64 keeps only a subset (N64 column = string exists in the ROM):

| Code | unlocks | flags | N64 |
|---|---|---|---|
| PWDTST | 0xFFFFFF | 0xFFFF | yes |
| WH1T3C4R | 0xFFFFFF | 0xFFFF | yes |
| J_D0GGY | 0x8000 | 0x200 | yes |
| F4TM4N | 0x2000 | 0 | yes |
| R4LF13 | 0x10000 | 0 | yes |
| 1H03 | 0x20 | 0 | yes |
| SW41TS | 0x20 | 0 | yes |
| V0LC4N0, C0L0MB0, M0_D, NZM4N, G10L1T0, 1G0R, TH4T_R0CKS, DA_H00D, H1GH_NRG, K_D0GG, THR4K4, N0SL33P, C1NDY, CR0NST4RR, M1N14CT10N, HW_T3ST3RS, SH0RTY_L | various | various | no |

The N64 masks may differ; verify against the `Password_Decode` table before documenting them in `MECHANICS.md`.

## What it does not provide

- Direct match percentage: different architecture and compiler.
- Names: the PS1 executable has no game symbols (only PsyQ: `CdInit`, `ApplyMatrixLV`, …).
- The PC port's `hotwheels.exe` is a static recompilation to x86, not a decompilation.
