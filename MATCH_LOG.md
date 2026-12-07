# Per-function match log

One entry per function worked on: size, initial match, final result, hypotheses tried, and why it matched or not.
Failed reconstructions keep their lessons here; decide whether they belong in `NON_MATCHING`.
Percentages of the whole project follow METRICS.md (objdiff only).

**Per-function template (AGENTS.md §5):**
```
## <Func> (<unit>, <B> B / <n> instr, frame 0x..) — exact MATCH | NON_MATCHING <x>/<n> — <date>
- **REA/Ghidra:** queries used (pseudocode, callers/callees, xrefs, siblings) and what they contributed; skipped queries + technical justification.
- **Confirmed in ASM:** what was verified against the .s (and what in the pseudocode was misleading).
- **Hypotheses:** numbered, with the concrete instruction that had to change and the measured effect.
- **Changes:** what landed in src/ / include/.
- **objdiff result:** exact match (counts) | NON_MATCHING (does not count) + project objdiff % if measured.
- **Bytes recovered:** official B (0 if NON_MATCHING).
```
Entries prior to session 42 use a free-form format; they are kept as-is.

## Car_ComputeMass (unit_31E10, 752 B / 188 instr, frame 0x0) — MATCHED 2026-11-24
- **Initial match:** previous draft `.scratch/ul/nr/near_95970.c` (70/202 per PATTERNS.md; 102/188 in this session).
- **Final:** 188/188 words, `make clean && make` OK, `verify_funcs.py` all functions OK. objdiff +752 B.
- **Hypotheses**
  1. Stock draft with a private `Car95_` struct: pointer register in `$t0` instead of `$a3`, wrong p.z/abs/loop-tail
     order. Declaration permutation (declperm, 120 orders): no match.
  2. Index-based loop (`c->whl[i]`), `register c`, `n` as `u8`: worse (78-101/188).
  3. `w->p.z -= (f & 1) ? c->f524 : c->f50C;` as a ternary instead of if/else: **fixed** the `$a3` allocation
     (p.z load happens before the branch) — keep.
  4. Loop header `w++, i++` instead of `i++, w++`: **fixed** the counter increment position in the tail — keep.
  5. Absolute value: ternary, `if/else`, inline `absf_`, `y = x; if (x<0) y = -x;` with a separate `x`:
     all coalesce `y` and `x` into one register (`bc1tl neg.s f0,f0`), the original has
     `bc1f; mov.s f2,f0; neg.s f2,f0`. `y = -x; if (x >= 0) y = x;` gave the right shape but swapped neg/mov.
  6. **Reusing the same variable** for the difference and the final doubled/max value
     (`d = pos.x - cx; y = d; if (d < 0) y = -d; d = y + y; ...; extent.x = d;`) **matched**.
- **Why it matched:** GCC 2.7.2's allocator only keeps `y` and `x` apart when `x`'s pseudo is still live after
  the `neg` (it is redefined later by `d = y + y`); a fresh temporary lets the `mov` coalesce away.
- **Header changes (offsets unchanged):** `include/car.h` now names `wheelCount`, `centerRaw`, `extentRaw`,
  `wheelPosRaw[6]`, `wheelWRaw[6]`, `wheelHRaw[6]`, `nFront`, `nRear`, `extent` (Vec3f), `f5F4/f5F8/f5FC`.
- **Not a NON_MATCHING candidate;** no match-debt tricks used. The old PATTERNS.md entry for Car_ComputeMass
  (70/202) is now stale.

## Gfx_UpdateLights (unit_103B0, 676 B / 169 instr, frame 0x28) — NON_MATCHING 146/169 (objdiff 86.36 % fuzzy), 2026-11-24
- **Context:** REA/Ghidra integration test (see `tools/rea/README.md`). No match → kept under `#ifdef NON_MATCHING`
  with `INCLUDE_ASM` on the normal path; ROM SHA-1 intact; official objdiff byte count unchanged.
- **Useful REA/Ghidra findings:** (1) pseudocode with the right structure (7×16+8 B copy loop, pools, lights
  loop); (2) `0xDC08000A`/`0xDB020000` → F3DEX2 `gSPLight(.., n)` and `gSPNumLights` (manual decoding); (3) xrefs of
  `gLightsDirty` (24 sites) and callers (Model_Draw, Light_SetCount, Gfx_BeginScene, World_DrawSlot); (4) callees
  (MtxPool_Grow, GfxPool_Grow) once the `.NON_MATCHING` ELF aliases were removed.
- **Hypotheses**
  1. Direct global `gNumLights` at every use: 113/169 (gcc reloads lui/lbu, no `$s1`).
  2. `n = &gNumLights` after the copy + `GFX_RESERVE(*n + 2)`, loop `i < *n`: **146/169** (best).
  3. `volatile u8 *n`: 146/169, same diff, larger size; discarded (unjustified trick).
  4. Declaration permutation (6 orders × volatile/non-volatile): no change.
  5. Tail with direct `gNumLights` (as the original appears to do): 137/169, worse.
  6. `lights + (i*16 + 8)`: 141/169, worse.
- **Residual diff:** the original keeps `lights` in `$s0` and `&gNumLights` in `$s1` (ours are swapped), copies `$s1` to `$a3` for the
  loop test and recomputes `&gNumLights` in the tail. Likely cause: a different loop/prologue expression in the source.
- **Pending:** revisit with a new hypothesis (e.g., a different `u8 *` for the loop, or GFX_RESERVE macro evaluating n differently).

## Session 39 (2026-11-24) — related groups with REA/Ghidra; no new exact matches, 4 NON_MATCHING reconstructions
Method: per group, `procedure_pseudo_code` + callers/callees (REA) as skeleton; m2c is not installed, so Ghidra
pseudocode replaced `show.py`. Measurement: `hand.py` (words), `tryin.py` (inside the unit, with real registers) and three
new utilities in `.scratch/s39/` (`skel.py` = mnemonic skeleton; `dis.py` = batch objdump; `rperm.py` = random declaration permutation).
**objdiff result: unchanged (74.97 %).** ROM SHA-1 intact (`make` → OK). All four functions stay under `#ifdef NON_MATCHING`.

### Controls_SetupTexts (unit_53B30, 912 B) — NON_MATCHING 224/228 words
- REA: pseudocode gave the structure (two P1/P2 loops + two remaps); `Text_ButtonGlyphs` and `sysInputGetKeyName` already existed.
- Hypotheses: (1) local pointers `p`/`tab`: 154/234 (gcc hoists them before the loop; the original does not); (2) `D_800F5F4C[]`/`D_800F5F50[]` as
  arrays with no locals: 193/228; (3) `j++, i++` in that order in the header: 222/228; (4) `j = 0; y = 173;` before the P2 loop: 224/228.
- Residual: gcc loads `D_8012410B/C` (a1) before `D_8014126C` (a2) in both remap calls; the original loads a0, a2, a1.
  Tried with no effect: `50 * n`, `(u8)` cast, local `n`, local `t`, assignment inside the call, `char *` extern, `volatile`.
- Lesson: `gControlsRemapP1/P2` are read with `lbu` → `*(u8 *)&` (the unit declares them `s8`).

### HighScores_SetupTexts (unit_53B30, 1080 B) — NON_MATCHING 209/270
- REA: clear pseudocode; the category dispatch is a **`switch`** (`bltz`/`slti` tree; an `if (x < 2)` on `u8` generates `sltiu`).
  `case 0: case 1: …; case 2: default: …` reproduces `bltz → slti → beqz` (explicit `case 2:` is required).
- `sel` is `u32` (no `andi` in `sll`/`multu`); `fmt = &D_80100CA0` as a local assigned right before the first `sprintf` (sibling RaceWin).
- Residual: gcc hoists `&buf[1]` to a register and assigns `sel`/`i` to different registers ($s7/$s3 instead of $s4/$s2). `declperm` (8! orders) no match.

### Garage_SetupTexts (unit_53B30, 1388 B) — NOT saved (143/347)
- REA: two nearly identical P1/P2 blocks; the third `Menu_SetText` is a common tail after `goto` (`LAB_800bed78`).
- Pending due to structure: the original assigns `p = &D_800F5F40` *inside* each path and keeps `100` as a `u8` hoisted in `$s5`
  (`andi $s1,$s5,0xFF`) only in the "dirty" path. Template in `.scratch/s39/gs8.c`. Do not continue without a new hypothesis.

### Password_Encode (unit_50510, 800 B) — NON_MATCHING 782/800 words (18 different, inside the unit)
- REA gave the full algorithm (24-bit unlock mask + 11 bytes + 5-bit packing + checksum + 6-pair permutation).
- **Key finding:** `Unlocks_GetMask` is `inline` (GNU89: emitted out-of-line *and* expanded) → the mask lives on the stack (`sw/lw 0x10($sp)`).
  Passing `Unlocks_GetMask(p, &mask)` with the function already defined and marked `inline` reproduces the prologue; `p` stays in `$a0`.
- `% 32` per branch (inside each `if`) reproduces `bgez/addiu 31/andi 0x3E0`; with the shared variable we get `sra/sll`.
- `((u8)(b23 << 4) & 0x80)` gives `andi 0x80` (with plain `& 0x80` gcc uses `-128` in a register or `0x3F80`).
- Permutation loop: with `i * 2` and a single table gcc hoists the addresses; with `j2 = i * 2` (s32) and two symbols
  (`D_800F601C`/`D_800F601D`) it does not. Dropped from 60 to 18 differing words.
- Residual: `bi` and `r` swap `$a2/$a3`; order of the `out[k] = …` statement. Tried with no effect: declaration order (4!),
  initialization order (3!), initializations at the top, temporary `c`.

### Password_Decode (unit_50510, 1304 B) — NON_MATCHING 239/328
- Same `inline` for `Unlocks_SetMask` (two expansions: cheat table and decoded mask). 20 B copy = struct `Cdt20_`
  (lwl/lwr/swl/swr). Cheat table `{char *name; u32 mask; u32 w1C}` (7 × 12 B) at `D_800F5FC8`.
- Residual: register allocation ($s1 in the original) and character-search loop shape (the original rotates the loop with
  `andi` in the `bnel` delay slot); same `j2` trick for the permutation.

### Near-matches reviewed (unchanged)
- `SceneNode_DrawMesh` (5 words): right structure with `if (mat != NULL) {…; lastId = id;} else {lastId = id;}` (gives `beqzl` with the
  store in the delay slot). Only registers differ: original p3C=$v0/mat=$a0; ours $v1/$v0. Tried: local `mt`, `me`, `(mt = …)`, inverted if/else
  (worse, 36). Do not continue without a new hypothesis.
- `SndCmd_SetEnvelopePreset` (5 words): the original leaves `e` as a copy (`move $a3,$v0` in the `bnez` delay slot) and r in `$a2`;
  tried reordering `r`/`e` and expressions: gcc always coalesces and assigns `e` directly to `$a3`.

### Documented REA analysis limits
See `tools/rea/README.md` (sections "Verification of prepare_elf.py" and "Limitations"): `prepare_elf.py` now verifies symbols,
addresses, section headers and all 206 PROGBITS contents; the ELF has no relocations, so references are absolute.

### Session 40: Model_SetWheel (unit_06050, 140 B) — no match
- Deduced signature: (u8 slot, u8 w, f32 rx, f32 ry, f32 rz, s32 unused, u8 surface, u8 contact, Vec3f *pos, Vec3f *n); calls Model_SetWheelContact and then Model_SetPartRotation. Logic is right.
- Residual: registers. Original s0=slot, s1=w, f20=rz, f22=rx, f24=ry; ours s1=slot, s0=w, f24=rz, f20=rx, f22=ry.
- Tried: 325 local combinations (s, ww, x, y, z in all orders/subsets) with no effect. Source reverted to INCLUDE_ASM.

## Ai_ApplyImpulse (unit_22440, 1088 B / 272 instr, frame 0x40) — MATCHED 2026-11-24
- **Context:** Evaluation and integration of REA 6.4.0 + Ghidra 12.1.4 (`tools/rea/prepare_elf.py`, `tools/rea/rea_query.py`).
- **Initial match:** previous draft `.scratch/ul/nr/near_84B9C.c` (250/272 words, size 1072/1088 B).
- **Final:** 272/272 words (100% ByteMatch), `make` OK (SHA-1 `94913a07e49005ffd43dfdfa16ff5862bdb93748`), `verify_funcs.py` OK, objdiff +1088 B (75.17% code, 1777/1910 functions; `inventory.py`: 75.20%, 417064/554576 B).
- **REA/Ghidra findings + ASM comparison:**
  1. `procedure_pseudo_code` showed the three dot products (`impulse` against the 3 rows of `car->rot`), the `0x2A8` stride on `gAi[*param_1]`, and the accesses to `D_80114A84` (`steer`), `D_80114A80` (`throttle`), `D_80114A7C` (`ctlTimer = 2`) and `D_80114A38` (`braking = 1`).
  2. `procedure_callers` identified the sole direct caller (`0x80084fdc` = `Ai_SyncCars`), and `xrefs` on `0x80114a80`, `0x80114a84` and `0x80114a7c` located every access in `Ai_ApplyImpulse`, `Ai_InitRacer` (`0x80086140`) and `Ai_RestoreSlot` (`0x80086b40`).
  3. Comparing the pseudocode with the original ASM: in the earlier draft `gAi[o[0]].ctlTimer = 2` was outside the `if/else` of `0.0f < x` and `0.0f < z`, which made GCC 2.7.2 put `ctlTimer = 2` in the same basic block as `if (0.0f < y)`, hoisting `li $a2, 2` and advancing `mtc1 $zero, $fv0; c.lt.s $fv0, $ft2`. Placing `gAi[o[0]].ctlTimer = 2` inside each `if/else` branch (just like in `0.0f < y`) dropped the diff from 22 instructions to just 2 (`270/272`, exact size 1088/1088 B).
  4. The 2 remaining differences were the order of `sll $a1, $v0, 3` versus loading `D_80138D4E`/`D_80138D50` in both `throttle` subtraction branches: changing `((f32)(D_80138D4C - 100) < gAi[o[0]].throttle - D_80138D4E)` to `(gAi[o[0]].throttle - D_80138D4E > (f32)(D_80138D4C - 100))` evaluated the left operand (`gAi[o[0]].throttle - ...`) first just like in the addition branches, achieving **272/272 (MATCHES 0x440)**.

## Session 40 (2026-11-24) — Hud_DrawSlideFromLeft/Right and Save_ReadAll: 3 NON_MATCHING reconstructions
No new exact matches; ROM OK (`#ifdef NON_MATCHING` with `INCLUDE_ASM` in `#else`). Drafts in `.scratch/s40/`.
- **Hud_DrawSlideFromLeft/Right (unit_49CF0)**: same size (452/440 B) and same instructions except for the $s1/$s2 swap (string ↔ element).
  Key findings: `u8 pad[8]` (8 B extra frame), `s32 w` joined after if/else (the add comes after the join), `e->gap` (0xE), `-(e->w >> 1) + mid`
  in the center branch, `(s16)e->x` in Left. No effect on the swap: `register`, `s0/e0` copies, declaration order, do-while, `while (*s)`, `p = s`.
- **Save_ReadAll (unit_50510)**: 772/776 B. Two loop variables (i for the main loop, j for the clear and slot loops).
  Residual: the original hoists `&sysSaveRead` into $fp (uses [0] and [-1] = sysPakGetState) and leaves `&gSaveSlots` unhoisted; ours is reversed.
  No effect: `fn = sysSaveRead`, `register`, byte-offset form, `r` flag in the tail (the original uses bnel/beql with v1).
- Next candidates: Race_ReadPlayerControls (844 B, float), CupResults_SetupTexts.

## Session 41 (2026-11-24) — REA + Ghidra as active method
Per-function flow: `procedure_pseudo_code` + `procedure_callers/callees` + `xrefs` + `procedure_assembly` (REA) → compare with MIPS `.s` → C → `try.py`/word comparison → `make` (SHA-1) + `verify_funcs.py`.
- **LZ_AdvanceBits (src/lz.c, 168 B) — MATCH 42/42.** Ghidra pseudocode typed `param_1` as `char` (u8); the earlier TODO assumed `int n`. With `register u8 n, register u8 *p` (-O0) it matches. REA also gave the sole caller (`LZ_Decompress`) and all xrefs of `D_8010C400`; `procedure_assembly` of the caller confirmed `a0 = n`, `a1 = p`.
- **Model_SwapPalette (unit_06050, 324 B) — NON_MATCHING 72/81.** Ghidra gave the structure (`Model.palIdx`, `pals[].colors + 8`, 7 colors, darken >>1 / >>3). Findings applied against ASM: `dst[k]` indexing (generates loop pointer `$t4`), separate `dst += 4` (`addiu` delay slot), `u32 hi/mid/lo` temporaries and `lo | (hi | mid)`. Residual: order of 3 `sll`s in packing.
- **SndCmd_SetEnvelopePreset (unit_6E610, 332 B) — NON_MATCHING 79/83.** Ghidra: varint (0x80), 7-byte table in `unk74->unk18`, same body as `SndCmd_SetEnvelope` (already matched). `id &= 0x7F; id <<= 8; id |= *p++` removed 4 diffs. Residual: the original copies the entry pointer into `$a3` (`bnez` delay slot).
- **PauseUi_DrawText (unit_6AE90, 352 B) — NON_MATCHING ~71/88.** Ghidra: two passes (measure/draw), centering with `(s16)w`, kerning only if `s[1] != 0`. A local copy of `cx` and `kern + t` sums fixed register allocation ($s4/$fp/$s5-$s7). Residual: loop header (`lbu $v0,0($s3)`) and prologue moves.
- ROM intact: `make` OK (SHA-1) and `verify_funcs.py` OK. Only new match: LZ_AdvanceBits; the other three stay as NON_MATCHING with `INCLUDE_ASM` in `#else`.

## Session 42 (2026-11-24)
- **Race_ReadPlayerControls (unit_2C6A0, 844 B) — NON_MATCHING 194/211.** K&R signature (`u8 pl` → s32), `sysInputGetControl` as array (address in register), `D_80138D40` as array (avoids moving `yaw` stores to delay slot), `if/else if/else if` clamp with third check `t<0`, car.h: `unk01C/unk020` (f32). Residual: 1.0 lands in `$f6` instead of `$f0` and the 2nd branch is not branch-likely. Permuter 7 min: best 550 (base 620), no match. Drafts in .scratch/s42/.

## Session 43 (2026-11-24)
- **RaceAudio_Update (unit_2C6A0, 1400 B) — draft 317/350 words, exact size 1400/1400, NOT applied** (`.scratch/s43/ra9.c`, previous `.scratch/ul/s36/auto/RaceAudio_Update.c` ~258). REA/Ghidra gave the structure (do-while with `D_801184C1 != 0` guard, clamp, rpm smoothing, marker loop `puVar4/puVar6`).
  Findings that raised 258 → 317: `audCarSndSetRpm[]` pointer table with negative indices (-5 pos, -4 vel, -3 reverb; +1 throttle, +2 StartLoopA, +3 StopLoopA) so GCC hoists `s4/s6`; all audio args as `s32` (floats/vectors passed as words: `*(s32 *)&D_801184C8[n].vol`, 16 B `s32 pos[4]`/`vel`/`up`/`fwd`); `n = i` (u32) as index of first block; `MIN(MAX(vol,1000),6000)`; `u32 *tm = &D_80118534`; `snd = D_800F3708[kind][(b < a) ? 0 : 1]`; timer with `if (t <= dt) {StopLoopB(); t = 0;} else t -= dt`; StopLoopA/StopLoopB in else/timer via own symbol.
  Residual: missing hoist of `s7 = s4 + 0x10` (SetLoopAVolume), load order of `a/b` before `c.lt.s`, `andi/sll` of `m` in timer block, stack arg order of `audListenerSetOrientation`, and thus one fewer saved register (s7). Neither `fv = &audCarSndSetRpm[4]` nor a custom array fixes it.
- SndCmd_SetEnvelopePreset: no changes (var_a..var_p6 already tried in s41).

## Session 44 (2026-11-25) — 3 new exact MATCHes (+3,696 B, 2 complete units) and 1 NON_MATCHING

## Bld_StepRacer (unit_21150, 1892 B / 473 instr, frame 0xF8) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code` + `procedure_callers`/`procedure_callees` on `Bld_StepRacer`; showed reading track records with `Bld_ReadRecord`, the 6-case switch (`jtbl_800FFA50`) for waypoint transitions, and updating `a0/b0` and `a1/b1` based on `rec.a.kind == 0`.
- **Confirmed in ASM:** Ghidra merged the tail of `if (rec.a.kind == 0)` into a single block before `a->ang = 0.0f; if (flag)`. In the original `.s` (`0x80080EA8..0x80080EE0`), `a->a1 = rec.a.f30; a->b1 = rec.a.f34;` are at label `.L80080EC8` before `if (flag)` (`beqz $s1, .L80080F08`), with `sw $zero, 0x14($s0)` (`a->ang = 0.0f`) placed in the `beqz` delay slot. Also, in the `rec.a.kind == 0` branch, stores go in order `a->a0 = a->a1; a->b0 = a->b1;` (`0x6C/0x70` before `0x74/0x78`), a difference `try.py` hid due to `RELOC_OPS` masking on `lwc1`/`swc1`.
- **Hypotheses:**
  1. Earlier draft `.scratch/ul/nr/near_80C20.c` (471/473 words): placing `a->ang = 0.0f; a->a1 = rec.a.f30; a->b1 = rec.a.f34;` together after `if/else` made GCC 2.7.2's scheduler interleave `sw $zero, 0x14($s0)` between `a1` and `b1`, putting `swc1 $f0, 0x78($s0)` in the `beqz $s1` delay slot.
  2. Duplicating `a->a1 = rec.a.f30; a->b1 = rec.a.f34;` in a second `if (rec.a.kind == 0) { ... } else { ... }` right before `a->ang = 0.0f; if (flag)`: GCC cross-jumps to `.L28` before `a->ang = 0.0f`, isolating `a->ang = 0.0f; if (flag)` so `sw $zero, 0x14($s0)` fills the `beqz` delay slot → **473/473 words**.
  3. Reordering `a->a0 = a->a1; a->b0 = a->b1;` in the `rec.a.kind == 0` branch and adding `Bld_StepRacer jtbl_800FFA50` to `rodata_refs.txt`: fixed the 4 words at `0x80080EAC..0x80080EBC` in the final ROM link.
- **Changes:** `src/unit_21150.c` (`Bld_StepRacer` in C, unit `unit_21150` 100% complete), `rodata_refs.txt`.
- **objdiff result:** exact MATCH (473/473), 78.35 % of project after integration.
- **Bytes recovered:** 1,892 B.

## HighScores_SetupTexts (unit_53B30, 1080 B / 270 instr, frame 0x98) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code` + `xrefs` of `0x800F5F80` (`D_800F5F80`) and review of sibling functions in `src/unit_53B30.c` (`HighScores_Enter`, `HighScores_Draw`).
- **Confirmed in ASM:** At `.L800C4D10`, the original ASM computes `lui $v0, %hi(gMenuObjs+120); addiu $v0, $v0, %lo(gMenuObjs+120); lw $a0, 0($v0); move $s7, $v0` on the first `Menu_SetText` call, and reuses `lw $a0, 0($s7)` in subsequent ones. `0x800F5F80` is `gMenuObjs[30]` (`0x800F5F08 + 30 * 4`). Also, `switch (D_80141226)` requires explicit `case 2:` next to `default:` to emit the `bltz / slti / beqz` tree, and `y = 0xA0;` goes right after `Menu_SetText(gMenuObjs[30], 1, ...)` and before `for (i = 0; i < 5; i++)`.
- **Hypotheses:**
  1. Replacing local pointer `p = &D_800F5F80` with direct array access `gMenuObjs[30]` in all `Menu_SetText` calls: GCC 2.7.2 CSEs the `&gMenuObjs[30]` address into `$s7` after the first `lw $a0, 0($v0)`, eliminating the 4 differing words from `.scratch/ul/nr/near_C4D10.c` (266/270 → **270/270**).
- **Changes:** `src/unit_53B30.c` (promoted from `#ifdef NON_MATCHING` to active C code).
- **objdiff result:** exact MATCH (270/270), 78.54 % of project after integration.
- **Bytes recovered:** 1,080 B.

## RaceView_DrawScene (unit_4F640, 724 B / 181 instr, frame 0xB0) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code` + `procedure_callees` (`svcCameraSetPerspective`, `svcModelSetAlpha`, `svcScreenSetViewport`, `World_Draw`, `Cars_Draw`, `Particles_Draw`).
- **Confirmed in ASM:**
  1. The `svcCameraSetPerspective` call is split into `if (gRaceViewCount == 1) ... else ...`, loading the 4th float argument (`1.3333334f` or `2.6666667f`) into `$a3` with `lui/ori` in each branch.
  2. The alpha calculation (`((car->timer == 0 ? 0xFF : 0) & 0xFF) | 0x7F`) passes an `s32` to `svcModelSetAlpha(u8, s32)` without an extra `andi $a1, 0xFF`.
  3. In the split-screen block (`if ((u32)gRaceViewCount >= 2)`), `$fp = (h >> 1) + 1` and `$s7 = (h >> 1) - 1` are computed before or loop-invariant to the loop, and the second argument of `svcScreenSetViewport` uses `-(i == 0) & t` (`andi / sltiu / negu / and / sll / sra`).
- **Hypotheses:**
  1. Combining the `if/else` of `svcCameraSetPerspective` and alpha calculation from `.scratch/ul/nr/near_AEB28.c` with local variables `t = h / 2 + 1; b2 = h / 2 - 1; mask = i == 0; vh = b2; svcScreenSetViewport(0, -mask & t, w, vh);` from `.scratch/ul/s37/rv_lote.c`: GCC hoists `t` to `$fp` and `b2` to `$s7` in the exact loop-prologue order → **181/181 words**.
- **Changes:** `src/unit_4F640.c` (`RaceView_DrawScene` in C, unit `unit_4F640` 100% complete).
- **objdiff result:** exact MATCH (181/181), 78.67 % of project (434,864 / 552,760 B, 1,791 / 1,910 functions).
- **Bytes recovered:** 724 B.

## Coll_LoadLevel (unit_39C90, 636 B / 159 instr, frame 0x138) — NON_MATCHING 155/159 — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code` + `procedure_callees` (`sprintf`, `File_Load`, `Memory_Alloc`, `Coll_RelocateTree`, `Coll_InitRooms`, `Coll_BuildRoomBounds`, `Coll_InitCells`).
- **Confirmed in ASM:** The function formats `"%s.bvh"`, loads the file into `gCollLevel`, allocates the rooms/cells tables and calls the init routines. At `0x80099110`, the original ASM reloads `gCollLevel` twice in a row (`lw $v0, %lo(gCollLevel)($s2); lw $a1, %lo(gCollLevel)($s2)`).
- **Hypotheses:**
  1. Clean reconstruction from `.scratch/ul/nr/near_98FE8.c`: **155/159 words** (628/636 B); the only difference is the redundant double load of `gCollLevel` at `0x80099110` and 1 ordering instruction in the final loop arguments.
- **Changes:** Saved under `#ifdef NON_MATCHING` with `INCLUDE_ASM` in `#else` in `src/unit_39C90.c`.
- **objdiff result:** NON_MATCHING (does not count in objdiff).
- **Bytes recovered:** 0 B.

# Session 45 (2026-11-25) — investigation only, no exact match integrated

Nothing was promoted into `src/` this session: every candidate is still a near miss, so objdiff stays at
**78.67 %** (434,864 / 552,760 B, 1,791 / 1,910 functions). All drafts are kept in `.scratch/s45/`.

## Tooling fix: `tools/match/try.py` printed the wrong `+` lines
- **Confirmed in ASM:** the `+` side of every diff was taken from `objdump`'s *line index* instead of the
  instruction address, so from the first `nop` onward our instructions were reported shifted (e.g. a `nop`
  shown as `bc1f`). The masked word comparison and the `matching N/M` count were always correct; only the
  printed mnemonics were wrong, which had been sending earlier sessions after phantom differences.
- **Changes:** `tools/match/try.py` now maps `objdump` output by `address / 4`. A side-by-side variant of the
  same diff lives in `.scratch/s45/sbs.py`.

## Garage_SetupTexts (unit_53B30, 1388 B / 347 instr, frame 0x50) — NON_MATCHING 341/347
- **REA/Ghidra:** `procedure_pseudo_code` gave the whole shape: per-player `ready` / `dirty` branches, the
  `prev` / `cur` / `next` wrap-around over 41 cars, three `Car_IsUnlocked` probes and the shared third
  `Menu_SetText` reached by `goto LAB_800bed78` (GCC cross-jumping).
- **Confirmado en ASM:** (1) `gGarageDirtyP1/P2` are read with `lbu`, so they are `u8`, not `s8`.
  (2) `$s5 = 0x64` is hoisted into the prologue and each use is `andi $s1, $s5, 0xFF` — the greyed-out colour
  is a local `u8 dim = 100;`, not a literal. (3) `addu $s0, $v1, $zero` appears at the end of *both* arms,
  so `cur` is assigned inside each arm; that 2-instruction tail is what lets GCC cross-jump `cur = i;
  next = cur + 1;` into the shared block at `.L800BEC38`. (4) the inner test is written
  `if (i + 1 >= 0x29) next = 0; else next = cur + 1;` — the `>=` form puts the `next = 0` block in the
  fall-through and makes the branch `bnez` on the `slti` result, as in the ROM.
- **Hypotheses tried:** nested vs flat `if/else` (294 → 314), `u8 dim = 100` (320), `cur = i` in all three
  arms (329, exact size), inverted inner test (334), plus 120 permutations of the declaration block and
  `register` qualifiers (no change). decomp-permuter then found a copy (`new_var = i` in the P2 half) that
  fixes the `i` / `i & 0xFF` register swap: **341/347**.
- **Residual:** 6 words. `prev` must live in `$v0` (shared with the `i - 1` / `i + 1` / `slti` temporaries);
  GCC gives it `$a2`. `s32 prev`, `register u8 prev` and moving its declaration do not change it.
- **Bytes recovered:** 0 B. Draft: `.scratch/s45/garage_setuptexts_341.c`.

## GfxPools_Init (gfx_pools, 416 B / 104 instr, frame 0) — NON_MATCHING 82/104
- **REA/Ghidra:** `procedure_pseudo_code` listed all 40 stores; mapping them onto `GfxPool`/`VtxPool`/
  `MtxPool` (0x320 / 0x90 / 0x90 bytes) shows the function is exactly six inlined `*Pool_Init` calls plus
  `gGfxPoolIndex = 0` and the three head pointers.
- **Confirmed in ASM:** the store order (`end`, `chunks[0]`, `ptr`, `capacity`, …, with every
  `chunks[1] = NULL` / `chunkCount = 1` grouped at the end) is what the existing `inline` helpers already
  produce — those helpers are real ROM functions (`GfxPool_Init = 0x80071B50`, `VtxPool_Init = 0x80071D44`,
  `MtxPool_Init = 0x80071EBC`) and already match, so their bodies are fixed. `0x300`/`0x40`/`0x80` share one
  register (`$a0`) and the constant `1` lives in `$a2`.
- **Hypotheses tried:** `&gGfxPools[n]` vs `gGfxPools + n`, `D_80134FD0[n]` vs `&D_80134FD0[n][0]`,
  `gGfxPools[gGfxPoolIndex]` in the tail, and a `for (i = 0; i < 2; i++)` loop (11/104, wrong size) all stay
  at 53/104 with the exact size. decomp-permuter found that moving `gGfxPoolIndex = 0;` *between the two
  `GfxPool_Init` calls* jumps to **82/104**; all seven positions for that statement were then measured
  (0: 49, 1: 82, 2-5: 72-73, 6: 53).
- **Residual:** 22 words, all in the Mtx half plus the constant `1` landing in `$a1` instead of `$a2`.
- **Bytes recovered:** 0 B. Draft: `.scratch/s45/gfxpools_init_82.c`.
- **TODO(match-debt):** the `gGfxPoolIndex = 0;` position that scores best is not plausible source; keep it
  as a measurement, not as the answer.

## CupResults_SetupTexts (unit_53B30, 1516 B / 379 instr, frame 0xB8) — NON_MATCHING 306/380
- **REA/Ghidra:** `procedure_pseudo_code` gave both copies of the row loop (3 rows + 3 blanks when
  `gProfileP1->cup == 2`, else 6 rows) and the trailing `Menu_SetText(..., 0x12, D_80141500, 200, 200, ...)`.
- **Confirmed in ASM:** (1) `D_80123F8A` is `D_80123F60[i].f2A` (stride 0x2C) and `D_80123EDC` is
  `gRaceSetup.p[i].car` (`gRaceSetup = 0x80123EA8`, `p` at +0x24, `RacerSetup` 0x14 bytes, `car` at +0x10).
  (2) `D_80123EC1` is read inside the first loop (`lbu $v0, 0x0($t1)` after the store), so it goes through the
  `lap = &D_80123EC1` pointer idiom already used by `Race_ReturnCup`. (3) `sprintf(buf1, ...)` is called in
  *both* arms of `if (i == 0)` and GCC cross-jumps the `jal` — writing it as a single call after the `if`
  costs ~17 words. (4) the blank-row loop reuses the `y` of the last row (original bug, must be kept).
- **Hypotheses tried:** single `sprintf` after the `if` (289) → one `sprintf` per arm (**306**);
  `lap`/`recs` pointer idiom (−2), `s32 m, s` (−21), `s32 pos` (−20) all made it worse.
- **Residual:** 74 words: `pos` gets two moves instead of one, `y` is computed before the call instead of
  in the middle of the argument setup, and the blank-row loop keeps `y` in a different register.
- **Bytes recovered:** 0 B. Draft: `.scratch/s45/cupresults_setuptexts_306.c`.

## Race_ReadPlayerControls (unit_2C6A0, 844 B / 211 instr, frame 0x30) — NON_MATCHING 194/211
- **REA/Ghidra:** `procedure_pseudo_code` confirmed the 13 `sysInputGetControl` reads, the `0x47B`
  (`finished`) early-out and the speed-dependent steering scale.
- **Confirmed in ASM:** `add.s $fv0, $fv0, $ft1` means the scale is `t * (b - a) + a`, not `a + t * (b - a)`
  (fixed this session); `a` is `$f6` and `b` is `$f8`, with `1.0f` in `$f0`.
- **Hypotheses tried:** operand order of the final `add` (fixed, no net count change), `a`/`b` declaration
  order, hoisting them to the top of the function, inlining both `(f32)D_80138D4x` reads (179/213) and the
  Ghidra `if (0.0f <= t)` clamp shape (192) — none beat 194. ANSI vs K&R parameter form is equivalent.
- **Residual:** 17 words: `1.0f` must stay in `$f0` (we get `$f6`, which pushes `b` into `$f0`), and the
  second and third clamp arms must be branch-likely (`bc1tl` + `mov.s` in the delay slot) into the shared
  `sub.s` block. decomp-permuter only reached 595 from a 615 base.
- **Bytes recovered:** 0 B. Draft: `.scratch/s45/race_readplayercontrols_194.c`.

## Coll_LoadLevel (unit_39C90) — still NON_MATCHING 155/159, 9 new hypotheses ruled out
- **Confirmed in ASM:** at `0x80099110` the ROM really loads the same symbol twice
  (`lw $a0, %lo(gCollLevel)($a0)` then `lw $v1, %lo(gCollLevel)($v1)`); both relocations resolve to
  `0x8011B334`. Everything else in the function (155/159 words, 628/636 B) already matches, including the
  registers: base in `$a0`, running pointer in `$v1`.
- **Hypotheses tried (all 155/159 or worse):** `h = gCollLevel` local base; `(Ent90_ *)(gCollLevel + 1)`
  pointer arithmetic; `sizeof(Level_)` instead of `0xD8`; a running `p` assigned before the stores;
  `(u8 *)mem + 0xD8` with `mem` live across `svcFileLoad` (GCC keeps `mem` in `$s0` instead of
  rematerialising it from the global — 149/159); passing `gCollLevel` instead of `mem` to `svcFileLoad`;
  `u8 *mem`; and a `volatile` re-read (156/160 but 640 B — the volatile form needs `lui/addiu/lw`, the ROM
  has `lui/lw`).
- **Conclusion:** GCC 2.7.2 CSEs a repeated global load inside one basic block and does not invalidate it
  across stores through pointers, so no plain C form reproduces the duplicate. Two distinct pseudos are
  needed; the remaining idea is a second declaration of the same address, which would be match debt.
- **Bytes recovered:** 0 B. Draft: `.scratch/s45/coll_loadlevel_155.c`.

# Session 46 (2026-11-25)

## Model_SetWheel (unit_06050, 140 B / 35 instr, frame 0x40) — exact MATCH
- **REA/Ghidra:** not queried this session; session 40 already had the full signature and both callees
  (`Model_SetWheelContact`, `Model_SetPartRotation`), and the function has no globals.
- **Confirmed in ASM:** the C from session 40 was already correct; the only difference was register
  allocation (ROM: `slot`→`$s0`, `w`→`$s1`, `rz`→`$fs0`, `rx`→`$fs1`, `ry`→`$fs2`; ours swapped both sets).
- **Hypotheses:** compiling the same draft at `-O3` gave 35/35, so the difference is not in the code but in
  how GCC 2.7.2 treats a function it may inline (it keeps a copy of the RTL and renumbers the parameter
  pseudos, which changes the global-alloc order).
- **Changes:** the definition is declared `inline void Model_SetWheel(...)` (non-static, so the body is still
  emitted at -O2); added the `Model_SetWheelContact` prototype before it.
- **objdiff result:** 35/35, `make` OK (SHA-1 unchanged).
- **Bytes recovered:** 140 B.
- **Pattern:** a near-miss whose only diff is the parameter register order can be a non-static `inline`
  function: test the draft at `-O3` first (`sbs.py ... -O3`). Checked on the session-45 drafts
  (Garage_SetupTexts, GfxPools_Init, CupResults_SetupTexts, Race_ReadPlayerControls, Coll_LoadLevel) and on
  every `#ifdef NON_MATCHING` block: no change there.

## Cup_SetupRace (unit_53B30, 508 B / 127 instr, frame 0x38) — NON_MATCHING 126/127 (was 96/127)
- **REA/Ghidra:** pseudocode from session 37 (`D_80100E98` / `D_80100EA0` 5-byte locals, stride 0x2C).
- **Confirmed in ASM:** (1) in the `cup == 2` path `D_80123EC1` is reloaded after every `sw` and its address
  is CSE'd in `$a0`: the lap byte is `gRaceSetup.f19` (a struct field, so MEM_IN_STRUCT aliasing forces the
  reload). With the scalar `D_80123EC1` GCC keeps it in a register (85 → 112/127). (2) Each arm of
  `if (sysRandRange(5))` writes both rows 1 and 2 (`f2A` and `lap[]`); GCC cross-jumps the shared tail.
  (3) The lap-clear address in the shuffle loop is `(&lap[l] + base) + i*44`, not `(base + i*44) + lap*4`.
- **Hypotheses tried:** plain `D_80123F60[i].lap[l]` (112), `ofs` byte trick with a constant base (106:
  combine folds `l + i*11`), the same with a local `recs` base (120, but the base gets hoisted to `$s4`),
  and the row pointer `recs = (CupRec_ *)&D_80123F60->lap[D_80123EC1]; *(s32 *)((s32)recs + ofs) = 0;`
  (**126/127**). 25 further orderings/types and 20 min of decomp-permuter did not move the last word.
- **Residual:** 1 word of scheduling: `subu` of `i * 44` should come before the `lbu D_80123EC1`.
- **Bytes recovered:** 0 B. Draft: `.scratch/s46/_v_c3.c` (header `.scratch/s46/cup_h.c`).

## Input_Init (unit_0B140, 600 B / 150 instr, frame 0x40) — exact MATCH
- **REA/Ghidra:** not re-queried; the session-36 draft (`.scratch/ul/nr/near_6B2A0.c`) already had the logic
  (layout reset per pad, rumble probe, START-pad selection) and the 24-byte `D_800FEB20` initialiser.
- **Confirmed in ASM:** (1) the ROM keeps `&gInputLayoutCount` in `$s0` and derives the `gRumbleState`
  slot pointers (`$s0 + 0x54`) and `gContPattern` from it: the three symbols are one struct
  (`InputCtl_`: layout count, pattern at +0xC, four 0x54-byte slots at +0x10). With separate globals the
  code is the same but with `$s0`/`$s1` swapped (60 words); with a cast `*(T *)&gInputLayoutCount` GCC
  generates a different, shorter function. (2) The only other difference in the draft (147/151) was the
  delay slot of the first START test: the source loop is
  `i = 0; while (!(pads[i].button & 0x1000)) { if (++i >= 4) break; }`; `for` and `do/while` forms fill
  the slot from the branch target instead.
- **Changes:** `gInputLayoutCount` is now declared `extern InputCtl_ gInputLayoutCount;` in the unit
  (`Input_SetLayout` uses `.layouts`); local `ContPadII_` (Pad_ without the tail byte).
- **objdiff result:** 150/150, `make` OK.
- **Bytes recovered:** 600 B.

## Mesh_GetMaterialList (unit_19D40, 392 B / 98 instr, leaf) — still NON_MATCHING 91/98
- **Confirmed in ASM:** the session-36 draft is right except for one register swap in the object-list loop:
  the ROM gives the `out[count++]` pointer (loop giv) `$t0` (reusing the command pointer's register) and the
  id `$t1`; GCC gives them the other way round.
- **Hypotheses tried:** block-scoped id, reusing `id` for both loops (77), `out[count] = ...; count++`,
  operand order of the `&` test, `<` instead of `!=` (85), `s32`/`u16` types for `id`/`ref`/`count`, all 720
  declaration orders, `inline` / `-O3` (no change), decomp-permuter 400 s (best 40, only by reusing `max`,
  which changes the semantics).
- **Bytes recovered:** 0 B. Draft: `.scratch/s46/ml1.c`.

## SndSrc_Play (unit_01050, 420 B / 105 instr, frame 0x48) — NON_MATCHING 92/105 (was 90/105)
- **Confirmed in ASM:** (1) the `Snd_IsPlaying` result is a variable reused for the new handle
  (`h = Snd_IsPlaying(n->f10); if (h == 0) { h = Snd_Play(...); n->f10 = h; Snd_SetPitch(h, pitch); return 1; }
  return 0;`), which gives the ROM's `beqz` / `j` layout (+2). (2) The ROM computes
  `Snd3D_GetVolume(n) * gSfxVolume` into `$fs0` and never reads it (the `$fs0` save/restore is why the frame
  is 0x48); every sibling (`CarSnd_StartLoopA/B`) uses that volume as `v = ... * 128.0f * vol;
  if (v == 0) v = 1;` for `Snd_Play`'s second argument, which is a constant 1 here.
- **Hypotheses tried:** `if (vol) {}`, `v = vol * 0.0f` / `0 * vol` (keeps the mul but adds a
  conversion), unused `f32` parameter of a `static inline` helper, `inline` / `-O3`: none keeps exactly a dead
  `mul.s`.
- **Residual:** the dead `lwc1 gSfxVolume; mul.s` pair, `$fs1` for `pitch`, and the `move $a0, $v0` before
  the `beqz` (13 words).
- **Bytes recovered:** 0 B. Draft: `.scratch/s46/sp3.c`.

## Gfx_SetPerspective (unit_103B0, 708 B / 177 instr, frame 0x40) — NON_MATCHING, rewritten with GBI macros
- **Confirmed in ASM:** (1) `$s0 = 1` is hoisted to the prologue and used both for `clipFar != 1` and for the
  four `gSPClipRatio(FRUSTRATIO_1)` words: a local `one = 1`. (2) The display list is exactly
  `GFX_RESERVE(6); gSPMatrix(proj | load | nopush); gSPPerspNormalize(norm); gSPClipRatio(FRUSTRATIO_1);`.
  (3) `far = D_800F2114; far *= 0.25f;` (load straight into `$fs0`) fixes the prologue.
- **Residual (111 normalized words):** the ROM reloads `D_800F2168` for `guPerspective`'s first argument and
  loads `aspect` with an integer `lw $a3` instead of reusing the FPR copy of `D_800F2124` from the fovy
  division, i.e. CSE lost both values before the call; we have not found which source form causes that.
  The tail (DL stores) differs only by scheduling.
- **Bytes recovered:** 0 B. Draft: `.scratch/s46/gsp3.c` (applies inside unit_103B0 with `tryin.py`).

## Lap_GetTimes (unit_482C0, 624 B / 156 instr, frame 0x30) — exact MATCH
- **REA/Ghidra:** not re-queried; the session-37 draft (`.scratch/ul/nr/near_A7C8C.c`, 120/157) had the logic
  (finish estimate from `Ai_GetRaceDistance`, per-lap random times, best lap).
- **Confirmed in ASM / Changes (in order of effect):**
  1. `car->lapStart[lap] = X` evaluated the array address before the right-hand side; the ROM converts
     first: `t = (s32)((f32)t / car->k534);` as its own statement (122 → 18 normalized words).
  2. The random lap time adds the conversion first: `(s32)(gLapLength / k534) + svcRandRange(...)` (−1).
  3. `t = d * 1000` is computed before the remaining-distance threshold, written
     `n = (gLapCount - 1 - lap) * gLapLength;` (that form puts `lap + 1` in `$v0` like the ROM) (−9).
  4. decomp-permuter found the last 8 words: `gRaceClock` is read into a local before the store
     (`now = gRaceClock; car->lapStart[lap] = now + t;`), so it is loaded ahead of the `lap` index.
- **objdiff result:** 156/156, `make` OK.
- **Bytes recovered:** 624 B.

## Model_SwapPalette (unit_06050, 324 B / 81 instr, frame 8) — NON_MATCHING, 9 → 5 words
- **Confirmed in ASM:** the loop counter is unsigned (`sltiu`), and the palette index is first loaded into the
  same register as the counter (`$t3`): the source reuses the counter, `k = gModels[i]->palIdx;
  dst = gModels[i]->pals[k].colors;`.
- **Hypotheses tried:** 8 orderings/types of the RGBA5551 pack expression, `static inline` pack helpers,
  4 forms of the palette address, decomp-permuter 360 s (best only with a bogus double store).
- **Residual:** the three `sll` of the pack come out lo-first (ROM: hi, mid, lo) and the palette pointer /
  offset use `$v1`/`$v0` instead of `$v0`/`$v1`. The improved draft replaces the `#ifdef NON_MATCHING` body.
- **Bytes recovered:** 0 B.

## Gfx_ClearFrame (unit_13490, 668 B / 167 instr, frame 0x30) — NON_MATCHING, rewritten with GBI macros (52 words)
- **Confirmed in ASM:** the function is the standard z-buffer + frame-buffer clear:
  `GFX_RESERVE(12); gDPPipeSync; gDPSetDepthImage(OS_K0_TO_PHYSICAL(D_801380A8)); gDPPipeSync;
  gDPSetCycleType(G_CYC_FILL); gDPSetColorImage(RGBA, 16b, w, zbuffer); gDPSetFillColor(GPACK_ZDZ x2);
  gDPFillRectangle(0, 0, w - 1, h - 1); gDPPipeSync; gDPSetColorImage(..., osVirtualToPhysical(D_8014C648));
  gDPSetFillColor(GPACK_RGBA5551(r, g, b, 1) x2); if (gBgImage == 0) gDPFillRectangle(...); gDPPipeSync;`
  With the macros the whole middle (0x88–0x1E8) is identical (the old hand-written draft was 84/167).
- **Residual:** parameter registers (ROM: r→`$s5`, g→`$s6`, b→`$s4`; ours r→`$s4`, g→`$s5`, b→`$s6`) and
  the scheduling of the second fill colour. `inline`, K&R definition and signed/unsigned parameter types do
  not change the allocation; decomp-permuter (1630 → 720) only by inserting an empty `do {} while (0)`.
- **Bytes recovered:** 0 B. Draft: `.scratch/s46/cf1.c` (applies in unit_13490 with `tryin.py`).

## Gfx_SetViewport (unit_103B0, 820 B) — investigation only
- **Confirmed in ASM:** `gDPPipeSync; gDPSetScissor(G_SC_NON_INTERLACE, x, y, x + w - 1, y + h - 1);
  gSPViewport(*vp)` with a manual 3-command reserve on a `gDisplayListHead` copy taken before the Vp stores.
  The ROM reloads `D_800F2170` after every `sh` into the viewport, i.e. those stores are treated as aliasing
  the pointer; `Vp *`, `s16 *`, `volatile` and a one-field struct view all fail to reproduce that order.
- Draft: `.scratch/s46/sv1.c`; the unit was left unchanged.

**Session 46 result:** 3 exact matches (Model_SetWheel 140 B, Input_Init 600 B, Lap_GetTimes 624 B);
objdiff 78.92 % (1,794 / 1,910 functions). No commit (below the 30-function threshold).

# Session 47 (2026-11-25)

## Bg_DrawImage (unit_13490, 1204 B / 301 instr, frame 0x40) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`0x80078320`) and `procedure_callees` (`GfxPool_Grow`); showed 64×32 tiling, `n*10 + 14` command reserve, CI8 palette via `gBgPalette`, `timg + 0x200` and `x += 64` / `y += 32` loop.
- **Confirmed in ASM:** GBI commands match sibling `Image_DrawCI8Scaled`: `gDPPipeSync`, `G_CYC_COPY`, `G_RM_NOOP/G_RM_NOOP2`, `G_TT_RGBA16`, `G_TP_NONE`, `G_TF_POINT`, `gDPLoadTLUT_pal256(gBgPalette)` (which already includes its trailing `gDPPipeSync`), `timg += 0x200`, `gDPLoadTextureTile` CI8 + `gSPTextureRectangle` (`4<<10, 1<<10`), and restoring `G_TT_NONE` + `G_TF_BILERP`.
- **Hypotheses:**
  1. With `GFX_RESERVE(n + 14)` + extra `gDPPipeSync` + `timg += 0x200` before the macros: 283/306 (1224/1204 B).
  2. Removing duplicate `gDPPipeSync` and moving `timg += 0x200` after `gDPLoadTLUT_pal256`: **300/301** (1204/1204 B), only diff `addu $a0, $a0, $a2` vs `addu $4, $6, $4` at `00E0`.
  3. Writing the reserve sum as `(u32)((u32)(n * 8) + (u32)gDisplayListHead + 14 * 8)`: **301/301** exact.
- **Changes:** `Bg_DrawImage` integrated into `src/unit_13490.c` replacing `INCLUDE_ASM`.
- **objdiff result:** exact MATCH (counts), `make` OK (SHA-1 intact), `verify_funcs.py` OK.
- **Bytes recovered:** 1204 B.

## Model_UpdateWheelEffects (unit_06050, 1140 B / 285 instr, frame 0xE0) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`0x80065940`) and `procedure_callees` (`SkidMark_AddQuad`, `Particle_SpawnColored`, `Particle_SpawnJitteredVel`, `rand`); revealed the 6×`nParts` nested loop, the two random thresholds (`0x6E` and `0x3C`), the `11 || 12` surface special case and the `SkidMark_AddQuad` call followed by copying `lastPos`/`lastN` and `partA = 1`.
- **Confirmed in ASM:** `$s0 = &D_80138AAC` acts as a negative base for `gModels` (`-0x938`), `partB` (`-0x8F8`) and `partC` (`-0x8D4`), which requires declaring `gModels` as a unified `ModelAll_` struct (no cast). Color `D_800F0220[surf]` is passed as 3 `s32` scalars (`$s1/$s5/$s6`), and `b`/`surf` are `s32`.
- **Hypotheses:**
  1. Unified `ModelAll_` struct + `Vec3f col`: 223/285 (1140/1140 B).
  2. Color as 3 scalars `s32 c0, c1, c2` and `s32 b, surf`: 273/289 (reloaded `gModels.models[i]` and hoisted `20.0f` into `$f20`).
  3. Local pointer `Model_ *m = gModels.models[i]` for the `pos += m->mtx[0][2] * 20.0f` block: **285/285**.
  4. When integrating into `src/unit_06050.c`, the cast `((ModelAll_ *)&gModels)` broke codegen (PATTERNS.md); changing `extern Model_ *gModels[6]` to `extern ModelAll_ gModels` and declaring `u32 j; u32 i;` (to fix spills `0x5C/0x64($sp)`): **285/285** and ROM OK.
- **Changes:** `src/unit_06050.c` (`ModelAll_ gModels`, `Model_UpdateWheelEffects`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 1140 B.

## Ai_RestoreSlot (unit_22440, 2100 B / 525 instr, leaf) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`0x800937e8`), no callees (leaf); showed the `0x88`-byte struct copy (`blk`), initialization of `v94[0..3]`, `m[3][3]` matrix, two 10-element loops (`h1`/`h2`) and zeroing of counters/vectors.
- **Confirmed in ASM:** all accesses reload `car->id` and multiply by `0x2A8` on `gAi` (no local pointer or cast on `gAi`).
- **Hypotheses:**
  1. Direct draft using `SlotD_` on `gAi[car->id]`: **525/525** on the first try.
  2. When integrating into `src/unit_22440.c`, neither local pointer `ai` (`0x760`) nor cast `((SlotD_ *)gAi)` (`0x7E8`) matched; unifying `SlotD_` fields into `Slot85_` (union at `+0x08` for `f24` and `blk`): **525/525** exact (`0x834`).
- **Changes:** `src/unit_22440.c` (unified `Slot85_` + `Ai_RestoreSlot`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 2100 B.

## MenuCar_Draw (unit_53B30, 1608 B / 402 instr, frame 0x80) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (4), `procedure_callees` (`Menu_DeltaTenths`, `Menu_DeltaSeconds`, `Menu_InitViewMtx`, `cosf`, `sinf`); showed angle/scale/position smoothing and the two matrix rotations (`-80°` and `D_800F60B0[id]`) matching sibling `Menu_DrawModel`.
- **Confirmed in ASM:** `sw $a1..$a3` to `0x84..0x8C($sp)` confirms second parameter `Vec3f off` by value; `0x10($sp)` is `Vec3f d` declared before `f32 m[3][4]` (`0x20($sp)`).
- **Hypotheses:**
  1. First draft with `id != 0` in `Menu_DeltaTenths`/`Menu_DeltaSeconds`: 357/402 (extra `sltu` and `$s2`).
  2. `if (id == 0) ... else ...` for both calls: 384/402 (exact size 1608/1608).
  3. Local `f32 diff = D_800F60B8[id] - D_800F60B0[id]` (and similarly for `60A8/60A0`) to evaluate target before source: **402/402**.
  4. When integrating into `src/unit_53B30.c`: declared `sysModelRotateAllParts`/`sysModelDrawWithLookAt`, updated the 6 callers to `*(Vec3f *)&D_801240E8/F4`, and placed `Vec3f d` before `m[3][4]`: **402/402** and ROM OK.
- **Changes:** `src/unit_53B30.c` (`MenuCar_Draw` and prototype/callers).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK; **official objdiff: 80.01 % (442,280 / 552,756 B, 1,798 / 1,910 functions, 174 / 221 complete units)**.
- **Bytes recovered:** 1608 B.

## Near-match drafts from session 47 (not integrated, 0 official B)
- **Hud_DrawTurbos (`unit_49CF0`, 1528 B):** `.scratch/s47/hd_f2.c` (**374/382**, 1524/1528 B, exact registers, only missing `addu $s4, $v0, $zero` at `0130`) and `.scratch/s47/hd_m2.c` (342/382, **1528/1528 B**, exact instructions with `$s4..$s7` rotation).
- **Coll_SyncObjects (`unit_39C90`, 1216 B):** `.scratch/s47/cs_for.c` (**277/304**, 1212/1216 B); solved bitwise `&` on rest thresholds, `!(x < 0.0f) && !(x > 0.0f)` and `static inline TransformShape_`; residual: `i = 0` is hoisted to delay slot of `004C` instead of `0140`.
- **Audio_Init (`unit_01050`, 1164 B):** `.scratch/s47/audio_init.c` (**273/291**, 1164/1164 B); `AudioGlobals_` struct matches both countdown loops (`+0x28` and `+0x10C`) and 5 separate ROM symbols fix exact size; residual: `sched` hoists `lui $a0, PTR_ROM_START` to `00C8` instead of `0338`.

**Session 47 result:** 4 exact matches (`Bg_DrawImage` 1204 B, `Model_UpdateWheelEffects` 1140 B, `Ai_RestoreSlot` 2100 B, `MenuCar_Draw` 1608 B = **+6,052 B**); **objdiff 80.01 % (442,280 / 552,756 B, 1,798 / 1,910 functions, 174 / 221 complete units)**. No commit (below the 30-function threshold).

# Session 48 (2026-11-25)

## RaceAudio_Update (unit_2C6A0, 1400 B / 350 instr, frame 0xB8) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`0x8008c548`), `procedure_callees` (`AnimTrack_GetPos`, `RaceCam_GetListener`, `Car_GetAudioInfo`); showed the voice timer (`D_80118534`), car loop with RPM clamp/rate-limit, A/B loops and animated-source loop (`D_800F3704`).
- **Confirmed in ASM:** Ghidra omitted the argument of the indirect call `audVoicePlayRandom(D_8011852C)` (`$a0` already loaded before `bne $a0, 3`); the audio pointer block at `0x8014C0D0..0x8014C0F4` is addressed from an `AudLoop_` struct (`$s4`, `$s6`, `$s7`); `D_801184C0` is `u8` (`lbu`).
- **Hypotheses:**
  1. Initial draft with `AudLoop_` and `MIN/MAX`: 296/357 (1428/1400 B).
  2. `slipB < slipA ? 0 : 1`, `if (hold <= dt)` first, pointer `E10_ *p` with `p++, i++`, and `u32 *tp = &D_80118534`: 339/350 (1400/1400 B).
  3. Added `audVoicePlayRandom(D_8011852C)` argument and changed `D_801184C0` from `s8` to `u8` in `src/unit_2C6A0.c`: **350/350** exact.
- **Changes:** `src/unit_2C6A0.c` (unified `E10b_`, `D_801184C0` as `u8`, integrated `RaceAudio_Update`).
- **objdiff result:** exact MATCH (counts), `make` OK (SHA-1 intact), `verify_funcs.py` OK.
- **Bytes recovered:** 1400 B.

## CollBox_EdgeSeparatingAxis (unit_39C90, 1220 B / 305 instr, leaf, frame 0x98) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`0x800a25ec`), no callees (leaf); showed the transpose of `boxA`'s 3×3 matrix, transforming `dir` and `b->pos - a->pos`, and the 7 SAT tests with exits `1, 2, 3, 5, 7, 10, 13, 0` and writes to `D_8011B764[]`.
- **Confirmed in ASM:** `Mat3T_MulVec_` inline with `Vec3f *` reproduces the return copy through `0x58($sp)` to `0x00($sp)` and `0x48($sp)`; `if (v < 0.0f) v = -v;` avoids `mov.s`; `f32 eps = 0.001f;` fixes the load at `0x170`.
- **Hypotheses:**
  1. `ABSF` macro + pass by value: 58/364 (1456/1220 B, double-evaluated).
  2. `Mat3T_MulVec_` by pointer + locals `tx/ty/tz/hx/hy/hz/len/dx/dy/dz` + `if (v < 0.0f) v = -v;`: 233/310.
  3. Order `tx..len..dx`, parenthesization `tx*dx + (ty*dy + tz*dz)` / `hx*ax + (hy*ay + hz*az)` and `f32 eps = 0.001f;`: **305/305** exact.
- **Changes:** `src/unit_39C90.c` (`CollBox_EdgeSeparatingAxis`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 1220 B.

## Cars_Init (unit_31E10, 2320 B / 580 instr, frame 0xD8) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`0x8008baa0`), `procedure_callees` (`Coll_GetStartPos`, `Car_ComputeMass`, `RigidBody_Init`, `Quat_ToMtx3`, `Bld_GetStartPos`, `Ai_InitRacer`, `Coll_AddCar`, `Race_LoadProgressStep`, `memset`).
- **Confirmed in ASM:** `RigidBody_Init` takes 3 scalars `extent.x/y/z` + `Vec3f zero`; `svcModelLoadDefault`/`svcCarInfoLoadEx` in `SvcModel_` struct; `svcModelSetTransform` addresses `&gCars[i].m2C + 0x94` (`$s7`); `switch (cfg->p[i].kind)` for flags 1/2; `gCars[i].k53C *= ...; gCars[i].k53C = MIN(..., 4.0f);` duplicated in both human/AI `if/else` branches.
- **Hypotheses:**
  1. Initial draft with `Vec3f` in `RigidBody_Init`: 464/580.
  2. 3 floats in `RigidBody_Init`, `switch (kind)`, `offset = gCars[i].center` struct copy and `k53C` in both branches: 557/581.
  3. `(Mtx3f *)((u8 *)&gCars[i].m2C + 0x94)` in `svcModelSetTransform`: 575/580 (2320/2320 B).
  4. `f32 ox = offset.x;` before `offset.z += h;` with expanded matrix-vector multiply: **580/580** exact.
- **Changes:** `src/unit_31E10.c` (`#include "race.h"`, `Cars_Init`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 2320 B.

## Model_SetPartRotation (unit_06050, 1276 B / 319 instr, frame 0xB0) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (5), `procedure_callees` (`cosf`, `sinf`); showed the 3×4 stack matrix (`piv`, `(0,0,ry)`, `RotateZ(-rx)`, `RotateX(-rz)`, `-piv`), child-list traversal (`+0x50`/`+0x4C`), copy to `mtx[part + 1]` and scaling by `D_80138AB4`.
- **Confirmed in ASM:** `Mtx34_Identity` with chained `= 0.0f` assignment (like `Model_SetTransform` in the same unit) emits `swc1 $fv0`; `D_80138AB4` reloaded 9 times because it belongs to `D_80138190.partScale` (`MEM_IN_STRUCT_P`); row-by-row rotations with 2 temporaries `a, b` (like `unit_53B30.c`).
- **Hypotheses:**
  1. `static inline` helpers with 6 temporaries + standalone `D_80138AB4`: 121/319 (1176/1276 B).
  2. `D_80138190.partScale` + chained `= 0.0f` + `m[r][3] += ...`: 215/319 (1248/1276 B).
  3. `Mtx34_RotateZ_`/`Mtx34_RotateX_` row-by-row with 2 temporaries `a, b`: **319/319** exact.
- **Changes:** `src/unit_06050.c` (`MdlInst_.next`/`child`, `Model_.partPos[6]`, `Model_SetPartRotation`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 1276 B.

## Clouds_Init (unit_0B140, 1268 B / 317 instr, frame 0xA0) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`0x800655cc`), `procedure_callees` (`Rand_Range`, `sprintf`, `File_GetSize`, `Memory_Alloc`, `File_Load`); showed the 5 `.rodata` doubles (`21000.0`, `14000.0`, `4294967296.0`), up to 6×6 grid, padding to 36 and loading 3 textures.
- **Confirmed in ASM:** `vel` is a `Vec2f_` struct copied with `lw/sw`; `s32 rv = Rand_Range(100); vel.x = (f64)(rv % 7 - 3);` emits `addu $a1, $v0, $zero` before `mult`; `if (max->z + 1200.0f > 10000.0f)` keeps `z` at `0x34($sp)`; `gCloudCount = nx * ny` before `D_80101EA0[1] = min->y`.
- **Hypotheses:**
  1. Separate `vx`/`vy` and reused `i`: 199/320 (1280/1268 B).
  2. `Vec2f_ vel` + separate `s32 k`: 285/317 (1268/1268 B).
  3. `c++, j++`, `c++, k++`, `if (max->z + 1200.0f > 10000.0f)`, `gCloudCount` before `D_80101EA0[1]`: 301/317.
  4. Local `s32 rv = Rand_Range(100);`: **317/317** exact.
- **Changes:** `src/unit_0B140.c` (`#include "math.h"`, `Clouds_Init`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK; **official objdiff: 81.37 % (449,764 / 552,756 B, 1,803 / 1,910 functions, 174 / 221 complete units)**.
- **Bytes recovered:** 1268 B.

## Near-match drafts from session 48 (not integrated, 0 official B)
- **Hud_ShowTrick (`unit_49CF0`, 1984 B):** `.scratch/s48/ht5_cond_not1.c` (**491/497**, 1988/1984 B) and `.scratch/s48/ht4_if2.c` (**485/496**); solved `t0`/`t1`, `if (gHudPlayerCount != 2)` order, `static inline MeasureText_` with `Font_GetKerning(0, *s++, *s)`; residual: 5 words in the `turbos == 1` `sprintf` (GCC propagates `turbos` to `1` in `if/else` and hoists `D_800F39F4` in ternary).
- **SortQueue_Sort (`unit_20830`, 816 B):** `.scratch/s48/sq_v3.c` (66/204, 808/816 B, 1-register shift in `l`/`sp`/`r`).
- **Hud_DrawTurbos (`unit_49CF0`, 1528 B):** `.scratch/s48/hd_v5.c` (342/382, 1528/1528 B exact; `count = (D_800F3B18[idx].b = turbos - base);` matches `0x12C..0x13C` but rotates `$s4..$s7`).

**Session 48 result:** 5 exact matches (`RaceAudio_Update` 1400 B, `CollBox_EdgeSeparatingAxis` 1220 B, `Cars_Init` 2320 B, `Model_SetPartRotation` 1276 B, `Clouds_Init` 1268 B = **+7,484 B**); **objdiff 81.37 % (449,764 / 552,756 B, 1,803 / 1,910 functions, 174 / 221 complete units)**. No commit (below the 30-function threshold).

# Session 49 (2026-11-25)

## Input_Update (unit_0B140, 736 B / 184 instr, frame 0x28) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (indirect via `sysInputUpdate`), `procedure_callees` (`osGetCount`, `nuContDataGet`); showed the 14-control loop structure (8 analog with `±7.0` deadzone, `±255.0 / 63.0` scale, and 6 digital with `±40` threshold), `[0, 255]` clamping and saving `time`.
- **Confirmed in ASM:** `D_800FEBB8..D_800FEBE0` in ROM are `4294967296.0, 7.0, 255.0, 63.0, -7.0, -255.0`; the `0..7` vs `8..13` dispatch (`slti 8; beqz; bltz`) is a `switch (i)` (cases `0..7` + `default`), and `switch (bind)` orders cases `0x80000, 0x40000, 0x20000, 0x10000, 0, default`.
- **Hypotheses:**
  1. `if (i < 8 && i >= 0)` with `f64 dt`: 131/190 (`sltiu 8` instead of `slti 8 + bltz`).
  2. `switch (i)` + `switch (bind)` with cases in reverse order and `u32 bind; s32 val;`: 178/184 (736/736 B).
  3. `f32 dt2 = (f64)(u32)(t - gRumbleState[pad].time); if (dt2 < 0.0f) dt2 = 0.0f;` + `bind & cont.button`: 182/184.
  4. `if (bind & cont.button) { val = 1; } else { val = 0; }` in the digital `default:`: **184/184** exact.
- **Changes:** `src/unit_0B140.c` (`Input_Update`; completes `unit_0B140` at 100 %).
- **objdiff result:** exact MATCH (counts), `make` OK (SHA-1 intact), `verify_funcs.py` OK.
- **Bytes recovered:** 736 B.

## Ai_InitRacer (unit_22440, 2700 B / 675 instr, frame 0x20) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`Cars_Init`), `procedure_callees` (`Bld_InitRacer`, `RaceClock_Get`); showed the initial `D_80138D3E..3F` lerp, position/matrix copies, vector zeroing, `Bld_InitRacer`, the two 10-entry loops (`h1`/`h2`), the LCG `D_80115854 * 0x19660D + 0x3C6EF35F % 201 - 100` and the `u32 -> f64 -> f32` conversion of `D_80115824 * D_80115820`.
- **Confirmed in ASM:** just like sibling `Ai_RestoreSlot`, all accesses on `gAi[car->id]` use unified `Slot85_` with no local pointer; `divu` by `0xC9` (without magic multiplication) comes from a `static inline u32 Ai_Rand_(u32 n)` function (GCC 2.7.2 expands `% n` before inlining the constant).
- **Hypotheses:**
  1. Initial draft with direct `% 201` and `Lerp85`: 640/681 (GCC emitted magic multiplication instead of `divu`).
  2. `static inline u32 Ai_Rand_(u32 n)` + direct lerp: 662/675 (2700/2700 B).
  3. Moving `gAi[car->id].f1FC = (s32)Ai_Rand_(201) - 100;` after `n1DC/z1F8/z200/z204 = 0;`: **675/675** exact.
- **Changes:** `src/unit_22440.c` (unified `ok`, `f1FC`, `f258..u264`, `s2A0..b2A5` in `Slot85_`, `Ai_Rand_`, `Ai_InitRacer`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 2700 B.

## Car_AirControl (unit_31E10, 3120 B / 780 instr, frame 0x140) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`Car_UpdatePhysics`), `procedure_callees` (`RigidBody_ConstrainSpin`); showed the `±0.2f` deadzone, `0.98f` damping on `vE4`, dominant-axis selection (`yaw`/`roll`/`pitch`), opposite force pairs at `center ± axis * scale` and `RigidBody_ConstrainSpin(..., 1/2/0)`.
- **Confirmed in ASM:** uses inline helpers `Vec3_Scale`/`Add`/`Sub`/`Neg` and `push_AC_` (analogous to `push_954` in `Car_SelfRight`), copies `Mtx34f m` at `0x40($sp)`, `sPitch = car->scale; sYaw = sPitch; sRoll = sPitch;` with `sPitch *= pitch;` first, `Vec3_Neg_(&f)` after `Vec3_Sub_`, and two locals `tq1`/`tq2` in the `yaw` branch (`0xF0`/`0x100($sp)`) versus reused `tq1` in `roll`/`pitch` (fixes `-0x140` frame).
- **Hypotheses:**
  1. First draft with shared `f`/`pt`: 442/780 (3072/3120 B).
  2. `Vec3_Scale_(&car->vE4, &car->vE4, 0.98f)`, `f1/f2/f3`, `pt1/pt2/pt3` and `sPitch *= pitch` first before `center`: 688/780 (3120/3120 B).
  3. Inertias before `center` + `Vec3_Neg_` after `Vec3_Sub_` + explicit `tq1`/`tq2` in `push_AC_`: **780/780** exact and ROM OK.
- **Changes:** `src/unit_31E10.c` (`Car_AirControl` and `void Car_AirControl(Car *);` prototype).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 3120 B.

## CollBox_FindSeparatingAxis (unit_39C90, 3176 B / 794 instr, leaf, frame 0xC0) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`Coll_BroadPhase`, `Coll_ResolveBoxPair`), no callees (leaf); showed transposed matrix `mt`, product `R = mt * b->m`, vector `t = mt * (b->pos - a->pos)`, `abs(R) + 0.001f` and the 15 SAT tests storing `D_8011B764[0..14]`.
- **Confirmed in ASM:** direct sibling of `CollBox_EdgeSeparatingAxis`: `Mat3T_MulVec_FSA_` returning `Vec3f` by value, `f32 eps = 0.001f;`, `if (v < 0.0f) v = -v;` and right-associative sums (`a + (b + (c + d))`).
- **Hypotheses:**
  1. Initial draft with left-associative sums: 587/794 (3132/3176 B; `0x000..0x264` exact).
  2. Right-associative parenthesization on the 15 SAT axes and 3 dot products: **794/794** exact.
- **Changes:** `src/unit_39C90.c` (`Mat3T_MulVec_FSA_`, `CollBox_FindSeparatingAxis`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 3176 B.

## SkidMark_AddQuad (unit_1CC80, 1188 B / 297 instr, frame 0xB0) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`Model_UpdateWheelEffects`), `procedure_callees` (`sqrtf`); showed copying template quad `D_800F23C0`, `z += 3.5` offset (`D_800FF9F8`), max-radius calculation and insertion via `ParticlePool_Push(&gParticlesAlt, &p)`.
- **Confirmed in ASM:** 5 `Vec3f`s passed by value (`p0..p3, center`) + `s32 alpha, s32 surf`; `surf = D_800F2634[surf];` reuses `$a0` (forcing `lui $at` in `gas`); init order `flags, life, vx=vy=vz=0.0f, f58, alpha, alphaVel, r=g=b=0xFF, kind`; `static inline f32 maxf_sm_(a, b)` for the 4 maxes.
- **Hypotheses:**
  1. Initial draft with separate `p.vx/vy/vz` and `if`: 151/297 (1172/1188 B).
  2. Chained `= 0.0f` and `= 0xFF` + `static inline maxf_sm_` + `p0..p3 -= center` before `+= 3.5`: 267/297 (1188/1188 B).
  3. `surf = D_800F2634[surf];` at the start + `p.alphaVel = -0x40;` after `p.alpha`: **297/297** exact in `src/unit_1CC80.c`.
- **Changes:** `src/unit_1CC80.c` (`maxf_sm_`, `SkidMark_AddQuad`; completes `unit_1CC80` at 100 %).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK, `check_no_asm.py` OK; **official objdiff: 84.37 % (466,380 / 552,756 B, 1,814 / 1,910 functions, 176 / 221 complete units)**.
- **Bytes recovered:** 1188 B.

## Near-match drafts from session 49 (not integrated, 0 official B)
- **Mesh_GetMaterialList (`unit_19D40`, 392 B):** `.scratch/s49/mg8.c` (**91/98**, loop 1 and tail exact; residual: `$t0/$t1` swapped in loop 2).
- **SndSrc_Play (`unit_01050`, 420 B):** `.scratch/s49/sp5.c` (**96/105**, 416/420 B; `if (vol < 0.0f) vol = 0.0f;` keeps `mul.s $fs0`; residual at `-0x378` offset and `busy == 0`).

**Session 49 result:** 5 exact matches (`Input_Update` 736 B, `Ai_InitRacer` 2700 B, `Car_AirControl` 3120 B, `CollBox_FindSeparatingAxis` 3176 B, `SkidMark_AddQuad` 1188 B = **+10,920 B**; 2 units completed: `unit_0B140`, `unit_1CC80`); **objdiff 84.37 % (466,380 / 552,756 B, 1,814 / 1,910 functions, 176 / 221 complete units)**. No commit (20 functions gained since HEAD `51af82d`, below the ~30-function threshold).

---

## Session 51 (2026-11-25)

## Hud_ShowTrick (unit_49CF0, 1984 B / 496 instr, frame 0x50) — exact MATCH — 2026-11-25
- **REA/Ghidra:** Reused earlier analysis from session 48 (`.scratch/s48/ht5_cond_not1.c`, 491/497; structure, `MeasureText_`, bubble sort and `D_800F3934`/`D_800F3B18` already confirmed in REA/Ghidra).
- **Confirmed in ASM:** At `0x041C..0x0458`, the `turbos == 1` (`D_80141570`) and `else` (`D_80141574`) branches each load `$a0` and `$a3`, and share the cross-jumped tail `D_80100AD0` + `andi $a2, $s5, 0xFF` + `jal sprintf`; passing `(s16)turbos` to `sprintf` (just like `(s16)pts`) prevents GCC from propagating constant `1` into `$a2`. Also, `D_80100AC4` (`{0, 1, 2}`) is copied as `Order3_49CF0_` and `HudF0_` uses `ElPair_ el[3]` without a cast to preserve `D_800F39A4`/`D_800F39F4` symbols; `svcFontGetCharWidth` must be declared outside `#ifdef NON_MATCHING`.
- **Hypotheses:**
  1. Ternary inside `sprintf`: 485/496 (1968/1984 B).
  2. `if (turbos == 1)` with `turbos` as `u8`: 486/498 (GCC still propagates `li $a2, 1`).
  3. `if (turbos == 1)` passing `(s16)turbos` to `sprintf` in both branches + `Order3_49CF0_` (`D_80100AC4`) + `ElPair_ el[3]` in `HudF0_`: **496/496** exact and ROM OK.
- **Changes:** `src/unit_49CF0.c` (`E0Cb_.e`, `ElPair_`, `HudF0_.wC`/`el[3]`, `MeasureText_49CF0_`, `Hud_ShowTrick`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 1984 B.

## Garage_SetupTexts (unit_53B30, 1388 B / 347 instr) — exact MATCH — 2026-11-25
- **REA/Ghidra:** Reused earlier analysis from session 45 (`.scratch/s45/garage_setuptexts_341.c`, 341/347, exact size 1388/1388 B; 6-word residual: `prev` in `$a2` instead of `$v0` in P1 and P2).
- **Confirmed in ASM:** At `0x5F808..0x5F83C` (`Garage_SetupTexts.s`), `addiu $v0, $v1, -1` sits in the `bnez $v0, .L800BEC38` delay slot (after `slti $v0, $v0, 0x29`), which requires `prev` not to be live across `slti`.
- **Hypotheses:**
  1. Turning `else { prev = i - 1; if (i + 1 >= 0x29) ... else ... }` into `else if (i + 1 >= 0x29) { prev = i - 1; ... } else { prev = i - 1; ... }` in P1 and P2: `prev` is no longer live across `slti` and lands in `$v0`, achieving **347/347** exact.
- **Changes:** `src/unit_53B30.c` (`Garage_SetupTexts`, using `*(u8 *)&gGarageDirtyP1/P2` for `lbu` without altering other functions).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 1388 B.

## Coll_BoxVsWorldEdges (unit_39C90, 3784 B / 946 instr, frame 0x148) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`Coll_RacersVsWorldEdges`), `procedure_callees` (`CollBox_EdgeSeparatingAxis`); showed the loop over `obj->tris`, edge loads `EdgeBwe_` (`stride 0x14`), call to `CollBox_EdgeSeparatingAxis`, transform to box local space with `mt`, segment `[p0, p1]` clipping against the 6 planes `±hx/±hy/±hz`, `dx/dy/dz` depth calculation, pushing `body->offset`, and recording up to 2 contacts in `gCollContacts`.
- **Confirmed in ASM:** `CollBox_EdgeSeparatingAxis` returns `u8`; `Vec3_Sub(&tmp, &seg.pos, &box->pos)` before `Mat3_MulVec(mt, &tmp)`; each of the 6 clips saves `u8 a = (p0.c < hc); u8 b = (p1.c < hc);` and reuses `if (!a)` (`bnez $v1`) without re-evaluating `c.lt.s`; a single `f32 t` shared across the 6 clips, `depth` and `dot` fixes `$fa1` (`$f14`) and shifts `ldir.y` to `$a2`/`$fs1`; `dxp..dzm` with ternaries `(p0.c < p1.c)` and `((p0.c > p1.c) ? p0.c : p1.c) - (-hc)` emit `neg.s` + `sub.s`; direct `tmp.x = ldir.x * seg.len;` (no inline) fixes the `0x03D8`/`0x03DC` order.
- **Hypotheses:**
  1. Initial draft with local `t`s and `if (p0.x >= hx)`: 648/946 (3736/3784 B).
  2. `u8 CollBox_EdgeSeparatingAxis`, `Vec3_Sub(&tmp, ...)`, `u8 a, b; if (!a)` + shared `f32 t` with `depth`: 846/946 (3768/3784 B).
  3. Ternaries `dxp..dzm` with `neg.s` + `sub.s` and `t = Vec3_Dot(...)`: 945/946 (3784/3784 B).
  4. Direct `tmp.x/y/z = ldir.x/y/z * seg.len`: **946/946** exact and ROM OK.
- **Changes:** `src/unit_39C90.c` (`Coll_BoxVsWorldEdges`, `u8 CollBox_EdgeSeparatingAxis`, `void Coll_BoxVsWorldEdges(void *);` prototype).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK, `check_no_asm.py` OK.
- **Bytes recovered:** 3784 B.

## ModelData_Draw (unit_13490, 3572 B / 893 instr, frame 0x160) — exact MATCH — 2026-11-25
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers` (`World_Draw`), `procedure_callees` (`ModelData_SetVariant`, `Mtx34_Mul`, `Frustum_TestSphere`, `Mtx_New`, `SortQueue_Add`, `SceneNode_DrawMesh`, `SceneNode_DrawSingle`, `Particle_SpawnColored`, `ModelData_DrawShadow`, `rand`, `sqrtf`); showed LOD `0..3` selection against `gLodDist0..3`, node and child traversal with `childMtx[4][3][4]`, deformable quad `envVtx[16]` queued via `SortQueue_Add`, particle emission `(arg6 != 0) & (arg5 == 1)` and final call to `ModelData_DrawShadow`.
- **Confirmed in ASM:** `SceneNode_DrawSingle` and `ModelData_SetVariant` are expanded `inline` inside `ModelData_Draw`; in the grandchild loop (`child->child`), saving `a0Mtx = &m->childMtx[j]; a1Mtx = child; Mtx34_Mul((s32)a0Mtx, (s32)a1Mtx, tmpMtx);` reproduces the exact `$a0`/`$a1` load order; the reflective quad block `m->alphaEnv` updates the 16 vertices `ev[0..15]` symmetrically around `ev[0..7]` with `iy = (t0 >= 25.0f) ? 50 : (s32)(t0 * 2.0f)`.
- **Hypotheses:**
  1. Non-inlined calls to `SceneNode_DrawSingle` and `ModelData_SetVariant`: frame `0x130` instead of `0x160` (missing `buf[0x30]`).
  2. Marking both functions `inline` in `src/unit_13490.c` + `a0Mtx`/`a1Mtx` variables for grandchild multiply + `ev = m->envVtx` and particle loop with `vB0 = m->pos48[i + 1]`: **893/893** exact (completes `unit_13490` at 100 %).
- **Changes:** `src/unit_13490.c` (`inline SceneNode_DrawSingle`, `inline ModelData_SetVariant`, `MdlNodeMd_`, `MdlDraw_`, `ModelData_Draw`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 3572 B.

## Password_Encode (unit_50510, 800 B / 200 instr, frame 0x38) — exact MATCH — 2026-11-25
- **REA/Ghidra:** Reused earlier analysis from session 39 (`src/unit_50510.c` under `#ifdef NON_MATCHING`, 182/200 words; 18-word residual: `$a2`/`$a3` swap between `bi` and `r` and position of `out[k] = gPasswordChars[...]`).
- **Confirmed in ASM:** In `Password_Encode.s`, each branch of `if (r < 4)` writes directly to `D_80123D2C` and `out[k] = gPasswordChars[D_80123D2C]` before `k++; r += 5;` (no temporary `v`), and `bi` is reused as the `0..17` and `0..5` loop counter in the two final loops (removing `u8 i`).
- **Hypotheses:**
  1. Remove `v` and `i`, assign `D_80123D2C = ... % 32; out[k] = gPasswordChars[D_80123D2C];` inside both `if (r < 4) / else` branches, and initialize `bi = 0; k = 0; r = 0;`: **200/200** exact.
- **Changes:** `src/unit_50510.c` (`Password_Encode` promoted out of `#ifdef NON_MATCHING`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK, `check_no_asm.py` OK; **official objdiff: 89.28 % (493,488 / 552,756 B, 1,826 / 1,910 functions, 180 / 221 complete units)**.
- **Bytes recovered:** 800 B.

## NON_MATCHING reconstructions frozen after permuter pass (0 official B)
- **CarSnd_Update (`src/unit_01050.c`, 3296 B):** **819/824** words (exact size 3296/3296 B; saved under `#ifdef NON_MATCHING`; residual: 5 words at `0x019C..0x01C8` from `li $v1, 13` in `beqz $s7` delay slot; permuter 15 s without reaching 0).
- **Hud_DrawTurbos (`src/unit_49CF0.c`, 1528 B):** **374/382** words (1524/1528 B; saved under `#ifdef NON_MATCHING`; residual: register allocation on `D_800F3B18[idx].b = count = turbos - base` and `audSfxPlay` condition order; permuter 15 s without reaching 0).
- **Coll_PointsVsWorld (`src/unit_39C90.c`, 5232 B):** **969/1311** words (5244/5232 B, frame `0x288` and all stack offsets exact; saved under `#ifdef NON_MATCHING`; residual: FPR/GPR allocation and GIV strength reduction on `wnorm[k]`; permuter 15 s without reaching 0).

## CupResults_SetupTexts (unit_53B30, 1516 B / 379 instr, frame 0xB8) — NON_MATCHING 377/379 — 2026-11-26
- **REA/Ghidra:** `procedure_pseudo_code`, `procedure_callers`, `procedure_callees` (`Cup_GetPosition`, `Menu_SetText`, `Time_Minutes`, `Time_Seconds`, `Time_Hundredths`, `sprintf`); confirmed the two branches `gProfileP1->cup == 2` (3 time rows + 3 blank rows `3..5`) and `else` (6 point rows with `D_80123F60[i].f2A`).
- **Confirmed in ASM:** `u8 Cup_GetPosition(u8);` avoids the intermediate `move` before `andi $a1, $s4, 0xFF`; `Time_Minutes`/`Time_Seconds`/`Time_Hundredths` are expanded `inline`; in the `cup == 2` branch, `y = pos * 0x19 + 0xF0` is passed inline as the 5th argument of the first `Menu_SetText` and `s32 y` is declared inside `cup == 2` (`$s2`) while `s32 y2` is inside the `else` loop body (`$s0`, matching the `else` branch 100 %); before `for (i = 3; i < 6; i++)`, assigning `yBlank = y;` emits `addu $s1, $s2, $zero` and frees `$s2` for constant `1`.
- **Hypotheses:**
  1. Remove local `Profile *p = gProfileP1;` (base `.scratch/s45/cupresults_setuptexts_306.c` 306/380): 314/379 (1512/1516 B).
  2. Pass `y = pos * 0x19 + 0xF0` inline in the first `Menu_SetText` + `Time_*` inlines: 318/379.
  3. Scope `s32 y` to the `cup == 2` block and `s32 y2` to the `else` loop body: 369/379.
  4. Add `s32 yBlank = y;` before the `3..5` blank-row loop: **377/379** (exact size **1516/1516 B**).
  5. 5 additional variants for the `addu` order in `D_80123F60[i].lap[D_80123EC1]` (`0x0094`) and the position of `addu $s1, $s2, $zero` (`0x02C8`) did not exceed 377/379 → attempt cap reached.
- **Changes:** `src/unit_53B30.c` (`CupResults_SetupTexts` under `#ifdef NON_MATCHING`).
- **objdiff result:** NON_MATCHING (does not count), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 0 official B.

## Additional NON_MATCHING reconstructions worked on and saved in `src/` (0 official B)
- **Coll_SyncObjects (`src/unit_39C90.c`, 1216 B / 304 instr):** **277/304** words (1212/1216 B; `REA` confirmed inline `TransformShape_` and shared `sleepTimer` tail; 5 variants on the vertex loop `for`/`do-while`/`ShapeSync_ *s` did not exceed 277/304; saved under `#ifdef NON_MATCHING`).
- **Audio_Init (`src/unit_01050.c`, 1164 B / 291 instr):** **273/291** words (exact size 1164/1164 B; `REA` confirmed unified `gAudio` with `songTable[7]`, `sfxTable[61]` and `extra[9][8]`; residual: GCC schedules `lui/addiu` of `rom_files_CCCSND_PTR_ROM_START/END` after the `sfxTable` zeroing loop; saved under `#ifdef NON_MATCHING`).
- **Cup_SetupRace (`src/unit_53B30.c`, 508 B / 127 instr):** **96/127** words (496/508 B, up from 88/127 by using `D_80123EC1` directly without `u8 *lap` and `D_80123F60[i].lap[D_80123EC1] = 0`; 5 subsequent variants did not exceed 96/127; saved under `#ifdef NON_MATCHING`).
- **SndSrc_Play (`src/unit_01050.c`, 420 B / 105 instr):** **96/105** words (416/420 B; saved under `#ifdef NON_MATCHING`).
- **Mesh_GetMaterialList (`src/unit_19D40.c`, 392 B / 98 instr):** **91/98** words (388/392 B, loop 1 and tail exact; residual: `$t0/$t1` swapped in loop 2; saved under `#ifdef NON_MATCHING`).

**Session 51 result:** 5 exact matches (`Hud_ShowTrick` 1984 B, `Garage_SetupTexts` 1388 B, `Coll_BoxVsWorldEdges` 3784 B, `ModelData_Draw` 3572 B, `Password_Encode` 800 B = **+11,528 B**; 1 unit completed: `unit_13490`); **objdiff 89.28 % (493,488 / 552,756 B, 1,826 / 1,910 functions, 180 / 221 complete units)**. No commit (5 exact functions since HEAD `8df6220`, below the ~30-function threshold).

---

## Session 52 (2026-11-26)

## GfxPools_Init (gfx_pools, 416 B / 104 instr, frame 0x0) — exact MATCH — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH; technical justification); direct analysis of `.s` and the already-matched `inline` helpers in `src/gfx_pools.c` (`GfxPool_Init`, `VtxPool_Init`, `MtxPool_Init`).
- **Confirmed in ASM:** `GfxPools_Init` expands `inline` all 6 initializations (`gGfxPools[0..1]` with `0x300`/`D_80134FD0[0..1]`, `gVtxPools[0..1]` with `0x40`/`D_801347C0[0..1]`, `gMtxPools[0..1]` with `0x80`/`D_801480A0[0..1]`), sets `gGfxPoolIndex = 0` and loads `gDisplayListHead`, `gVtxHead`, `gMtxHead` from `[0].ptr`. The assignment order in the three `inline *_Init` helpers places `chunkCount = 1` after `end = pool->chunks[0] + pool->capacity` (before `ptr = pool->chunks[0]`), which allocates `0x300` to `$a0` and `1` to `$a2`.
- **Hypotheses:**
  1. With the previous `*_Init` order (`chunkCount = 1` on line 2): 53/104 words, exact size 416/416 B (`1` in `$a0`, `0x300` in `$a1`).
  2. Reordering `GfxPool_Init`/`VtxPool_Init`/`MtxPool_Init` to `capacity; chunks[0]; chunks[1] = NULL; end; chunkCount = 1; ptr;`: **104/104** exact (completes `src/gfx_pools.c` at 100 %).
- **Changes:** `src/gfx_pools.c` (`GfxPool_Init`, `VtxPool_Init`, `MtxPool_Init`, `GfxPools_Init` replacing `INCLUDE_ASM`).
- **objdiff result:** exact MATCH (counts), `make` OK, ROM SHA-1 `94913a07e49005ffd43dfdfa16ff5862bdb93748` OK, `verify_funcs.py` OK, `check_no_asm.py` OK; **official objdiff: 89.35 % (493,904 / 552,756 B, 1,827 / 1,910 functions, 181 / 221 complete units)**.
- **Bytes recovered:** 416 B.

## Mesh_BuildDisplayList (unit_19D40, 2708 B / 677 instr, frame 0x58) — NON_MATCHING 591/677 — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH); full analysis of `asm/nonmatchings/unit_19D40/Mesh_BuildDisplayList.s` and its 3 jump tables (`jtbl_800FF820`, `jtbl_800FF858`, `jtbl_800FF870`), plus sibling functions in `src/unit_19D40.c`.
- **Confirmed in ASM:** 13-case main switch (`0..12`), `G_TRI1`/`G_TRI2` triangle packing via `pendingTri` (`$t4`) and `pv0/pv1/pv2`, `curTex = p[0]; curTex &= 0xF; curTex += p[1] << 4;` in Case 3, render/combine words in Cases 5/6 based on `gLowRes.v == 1` and `mesh->alpha == 0xFF`, `gDPSetPrimColor` with `(mesh->alpha < pa) ? mesh->alpha : pa` in Case 7, and `mode = (p[0] & 0xF) + (p[1] << 4); mode = DecodeGeomMode_(mode); if (flipCull) mode = FlipCull_(mode);` with precomputed `f`/`b` in Cases 8/9.
- **Hypotheses:**
  1. Initial reconstruction of all 13 cases: 530/677 (2700/2708 B).
  2. Splitting `DecodeGeomMode_` and `FlipCull_` (with `u32 f, b`) + function-scoped `u32 mode` reused for `bits` and `mode` + `(mesh->alpha < pa) ? mesh->alpha : pa` in Case 7: **591/677** words, **exact size 2708/2708 B**, **0 opcode/scheduling diffs**; the remaining 86 words are solely `$s0..$s6` rotation (`curTex` gets `$s6` in GCC 2.7.2 `global.c` due to `15 refs / 664 insns` vs `p+3` with `89 refs / 629 insns`).
- **Changes:** `src/unit_19D40.c` (`Mesh_BuildDisplayList` saved under `#ifdef NON_MATCHING` with `TODO(match-debt)`).
- **objdiff result:** NON_MATCHING (does not count), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 0 official B.

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x48) — NON_MATCHING 318/326 — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH); direct analysis of `asm/nonmatchings/unit_50510/Password_Decode.s` and its already-matched sibling `Password_Encode`.
- **Confirmed in ASM:** Reusing `bi` across cheat, sum, zeroing and decoding loops; `static inline void Password_Unscramble_(u8 *p)` fixes the swap register order (`$t0`/`$a3`); `Password_FindChar_` + `Password_DecodeChar_` with `d = (u8)v - prev; return (d < 0) ? (d + 32) : d;` and `s32 val` match `0x000..0x2B4` and `0x2FC..0x514` at 100 %.
- **Hypotheses:**
  1. Raised from 239/328 to **318/326** words, **exact size 1304/1304 B**; 8-word residual at `0x2B8..0x2F8` (`bnez` vs `bnel` and `bltzl`/`andi` vs `bltz`/`j`).
- **Changes:** `src/unit_50510.c` (`Password_Decode` updated under `#ifdef NON_MATCHING`).
- **objdiff result:** NON_MATCHING (does not count), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 0 official B.

## n_alFxPull (unit_74AB0, 784 B / 196 instr, frame 0x48) — NON_MATCHING 190/196 — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH); analysis of `asm/nonmatchings/unit_74AB0/n_alFxPull.s` and headers `include/n_audio.h`, `include/n_abi.h`.
- **Confirmed in ASM:** `0x000..0x2BC` matches 100 % byte-for-byte (including `prev_outptr = &r->input[d->output]` with Nintendo's original quirk).
- **Hypotheses:**
  1. Reconstruction with `aDMEMMove(ptr++, 0x930, 0x7C0, 184 << 1)`: **190/196** words, **exact size 784/784 B**; 6-word residual at `0x2C0..0x2DC` from scheduling the last `aDMEMMove`.
- **Changes:** `src/unit_74AB0.c` (`n_alFxPull` saved under `#ifdef NON_MATCHING` with `TODO(match-debt)`).
- **objdiff result:** NON_MATCHING (does not count), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 0 official B.

## Coll_BoxCornersVsWorld (unit_39C90, 6472 B / 1618 instr, frame 0x278) — NON_MATCHING 992/1618 — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH); analysis of `asm/nonmatchings/unit_39C90/Coll_BoxCornersVsWorld.s` and its sibling `Coll_PointsVsWorld` in `src/unit_39C90.c`.
- **Confirmed in ASM:** Frame `0x278` and all stack offsets (`0x10..0x208`, spill `0x20C`) exact; iterates `gCollPathCars`, uses `ShapeBcw_ *shape = &obj->shape`, interpolates corners `(c0, c2, c3, c1)`, `CHECK_WALL_BCW` with local `f32 d` and loop `do { ... wnp++; k++; } while (wnp < &wnorm[4]);`.
- **Hypotheses:**
  1. Initial reconstruction -> **992/1618** words (6408/6472 B); residual: in loop 2 GCC hoists `1.0f` to `$s6/$s7` instead of `&wnorm[0]` in `$s6` and `4096.0f` in `$fp`; in loop 1 `pl.n.x` stays in `$f30` instead of `$a0`.
- **Changes:** `src/unit_39C90.c` (`Coll_BoxCornersVsWorld` saved under `#ifdef NON_MATCHING` with `TODO(match-debt)`).
- **objdiff result:** NON_MATCHING (does not count), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 0 official B.

**Session 52 result:** 1 exact match (`GfxPools_Init` 416 B, completing `src/gfx_pools.c` 100%) + 4 high-fidelity `NON_MATCHING` reconstructions/upgrades (`Mesh_BuildDisplayList` 591/677 exact size 2708 B, `Password_Decode` 318/326 exact size 1304 B, `n_alFxPull` 190/196 exact size 784 B, `Coll_BoxCornersVsWorld` 992/1618); **objdiff 89.35 % (493,904 / 552,756 B, 1,827 / 1,910 functions, 181 / 221 complete units)**. No commit (6 exact functions since HEAD `8df6220`, below the ~30-function threshold).

---

## Session 53 (2026-11-26)

## Model_SwapPalette (unit_06050, 324 B / 80 instr + align nop, frame 0x8) — exact MATCH — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH; technical justification); reused REA/Ghidra analysis from session 41 (`src/unit_06050.c` under `#ifdef NON_MATCHING`, 77/80 words).
- **Confirmed in ASM:** In `Model_SwapPalette.s`, `0x54..0x58` loads `lw $v0, 0x34($v0)` (`pals`) into `$v0` and `sll $v1, $t3, 3` (`k << 3`) into `$v1`; at `0xE4..0x104`, the three `>> 3` shifts are computed before the three `<< 11`, `<< 6`, `<< 1` shifts and finally `lo | (hi | mid) | 1`.
- **Hypotheses:**
  1. `dst = *(u16 **)((u8 *)gModels.models[i]->pals + (k << 3) + 4);`: fixes `0x54..0x58` → 79/80 words.
  2. Save `u32 a = hi << 11; u32 c = mid << 6; u32 d = lo << 1; dst[k] = d | (a | c) | 1;` after `hi/mid/lo = r/g/b >> 3`: fixes `0xF8..0x104` → **80/80** exact (completes `src/unit_06050.c` at 100 %).
- **Changes:** `src/unit_06050.c` (`Model_SwapPalette` promoted out of `#ifdef NON_MATCHING`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK, `check_no_asm.py` OK.
- **Bytes recovered:** 324 B.

## Scroller_DrawLine (unit_27A40, 492 B / 123 instr, frame 0x70) — exact MATCH — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH; technical justification); direct analysis of `asm/nonmatchings/unit_27A40/Scroller_DrawLine.s` and its sole caller `Scroller_Draw` in `src/unit_27A40.c`.
- **Confirmed in ASM:** Signature `void Scroller_DrawLine(u8 *str, s32 x0, s32 x1, s32 y, u8 bright)` (5th `u8` arg at `0x83($sp)`). Initializes `u32 x = 0; u8 *p = str;` before `if (bright != 0)` which sets `u8 r, g, b` to `0xFF` or `0xAA`; two `while (p[1] != 0)` passes accumulating `x += sysFontGetCharWidth(0, *p) + Font_GetKerning(0, *p, p[1]); p++;` (measures and draws centered with `x = (x0 + x1) / 2 - (x >> 1)`).
- **Hypotheses:**
  1. With temporary `cw` and `x = 0; p = str;` after `if (bright)`: 74/125 words (500/492 B).
  2. Initialize `u32 x = 0; u8 *p = str;` before `if (bright != 0)` and combine `x += sysFontGetCharWidth(0, *p) + Font_GetKerning(0, *p, p[1]);`: **123/123** exact (completes `src/unit_27A40.c` at 100 %).
- **Changes:** `src/unit_27A40.c` (updated prototype and `Scroller_DrawLine` replacing `INCLUDE_ASM`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK, `check_no_asm.py` OK.
- **Bytes recovered:** 492 B.

## PauseUi_DrawText (unit_6AE90, 352 B / 88 instr, frame 0x40) — exact MATCH — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH; technical justification); reused REA/Ghidra analysis from session 41 (`src/unit_6AE90.c` under `#ifdef NON_MATCHING`, 73/88 words).
- **Confirmed in ASM:** `cx` is `u16`, `w` and `x` are `s16`, `s = text` is assigned before `svcDraw2DSetColor(r, g, b)`, and the measurement pass is in a `static inline s16 PauseUi_MeasureText_(u8 *s)` helper (explaining `addu $s0, $s3, $zero` followed by `lbu $v0, 0x0($s3)` at `0x40`).
- **Hypotheses:**
  1. `u16 cx`, `s16 w = 0; s16 x;`, `s = text;` before `svcDraw2DSetColor`: 87/88 words (only `lbu $2, 0($s0)` vs `0($s3)` at `0x40`).
  2. Extract the measurement pass into `static inline s16 PauseUi_MeasureText_(u8 *s)`: **88/88** exact (completes `src/unit_6AE90.c` at 100 %).
- **Changes:** `src/unit_6AE90.c` (`PauseUi_MeasureText_` + `PauseUi_DrawText` promoted out of `#ifdef NON_MATCHING`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK, `check_no_asm.py` OK.
- **Bytes recovered:** 352 B.

## CarSnd_Update (unit_01050, 3296 B / 824 instr, frame 0xE0) — exact MATCH — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH; technical justification); started from the session 51 reconstruction (`src/unit_01050.c` under `#ifdef NON_MATCHING`, 819/824 words, exact size 3296/3296 B).
- **Confirmed in ASM:** In the `if (p1)` block of car 0 (`0x019C..0x01C8`), the original loads `gCarSnd[i].b45` into `$v0`, applies `andi $v1, $v0, 0xFF`, loads `13` into `$v0` and does `beq $v1, $v0`, preventing `li $v1, 13` from moving into the `beqz $s7` delay slot.
- **Hypotheses:**
  1. Assign `v = gCarSnd[i].b45;` before the `pitch` ternary in `if (p1)`: 822/824 words (eliminates the `li 13` hoist and extra `nop` after `mtc1`, but `v` lives across calls and uses `$s0` instead of `$v1`).
  2. Declare function-level `s32 type;` and use it for `gCarSnd[i].b45` in `if (p1)` and `gCarSnd[i].b44` in `if (p0)` (never crossing calls, so GCC assigns `$v1`): **824/824** exact.
- **Changes:** `src/unit_01050.c` (`CarSnd_Update` promoted out of `#ifdef NON_MATCHING`, removed duplicate `gListenerPos` declaration).
- **objdiff result:** exact MATCH (counts), `make` OK, ROM SHA-1 `94913a07e49005ffd43dfdfa16ff5862bdb93748` OK, `verify_funcs.py` OK, `check_no_asm.py` OK; **official objdiff: 90.16 % (498,368 / 552,756 B, 1,831 / 1,910 functions, 184 / 221 complete units)**.
- **Bytes recovered:** 3296 B.

## SortQueue_Sort (unit_20830, 816 B / 204 instr, frame 0xC8) — NON_MATCHING 158/204 — 2026-11-26
- **REA/Ghidra:** Not available in this environment (`rea` is not installed in PATH; technical justification); analysis of `asm/nonmatchings/unit_20830/SortQueue_Sort.s` and earlier draft `.scratch/s48/sq_v3.c` (66/204, 808/816 B).
- **Confirmed in ASM:** Numerical Recipes iterative quicksort with insertion-sort cutoff for `r - l < 7` and `s32 stack[50]`. `SORTQ_SWAP` argument order is `(l, (l+r)>>1)`, `(r, l+1)`, `(r, l)`, `(l, l+1)`, `(j, i)`, `(j, l)` with function-level temporaries `ta, tb, tk`, and all three median-of-3 comparisons use `>` (`key[l+1] > key[r]`, `key[l] > key[r]`, `key[l+1] > key[l]`).
- **Hypotheses:**
  1. Function-level `ta, tb, tk` + exact `SORTQ_SWAP` order: 140/204 words (808/816 B).
  2. Flip all 3 median-of-3 comparisons to `>` and order `i = l + 1; pivot = q->c[l]; j = r;`: **158/204** words, **exact size 816/816 B**; residual: `$t3/$t4` swap between `sp` and `q` plus `move $4, $9` at `0x12C`.
- **Changes:** `src/unit_20830.c` (`SortQueue_Sort` saved under `#ifdef NON_MATCHING` with `TODO(match-debt)`).
- **objdiff result:** NON_MATCHING (does not count), `make` OK, `verify_funcs.py` OK.
- **Bytes recovered:** 0 official B.

**Session 53 result:** 4 exact matches (`Model_SwapPalette` 324 B, `Scroller_DrawLine` 492 B, `PauseUi_DrawText` 352 B, `CarSnd_Update` 3,296 B = **+4,464 B**; 3 units completed: `unit_06050`, `unit_27A40`, `unit_6AE90`) + 1 `NON_MATCHING` reconstruction (`SortQueue_Sort` 158/204, exact size 816 B); **objdiff 90.16 % (498,368 / 552,756 B, 1,831 / 1,910 functions, 184 / 221 complete units) — past 90 %!** No commit (10 exact functions since HEAD `8df6220`, below the ~30-function threshold).


## Gfx_UpdateLights (unit_103B0, 676 B / 169 instr, frame 0x28) — exact MATCH — 2026-11-26
- **REA/Ghidra:** `rea_query.py Gfx_UpdateLights` (`procedure_pseudo_code`, `procedure_callers`, `procedure_callees`): confirmed 120 B copy from `D_800F1DE0`, `GFX_RESERVE(gNumLights + 2)`, `gSPLight` × `gNumLights` loop, ambient `gSPLight` + `gSPNumLights`, and `gLightsDirty = 0`.
- **Confirmed in ASM:** The original keeps `&gNumLights` in `$s1` across `GFX_RESERVE` + loop and reloads it into `$a1` after the loop (`extern u8 gNumLights[]` behavior), computes `&lights->l[i]` with `addiu +8` before `addu $s0`, and emits `sb $zero, gLightsDirty` after `sw $v0, 0xC($a0)`.
- **Hypotheses:**
  1. `extern u8 gNumLights[]` + removing `u8 *n`: 166/169 words (exact 676/676 B).
  2. `Lights7 *lights` (`&lights->l[i]`, `&lights->a`): 167/169 words (only `sb $zero, gLightsDirty` hoisted before `sw`).
  3. `((LightFlag_ *)&gLightsDirty)->v = 0` (`MEM_IN_STRUCT_P = 1` blocks the hoist without changing `extern u8 gLightsDirty;` in `Light_SetColor`): **169/169** exact (completes `src/unit_103B0.c` at 100 %).
- **Changes:** `src/unit_103B0.c` (`extern u8 gNumLights[]`, `Gfx_UpdateLights` promoted out of `#ifdef NON_MATCHING`, removed `#include "include_asm.h"`).
- **objdiff result:** exact MATCH (counts), `make` OK, `verify_funcs.py` OK, `check_no_asm.py` OK.
- **Bytes recovered:** 676 B.

## Coll_LoadLevel (unit_39C90, 636 B / 159 instr, frame 0x138) — exact MATCH — 2026-11-26
- **REA/Ghidra:** Skipped (earlier `NON_MATCHING` draft was <10 words away: 155/159 words, only missing a `lui/lw` pair for `gCollLevel` at `0x88..0x8C`).
- **Confirmed in ASM:** At `0x80099110`, the original loads `gCollLevel` into `$a0` and loads it again into `$v1` before `addiu $v1, $v1, 0xD8; sw $v1, 0xC0($a0)`.
- **Hypotheses:**
  1. Removing `mem`, local `u8 *ptr` pointer, local `Hdr90_ *h`: no change (155/159; CSE merges both `lw`s).
  2. Cast `((CollPtr_ *)&gCollLevel)->p + 0xD8` (`MEM_IN_STRUCT_P = 1` on RHS prevents CSE from merging the two `gCollLevel` loads): **159/159** exact.
- **Changes:** `src/unit_39C90.c` (`Coll_LoadLevel` promoted out of `#ifdef NON_MATCHING` with `TODO(match-debt)`).
- **objdiff result:** exact MATCH (counts), `make` OK, ROM SHA-1 `94913a07e49005ffd43dfdfa16ff5862bdb93748` OK, `verify_funcs.py` OK, `check_no_asm.py` OK; **official objdiff: 90.40 % (499,680 / 552,756 B, 1,833 / 1,910 functions, 185 / 221 complete units)**.
- **Bytes recovered:** 636 B.

**Session 54 result:** 2 exact matches (`Gfx_UpdateLights` 676 B, `Coll_LoadLevel` 636 B = **+1,312 B**; 1 unit completed: `unit_103B0`); **objdiff 90.40 % (499,680 / 552,756 B, 1,833 / 1,910 functions, 185 / 221 complete units)**. 12 exact functions gained since HEAD `8df6220` (no commit executed).

---

## Session 55 (2026-11-26)

## Audio_Init (unit_01050, 1164 B / 291 instr, frame 0x18) — exact MATCH — 2026-11-26
- **REA/Ghidra:** Reused earlier analysis (unified `gAudio` + `D_800EFD88[9][8]`).
- **Confirmed in ASM:** Separating `D_800EFD88[9][8]` from `AudioGlobals_` (`#define gAudio (*(AudioGlobals_ *)&gMusicHandle)` to avoid altering `Music_PlayTrack`), `do { } while (0);` barrier after `sfxTable[60]`, `ptrStart`/`ptrEnd` locals with `rom_files_CCCSND_PTR_ROM_START`/`END` and `rom_files_CCCSND_WBK_ROM_START`, and `p` pointers in both zeroing loops (`for (i = 6, p = &gAudio.songTable[6]; ...)` and `for (i = 60, p = &st[67]; ...)`): **291/291 exact**.
- **Changes:** `src/unit_01050.c` (`Audio_Init` promoted out of `#ifdef NON_MATCHING`).
- **objdiff result:** exact MATCH (counts), `make` OK, ROM SHA-1 `94913a07e49005ffd43dfdfa16ff5862bdb93748` OK, `verify_funcs.py` OK, `check_no_asm.py` OK.
- **Bytes recovered:** 1,164 B.

## NON_MATCHING improvements saved in `src/` (0 official B)
- **CupResults_SetupTexts (`src/unit_53B30.c`, 1516 B / 379 instr):** **378/379** (up from 377/379, exact size 1516 B; `rea_query.py` + `pos * 0x19 + 0xF0` in the `3..5` loop removes `yBlank` and closes the entire second half; only `addu $v0, $v0, $t0` vs `$v1` at `0x0094` remains).
- **n_alFxPull (`src/unit_74AB0.c`, 784 B / 196 instr):** **195/196** (up from 190/196, exact size 784 B; `rea_query.py` + precomputed `w1` before `do { } while (0);`; only the position of `addiu $v0, $t0, 0x8` remains).
- **SndSrc_Play (`src/unit_01050.c`, 420 B / 105 instr):** **100/105** (up from 96/105, exact size 420 B; `AudioBlock_` struct closes `0x000..0x0F4` at 100 %; 5-word residual in `Snd_IsPlaying`).
- **SortQueue_Sort (`src/unit_20830.c`, 816 B / 204 instr):** **179/204** (up from 158/204, exact size 816 B; `sp += 2` in both branches resolves the `$t3/$t4` swap).

**Session 55 result:** 1 exact match (`Audio_Init` 1,164 B = **+1,164 B**) + 4 `NON_MATCHING` upgrades (`CupResults_SetupTexts` 378/379, `n_alFxPull` 195/196, `SndSrc_Play` 100/105, `SortQueue_Sort` 179/204); **objdiff 90.61 % (500,844 / 552,756 B, 1,834 / 1,910 functions, 185 / 221 complete units) — past 500 KB!** 13 exact functions gained since HEAD `8df6220` (no commit executed).

---

## Session 56 (2026-11-26)

Environment note: `rea` is not available in `PATH` in this session (`prepare_elf.py` OK, analysis based on ASM + sibling code in `src/`).

## CupResults_SetupTexts (unit_53B30, 1516 B / 379 instr, frame 0xB8) — NON_MATCHING 378/379 — 2026-11-26
- **Hypotheses tried:** `volatile u8 *lap`, local `CupRec_ *recs` (like `Race_ReturnCup`, which fixes the `addu $v0, $v0, $t0` order but rotates `$t0/$t1/$t2` and adds 1 instr in the loop), and indexing variants `((s32 (*)[11])D_80123F60)[i][lap]`.
- **Result:** No improvement over 378/379 (no changes in `src/unit_53B30.c`).
- **Bytes recovered:** 0 official B.

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x58) — NON_MATCHING 318/326 — 2026-11-26
- **Hypotheses tried:** `s32`/`u8` in `Password_DecodeChar_` and `Password_FindChar_`, `if/else` vs ternary, `u8 val` vs `s32 val`, and `u8 v` to move `andi 0xFF` after `sb`.
- **Result:** No improvement over 318/326 (no changes in `src/unit_50510.c`).
- **Bytes recovered:** 0 official B.

## Coll_ProbeWheels (unit_39C90, 4244 B / 1061 instr, frame 0x400) — NON_MATCHING 835/1061 — 2026-11-26
- **Confirmed in ASM:** Full 4-pass reconstruction over `gCollRacers` (per-wheel bounds/radii init, curved rooms `flags & 0x800` with bilinear interpolation + `sqrtf` normalization, flat rooms with filtered portals, and final force/contact application with `D_800F38E4`/`D_801009F0`).
- **Result:** **835/1061** words (**4240/4244 B**, **1023/1061 opcode-only**; Pass 1: 87/90, Pass 4: 162/164, Pass 3: 203/246). Residual: `0x3F0` vs `0x400` frame because GCC keeps `($sp+0x10)+id*24` in `$s7` instead of spilling to `0x394($sp)`, shifting `nWheels`/`roomIdx` to `$t8` across all 4 passes and skipping the hoist of `$sp+0x10`/`id*12` out of Pass 2's outer loops.
- **Changes:** `src/unit_39C90.c` (`Coll_ProbeWheels` saved under `#ifdef NON_MATCHING` with `TODO(match-debt)`).
- **Bytes recovered:** 0 official B.

**Session 56 result:** 0 exact matches (+0 B; stopped by 3-consecutive-frozen `NON_MATCHING` rule without gaining bytes) + 1 large new `NON_MATCHING` reconstruction (`Coll_ProbeWheels` 835/1061, 4240/4244 B, 1023/1061 opcode-only); **objdiff 90.61 % (500,844 / 552,756 B, 1,834 / 1,910 functions, 185 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

---

## Session 57 (2026-11-26)

Environment note: `rea` is not available in `PATH` in this session (analysis based on ASM + sibling code in `src/`).

## SndSrc_Play (unit_01050, 420 B / 105 instr, frame 0x48) — NON_MATCHING 100/105 (1 residual instr) — 2026-11-26
- **Confirmed in ASM:** Changing `if (s != NULL) { ... if (busy == 0) { ... return 1; } } return 0;` to `if (s != NULL) { ... if (busy != 0) return 0; } else { return 0; }` followed by `Snd_Play`/`Snd_SetPitch`/`return 1;` reproduces 100 % of the control flow (`0xF8: beqz $s0, 0x150`, `return 0` block at `0x150`, `return 1` fallthrough at `0x180`).
- **Residual:** Only missing `addu $a0, $v0, $zero` before `beqz $a0` at `0x144` (verified 105/105 with a diagnostic `$a0` pin; pure-C variants reusing `h`, `id`, `busy`, `ret` and `switch` kept `beqz $v0`).
- **Changes:** `src/unit_01050.c` (`SndSrc_Play` updated under `#ifdef NON_MATCHING` with `TODO(match-debt)`).
- **Bytes recovered:** 0 official B.

## Race_ReadPlayerControls (unit_2C6A0, 844 B / 211 instr, frame 0x30) — NON_MATCHING 194/211 — 2026-11-26
- **Hypotheses tried:** inline `a`/`b`, `static inline` `LerpClamped`/`Clamp01`, `goto done`, ternaries and nested `if (!(t < 0.0f)) { if (!(t > 1.0f)) ... }` (fixes the 2nd `bc1tl` at `0x168`, but the 3rd stays `bc1fl` and `1.0f` remains in `$f6` instead of `$f0`).
- **Result:** No improvement over 194/211 (no changes in `src/unit_2C6A0.c`).
- **Bytes recovered:** 0 official B.

## n_alFxPull (unit_74AB0, 784 B / 196 instr, frame 0x48) — NON_MATCHING 195/196 — 2026-11-26
- **Hypotheses tried:** `aDMEMMove`, `static inline`, separate `ptr++`, `for (;0;)`/`do {} while (0)` barriers and `w0`/`w1` reordering.
- **Result:** No improvement over 195/196 (no changes in `src/unit_74AB0.c`).
- **Bytes recovered:** 0 official B.

## Mesh_GetMaterialList (unit_19D40, 392 B / 98 instr, frame 0x0) — NON_MATCHING 91/98 — 2026-11-26
- **Hypotheses tried:** explicit `u32 *dst = &out[count]` (`for` and `do-while`), shared `u32 m` across both loops, `u16`/`s32` types and `out[count] = m2; count++` increment variants.
- **Result:** No improvement over 91/98 (no changes in `src/unit_19D40.c`).
- **Bytes recovered:** 0 official B.

**Session 57 result:** 0 exact matches (+0 B) + 1 `NON_MATCHING` structural improvement (`SndSrc_Play` down to 1 residual instruction); **objdiff 90.61 % (500,844 / 552,756 B, 1,834 / 1,910 functions, 185 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

---

## Session 58 (2026-11-26)
- **REA/Ghidra note:** `prepare_elf.py` OK, but `rea` binary not available in `PATH`; analysis performed directly on ASM and `src/` context.

## SndSrc_Play (unit_01050, 420 B / 105 instr, frame 0x48) — exact MATCH — 2026-11-26
- **Winning hypothesis:** Just like sibling `CarSnd_PlayLoop*` functions, the original computes the dead integer volume `s32 v = s->v * 128.0f * vol; if (v == 0) v = 1;` between `busy = Snd_IsPlaying(s->f10)` and `if (busy != 0) return 0;`, which forces `addu $a0, $v0, $zero` before `beqz $a0`. Declaring `extern AudioBlock_ D_800EFD88;` in `src/unit_01050.c` resolves the true `-0x378` addressing from `gSndSrcList` and closes `unit_01050.c` at 100 %.
- **Bytes recovered:** +420 B.

## CupResults_SetupTexts (unit_53B30, 1516 B / 379 instr, frame 0xB8) — exact MATCH — 2026-11-26
- **Winning hypothesis:** `static inline u8 *Cup_AddOff_(u8 *b, u32 o)` prevents `fold()` from reassociating `(lap * 4 + D_80123F60) + i * sizeof(CupRec_)`, emitting `addu $v0, $v0, $t0` before `addu $v0, $v0, $v1`; locals `s32 *d = D_800F60E8; u8 *lap = &D_80123EC1;` after `gProfileP1->cupPoints[i]` fix the hoisting order (`$t2`, `$t1`, `$t0`). Fixed the real signatures of `Time_Seconds`/`Time_Hundredths` (`u16`) and `Cup_GetPosition` (`u8`).
- **Bytes recovered:** +1,516 B.

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 382/382 masked (377/382 exact) — 2026-11-26
- **Partial winning hypothesis:** `count = (D_800F3B18[idx].b = turbos - base)` with duplicated `reset` in the second branch crosses `global.c`'s `floor_log2(15 -> 16)` threshold, restoring exact `$s4..$s7` and `1528/1528 B` (382/382 identical instructions/registers).
- **Residual:** All 5 accesses to `turbos`'s spill slot land at `0x37($sp)` instead of `0x1F($sp)` because `u8 buf[24]` is allocated in `expand` before `reload` spills. Updated under `#ifdef NON_MATCHING`.
- **Bytes recovered:** 0 official B.

## n_alFxPull (unit_74AB0, 784 B / 196 instr) — NON_MATCHING 195/196 — 2026-11-26
- **Hypotheses tried:** `aDMEMMove`, `-O3`, pre/post-increment on `ptr`, `do {} while (0)` and `w0`/`w1` reordering; no improvement over 195/196 (no changes in `src/unit_74AB0.c`).
- **Bytes recovered:** 0 official B.

## Hud_DrawSlideFromLeft (unit_49CF0, 452 B / 113 instr) — NON_MATCHING 84/113 — 2026-11-26
- **Hypotheses tried:** removing `w`, `do-while` (flips `$s1/$s2` to the target order but grows to 476 B), combined `while` condition and `e->x += e->h8`; no net improvement (no changes in `src/unit_49CF0.c`).
- **Bytes recovered:** 0 official B.

**Session 58 result:** 2 exact matches (`SndSrc_Play` 420 B, `CupResults_SetupTexts` 1,516 B = **+1,936 B**; 1 unit completed: `unit_01050`) + `NON_MATCHING` improvement in `Hud_DrawTurbos` (382/382 masked, 377/382 exact); **objdiff 90.96 % (502,780 / 552,756 B, 1,836 / 1,910 functions, 186 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 59 (2026-11-26)

## Cup_SetupRace (unit_53B30, 508 B / 127 instr, frame 0x38) — NON_MATCHING 126/127 (improved from 96/127) — 2026-11-26
- **REA:** `procedure_pseudo_code` confirmed base-address access `&DAT_80123f8c` / `&DAT_80123fb8` + `D_80123EC1 * 4` in both branches of `cup == 2`, the `do/while` loop with pointer `pcVar4` over `used[r]`, and clearing `&D_80123F60 + i * 0x2c + D_80123EC1 * 4`.
- **Partial winning hypothesis:** Accessing `D_80123EC1` as a struct member (`((CupRace_ *)&D_80123EC1)->race`, `MEM_IN_STRUCT_P = 1`) forces the `$a0` reload after `sw $zero`, and duplicating `D_80123F60[2].lap[...] = 0` in both branches matches 100 % of `cup == 2`; in `else`, `ofs = i * sizeof(CupRec_)` + `CupSetup_AddOff_` matches 126/127 (exact 508/508 B).
- **Residual:** 1 scheduling position (`subu $v1, $v1, $a0` at `0x1A8` vs `0x1B0` after `lbu D_80123EC1`); `decomp-permuter` 25 s without reaching 0. Updated under `#ifdef NON_MATCHING` in `src/unit_53B30.c`.
- **Bytes recovered:** 0 official B.

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 382/382 masked (377/382 exact) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); confirmed structure of both loops, `D_800F3B3E[gHudPlayerCount][i]` and `D_800F3B5C` stride 3 (no extra insight: stack-offset residual).
- **RTL diagnosis (`-dl -dg`):** Without `u8 buf[24]`, `turbos` (reg 82) already lands at `0x1F($sp)` with `vars = 16` (`0x18..0x1F` + reg 117 `ST_REGS` at `0x24`), but any array/struct in `expand` is allocated before `reload` and pushes `0x1F` to `0x37`; structs/arrays for `turbos` drop to 342/382. No changes in `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

## Hud_DrawSlideFromLeft / Hud_DrawSlideFromRight (unit_49CF0, 452/440 B) — NON_MATCHING 84/113 and 80/110 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawTrickPopup`), `callees` (`Font_GetKerning`); confirmed types and shared loop (no extra insight: `$s1/$s2` allocation residual).
- **RTL diagnosis (`-dl -dg`):** In `global.c`, `e` (24 refs / 86 insns, priority `1.116`) beats `s` (14 refs / 48 insns, priority `0.875`). Splitting `e` after the loop swaps `$s1/$s2` to the target order (89/114, 456/452 B); combined `while` / `for` / `static inline` loop forms do not alter the order. No changes in `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x50) — NON_MATCHING 318/326 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`); confirmed 20 B stack copy, cheat/checksum loops and 5-bit decoding (no extra insight: 8-word residual at `0x2B8..0x2F8`).
- **Hypotheses tried:** 20-combination grid of types (`u8`/`s32`) and return forms (`if/else`, ternary, `goto`, inline block) in `Password_FindChar_`/`Password_DecodeChar_` + `decomp-permuter` 35 s; `s32` in `Password_FindChar_` + `u8 v` moves `sb` before `subu` and merges `andi $a3, $v0, 0xFF`, but still emits `bltzl` and `bnez` (315/326). No changes in `src/unit_50510.c`.
- **Bytes recovered:** 0 official B.

## Mesh_BuildDisplayList (unit_19D40, 2708 B / 677 instr, frame 0x58) — NON_MATCHING 591/677 — 2026-11-26
- **REA:** `procedure_pseudo_code` confirmed the 13 cases of `switch (*p >> 4)` and exclusive use of `curTex` in `case 3` and `case 12` (no extra insight: pure `$s0..$s6` rotation residual).
- **RTL diagnosis (`-dl -dg`):** `p+3`..`mesh` follow the exact priority order (`89, 82, 23, 23, 19, 17, 14`), while `curTex` (reg 78, 15 refs / 663 insns) gets `$s6` instead of `$s0`; `register` and declaration order do not change its priority. No changes in `src/unit_19D40.c`.
- **Bytes recovered:** 0 official B.

**Session 59 result:** 0 exact matches + major `NON_MATCHING` improvement in `Cup_SetupRace` (`96/127` → `126/127`, exact `508/508 B`); **objdiff 90.96 % (502,780 / 552,756 B, 1,836 / 1,910 functions, 186 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 60 (2026-11-26)

## SortQueue_Sort (unit_20830, 816 B / 204 instr, frame 0xC8) — exact MATCH — 2026-11-26
- **REA:** `procedure_pseudo_code` confirmed `SortQueue_` offsets (`+0x10`, `+0x970`, `+0x12D0`), the 3 swapped fields, `M = 7` cutoff and local stack `local_c8` with `piVar14 = piVar13 + 2` before `if`.
- **Winning hypothesis:** Replacing `do { ... } while (0)` with a `{ ... }` block in `#define SORTQ_SWAP(i, j)` removes `NOTE_INSN_LOOP_BEG`/`END` notes that in GCC 2.7.2 forced the `move $4, $9` (`&q->a[l]`) copy and blocked `addiu $t0, -1` in insertion sort; moving `sp += 2;` above `if (r - i + 1 >= j - l)` and ordering `i = l + 1; j = r; pivot = q->c[l];` closes **204/204 exact** and completes `src/unit_20830.c` at 100 %.
- **Bytes recovered:** +816 B.

## Cup_SetupRace (unit_53B30, 508 B / 127 instr, frame 0x38) — NON_MATCHING 126/127 — 2026-11-26
- **REA:** `procedure_pseudo_code` confirmed `cup == 2` structure, `local_28`/`local_20` and the `else` loop with `&D_80123F60 + uVar2 * 0x2c + D_80123EC1 * 4` (no extra insight: 1-scheduling-position residual).
- **Hypotheses tried:** Word-offset variants (`i * 11` + `<< 2`), `CupSetup_AddOff_` argument order, `(s32)`/`(u32)` casts and `decomp-permuter` 30 s; residual `subu $v1, $v1, $a0` at `0x1A8` vs `0x1B0` persists (no changes in `src/unit_53B30.c`).
- **Bytes recovered:** 0 official B.

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 382/382 masked (377/382 exact) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); confirmed structure and tables (no extra insight: stack-offset residual).
- **RTL diagnosis (`-dl -dg`):** Verified that `u8 buf[1]` keeps `vars = 16` and `0x1F($sp)`, while any `buf[>=8]` (even in inner/trailing blocks) shifts `turbos` to `0x1F + align8(N)`; `reg 117` (`ST_REGS`, `(use (reg:SI 117))`) explains `vars = 16` without `u8 buf[24]`, but not the +24 B up to `vars = 40`. No changes in `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

**Session 60 result:** 1 exact match (`SortQueue_Sort` **+816 B**, closes `src/unit_20830.c` at 100 %); **objdiff 91.11 % (503,596 / 552,756 B, 1,837 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 61 (2026-11-26)

## Save_ReadAll (unit_50510, 776 B / 194 instr, frame 0x48) — exact MATCH — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Save_Load`, `Save_CreateNew`, `LoadGame_Enter`), `callees` (`Memory_Alloc`, `Memory_Free`); confirmed `gSaveSlots` offsets (`0x500` / `0x140`), `id` write at `+0x00` after block copy and `sysSaveRead`/`sysPakGetState` access in the outer loop.
- **Winning hypothesis:** Typing `E140_` with `s32 id; u8 d[0x13C];` and writing `gSaveSlots[i][j].id = gSaveIds[i];` (instead of `*(s32 *)&gSaveSlots[i][j]`) keeps `loop.c` from hoisting `&gSaveSlots` to `$fp`, freeing `$fp` for `&sysSaveRead` (`0x0($fp)` and `-0x4($fp)`); together with `for (k = 0, n = 0xD90; k < n; k++)` (as in `Save_CreateOnPak`), this closes **194/194 exact**.
- **Bytes recovered:** +776 B.

## Cup_SetupRace (unit_53B30, 508 B / 127 instr, frame 0x38) — NON_MATCHING 126/127 — 2026-11-26
- **REA:** `procedure_pseudo_code` confirmed `local_28`/`local_20` and the `else` loop with `&D_80123F60 + uVar2 * 0x2c + D_80123EC1 * 4` (no extra insight: 1-scheduling-position residual).
- **Hypotheses tried:** `ofs` variants, flat/volatile `D_80123EC1`, `do { } while (0)`, `do-while`, `register` and `decomp-permuter` 25 s; `subu $v1, $v1, $a0` at `0x1B0` vs `0x1A8` persists. No changes in `src/unit_53B30.c`.
- **Bytes recovered:** 0 official B.

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 382/382 masked (377/382 exact) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); no extra insight (pure stack-offset residual).
- **Diagnosis:** Confirmed that the session cap without progress on `turbos`'s `0x37($sp)` vs `0x1F($sp)` offset has been reached; frozen as `NON_MATCHING` with no changes in `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

## Coll_SyncObjects (unit_39C90, 1216 B / 304 instr, frame 0x30) — NON_MATCHING 277/304 — 2026-11-26
- **REA:** `procedure_pseudo_code` and `callers` (`Coll_Update`); confirmed both vertex-transform expansions (`!b->asleep` branch and `type == 2` branch), `m[12]` on stack and loop `do { ... } while (bVar9 < *(byte *)(o + 0x48))`.
- **Hypotheses tried:** Reordering `src`/`dst`/`i` before and inside `for`, macros, inline helpers, `Mat34_`, `if/do-while` and declaration permutation; loading `src`/`dst` before `m[0..11]` matches size (`1216/1216 B` with `nop` at `0x4C`) but shifts loads to `0x78`/`0x80` (274/304). No changes in `src/unit_39C90.c`.
- **Bytes recovered:** 0 official B.

**Session 61 result:** 1 exact match (`Save_ReadAll` **+776 B** in `src/unit_50510.c`); **objdiff 91.25 % (504,372 / 552,756 B, 1,838 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 62 (2026-11-26)

## Mesh_GetMaterialList (unit_19D40, 392 B / 98 instr, frame 0x0) — exact MATCH — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Fx_ShatterMesh`), `callees` (`[]`); confirmed `switch (*p >> 4)` structure (cases `0..12`), `sub->count` loop and trailing fill `out[count..max-1]`.
- **Winning hypothesis:** Unifying `u32 m;` at function scope (shared across both loops) and separating each `case 0:`..`case 12:` with its own `p += ...; break;` (before `jump2` merges identical tails) raises `p`'s ref count above `m` in `global-alloc`, assigning `$t0` to `p`, `$t1` to `m` in both loops and `$t0` to `out + count` in the submesh loop (**98/98 exact**; `SubMeshMat_` avoids collision with `SubMesh_` in `unit_19D40.c`).
- **Bytes recovered:** +392 B.

## Coll_SyncObjects (unit_39C90, 1216 B / 304 instr, frame 0x30) — exact MATCH — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Update`), `callees` (`[]`); confirmed both inlined vertex-transform expansions (`!b->asleep` branch and `type == 2` branch), `m[12]` on stack and `*(byte *)(o + 0x48)` access.
- **Winning hypothesis:** Replacing `static inline void TransformShape_` with `#define TRANSFORM_SHAPE_(sp) { ... }` **without** `do { ... } while (0)` (avoids `NOTE_INSN_LOOP_BEG`/`END` in GCC 2.7.2) and sharing `s`, `m[12]`, `i`, `src`, `dst` at function scope fixes `sltu $v0, $v1, $v0`, the `nop` at `0x4C` and the full `$a2/$a3/$t0/$t1/$t2/$t3` allocation in both loops (**304/304 exact**).
- **Bytes recovered:** +1,216 B.

## Race_ReadPlayerControls (unit_2C6A0, 844 B / 211 instr, frame 0x30) — NON_MATCHING 194/211 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Race_Update`), `callees` (`Car_Get`, `RaceCam_SetFlag4A`, `Hud_SetVisible`); confirmed the double `< 0.0f` clamp check and the formula `((t * (D_80138D72 - D_80138D41) + D_80138D41) / 100.0f) * yaw`.
- **Hypotheses tried:** Reordering `a`/`b`, ternaries, `if/else if`, `goto`, `static inline LerpClamp`/`Clamp`, `c->yaw *= ...` and `decomp-permuter` (25 s); `greg` shows `b` (`reg 108`) gets `preferences: 32` (`$f0`) from `sub.s`, pushing `1.0f` to `$f6`, and the second clamp branch does not become `bc1tl`. No changes in `src/unit_2C6A0.c`.
- **Bytes recovered:** 0 official B.

**Session 62 result:** 2 exact matches (`Mesh_GetMaterialList` **+392 B**, `Coll_SyncObjects` **+1,216 B**; **+1,608 B**); **objdiff 91.54 % (505,980 / 552,756 B, 1,840 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 63 (2026-11-26)

## Coll_ProbeWheels (unit_39C90, 4244 B / 1061 instr, frame 0x400) — NON_MATCHING 887/1061 (improved from 835/1061) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (`[]`); confirmed `p0 = q0*t + q2*s`, exact stack layout (`local_3f0[216]`, `afStack_318..afStack_168`) and offset `local_6c = local_3f0 + id*0x18` for `wheelRad` (`+600`).
- **Hypotheses tried:** Changing `p0` to `q0*t + q2*s` and `p1` to `q3*s + q1*t` raises the match from `835/1061` to **887/1061** (+52 words, `0x200..0x3F0` and `0x548..0xA20` structurally exact). `-dL` dump (`loop.c`) confirms the root cause of the remaining residual (`0x3F0` vs `0x400` frame): in Pass 2's `rn` loop (399 insns) and `node` loop (416 insns), `loop.c` exhausts `threshold` 1 instruction before hoisting `id*12` (`regno 568`) and `$sp+0x10` (`regno 1196`), keeping `($sp+0x10)+id*24` in `$s7` instead of spilling to `0x394($sp)` and freeing `$s7` as a reload register across all 4 passes.
- **Bytes recovered:** 0 official B.

## Mesh_BuildDisplayList (unit_19D40, 2708 B / 677 instr, frame 0x58) — NON_MATCHING 591/677 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`SceneNode_PrepareMaterial`, `SceneNode_DrawMesh`, `ModelData_SetVariant`, `ModelData_Draw`), `callees` (`Gfx_LoadTexture`); confirmed the 13 cases and use of `curTex` (`iVar10`) only in `case 3` and `case 12`.
- **Diagnosis:** Remapping `$s0..$s6` confirms all 677/677 instructions are 100 % identical except for `curTex`'s rotation (`$s0` in target vs `$s6` in GCC 2.7.2, `15 refs / 706 insns` vs `p+3` with `89 refs / 684 insns`); type variants (`u16`/`s16`/`s32`), `register`, `case 3` expression and loop form did not move `curTex` to `$s0`. No changes in `src/unit_19D40.c`.
- **Bytes recovered:** 0 official B.

## Hud_DrawSlideFromLeft / Hud_DrawSlideFromRight (unit_49CF0, 452 B / 440 B, frame 0x40) — NON_MATCHING 84/113 and 80/110 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawTrickPopup`), `callees` (`Font_GetKerning`); confirmed loop flow, indirect `svcFontDrawChar`/`svcFontGetCharWidth` calls and final `e->x` adjustment.
- **Diagnosis:** `-df`/`-dg` confirms that in `global_alloc` `e` (`reg 73`, 24 refs / 126 insns) beats `s` (`reg 72`, 14 refs / 71 insns), assigning `$s1` to `e` and `$s2` to `s` opposite to target (and the extra 8 B frame corresponds to unused `0x18..0x1F($sp)`). No changes in `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

**Session 63 result:** 0 exact matches, structural `NON_MATCHING` improvement in `Coll_ProbeWheels` (`835/1061` → **887/1061**, +52 words); **objdiff 91.54 % (505,980 / 552,756 B, 1,840 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 64 (2026-11-26)

## Hud_DrawSlideFromLeft (unit_49CF0, 452 B / 113 instr, frame 0x40) — exact MATCH — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawTrickPopup`), `callees` (`Font_GetKerning`); confirmed the `*s` loop, both branches into `svcFontGetCharWidth` (`LAB_800aaad8`), `svcFontDrawChar` and final `e->x` adjustment.
- **Winning hypothesis:** Splitting `if ((s16)x >= e->x0 && (u8)c % mod == 0)` into nested `if`s with `svcFontGetCharWidth(0, *s)` in both `else`s gives `s` the extra reference before `jump2` needed to win `$s1` over `e` (`$s2`); copying `u8 *s = arg0; u8 c = cnt;` fixes the prologue (`sw $s2`/`$s1` and `addu $s3, $a3, $zero` at `0x2C`); `-e->gap + Font_GetKerning(...)` + `while (0) {}` closes the `lbu 0xE($s2)`/`subu`/`lbu 0($s1)` order (**113/113 exact**).
- **Bytes recovered:** +452 B.

## Hud_DrawSlideFromRight (unit_49CF0, 440 B / 110 instr, frame 0x40) — exact MATCH — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawTrickPopup`), `callees` (`Font_GetKerning`); confirmed identical loop structure to `Hud_DrawSlideFromLeft` and final `e->x = ... - ...` adjustment.
- **Winning hypothesis:** Same pattern as `Hud_DrawSlideFromLeft`: nested `if` with double `svcFontGetCharWidth`, `u8 c = cnt;`, `-e->gap + Font_GetKerning(...)` and `while (0) {}` barrier (**110/110 exact**).
- **Bytes recovered:** +440 B.

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x58) — NON_MATCHING 324/326 (improved from 318/326) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`); confirmed the 4 stages (`strcmp`, unscramble, sum+checksum, 5-bit unpack with `D_80123D2C` and `gUnlockBitMap`).
- **Hypotheses tried:** Extracting `static inline u8 Password_Wrap32_(s32 d) { if (d >= 0) return d; return d + 32; }` closes `bnel` (`0x2B8`), `bltz` (`0x2DC`) and `addiu $v0, $v1, 0x20` (`0x2F4`), raising `318/326` to **324/326** (1304/1304 B). 2-word residual: `andi $v0, $v0, 0xFF` at `0x2CC` (before `sb D_80123D2C`) vs `0x2D4` (after), and `andi $a3, $v0, 0xFF` in delay slot `0x2E8` vs `addu $v0, $v1, $zero`. Saved under `#ifdef NON_MATCHING` in `src/unit_50510.c`.
- **Bytes recovered:** 0 official B.

## Mesh_BuildDisplayList (unit_19D40, 2708 B / 677 instr, frame 0x58) — NON_MATCHING 591/677 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`SceneNode_PrepareMaterial`, `SceneNode_DrawMesh`, `ModelData_SetVariant`, `ModelData_Draw`), `callees` (`Gfx_LoadTexture`); no new insight (pure register rotation residual).
- **Diagnosis:** `-df`/`-dg` confirms `curTex` (`reg 78`, 15 uses / 706 insns) ranks 7th in `allocno_compare` (`$s6`) vs `p+3` (`reg 582`, 89 uses / 684 insns, `$s0`); loop variants (`for`/`while`), `register`, types and declaration order do not alter the `$s0..$s6` rotation. No changes in `src/unit_19D40.c`.
- **Bytes recovered:** 0 official B.

**Session 64 result:** 2 exact matches (`Hud_DrawSlideFromLeft` **+452 B**, `Hud_DrawSlideFromRight` **+440 B**; **+892 B**) + `NON_MATCHING` improvement in `Password_Decode` (`318/326` → **324/326**); **objdiff 91.70 % (506,872 / 552,756 B, 1,842 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 65 (2026-11-26)

## Coll_PointsVsWorld (unit_39C90, 5232 B / 1308 instr, frame 0x288) — NON_MATCHING 1258/1308 (improved from 969/1311) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (`gcc2_compiled.`); confirmed the 4-wall loop with `pfVar11 == local_1b0` (`k == 0`) and indexed accesses `uVar22` / `pfVar21`.
- **Hypotheses tried:** Removing `do { ... } while (0)` from `VEC3_SCALE_M` and `CHECK_WALL_PVW` (+169 words), sharing `i`, `Vec3f *vp` and `ContactPvw_ *c` across both loops, swapping operands in `Vec3_Cross_P_` (`b->y * a->z`, `b->x * a->z`, `b->x * a->y`), using `if (k != 0)` and direct dot product `wn.x * wnorm[k].x + ...` raises `969/1311` (5244 B) to **1258/1308 (exact 5232/5232 B, +289 words)**. 50-word residual: `startVert` (`$fp`) ↔ `roomIdx` (`$t4`) swap, `$fv0/$fv1` in `pl.n.y` (13w) and `$ft1/$ft3` in `vrot2` (19w). Saved under `#ifdef NON_MATCHING` in `src/unit_39C90.c`.
- **Bytes recovered:** 0 official B.

## Coll_BoxCornersVsWorld (unit_39C90, 6472 B / 1618 instr, frame 0x278) — NON_MATCHING 1481/1618 (improved from 992/1618) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (`gcc2_compiled.`); confirmed the 4-wall loop (`local_1b0`, `pfVar11 == local_1b0`), `s32 pd0s/pd1s` (`lh`) and structure of the 2 loops over `gCollPathCars`.
- **Hypotheses tried:** Removing `do { ... } while (0)` from `VEC3_SCALE_M` and `CHECK_WALL_BCW` (+322 words), changing `pd0s`/`pd1s` to `s32` (+68), sharing `ContactBcw_ *c` (+6) and replacing the `do-while (wnp)` loop with `for (k = 0; k < 4; k++)` using direct dot products on `wnorm[k]` + `if (k != 0)` raises `992/1618` (6408 B) to **1481/1618 (exact 6472/6472 B, +489 words)**; `0x0000..0x04C4` and `0x058C..0x0E0C` match 100 % (with `&wnorm[0]` in `$s6`, `shape` in `$s7` and `4096.0f` in `$fp`). Residual (137 words): FPR allocation in `vrot1`/`vrot2` and `CHECK_WALL_BCW`. Saved under `#ifdef NON_MATCHING` in `src/unit_39C90.c`.
- **Bytes recovered:** 0 official B.

## Coll_ProbeWheels (unit_39C90, 4244 B / 1061 instr, frame 0x400) — NON_MATCHING 887/1061 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (`gcc2_compiled.`); confirmed the 4 passes over `gCollRacers`, `dotN` calculation with `carUp[id]` (`afStack_168 + uVar39 * 3`) and hoisting of `uVar39 * 3` / `uVar39 * 0xc`.
- **Diagnosis:** Introducing `static inline f32 DotPW_(Vec3f *a, Vec3f *b)` in `carUp[id] * tmp` matches exact size (`4244/4244 B`), achieves 100 % in Pass 1 (`0x000..0x144`) and hoists `&carUp[0]` at `0x178`, but drops 1 word (`886/1061`) as `rn` lands in `$t8` instead of `$fp`; `register`/declaration/`up = &carUp[id]` variants do not exceed `887/1061`. No changes in `src/unit_39C90.c`.
- **Bytes recovered:** 0 official B.

**Session 65 result:** 0 exact matches, major `NON_MATCHING` structural improvements in `src/unit_39C90.c` (`Coll_PointsVsWorld` `969/1311` → **1258/1308**, exact 5232/5232 B; `Coll_BoxCornersVsWorld` `992/1618` → **1481/1618**, exact 6472/6472 B; +778 exact words accumulated); **objdiff 91.70 % (506,872 / 552,756 B, 1,842 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 66 (2026-11-26)

## Coll_PointsVsWorld (unit_39C90, 5232 B / 1308 instr, frame 0x288) — exact MATCH 1308/1308 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (`gcc2_compiled.`); no structural changes (pure register-allocation and CSE residual).
- **Winning hypothesis:** (1) Assigning `dist = Vec3_Dot_P_(&objRel, &pl.n) + pl.d; if (dist < obj->radius)` moves `dot + pl.d` to `global_alloc` (`$fa1`) and closes the 13 words at `0x194..0x20C`; (2) introducing shared `f32 vn;` between Loop 1 and Loop 2 (`vn = ...; if (vn < 0.0f)`) closes the 19 words of `vrot2` (`0x1190..0x1254`); (3) reusing `j` instead of `k` in `for (j = 0; j < 4; j++)` matches `reg_n_sets(j) == 4` in `cse.c`, keeping `sltu $v0, $t2, $v0` (`0x22C`), dropping `REG_N_REFS(startVert)` below `roomIdx` and swapping `$fp`↔`$t4` (**1308/1308 exact**). Integrated in `src/unit_39C90.c` (no `TODO(match-debt)`).
- **Bytes recovered:** **+5,232** official B.

## Coll_BoxCornersVsWorld (unit_39C90, 6472 B / 1618 instr, frame 0x278) — NON_MATCHING 1566/1618 (improved from 1481/1618) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (`gcc2_compiled.`); no new insight (pure FPR allocation residual).
- **Hypotheses tried:** Sharing `f32 vn;` between Loop 1 and Loop 2 closes 100 % of both `vrot1`/`vrot2` blocks (+49 words → `1530/1618`); extracting `static inline f32 SubAbs_B_(f32 d, f32 p)` and assigning the last step directly (`wd[idx] = SubAbs_B_(d, Vec3_Dot_B_(&wn, &ax2))`) closes 100 % of `ax1`, `ax2` and `0xF1C..0xF24` (+36 words → **1566/1618**, exact 6472/6472 B). Residual (52 words): solely the same 13 words × 4 walls of local FPR permutation (`$f6/$f8/$f2/$f4`) in `ax0` of `CHECK_WALL_BCW`. Updated under `#ifdef NON_MATCHING` in `src/unit_39C90.c`.
- **Bytes recovered:** 0 official B.

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x58) — NON_MATCHING 324/326 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`); no new insight (2-instruction residual in `Password_DecodeChar_`/`Password_Wrap32_`).
- **Diagnosis:** Tried type variants (`u8 v`, `s32` in `Password_FindChar_`/`Password_Wrap32_`, CSE via `D_80123D2C`, ternary/variable `res` in `Password_Wrap32_`, `u8 val`): `u8 v` or `s32 Password_FindChar_` collapses the `j .L800B0D20` trampoline (drops to `310/326`) and the rest stay at `324/326`. No changes in `src/unit_50510.c`.
- **Bytes recovered:** 0 official B.

**Session 66 result:** 1 large exact match (`Coll_PointsVsWorld` **+5,232 B**, 1308/1308) + `NON_MATCHING` improvement in `Coll_BoxCornersVsWorld` (`1481/1618` → **1566/1618**, +85 words); **objdiff 92.65 % (512,104 / 552,756 B, 1,843 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 67 (2026-11-26)

## Coll_BoxCornersVsWorld (unit_39C90, 6472 B / 1618 instr, frame 0x278) — exact MATCH 1618/1618 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (`gcc2_compiled.`); confirmed the 4 wall blocks and the 3 axes `ax0..ax2` on `wd[idx]`.
- **Winning hypothesis:** Removing local temporary `f32 d;` in `CHECK_WALL_BCW` and assigning directly `wd[idx] = Vec3_Dot_B_(&wn, &wv); wd[idx] = SubAbs_B_(wd[idx], Vec3_Dot_B_(&wn, &ax0)); ...` resolves the local FPR permutation (`$f6/$f8/$f2/$f4`) in `ax0` across all 4 walls and closes the 52 residual words (**1618/1618 exact**, `6472/6472 B`). Integrated in `src/unit_39C90.c` (no `TODO(match-debt)`).
- **Bytes recovered:** **+6,472** official B.

## Coll_ProbeWheels (unit_39C90, 4244 B / 1061 instr, frame 0x400) — NON_MATCHING 899/1061 (improved from 887/1061) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (`gcc2_compiled.`); confirmed the 4 passes over `gCollRacers` and `carUp[id]` access with hoisted pointer.
- **Hypotheses tried:** Combining `static inline f32 DotPW_(&carUp[id], &tmp)` in Pass 2 with `dist = rel.x * pl.n.x + rel.y * pl.n.y + rel.z * pl.n.z + pl.d; if (dist < o->b.rad)` in Pass 3 matches exact size (`4244/4244 B`) and gains +12 words (`887/1061` → **899/1061**); `Vec3_*` variants in Pass 2 do not cross `loop.c`'s hoisting threshold for `0x3F0` vs `0x400`. Updated under `#ifdef NON_MATCHING` in `src/unit_39C90.c`.
- **Bytes recovered:** 0 official B.

## Ai_Step (unit_22440, 13120 B / 3280 instr, frame 0x3C8) — NON_MATCHING 2512/3280 (initial draft) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Ai_Update`), `callees` (`Bld_StepRacer`, `Mtx3_Orthonormalize`, `Car_StartCrash`, `RaceClock_Get`, `cosf`, `sinf`); recovered all 21 loops over `gAi[6]` (stride `0x2A8`), all `SlotAi_`/`TrkAi_` offsets and the `u32 dtMs` parameter.
- **Progress:** Full draft under `#ifdef NON_MATCHING` in `src/unit_22440.c` with function-scoped `SlotAi_ *ai` + `Car *car` (**2512/3280 words**, `12712/13120 B`, exact frame `0x3C8`). Loops 7–10 and 20 already nearly 100 %; residual delta (-408 B) concentrated in Loop 3 (`Bld_StepRacer`/branches), Loops 13–14 (smoothing/base) and Loops 17–19 (roll/stunts).
- **Bytes recovered:** 0 official B.

**Session 67 result:** 1 large exact match (`Coll_BoxCornersVsWorld` **+6,472 B**, 1618/1618) + `NON_MATCHING` progress on `Coll_ProbeWheels` (`887/1061` → **899/1061**, exact 4244/4244 B) and initial draft of `Ai_Step` (**2512/3280**, exact frame `0x3C8`); **objdiff 93.82 % (518,576 / 552,756 B, 1,844 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 68 (2026-11-26)

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 377/382 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); no new insight (pure stack-slot ordering residual).
- **Diagnosis:** Confirmed by isolating `Hud_DrawTurbos` that without `u8 buf[24]` the `turbos` spill lands at exact `0x1F($sp)` (with `$s0` at `0x28($sp)` and `-0x50` frame), whereas any `buf[24]` in `expand` shifts both `$s0` (`0x40`) and `turbos` (`0x37`) by `+0x18`; `volatile u8 turbos` breaks optimizations (`339/389`). No changes in `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

## Cup_SetupRace (unit_53B30, 508 B / 127 instr, frame 0x38) — NON_MATCHING 126/127 — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`[]`), `callees` (`[]`); no new insight (1 scheduling instruction residual `subu $v1, $v1, $a0` at `0x1A8` vs `0x1B0`).
- **Diagnosis:** Tried 14 variants on the `else` loop (direct indexing, `u32`/inline `ofs`, swapping `CupSetup_AddOff_` parameters, reordering with `used[r] = 1` and `lp` pointer); all stay at `126/127` or drop to `106-113/127`. No changes in `src/unit_53B30.c`.
- **Bytes recovered:** 0 official B.

## Ai_Step (unit_22440, 13120 B / 3280 instr, frame 0x3C8) — NON_MATCHING 3037/3280 (improved from 2512/3280) — 2026-11-26
- **REA:** `procedure_pseudo_code`, `callers` (`Ai_Update`), `callees` (`Bld_StepRacer`, `Mtx3_Orthonormalize`, `Car_StartCrash`, `RaceClock_Get`, `cosf`); confirmed the 21-loop structure over `gAi[6]` and the branch, smoothing, roll-matrix and stunt blocks.
- **Progress:** Direct access to global `gAi[i]` (with `extern Slot85_ gAi[];` under `#ifndef NON_MATCHING`), exact signature `u8 Bld_StepRacer(..., PlaneAi_)` (16 B 4th arg, aligns the entire stack), `AiCfg_` struct for `D_80138D51..D_80138D57`, inline ternary `FABS_` macro in Loops 4 and 13, `< 0.0f || > 0.0f` in Loop 14, inverted branches in Loops 4/13/18/20, `u8 willCrash` + `if (rate != 0.0f)` per branch in Loop 18, two-step `proj` in Loop 6, unrolled `rollM`/`skewM` and `continue;` in `else` of Loop 21. Up **+525 words** (`2512/3280` → **3037/3280**, `13072/13120 B`, delta `-48 B`). Loops 1–2, 5–16 and 20–21 practically at 100 %. Updated under `#ifdef NON_MATCHING` in `src/unit_22440.c`.
- **Bytes recovered:** 0 official B.

**Session 68 result:** major `NON_MATCHING` progress in `Ai_Step` (`2512/3280` → **3037/3280**, +525 words, `13072/13120 B`, delta `-48 B`) + unchanged diagnoses in `Hud_DrawTurbos` (`377/382`) and `Cup_SetupRace` (`126/127`); **objdiff 93.82 % (518,576 / 552,756 B, 1,844 / 1,910 functions, 187 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 69 (2026-12-01)

## Cup_SetupRace (unit_53B30, 508 B / 127 instr, frame 0x38) — exact MATCH (was NON_MATCHING 126/127)
- **REA:** not re-queried (sessions 59–68 already confirmed the layout: `&D_80123F60 + race * 4 + i * 0x2C`); the clue came from GCC's own `-dS`/`-dR` dumps.
- **Diagnosis:** in sched1 the `lbu D_80123EC1` (insn 268) and `sll` (257) tie at priority `7f000001` and the higher LUID goes last; the load's consumer `sll race,2` (271) is placed at T-8 because `la D_80123F60` (273) has a higher LUID and wins T-7. sched2 then keeps `lbu` before `subu`.
- **Winning hypothesis:** `p = CupSetup_AddOff_((u8 *)D_80123F60, race * sizeof(s32)); *(s32 *)CupSetup_AddOff_(p, ofs) = 0;`: the inline copies the base into its parameter first, so `la` precedes the race load in RTL, the tie flips and `subu` lands at 0x1A8 (**127/127**).
- **Bytes recovered:** +508 B.

**Session 69 result:** 1 exact match (`Cup_SetupRace` **+508 B**); **objdiff 93.91 % (519,084 / 552,756 B, 1,845 / 1,910 functions, 188 / 221 complete units)**. Verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

## n_alFxPull (unit_74AB0, 784 B / 196 instr, frame 0x60) — exact MATCH (was NON_MATCHING 195/196)
- **REA:** not queried; the clue came from `tools/ultralib/src/audio/reverb.c` (`alFxPull`) and the `-dS` dump.
- **Diagnosis:** sched1 boosts single-set copies (`_a = ptr`, birthing → `7f000001`), but the hard-coded constants were two insns (`lui` + `ior`) and never boosted, so `w0` was placed before `_a`.
- **Winning hypothesis:** follow the libultra source: constant locals `input = 0x7C0; output = 0x930;`, swapped `buff1`/`buff2` in the loop, and a plain `aDMEMMove(ptr++, output, 0x7C0, 184 << 1);`. CSE folds `output` into one `set`, which flips the order (**196/196**); the old `do {} while (0)` barrier is gone.
- **Bytes recovered:** +784 B.

## Race_ReadPlayerControls (unit_2C6A0, 844 B / 211 instr, frame 0x30) — NON_MATCHING 194/211 (unchanged)
- **REA:** not re-queried (no new data); diagnosis from `-dg`/`-dl` (`.scratch/s69/rp/g.txt`).
- **Diagnosis:** `b` (pseudo 110) is the first operand of `sub.s` (`b - a`) whose result is local-allocated to `$f0`, so it prefers `$f0`; global.c then keeps `1.0f` (pseudo 118, allocated earlier) off `$f0` (`regs_someone_prefers`) and it lands in `$f6`. The `bc1tl` conversions of the 2nd/3rd clamp branches follow from that register choice.
- **Hypotheses tried (7, no improvement over 21 diffs):** `t * (b - a) + a` (fixes the `add.s` operand order, same count), `(b - a) * t + a`, `c->yaw *= ...`, `c->yaw * (...)`, ternary clamp, `f32 one = 1.0f`, `b -= a`. Permuter 15 min: the only better score (425) changes the logic (`t = 1.0f; t = 0.0f;`), discarded.
- **Bytes recovered:** 0 B. Frozen (variant limit).

**Session 69 result (final):** 2 exact matches (`Cup_SetupRace` +508 B, `n_alFxPull` +784 B); **objdiff 94.05 % (519,868 / 552,756 B, 1,846 / 1,910 functions, 189 / 221 complete units)**. Verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 70 (2026-12-01)

## Race_ReadPlayerControls (unit_2C6A0, 844 B / 211 instr, frame 0x30) — NON_MATCHING 200/211 (was 194/211)
- **REA:** not re-queried; diagnosis from the target branch shape and `-dg`/`-dl` dumps (`.scratch/s70/g1.greg`).
- **Diagnosis:** in the ROM all three clamp checks are `bc1tl .L1EC` with the `mov.s` stolen into the delay slot, and the no-clamp path ends in `j .L1F0` with `sub.s` (b - a) in its slot. That only happens when the arms are out of line (checks first, `goto done`, then `t = 0 / 1 / 0` blocks); reorg then steals each arm into its branch. With the arms inline (`if / else if`), the 2nd check stays `bc1f` + `j` and the 3rd becomes `bc1fl`.
- **Partial winning hypothesis:** checks with `goto zero / one / zero2; goto done;` and the arms after them (**197/211**, all branch words now match). Residual (14 words): FP registers only. `b - a` is local-allocated to `$f0`, so `b` prefers `$f0`, `1.0f` avoids it and lands in `$f6`; the ROM has `1.0f`=`$f0`, `a`=`$f6`, `b`=`$f8`, and the final `div.s` result in `$f2`.
- **Hypotheses tried without improvement (~20):** MIN/MAX and ternary clamps (186–189), `static inline Clamp01` with returns (194, inline arms), `do/while(0)`, `for(;;)`, `while(1)` with `break` (188), `else goto done` (194), shared `zero` arm (192–193; `1.0f` moves to `$f4`), `b - a` computed per arm into `d` (191, `d` becomes global and `t` takes `$f0`), `static inline Lerp`/`LerpClamp` (197, same registers), `t = t*(b-a)+a`, `c->yaw *= ...`, block-scoped `k` (196–197). Permuter 20 min on the 197 base: two of its best outputs (score 65) use an uninitialised `new_var` for `1.0f` (logic change, discarded); the third wraps everything from the 2nd check to the final store in `do { ... } while (0)`, which gives **200/211** (`a` now in `$f6`; `1.0f` still `$f8`, `b` `$f0`).
- **Bytes recovered:** 0 B. Draft: `.scratch/s70/race_readplayercontrols_200.c`; `src/unit_2C6A0.c` updated under `#ifdef NON_MATCHING` (TODO(match-debt) for the goto layout and the `do/while (0)` block).

# Session 71 (2026-12-01)

## Race_ReadPlayerControls (unit_2C6A0, 844 B / 211 instr, frame 0x30) — NON_MATCHING 203/211 (was 200/211)
- **Diagnosis:** in the ROM the final `div.s` writes `$f2` (not tied to its dying first operand), so its result is a global pseudo, not an expression temp. Permuter (20 min on the 200 base) found `c->yaw = (lim = ... / 100.0f) * c->yaw` (201); the ROM register is `t`'s (`$f2`).
- **Partial winning hypothesis:** `t = (t * (b - a) + a) / 100.0f; c->yaw = t * c->yaw;` → **203/211**, the tail matches. Residual (8 words): `1.0f` in `$f8` instead of `$f0`, `b` in `$f0` instead of `$f8`. `-dg`: `b` gets a `$f0` preference (it follows whichever byte is loaded second, into `$v0`; swapping the loads moves it to `a`); since `1.0f` has no preference of its own, `prune_preferences` keeps it off `$f0`.
- **Hypotheses tried without improvement:** `c->yaw * (...)`, `c->yaw *=`, `s`/block-scoped `k` for the lerp or the div (194–200), `b -= a` (195), `lim = b - a` / `t * (lim = b - a)` (202), split `t = t * (b - a)` (199), swapped or late `a`/`b` loads (198–202), `f32 one = 1.0f` (203), reusing `s` for `1.0f` (189). Permuter 20 min on the 203 base: the only better output (score 40) changes the logic (`b = 1.0f` in an arm), discarded.
- **Bytes recovered:** 0 B. Draft: `.scratch/s71/race_readplayercontrols_203.c`; `src/unit_2C6A0.c` updated under `#ifdef NON_MATCHING`.

# Session 72 (2026-12-01)

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x58) — NON_MATCHING 324/326 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`); confirmed the 4 stages with no new structural insight (2-word residual: `andi 0xFF` vs `sb D_80123D2C` order and `addu $v0, $v1, $zero` delay slot at `0x2E8`).
- **Diagnosis:** 14 variants on `Password_FindChar_` (`s32` vs `u8`), `Password_DecodeChar_` (direct inline, `u8 v`, `s32 prev`) and `Password_Wrap32_` (`s32`, ternary, `d < 0`, 2 args) stay at `324/326` or drop to `310–322/326`. Frozen.
- **Bytes recovered:** 0 official B.

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 377/382 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); no new insight.
- **Diagnosis:** Probing `buf[0..8]` and `-dr`/`-dl`/`-dg` dumps confirm that without `buf`, `vars=16` and `turbos` lands at `0x1F($sp)`, whereas any `buf[>=2]` in `expand` shifts `turbos` to `0x37($sp)` and `volatile u8 turbos` lands at `0x18($sp)` (`339/389`). Frozen (session limit).
- **Bytes recovered:** 0 official B.

## Mesh_BuildDisplayList (unit_19D40, 2708 B / 677 instr, frame 0x58) — NON_MATCHING 591/677 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers`, `callees` (`Gfx_LoadTexture`); no new insight (pure `$s0..$s6` rotation).
- **Diagnosis:** `-df`/`-dg` confirms the relative order `p+3 > p > v2 > v1 > v0 > 0xE200001C > mesh` matches target and only `curTex` (`15 refs / 706 insns`, pri 637 vs 7807 for `p+3`) jumps to `$s0`; `register`, `u16` and inline expression do not alter the rotation. Frozen (session limit).
- **Bytes recovered:** 0 official B.

## Ai_Step (unit_22440, 13120 B / 3280 instr, frame 0x3C8) — NON_MATCHING 3257/3280 (improved from 3037/3280)
- **REA:** `procedure_pseudo_code`, `callers` (`Ai_Update`), `callees` (`Mtx3_Orthonormalize`, `Bld_StepRacer`, `Car_StartCrash`, `RaceClock_Get`, `cosf`); confirmed `steer` clamp order (`0.5235984` before `-0.5235984`), wheel loop with `0x1B0` base pointer and unsigned `gAiPhysicsCarCount` (`u8`).
- **Progress (+220 words, exact size `13120/13120 B`):** row-by-row `rollM` rotation in Loop 17 (+86w), chained `= 0.0f` assignment in `rollM`/`skewM` (+37w), `ang` division and `c, c, s, -s` order in Loop 19 (+13w), `{ u32 two = 2; axis = Ai_Rand_Step_(two) * 2; }` + separate zeroing in Loop 18 (+25w), two `{ f32 inv = ...; }` blocks in Loop 16 (+11w), `ai->car->state == 1` in Loop 12, `t1 + ai->angVel` in Loop 11, `switch (ai->ctlTimer)` in Loop 4, `s32 cap = 255; if (totalWeight <= 255) cap = totalWeight;` + `numFree`/`totalWeight` order in Loop 3, `rp = &car->points[0].rate` pointer + `spd` hoist in Loop 20, and `extern u8 gAiPhysicsCarCount`. Residual of **23 words** (99.30 %): 1w sched at `0x594`, 7w hoist `D_80138D51.b0` at `0x748/0x978`, 9w `$s5/$s6` swap in Loop 18, and 3w sched (`0xAE8`, `0x2D90`, `0x32AC`). Saved under `#ifdef NON_MATCHING` in `src/unit_22440.c`.
- **Bytes recovered:** 0 official B.

# Session 73 (2026-12-01)

## Ai_Step (unit_22440, 13120 B / 3280 instr, frame 0x3C8) — NON_MATCHING 3270/3280 (improved from 3257/3280)
- **REA:** `procedure_pseudo_code`, `callers` (`Ai_Update`), `callees` (`Mtx3_Orthonormalize`, `Bld_StepRacer`, `Car_StartCrash`, `RaceClock_Get`, `cosf`) in a single batch query with `Coll_ProbeWheels`; no new structural insight on the 7 remaining spots (all expansion/scheduling/regalloc).
- **Progress (+13 words, 99.70 %, exact `13120/13120 B`):** closed 5 of the 7 residual spots: (1) `rem = 255 - totalWeight` before loop `j` in Loop 3 (`0x594/0x59C`), (2) `MIN`/`MAX` macro-style expansion of `D_80138D51.b0` in Loop 4 triggers `addiu $t0, $a2, -1` hoist (`0x748..0xA78`, +9w), (3) `ai->blk.c < ai->latPos` at `0xAE8`, (4) `if (j < car->nPoints) { f32 *rp = ...; do { ... } while (...); }` in Loop 20 (`0x3084..0x3094`, +2w), (5) `ai->minRubber > ai->curRubber` at `0x32AC`. Residual of **10 words** (only 2 spots): `$s5/$s6` swap in Loop 18 (9w, `-df`/`-dg` confirms `reg 2617` (`1`, 11 refs / 172 insns) > `reg 3224` (`i*0x2A8`, 7 refs / 164 insns) with identical conflict set) and 1w sched in Loop 19 (`& 4`, `0x2D90/0x2D94`: exhaustive 24-order permutation confirms moving `s` before the second `c` removes `mov.s $fv1, $fv0`). Saved under `#ifdef NON_MATCHING` in `src/unit_22440.c`.
- **Bytes recovered:** 0 official B.

## Coll_ProbeWheels (unit_39C90, 4244 B / 1061 instr, frame 0x400) — NON_MATCHING 899/1061 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (indirect `sqrtf`); showed `dotN` order and `local_3f0[216]` + stack array layout (`0x10..0x2CF`).
- **Diagnosis (`-dL`):** in Pass 2 (`Loop 319..1281`, 399 insns), `loop.c` moves 5 invariants (`4096.0f`, `1.0f`, `0.01f`, `id<<1`, `id*3`) and marks `Insn 2844` (`id*12`, `life 253`, `savings 1`) as `not desirable`, while `Insn 1090` (`&carUp[id]`) stays `consec 1`, preventing `$sp+0x298` from leaving the `rn`/`node` loop (`0x3F0` vs `0x400` frame). 6 variants tried (inline `dotN` 900/1061 but `-16 B`, `dist` inside `if (dotN > 0.9f)` 859, local `up` 803–838, removing `tmp` 633, `DotPW_` swap/by-val 796–895) without beating the `899/1061` base (`4244/4244 B`). Frozen.
- **Bytes recovered:** 0 official B.

# Session 74 (2026-12-01)

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x58) — NON_MATCHING 324/326 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`); no new structural insight (2-word residual at `0x2CC`/`0x2D4` and `0x2E8`).
- **Diagnosis (`-da` + `decomp-permuter`):** (1) `sched1` flips `sb D_80123D2C` before `andi $v0, 0xFF` if `sb` does not depend on `andi` (confirmed with `q1_goto_u8`), but in `combine` a `Password_FindChar_` with `return` sets `reg_nonzero_bits[205] == 0xFF` and eliminates `andi` unless it has ≥2 uses; (2) at `0x2E8`, `cse2` substitutes `reg/v 214` (`$v1`) with `reg 213` (`$v0`) in the `bltz` fallthrough, collapsing `move $v0, $v1` to a no-op and letting `reorg` thread `andi $a3, $v0, 0xFF`. 6 rounds of variants (`D_80123D2C` reload, `u8`/`s8` `res`, `goto`, K&R, ternaries, `t = ...; d = t;` + `u8 res`/`prev`) and `decomp-permuter` (4,194 iterations with `PERM_RANDOMIZE` in `.scratch/s74/dp_pw1` and `dp_pw2`) do not drop below `324/326`. Frozen with no changes in `src/unit_50510.c`.
- **Bytes recovered:** 0 official B.


# Session 75 (2026-12-01)

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 377/382 (unchanged, definitive `cc1` diagnosis)
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); confirmed structure, types and accesses to `D_800F3B18`, `D_800F3B3E`/`D_800F3B48` and `D_800F3B5C` (no extra insight on the stack residual).
- **Diagnosis (`cc1` + `-da`):** Disassembled `_assign_stack_local`, `_reload` and `_compute_frame_size` in `tools/gcc_2.7.2/cc1`: `frame_offset` grows monotonically from `0` with no reuse; with `align=-1` (`_alter_reg`), `offset = ((frame_offset+7)&~7) + (8-mode_size) + args(24)`. Thus `turbos` at `0x1F($sp)` (`24+7`) requires `frame_offset == 0` at the end of `expand` (definitively ruling out `u8 buf[24]` or any array/struct/volatile local in `expand`). Without `buf[24]`, all 360 body instructions (including all 5 accesses to `0x1F($sp)`) match bit-for-bit with `vars=16` (`reg 82` at `0x1F` + dead `combine` `(use (reg:SI 117))` from `s8 pos` at `0x24`); the missing +24 B (`vars=40`) can only come from 3 additional dead pseudos in `_alter_reg` after `reg 82` (mechanism verified with `s32 i` → `dead_uses=3`, `vars=40`, and surveys in `Model_SetLightIntensity`/`Bg_DrawImage`/`CarSnd_Update`). Also identified the real table `D_800F3B48[gHudPlayerCount - 1]` (`u8[2][10]` at `0x800F3B48`, folded by GCC to `D_800F3B3E`). 18+ variants tried (unified `gHud`, 2D/1D `D_800F3B48`, 2D/1D/separate `D_800F3B5C`, `s16`/`s32`/`u32` `x`/`y`, `while`, no `goto`, ternaries, `s8 d/e`, `u32 RaceClock_Get`, `static inline DrawBar_`, `-O1/-O2/-O3/-g` flags) without generating the 3 extra dead uses while preserving the 360 body instructions → frozen with updated `TODO(match-debt)` comment in `src/unit_49CF0.c`. Drafts in `.scratch/s75/`.
- **Bytes recovered:** 0 official B.

# Session 76 (2026-12-01)

## Ai_Step (unit_22440, 13120 B / 3280 instr, frame 0x3C8) — exact MATCH 3280/3280 (+13,120 B)
- **REA:** `procedure_pseudo_code`, `callers` (`Ai_Update`), `callees` (`Mtx3_Orthonormalize`, `Bld_StepRacer`, `Car_StartCrash`, `RaceClock_Get`, `cosf`) in a single batch query with `Mesh_BuildDisplayList` and `Race_ReadPlayerControls`; no extra structural insight on the final 2 spots (both `flow`/`global.c`).
- **Winning hypothesis:** (1) In Loop 18, merging the two nested `if`s with duplicated `else { ai->stuntFlags = 1; }` into a single `if (ai->stuntDur > t1s && (Ai_Rand_Step_(2) == 0 || willCrash))` reduces `reg 2617` (`1`) from 11 to 9 refs in `flow.c` (`pri 813 < 903` for `i*0x2A8`, since `local-alloc` doubles `live_length` of `REG_EQUIV` constants: 172→332), closing the 9 words of the `$s5/$s6` swap (`reorg` steals `sh $s6` into delay slot `0x2A9C`); (2) in Loop 19 (`& 4`), writing `c, s, c, -s` (`[1][1]=c; [2][1]=s; [2][2]=c; [1][2]=-s`) and sharing function-scoped `f32 s` with `spd` from Loop 20 fixes `s` in `$fv1` (`$f2`) and lets `sched2` hoist `neg.s` → `3280/3280`. On ROM linking, also caught the `impVel.y`/`impVel.z` swap (`0xBF4`) and unified `SlotAi_` (with `union { f32 f; s32 z; }` on the 6 zeroed fields) and `AiCfg_ D_80138D50` in `src/unit_22440.c` (unit 100 % complete).
- **Bytes recovered:** +13,120 official B.

## Race_ReadPlayerControls (unit_2C6A0, 844 B / 211 instr, frame 0x30) — exact MATCH 211/211 (+844 B)
- **REA:** `procedure_pseudo_code`, `callers` (`Race_Update`), `callees` (`RaceCam_SetFlag4A`, `Car_Get`, `Hud_SetVisible`); confirmed the double `t < 0.0f` clamp branch and accesses to `D_80138D40`/`D_80138D41`/`D_80138D72`.
- **Winning hypothesis:** Replacing the `do/while(0)` + 4 `goto`s of `match-debt` with the real macro-style `MIN(MAX(t, 0.0f), 1.0f)` expansion: `t = ((t < 0.0f ? 0.0f : t) > 1.0f) ? 1.0f : (t < 0.0f ? 0.0f : t);` with `f32 a = D_80138D41; f32 b = D_80138D72;`. Without `do/while(0)` the loop weight on `0.0f`/`1.0f` disappears and `1.0f` regains `$f0` while `b` goes to `$f8` → `211/211` (unit `unit_2C6A0` 100 % complete).
- **Bytes recovered:** +844 official B.

## Mesh_BuildDisplayList (unit_19D40, 2708 B / 677 instr, frame 0x58) — exact MATCH 677/677 (+2,708 B)
- **REA:** `procedure_pseudo_code`, `callers` (`SceneNode_PrepareMaterial`, `SceneNode_DrawMesh`, `ModelData_SetVariant`, `ModelData_Draw`), `callees` (`Gfx_LoadTexture`); no extra insight (pure `$s0..$s6` rotation).
- **Winning hypothesis:** In `case 3`, using a local temporary `u32 tex;` before `dl = Gfx_LoadTexture(dl, &texs[tex]);` and assigning `curTex = tex;` **after** the call. Since `tex` lives in a single basic block and crosses 1 call, `local_alloc` assigns it `$s0` before `global_alloc`; `p+3..0xE200001C` shift to `$s1..$s6` and `curTex` coalesces with `tex` in `$s0` with no extra copy → `677/677` (unit `unit_19D40` 100 % complete).
- **Bytes recovered:** +2,708 official B.

**Session 76 result:** 3 exact matches (`Ai_Step` **+13,120 B**, `Mesh_BuildDisplayList` **+2,708 B**, `Race_ReadPlayerControls` **+844 B**; **+16,672 B** total, 3 complete units); **objdiff 97.07 % (536,540 / 552,756 B, 1,849 / 1,910 functions, 192 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 77 (2026-12-01)

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x50) — NON_MATCHING 324/326 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`) in a single batch query with `Hud_DrawTurbos` and `Coll_ProbeWheels`; no extra structural insight on the 2-word residual.
- **Hypotheses:** 5 rounds on `Password_FindChar_` (`u8`/`s32`/`u16`/`s16`), `Password_DecodeChar_` (`u8 v`, `s32 d`, duplicate CSE `v - prev`, assignment in expression `(D_80123D2C = v) - prev`, no `Password_DecodeChar_` wrapper). Confirmed in `-da` that `u8 v` moves `sb` before `andi` but `combine` eliminates `andi` by folding it into `minus` (`reg_nonzero_bits == 0xFF`), and `cse2` substitutes `reg/v 214` with `reg 213` in the `bltz` fallthrough. Frozen with no changes in `src/unit_50510.c`.
- **Bytes recovered:** 0 official B.

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 377/382 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); no extra structural insight on the stack residual (+24 B in `_alter_reg`).
- **Hypotheses:** 6 rounds based on the ghost `(use (reg:SI ...))` mechanism confirmed in `Font_GetKerning` (`s8`/`s16` with extension folded by `combine` after `flow`): `svcFontDrawChar(..., s32/s16)` prototypes, `s16 dy`/`r,g,b`, `s8 font/zero/ten/layer`, `s16 y1p/yp1/yp2` with `u16 y` and `s32 y` (`d2_s32y_s16_3y_in_loop1` reached `frame=0x68, vars=40` keeping `0x1F($sp)`, but with real `sw/lw` spills of loop invariants). Frozen with no changes in `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

## Coll_ProbeWheels (unit_39C90, 4244 B / 1061 instr, frame 0x400) — exact MATCH 1061/1061 (+4,244 B)
- **REA:** `procedure_pseudo_code`, `callers` (`Coll_Solve`), `callees` (indirect `sqrtf`); confirmed the `q1 * t + q3 * s` order in `p1` (lines 230–234) and direct access to `carUp[id]` in Pass 2.
- **Winning hypothesis:** Disassembled `_move_movables` in `tools/gcc_2.7.2/cc1`: `if (moved_once[regno]) threshold <<= 1;` permanently doubles `threshold` for every invariant already moved, so `0.01f` moved out of loop `j` exhausted the threshold 1 instruction before `id * 12` in loop `rn` and `$sp + 0x10` in loop `node`. (1) Removing `DotPW_` (direct `carUp[id].x * tmp.x + ...`) eliminates `consec 1` and the double store at `0x44C/0x450`; (2) declaring `f32 scale = 0.01f;` in the `room->flags & 0x800` block avoids `moved_once` on `0.01f`, allowing `id * 12` and `$sp + 0x10` to hoist and closing the `0x400` frame (`921/1063`); (3) separating `e0, e1` from `d0, d1` for the second interpolation in loop `j` frees `d0/d1` to `local-alloc` (`$ft1/$ft0`), eliminating the `mfc1`/`mtc1` spill at `0x514/0x530`; (4) fixing `p1 = q1 * t + q3 * s` closes up to `1022/1061` (591 consecutive exact instructions `0x000..0x93C`); (5) declaring `f32 minDot = 0.9f;` in the `room->flags & 0x800` block makes `0.9f` rematerialize in spill register `$fs1` (`0x940`), advancing `last_reload_reg` by 1 and aligning `$s7`/`$t8` across the remaining 37 words (`0x95C..0x1034`) → `1061/1061` (unit `unit_39C90` 100 % complete).
- **Bytes recovered:** +4,244 official B.

**Session 77 result:** 1 exact match (`Coll_ProbeWheels` **+4,244 B**, unit `unit_39C90` 100 % complete); **objdiff 97.83 % (540,784 / 552,756 B, 1,850 / 1,910 functions, 193 / 221 complete units)**. Only 2 game functions remain across the entire project (`Hud_DrawTurbos` and `Password_Decode`). Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK.

# Session 78 (2026-12-01)

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x50) — NON_MATCHING 324/326 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`) in a single batch query with `Hud_DrawTurbos`; no extra structural insight on the 2-word residual.
- **Hypotheses:** 5 new rounds (`u8`/`s8 r = d` in `Password_Wrap32_`, 2-arg `u8`/`s32` helpers, `s32` return in `Password_Wrap32_`, re-reading `D_80123D2C` after `sb` as in `Password_Encode`, `while (0) {}` barriers, loop with `break`, K&R) + `-fno-rerun-cse-after-loop` diagnosis and binary scan of the entire ROM (`0x800B0D38` is the **only** occurrence of `branch / move rB,rA / j / move rA,rB` in all 550 KB). Confirmed that even without `cse2`, `cse1` substitutes `$v1` with `$v0` in the fallthrough (`t2_res_u8_lt` produces `move $2,$3` only in jump `0x2F4`), whereas target keeps `$v1` in both branches (`0x2E8` and `0x2F4`); and reading `D_80123D2C` after `sb` moves `sb` before `subu` but `combine` eliminates `andi` due to `nonzero_bits == 0xFF`. Frozen without touching `src/unit_50510.c`.
- **Bytes recovered:** 0 official B.

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 377/382 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); no extra structural insight on the stack residual (+24 B in `_alter_reg`).
- **Hypotheses:** Exhaustive audit of all callers of `_assign_stack_local` in `tools/gcc_2.7.2/cc1` (`otool -tV`): confirmed that after `expand` only `_alter_reg` (`0x100171b26`/`0x100171cb0`) can grow `frame_offset` from `16` to `40` while keeping `turbos` at `0x1F($sp)`. Compared against the real dead `(use (reg:SI ...))` patterns in `Font_GetKerning`, `Hud_DrawResults`, `Model_SetLightIntensity` and `CarSnd_Update`; 4 rounds (2D/1D `D_800F3B5C[][3]`, `D_800F3B48[gHudPlayerCount - 1]`, `u8`/`s16`/unprototyped `svcDraw2DSetColor` and `svcFontDrawChar`, local and parameter `s8`/`s16` variants) stay at `vars=16` (`382/382` masked) or break the body. Frozen without touching `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

**Session 78 result:** no official change (`0 B`, `Password_Decode` `324/326` and `Hud_DrawTurbos` `377/382` frozen after exhausting budget); **objdiff 97.83 % (540,784 / 552,756 B, 1,850 / 1,910 functions, 193 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK. Drafts in `.scratch/s78/`.

# Session 79 (2026-12-01)

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x50) — NON_MATCHING 324/326 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`) in a single batch query with `Hud_DrawTurbos`; no extra structural insight on the 2-word residual (`0x2CC`/`0x2D4` and `0x2E8`).
- **Diagnosis (`-da`):** traced `rtl -> jump -> cse -> loop -> cse2 -> combine -> greg` of the baseline (`324/326`) and `u8v.c`: (1) in `combine`, `andi` (`insn 433`) survives in `base_pw.c` because `reg/v:SI 209` has 2 uses (`sb` and `subu`), whereas moving `sb` before `andi` (`u8 v`) leaves `zero_extend(205)` with 1 use and `combine` folds it into `minus` via `nonzero_bits == 0xFF` (confirmed with `(s8)` which preserves `andi` at `0x2D4` but inserts `sll/sra`); (2) in `cse1`/`cse2`, swapping destinations `213 <-> 214` keeps `441` (`bltz`) and `442` (`fallthrough`) on the same pseudo (`213`), while `448` (`+ 32`) uses the other (`214`) by going through a `reg:QI` after `code_label 446`. 5 rounds (`FindChar_` `s32`, no `Wrap32_`, ternaries, `(v - prev)` repeated after `sb`, `d += 32`, `u8 res`, `switch`, `goto found`, `u8 t = d`/`d + 0`/`Id8_`, `u8 val`, 2-arg `Wrap32_`) without exceeding `324/326` → frozen without touching `src/unit_50510.c`.
- **Bytes recovered:** 0 official B.

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — NON_MATCHING 377/382 (unchanged)
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); no extra structural insight on the stack residual (+24 B in `_alter_reg` after `0x1F($sp)`).
- **Diagnosis (`-da` + scan of 35 HWTR units):** scanned all real dead `(use (reg:SI ...))` notes emitted by `combine` (`distribute_notes` when combining 3 insns) in the repo: (a) `s32`/`u32` loops (`ltu`/`lt`/`and`), (b) `plus:SI` with `symbol_ref` (`Model_SetLightIntensity`, `PauseUi_BuildText`, `Pickup_Collect`, `MenuTexts_Alloc`), (c) `ashift/ashiftrt` (`s8`/`s16` from memory, like `reg 117` already present in `Hud_DrawTurbos`), and (d) propagated `0` constant (`CarSnd_Update`). 6 new rounds (`s16 y` with `s32`/`s16`/unprototyped `svcFontDrawChar`, `u32 t`/`RaceClock_Get`, explicit/`static` array sizes, `((s32 *)D_800F3B18)[idx*3]`, `MenuTexts_Alloc`-style address arithmetic, `static inline` `TurboElapsed_`/`TurboY_`/`SetTurboColor_`, `u8`/`s32` `r,g,b`, `u32 i` with `(u8)` casts → `dead=[117,443,446]` `vars=32` but changes the body, and loop-condition/`do-while` reordering) stay at `dead=[117]` (`vars=16`, `382/382` masked) or break the body → frozen without touching `src/unit_49CF0.c`.
- **Bytes recovered:** 0 official B.

**Session 79 result:** no official change (`0 B`, `Password_Decode` `324/326` and `Hud_DrawTurbos` `377/382` frozen after exhausting budget); **objdiff 97.83 % (540,784 / 552,756 B, 1,850 / 1,910 functions, 193 / 221 complete units)**. Final verification (`make`, SHA-1 `94913a07…`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK. Drafts in `.scratch/s79/`.

# Session 80 (2026-12-01)

## Hud_DrawTurbos (unit_49CF0, 1528 B / 382 instr, frame 0x68) — exact MATCH 382/382 (+1,528 B)
- **REA:** `procedure_pseudo_code`, `callers` (`Hud_DrawPlayer`), `callees` (`Car_Get`, `RaceClock_Get`); confirmed structure, types and accesses to `D_800F3B18`, `D_800F3B3E`/`D_800F3B48` and `D_800F3B5C` (no extra insight on the stack residual).
- **Winning hypothesis:** Disassembled `_distribute_notes` (`0x100130d13..0x10013102b`) and `_alter_reg` in `tools/gcc_2.7.2/cc1`: a 3-to-2 `combine` where `i1` (e.g. `symbol_ref`) stays live after `i3` reuses `i2` for `newi2pat` and leaves `i2`'s old destination as a dead `(use (reg:SI ...))` (+8 B in `_alter_reg`, 0 instructions emitted). Reading `base` and `count` as a flat 1D array `D_800F3B1C[idx * 12 + 0/1]` (2 dead uses: `108`, `115`) and expressing `-1` as pointer subtraction `p1 - p2` with `u8 *p1 = D_800F3B1C + 3; u8 *p2 = D_800F3B1C + 4;` (which keeps the symbol base live until `p1 - p2` and generates the 3rd dead use `103` folding to `const_int -1` with no extra instructions) + `((Hud3B3E_ *)&D_800F3B3E)->y[gHudPlayerCount - 1][...]` matches `frame=0x68`, `vars=40`, `turbos` at `0x1F($sp)` and all 382/382 exact words (unit `unit_49CF0` 100 % complete).
- **Bytes recovered:** +1,528 official B.

**Session 80 result:** 1 exact match (`Hud_DrawTurbos` **+1,528 B**, unit `unit_49CF0` 100 % complete); **objdiff 98.11 % (542,312 / 552,756 B, 1,851 / 1,910 functions, 194 / 221 complete units)**. Only **1** game function left pending (`Password_Decode`). Final verification (`make`, SHA-1 `94913a07e49005ffd43dfdfa16ff5862bdb93748`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`) OK. Drafts in `.scratch/s80/`.

# Session 81 (2026-12-01)

## Password_Decode (unit_50510, 1304 B / 326 instr, frame 0x50) — exact MATCH 326/326 (+1,304 B)
- **REA:** `procedure_pseudo_code`, `callers` (`Password_Apply`), `callees` (`strcmp`); confirmed all 4 stages, `byte`/`uint` types and accesses to `gPasswordChars`, `D_80123D2C`, `D_800F5FC8`/`D_800F5FCC`/`D_800F5FD0`, `D_800F601C`/`D_800F601D`, `D_800F6030` and `gUnlockBitMap`.
- **Winning hypothesis:** Disassembled `_canon_reg`, `_set_nonzero_bits_and_sign_copies`, `_nonzero_bits` and `_combine_instructions` in `tools/gcc_2.7.2/cc1`: (1) at `0x2E8`, copying `s32 d = v - prev;` into `s16 dr = d;` (`HImode`) prevents `cse` from merging `dr` (`HImode`) with `d` (`SImode`) in `_canon_reg`, so `bltz` tests `d` (`$v0`) while both the fallthrough (`res = dr` → `addu $v0, $v1, $zero` at `0x2E8`) and the branch (`res = dr + 32` → `addiu $v0, $v1, 0x20` at `0x2F4`) read `dr` (`$v1`), closing `325/326` without needing `Password_Wrap32_`; (2) at `0x2D4`, during pass 1 of `_combine_instructions` (`_nonzero_sign_valid == 0`), `_nonzero_bits` only reads `reg_last_set_nonzero_bits` across labels if `reg_n_sets[r] == 1`; sharing `u32 idx;` between the cheat loop (`idx = bi; strcmp(D_800F5FC8[idx].name, ...)`) and the search loop (`idx = fi; if (gPasswordChars[idx] == ch) { v = idx; goto found; }`) makes `reg_n_sets[idx] > 1`, so `reg_nonzero_bits[v]` stays `0xFFFFFFFF` and `combine` keeps `andi $v0, $v0, 0xFF` after `sb D_80123D2C` (`0x2D4`) → `326/326` (unit `unit_50510` 100 % complete, **game 1373/1373 = 100.00 %**, **audio 100.00 %**, **system 100.00 %**).
- **Bytes recovered:** +1,304 official B.

**Session 81 result:** 1 exact match (`Password_Decode` **+1,304 B**, unit `unit_50510` 100 % complete); **objdiff 98.35 % (543,616 / 552,756 B, 1,852 / 1,910 functions, 195 / 221 complete units)**. **100.00 % of game (`1373/1373`), audio (`188/188`) and system (`87/87`) functions completed** (only out-of-scope pure ASM routines in libultra/libc remain). Final verification (`make`, SHA-1 `94913a07e49005ffd43dfdfa16ff5862bdb93748`, `verify_funcs.py`, `check_no_asm.py`, `objdiff_report.py`, `progress.py --readme`) OK. Drafts in `.scratch/s81/`.

## libc batch 1 (session 84, 2026-12-01): 13 exact matches, +1,712 B
- **`ldiv`, `lldiv`** (`src/libc/ldiv.c`, 0x1C0 B with padding): ultralib `src/libc/ldiv.c` unchanged, `-O2` (`-O1` does not match).
- **KMC libc, `-O1`:** `memset` + `setmem` (`src/libc/memset.c`), `rand` + `srand` (`src/libc/rand.c`; at `-O2` the scheduler moves the seed store after the return value, 12/16 words), `strcat`, `strcmp`, `strcpy`, `strcasecmp`, `strlwr`, `tolower`, `toupper` (one file each).
- **Shapes that mattered:** `strcmp` reuses the difference variable `d` as the byte mask and tests the low byte as `w1 << 24`; byte loops are `for (;;) { ...; if (d != 0 || c == 0) return d; }`. `strcat` uses two `for` loops (alignment, then word scan) and `goto copy`. `strlwr` needs a `char c` local (`lbu` + `sll`/`sra`).


## libc batch 2 (session 85, 2026-12-01): 4 exact matches, +1,136 B
- **`__sincos`, `sin`, `cos`, `tan`** (`src/libc/math.c`, 0x470 B with padding): KMC libc at `-O1`, matched on the first draft. `__sincos` is a 52-step CORDIC in 2^60 fixed point (`long long`; gcc inlines the 64-bit shifts and calls `__fixdfdi`/`__floatdidf`); `sin`/`cos`/`tan` round `x / pi` to `n`, subtract `n * pi`, and flip the sign when `n` is odd.
- **Forms that mattered:** the small-angle test is `(x < 1e-8) & (x > -1e-8)` (two store-flags and an `and`, not branches) and the sign flip is `return (n & 1) ? -s : s;` (`bnel` + `neg.d` in the delay slot). The 2 `nop`s after `c.lt.d` come from the assembler (objdump prints them as `...`).
- **`ll.s` stays assembly:** it is handwritten (`xor r,r,r` zeroing, `$ra` saved in `$t5`, `__umoddi3` reading the remainder from `$t1` of `__ll_udivrem32`), so no compiler produces it. Named: `__ll_pad`, `__muldi3`, `__ll_udivrem`, `__ll_udivrem32`, `__divdi3`, `__moddi3` (new label inside the old `__divdi3`), `__udivdi3`, `__umoddi3`, `__fixdfdi`, `__floatdidf`.


## libultra handwritten assembly (session 86, 2026-12-01): 22 ultralib `.s` files (all 32 `INCLUDE_ASM` + `__osPopThread`) → **100.00 % objdiff**
- **`func_800E2D40`…`func_800E2D90` (`0x60` B of nops):** identified as `tools/ultralib/src/os/parameters.s` (low-memory `ABS` definitions `leoBootID`, `osTvType`, `osRomType`, `osRomBase`, `osResetType`, `osCicId`, `osVersion`, `osMemSize`, `osAppNMIBuffer`, plus `.space 0x60`).
- **22 original `.s` files built from `tools/ultralib/src/` (`VERSION_J`, `_FINALROM`):** `os/setintmask.s` (with `.rodata` `__osRcpImTable`), `os/invaldcache.s`, `os/writebackdcacheall.s`, `gu/sqrtf.s`, `libc/bcopy.s`, `libc/bzero.s`, `os/getcount.s`, `os/probetlb.s`, `os/parameters.s`, `os/exceptasm.s` (with `.data` `__osHwIntTable`/`__osPiIntTable`, `.rodata` `__osIntOffTable`/`__osIntTable`, and `__osPopThread` removed from `tools/asm_allowlist.txt`), `os/interrupt.s`, `os/invalicache.s`, `os/writebackdcache.s`, `libc/bcmp.s`, `os/getcause.s`, `os/getsr.s`, `os/setcompare.s`, `os/setfpccsr.s`, `os/setsr.s`, `os/setwatchlo.s`, `os/maptlbrdb.s`, `os/unmaptlball.s`.
- **objdiff:** `tools/objdiff_report.py` counts ultralib `.s`, `asm/libc/ll.s` (KMC 64-bit arithmetic), and `asm/1000.s` (N64 crt0 entrypoint) as complete → **100.00 %** (552,720 / 552,720 B, 1,965 / 1,965 functions, 235 / 235 complete units).
