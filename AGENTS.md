# HWTR: closing the legacy version

The game, audio and system code match 100 % (tag `v1.0-game-100pct`). The goal now is the
**legacy version at 100 %**: the same ROM, every function in its original form (C, or the
SDK's own assembly) and code a person can read. Ports, builds for other systems and the
ideas in `IDEAS.md` come after the tag `legacy-1.0`. The workflow of sessions 1–81 is
history: its patterns live in `tools/match/PATTERNS.md` and `MATCH_LOG.md`.

## Invariants

1. **The ROM never changes on `main`.** Every commit builds a ROM with SHA-1
   `94913a07e49005ffd43dfdfa16ff5862bdb93748`.
2. **No new fixed addresses.** `tools/check_shiftability.py --fail-on medium` passes
   (see `docs/SHIFTABILITY.md`).
3. **No tricks.** No `asm()`, nops, `.space`, stubs or ROM edits in C
   (`tools/check_no_asm.py`).
4. **Legacy only.** No ports, other builds or non-matching branches before `legacy-1.0`.
5. **One agent.** No parallel agents or subagents edit the tree.

## Definition of done

- objdiff 100 %: libc in C; libultra functions written in assembly built from ultralib's
  original `.s` files and counted as complete.
- No `func_80xxxxxx`, no `unkXXX` fields in the shared structs, no `src/unit_*.c` file names.
- `D_80xxxxxx` only for data whose use is unclear, each with a comment saying what is known.
- Every `TODO(match-debt)` reviewed: simplified, or kept with a one-line reason.
- Everything in English: comments, docs, logs and commit messages. Only the translated
  READMEs (`README.es.md`, `README.pt-BR.md`) stay in their languages.
- Optional last task: absolute zero (every symbol and field named or explicitly defined).

## Session protocol (one task per session; `/clear` between tasks)

Trigger: "continúa el cierre de HWTR" (or similar).

1. **Start:** read this file and the last entry of `SESSION.md`. Run `git status`: if the
   previous task is not committed, stop and ask the user. Take the first unchecked task.
2. **Work:** stay inside the task's files. If a change needs files of a later task, write it
   down in that task's line instead of doing it.
3. **End:** run the verification below and `python3 tools/legibility_report.py` (from L0
   on), write the `SESSION.md` entry, tick the task with the date, summarize in a few lines,
   run `make clean && make` (SHA-1 OK), commit, and run `say "listo"`.
4. **Too big:** if a task does not fit in one session, split it here (`L4a`, `L4b`…), finish
   a coherent part, and leave the tree building and verified.

## Task sequence

Legibility tasks (L*) cover, for each file: names for `D_`, `func_` and `unk` fields (from
use, REA/Ghidra xrefs and strings), shared structs moved to `include/`, duplicated local
typedefs merged, `TODO(match-debt)` and other `TODO`s reviewed, comments in English. Typed
struct members can change GCC's aliasing (`MEM_IN_STRUCT`): test a struct change on its own.
Each task proposes the final file name in the table below; R1 applies all renames at once.

- [x] **C0** Commit the shiftability work and the new rules (user: `make clean && make`). (2026-12-01)
- [x] **L0** (2026-12-01) `tools/legibility_report.py`: counts per file of `D_`, `func_`, `unk`,
      `TODO(match-debt)`, `TODO`, Spanish comments; tracked as a verification tool.
- [x] **K1** (2026-12-01) libc batch 1 (`srand`, `rand`, `tolower`, `toupper`, `strlwr`, `ldiv`,
      `strcasecmp`, `memset`, `strcat`, `strcpy`, `strcmp`): compare with ultralib first.
      Done in `src/libc/`, one file per object; also `lldiv` (same object as `ldiv`) and
      `setmem` (was `func_800E6BF0`, same object as `memset`). KMC libc builds with `-O1`.
- [x] **K2** (2026-12-01) libc batch 2: `sin`, `cos`, `tan`, `__sincos` in `src/libc/math.c`
      (`-O1`). `ll.s` is KMC's handwritten assembly (not compiler output): named
      (`__ll_udivrem`, `__ll_udivrem32`, `__moddi3`, `__fixdfdi`, `__floatdidf`, `__ll_pad`) and
      left for U1 to count like libultra's `.s`. Data: `__ctype`, `__sincos_atan`, `__rand_seed`.
- [x] **U1** (2026-12-01) libultra: `func_800E2D40`…`func_800E2D90` identified as ultralib
      `parameters.s` (0x60 padding + low-memory ABS symbols); replaced all 32 `INCLUDE_ASM`
      functions (and `__osPopThread` match-debt) with 22 original `.s` files built directly
      from `tools/ultralib/src/` (`VERSION_J`, `_FINALROM`). `objdiff_report.py` counts
      ultralib `.s`, `asm/libc/ll.s` and `asm/1000.s` as complete (**100.00 % objdiff**).
- [x] **U2a** (2026-12-01) libultra/libaudio names from ultralib in `unit_78D70`–`unit_86870`:
      50 `D_` and 4 `unk` (`__Dom1SpeedParam`/`__Dom2SpeedParam` fields, `osClockRate`,
      `__osFinalrom`, `osResetType`, `osAppNMIBuffer`, `eqpower`, `__osPfsPifRam.pifstatus`,
      xprintf/xldtob tables, cosf/sinf statics as `cosf_*`/`sinf_*`, `ALResampler` fields;
      function-local statics as `<function>_<name>`). The user's `TODO (Clean version)` in
      `unit_7AA80` still says `D_800FB490` (now `eqpower`, not `alGlobals` pan table).
- [x] **U2b** (2026-12-01) nusys, n_audio and sound manager names in `unit_726E0`–`unit_787F0`,
      `include/nusys.h` and `include/n_audio.h`: 103 `D_` and 16 `unk` eliminated (0 `D_`/`func_`/`unk`
      left across `unit_726E0`–`unit_87570` and library headers); `NUSched`/`NUScClient`/`NUContPakFile`/
      `NUContRmbCtl`/`NUSiCallBackList` in `nusys.h`, `N_ALSynth` (`maxAuxBusses`/`sv_dramout`/`sv_first`)
      in `n_audio.h`, `SndConfig` (`musConfig`) in `unit_72CF0.c`, `gMainStack` reloc in `reloc_addrs.txt`,
      `rspbootTextStart`/`rspbootTextEnd`/`n_aspMain*`; split `unit_730F0.c` from `unit_72FB0.c`,
      removing `asm("nop")` from `Snd_InitFrameSize` and `tools/asm_allowlist.txt`.
- [x] **L1** (2026-12-01) Car physics: `unit_31E10` (Car), `include/car.h`, `unit_47B70`,
      `unit_4D480` (RigidBody), `unit_48FA0` (Quat), `unit_48B00` (Array/RefList), `unit_464D0`
      (Debris). 51 `D_`, 1 `func_` (`Car_UpdateUnused`), 87 `unk` (all 33 in `include/car.h`)
      and 4 `TODO(match-debt)` eliminated (0 `D_`/`func_`/`unk`/`debt` left in L1 files);
      `gTuning` (`0x100` B) + `TUNING_*` enums and `Contact`/`ContactPair` in `physics.h`,
      `CarEngine` + typed `CarPoint` fields in `car.h`, unified `Debris`/`DynArray`/`RefNode`,
      `DEBUG_NOP()` removed from `Car_GetState` (`f32 (*rot)[3]`). The user's 4
      `TODO (Clean version)` comments in `unit_4D480` remain untouched (one still cites `D_80138D38`,
      now `gTuning`).
- [x] **L2** (2026-12-01) AI: `unit_22440`. 14 `D_` eliminated (0 `D_`/`func_`/`unk`/`debt`
      left); sized `gAi` (`0xFF0`, collapsing 50+ inner BSS labels including `D_80114838`),
      named `gAiLapLength`/`gAiLapCount`/`gAiBaseSpeedScale`/`gAiRubberMin`/`gAiRubberMax`/
      `gAiRubberLead`/`gAiDifficulty`/`gAiRubberMargin`/`gAiLastLapBias`/`gAiRaceLaps`/
      `gAiIsTurboCup`/`gAiRandSeed` and `sAiTurboCupName` (`"tcup"`), added `include/ai.h`
      (`AiPath` + public `Ai_*` prototypes) and AI `TUNING_*` constants in `include/physics.h`,
      merged local `CarD_`/`CarG_`/`BlkD_`/`BlkG_`/`PlaneAi_` stubs and dropped `AiSlot` union
      workarounds.
- [x] **L3** (2026-12-01) Collision, track objects and replay: `unit_39C90`, `unit_4FE30`,
      `unit_4FB80`. 9 `D_` and 1 `TODO(match-debt)` eliminated (0 `D_`/`func_`/`unk` left);
      named `gSurfaceFriction`, `sCollScnFmt`, `gCollSepDepth` (`0x40`, collapsing 7 BSS
      labels), `gCollTrackFlags`, `gCollCheckpointCount` (`0x8`), `gCollCheckpointDist`
      (`0x30`, replacing `D_8011C82C[idx]` with `gCollCheckpointDist[idx - 1]`), sized
      `gCollNodePool` (`0x2000`); replaced `D_80100B00` in `TrackObj_Init` with a zero `Vec3f`
      literal via `rodata_refs.txt`; added `CollNode`, `CollShape`, full `Collider` and
      `Contact.surface` in `include/physics.h` plus `Car.groundDist` in `include/car.h`;
      collapsed 50+ local structs in `unit_39C90.c` into `CollObj`/`CollLevel`/`CollRoom`/
      `CollQuad`/`CollPortal`/`CollEdge`/`CollEvent`/`CollPlane`/`CollSeg`/`Car`/`RigidBody`;
      removed `Replay_Record` match-debt (`end = q - REPLAY_HDR_SIZE`), reviewed `Coll_LoadLevel`
      `MEM_IN_STRUCT_P` reload (kept with one-line reason), and left the user's `TODO (Bug check)`
      in `unit_4FB80.c` untouched.
- [x] **L4** (2026-12-01) Race: `unit_2C6A0` (Race/RaceAudio), `unit_2F4F0` (RaceCam),
      `unit_482C0` (RaceClock), `unit_4F640` (RaceView), `unit_28C10` (Pickup, Trick). 70 `D_`,
      1 `unk` (`RaceCam.id`) and 1 `TODO(match-debt)` (`Pickup_Shutdown` `asm("$4")`) eliminated
      (0 `D_`/`func_`/`unk`/`debt` left in L4 files); sized `gTrickPriority`/`gTrickTurbos`/
      `gTrickPoints`/`gTrickNames`/`gRaceAudioCars`/`gRaceSfx`/`gRaceCams` (collapsing 110+
      inner labels); named pickup/mystery-car, trick, race/audio/jukebox, camera, clock/lap
      and service-table globals (`svcModelSetStealth`, `svcScreenBeginScene`,
      `svcScreenEndScene`, `svcScreenDrawLine`, `audUpdate`); adopted `Collider.pickup`,
      `Contact`, `Car`, `RaceSetup` and `RaceResult.unlockedCars` and added steer/cam `TUNING_*`
      enums in `include/physics.h`. All 10 user `TODO` comments remain untouched (one in
      `unit_2C6A0` still cites `D_801184C8`/`D_801184C1`/`D_801184C2`).
- [x] **L5** (2026-12-02) HUD: `unit_49CF0`. 47 `D_` eliminated (44 in `unit_49CF0.c`, 3
      propagated to `unit_53B30.c`; 0 `D_`/`func_`/`unk` left in `unit_49CF0.c` and
      `include/hud.h`); sized `gHudState` (`0x1E0`, collapsing 40+ inner labels into 2x `0xF0`
      per-player overlay state), `gHudTurboAnim` (`0x18`), `gHudTurboBarY` (`0x14`),
      `gHudTurboBarColors` (`0x1E`), `gDebris` (`0xE20`, eliminating phantom `D_8011F68F`),
      `gHudResultOrder`/`gHudRacerCar`, `gCarDisplayNames` (`0xA8`), `gPlayer1Name`/`gPlayer2Name`,
      and all 12 HUD rodata symbols; replaced `D_80141438`..`D_80141574` with `gLangText[LANG_*]`,
      added `include/hud.h`, adopted `Car` (`c->speed`, `c->b13C`, `p->lapStart[gHudLapCount - 1]`)
      and `RaceClock_Get(void)`, and reviewed all 7 `TODO(match-debt)` items (simplified
      `Hud_DrawTurbos` to clean struct reads for `base`/`gained` while keeping the 3 `-1`
      pointer-diff dead slots, plus the verified `Hud_DrawSlideFromLeft`/`Right` and
      `Font_GetKerning(0, *c++, *c)` reasons).
- [x] **L6** (2026-12-02) Graphics core: `unit_103B0`, `unit_13490`, `unit_19D40`, `screen.c`,
      `gfx_pools.c`, `util.c`, `include/gfx.h`. 124 `D_` (113 in L6, 11 propagated), 2 `unk`
      (`GfxPool.pad31C`, `Texture.pad03`) and 2 `TODO(match-debt)` (`Screen_EndFrame`,
      `Mesh_ApplyPointLights`) eliminated (0 `D_`/`func_`/`unk` left across L6 files and
      `include/gfx.h`); unified `ScreenState gScreen` (`0x800F20F4`, size `0x94`, collapsing 27
      screen/camera/frustum/stats labels and 7 local wrapper structs), `Lights7 gLights`
      (`0x800F1DE0`, size `0x78`), `osViModeTable` (`0x1180`, collapsing `D_800FB6F0`/`920`/`9C0`
      into `osViModeTable[gViModeIndex + OS_VI_NTSC_*]`), `gGfxPools`/`gVtxPools`/`gMtxPools`,
      `gGfxTasks`, `gPointLights`, `gWorldSlots`, `gPakNoteStates` (`OSPfsState[16]`),
      `gParticleTextures` (`0x7C`), and `gGfxInitDLPhys`/`gModelBoostDLPhys`/`gModelShadowDLPhys`/
      `gVtxSegment`; decoded all N64 Controller Pak strings and replaced expanded GBI macros in
      `ModelData_Load` with standard `gDP*`/`gSP*` calls. Preserved all 5 user
      `TODO (Clean version)` comments in `screen.c` (3) and `gfx_pools.c` (2); verified the 3
      remaining `TODO(match-debt)` items in `unit_13490.c` (2) and `unit_19D40.c` (1).
- [x] **L7** (2026-12-02) Models and effects: `unit_06050`, `unit_0D1F0`, `unit_1CC80`, `unit_20830`,
      `unit_21150`. 51 `D_` (49 in L7, 2 propagated to `unit_01050.c`) and 7 `unk` eliminated
      (0 `D_`/`func_`/`unk` left across all five L7 files and `include/world.h`/`include/ai.h`);
      unified `WorldState gWorld` (`0x8013816C`, size `0x94C`, collapsing 17 world/model/wheel/cheat
      labels including `gTrackWorld`/`gTrackSky`/`gModels`/`gFlatTexturesMode`/`gTranslucentWorldMode`/
      `mirroredTrack`/`bigWheels`/`bigWheelsScale`/`dt`/`anyWheelContact`), `gBldHeader` (`0x20`,
      collapsing `gBldLapLength` and 6 inner `.BLD` header labels), `gBldData`/`gBldMirrorX`,
      `gModelBuffers` (`0x8`, collapsing `D_80101E84`), `gModelMaxLod`/`gModelMinLod`,
      `gSurfaceDustColors` (`0x9C`), `gWaterSplashVel` (`0xC`), `gExplosionRingDL`, `gExplosions`
      (`0x2A80`), `gSortQueueBufs` (`0x83E0`), `gParticles`/`gParticlesAlt`/`gParticlesSparks` (`0x10`
      each) + pool buffers and all 13 particle DL/Vtx/anim/skid tables and 8 rodata strings; added
      `include/world.h` and `BldRespawn` in `include/ai.h`, adopted `AiPath` in `Bld_InitRacer`/
      `Bld_StepRacer`, `Contact`/`Collider`/`RigidBody`/`Car`/`RaceSetup` in `unit_06050.c`,
      `Texture` in `unit_0D1F0.c`/`unit_1CC80.c`, and standard F3DEX2 GBI macros in `SortQueue_Draw`;
      verified all 7 `TODO(match-debt)` items still affect GCC 2.7.2 codegen and preserved all 3 user
      `TODO` comments in `unit_1CC80.c`.
- [x] **L8** (2026-12-02) Sound driver (`libmus` player + FX): `unit_6E610`, `include/snd.h`.
      14 `D_`, 3 `func_` (`SndBank_GetCount`, `Snd_GetWaveCount`, `Snd_GetWaveTable`), all 100
      distinct `unk` fields (692 occurrences), and 2 `TODO(match-debt)` eliminated (0 `D_`/
      `func_`/`unk` left in `unit_6E610.c` and `include/snd.h`); named all 6 reverb preset
      tables (`gSndFxNoneParams`..`gSndFxEchoParams`), `gSndDefaultTaskHooks`, `gSndPlayer`
      (`ALPlayer`, `0x14`, collapsing `D_80127920..28`), `gSndMasterSfxVol`/`gSndMasterSongVol`,
      `gSndFxSyn`, `gSndFxPool` (`0x18`, collapsing `D_8014C6E0..F4`), and all 13 `SndCmd_Op*`
      handlers; replaced `D_801016A0` in `SndCmd_SetBendRange` with `1.0 / 64.0` via
      `rodata_refs.txt`; added `include/snd.h` (`SndConfig`, `SndBank`, `SndSeq`, `SndWaveBank`,
      `SndVoice`) and adopted `include/n_audio.h` types (`N_ALSynth`, `N_ALAuxBus`, `N_ALMainBus`,
      `N_PVoice`, `N_ALVoice`, `ALFx`, `ALDelay`, `ALResampler`, `ALLowPass`, `ALWaveTable`,
      `ALVoiceConfig`, `ALSynConfig`); eliminated all `register asm` pins in `SndVoice_Reset`
      and removed `Song_Relocate` by making `Snd_RelocatePtrs` inline (`__MusIntRemapPtrs`);
      re-verified the remaining `Snd_PlaySongAtMarker` `goto` loop and preserved all 3 user
      `TODO (Clean version)` comments verbatim (one still cites `unk68`/`unkDC`/`unk20`).
- [x] **L9** (2026-12-02) Game audio, NuSys audio task & track-SFX/FSM: `unit_01050`, `unit_6E0C0`,
      `unit_6E200`, `unit_6E480`, `unit_6E4B0`, `unit_6E4F0`, `unit_6E530`, `unit_6E5A0`, `unit_69E80`,
      `include/nusys.h`. 39 `D_`, 2 `func_` (`Svc_StubTrue`, `Audio_StubTrue`), and 1 `TODO`
      eliminated (0 `D_`/`func_`/`unk` left across all 9 L9 files and `include/nusys.h`); unified
      `AudioState gAudio` (`0x800EFC64`, size `0x4A4`, collapsing `gSndSrcCount`, `gMusicHandle`,
      `gMusicVolume`, `gSfxVolume`, `gVoiceVolume`, `gSongTable`, `gSfxTable`, `D_800EFD88`
      [`trackSndTable[12][8]`], `gListener*`, `gCarSnd`, `D_800EFF40..7F`, `gSndSrcList`,
      `gTrackSndIndex`, `gMusicTrack` and ~200 inner `.data` labels); named announcer tables
      (`gVoiceCrashSfx`/`Count`, `gVoiceTrickASfx`/`Count`, `gVoiceTrickBSfx`/`Count`),
      `svcCameraUnused`, `sTuningPrmName`, `gIdleStack` (`0x2000`), `gAudioTaskSchedMesgBuf`/
      `ReplyMesgBuf`/`ReplyMesgQ`/`Client`/`SchedMesgQ`, and sized `gAudioTask` (`0x58`),
      `gSndConfig` (`0x44`), `gIdleThread`/`gMainThread` (`0x1B0`); replaced all 9 `.rodata` `D_`
      constants in `unit_01050.c` with plain C literals via `rodata_refs.txt`; added
      `NU_SC_RETRACE_MSG`/`NU_SC_PRENMI_MSG` to `include/nusys.h` (resolving `unit_6E530.c`'s
      `TODO`); unified `MenuObj`/`MenuText`/`MenuSprite`/`MenuField`/`TrackSfxDef`/`Fsm`/`FsmState`
      and `Vec3f` in `unit_69E80.c` and adopted `RaceSetup`/`SndConfig`/`SndSrcNode`/`CarSndSlot`
      in `unit_01050.c`; re-verified the 4 remaining `TODO(match-debt)` items (`Audio_Init`
      barrier, 3× `MenuTexts_*`/`MenuObjs_CopyTexts` `addu` operand order) and preserved the user
      `TODO (Bug potential)` in `unit_6E0C0.c`.
- [x] **L10** (2026-12-02) Menus, part 1: `unit_53B30` first half (to `Cup_SetupRace`), new
      `include/menu.h` and `include/lang.h`. 172 `D_` eliminated (302 → 130 left in the file,
      none in code before line 3800; the rest are in user `TODO` comments); ~100 names in
      `symbol_addrs.txt`; `RaceResult`/`RacerResult` (`include/race.h`) and the save record
      tables (`SaveRecord`/`SaveRecTable`, `include/save.h`) mapped; `OFFSETOF` in
      `include/common.h`; 3 `TODO(match-debt)` removed, 1 added (`Save_InitDefault`).
- [x] **L11** (2026-12-02) Menus, part 2: `unit_53B30` second half. 130 `D_` eliminated (0
      `D_`/`func_`/`unk` left in the file): ~100 names in `symbol_addrs.txt`; `gMenuObjs`
      aliases → `gMenuObjs[MENU_OBJ_*]` (enum extended to 32 in `include/menu.h`) and
      `gLangText` aliases → `gLangText[LANG_*]`; local `RaceSt_`/`RaceRes_` → `RaceResult`;
      `TBL_`/`N10_`/`E34b_`/`MnC0_`/`MnC3_`/`ElC05_`/`Ls2C_` → `MenuObj`/`MenuModelDef`/
      `MenuModelState`; `Bars4_` → `GarageStats`; `CdtEntry_` → `CarInfoText` (`include/menu.h`);
      `ObjG1d_` dropped. `unit_69E80.c` adopting `include/menu.h` moved to F1.
- [x] **L12a** (2026-12-02) Menus, pause, input and save, names: `unit_50510`, `unit_68D10`,
      `unit_699E0`, `unit_6C240`, `unit_0B140`, `unit_277E0`, `unit_27950`, `unit_27A40`. 45 `D_` and
      1 `func_` (`Stats_UnusedNop`) eliminated (0 `D_`/`func_`/`unk` left in all ten L12 files);
      `gLangText` sized `0x4B0` and `gJukeboxDefaultStr` folded into `gLangText[LANG_UNKNOWN]`;
      `gSaves` (`GameSave[4]`), `gSaveSlots` (`Profile[4][4]`) sized; `GameSave.playerIds[2]`,
      `SAVE_FILE_*` layout in `include/save.h`; password code on `Profile` and `PasswordCheat`;
      `unit_277E0` adopts `CarInfoText`; 2 `TODO(match-debt)` added in `unit_50510` (word copies of
      `Profile`, `SaveSlot_Add` byte offset).
- [x] **L12b** (2026-12-02) Menus, pause, input and save, types: `unit_50510` layout/animation on
      `MenuText`/`MenuSprite`/`MenuChar` (`MenuPos pos`/`target`)/`MenuModelDef`/`MenuModelState`
      (`MENU_SLIDE_*`), pause UI on `MenuObj`/`MenuSprite` (`PAUSE_PLACE_*`), `gPauseMenus[5]`
      (`PAUSE_MENU_*`), `include/fsm.h` (`gPauseFsm` sized, `gPauseCurState` → `gPauseFsm.cur`),
      `InputState gInput` in `include/input.h` (collapsing `gInputLayoutCount`, `gContPattern`,
      `gRumbleState`, `gPadBindings`, `gPadControls`; propagated to `file_table.c`), `Cloud`, `Vec2f`,
      `MenuScroller`. 8 match-debt reviewed (`if (buf)` ×3 and `&m->sprites[i]` kept; 6 tricks in
      `unit_6AE90` documented). Proposed names: `unit_50510` → `save_menu.c`, `unit_6AE90` →
      `pause_ui.c`, `unit_6C240` → `pause_menu.c`, `unit_6ADC0` → `pause.c`, `unit_0B140` → `input.c`,
      `unit_27A40` → `menu_text.c`. Left for L13: `game_config.c` adopting `include/fsm.h`
      (`gMenuFsm`). Left for F1: `unit_53B30` prototypes of the `Menu_*`/`Scroller_*` functions.
- [x] **L13** (2026-12-02) System files: `anim_track.c`, `debug_text.c`, `file_table.c`, `font.c`,
      `game_config.c`, `game_init.c`, `heap.c`, `lz.c`, `memory.c`, `sys_table.c`. 14 `D_`, 2 `func_`
      and 8 `unk` eliminated (0 left in the whole tree): LZ, font, debug font, car-unlock cheat and pak
      state names, `gMainHeapStart = main_BSS_END`, `NUContPakFile`/typed `AsyncRead` in `file_table.c`,
      `gMenuFsm` on `include/fsm.h`. 3 match-debt kept (already documented). The user's Spanish `TODO`
      in `anim_track.c` is left for F2.
- [x] **R1** (2026-12-02) Apply the module renames: all 188 `src/unit_*.c` files renamed
      (45 game/audio modules from the table below, 5 `src/libmus/`, 16 `src/n_audio/`,
      28 `src/nusys/`, 94 `src/libultra/{io,os,audio,gu,libc,sched}/`), updated
      `hotwheelsturbo.yaml` (`c` + `rodata`), `Makefile`, `objdiff.json`, `report/us/`,
      `tools/cc.py` (`rglob` for `asm/data/**/*.rodata.s`), and pruned 11 stale entries from
      `tools/asm_allowlist.txt`. `legibility_report.py --check` passes (`0 src/unit_*.c`).
- [x] **F1** (2026-12-06) Global pass: shared types consolidated in `include/` (`car.c` adopting
      `include/ai.h` for `AiPath`/`BldRespawn` instead of `AiSlotState`/`RespawnRec_`,
      `menu_fsm.c` adopting `include/menu.h`, `libmus/aud_thread.c` adopting `SndConfig` from
      `include/snd.h`, `Menu_*`/`Scroller_*` prototypes moved to `include/menu.h` and pruned
      from `menu.c`/`save.c`; `CarsResult_` kept in `car.c` for GCC 2.7.2 matching),
      `legibility_report.py --check` passes (`0 D_`/`func_`/`unk`/`src/unit_*.c`; only the 6
      RSP microcode offsets inside `assets/rsp_text.bin` remain as `D_` in `symbol_addrs.txt`/
      `undefined_syms.txt`).
- [x] **F2** (2026-12-06) Docs: READMEs (en/es/pt-BR), `METRICS.md`, final `SESSION.md` summary;
      Spanish history in `SESSION.md`, `MATCH_LOG.md`, other docs (`ASSET_WORK_PLAN.md`,
      `CREDITS.md`, `MECHANICS.md`, `PS1_XREF.md`, `tools/match/{README,PATTERNS}.md`,
      `tools/REMASTER_HD.md`) and tool/source comments/messages translated to English
      (`legibility_report.py`: `0 es`); tag `legacy-1.0`.
- [x] **F3** (2026-12-06) Absolute zero: named all 6 RSP F3DEX2 microcode text/data symbol pairs
      (`gsp{F3DEX2,L3DEX2,F3DEX2_Rej,F3DEX2_NoN,F3DLX2_Rej,S2DEX2}_fifo{Text,Data}Start`) in
      `symbol_addrs.txt`, `undefined_syms.txt`, `asm/data/928B0.data.s`, and `asm/data/9D440.data.s`
      (0 `D_`/`func_`/`unk` anywhere in `symbol_addrs.txt`, `undefined_syms.txt`, `include/`, or
      `src/`), and named the remaining hex-offset fields in `RigidBody` (`include/physics.h`:
      `gravityMag`, `centerOffset`, `sleepFrames`) and `Car` (`include/car.h`: `inertia`,
      `centerOffset`, `angMom`, `frozen`, `sleepFrames`, `hasGroundNormal`) across all 8 callers.

### After `legacy-1.0`

- [ ] **T1** Refresh the local track editor (`tools/track_editor/`, not committed) from the
      final decomp names. Fixed on 2026-12-02: room origins, curved-quad rooms, delta
      waypoint drags, room flag labels 0x100/0x800, event deletion, WLD node matrices
      (absolute, not composed with the parent: `SceneNode_Draw`), prop OBBs (stored vector is
      the full size, node rotation; animated props and flag-1 sound markers follow their
      path; event-started paths rest at key 0), 3D track sounds (props, events and markers use
      `SndSrc_Play`'s per-track table, not `gSfxTable`); `verify_codecs.py` now
      checks room containment and WLD node placement. Pending:
      - `track_meta.py`: replace guessed names with names from the source (surface types:
        the source only gives meaning to 3, 4 (car flags 0x2000/0x1000) and 6 (off-road
        drag); track names; car flags set by room flags; link/event flags) and drop the
        "verified from source" claims that are not; name the `SFX_TABLE` (car/menu) sounds and
        `D_800EFD88.extra` (per-track 3D sounds) after L9.
      - `bld_codec.py`: the op 0 `remDist` field is a time (×0.1 s, `Bld_StepRacer`), not a
        distance; check `rightW`/`leftW` and the respawn record fields (L7, `AiPath`).
      - `scn_codec.py`: "spawns" are camera points (`CamSpawnPoint`, `race_cam.c`); name the
        event bytes after `seekKey` from L9 (`unit_69E80`, `TrackSfx_Trigger`).
      - New rooms (`createScnRoomBox`): connect them with portals and split neighbours
        (see `Coll_UpdateRooms`); until then the menu marks it as not working in-game.
      - WLD additions (pickups, props, sounds, cameras) change the file size: test in an
        emulator before removing the "experimental" marks; also check that nothing in the
        kept prefix points into the rewritten tail (`WorldData_Relocate`).

### Module names (filled in by each L task, applied by R1)

| Current | New |
|---|---|
| `src/unit_01050.c` | `src/audio.c` |
| `src/unit_06050.c` | `src/world.c` |
| `src/unit_0B140.c` | `src/input.c` |
| `src/unit_0D1F0.c` | `src/effects.c` |
| `src/unit_103B0.c` | `src/gfx.c` |
| `src/unit_13490.c` | `src/scene.c` |
| `src/unit_19D40.c` | `src/mesh.c` |
| `src/unit_1CC80.c` | `src/particles.c` |
| `src/unit_20830.c` | `src/sort_queue.c` |
| `src/unit_21150.c` | `src/bld.c` |
| `src/unit_22440.c` | `src/ai.c` |
| `src/unit_277E0.c` | `src/car_names.c` |
| `src/unit_27950.c` | `src/charset.c` |
| `src/unit_27A40.c` | `src/lang.c` |
| `src/unit_28C10.c` | `src/pickup.c` |
| `src/unit_2C6A0.c` | `src/race.c` |
| `src/unit_2F4F0.c` | `src/race_cam.c` |
| `src/unit_31E10.c` | `src/car.c` |
| `src/unit_39C90.c` | `src/collision.c` |
| `src/unit_464D0.c` | `src/debris.c` |
| `src/unit_47B70.c` | `src/car_engine.c` |
| `src/unit_482C0.c` | `src/race_clock.c` |
| `src/unit_48B00.c` | `src/containers.c` |
| `src/unit_48FA0.c` | `src/quat.c` |
| `src/unit_49CF0.c` | `src/hud.c` |
| `src/unit_4D480.c` | `src/rigid_body.c` |
| `src/unit_4F640.c` | `src/race_view.c` |
| `src/unit_4FB80.c` | `src/replay.c` |
| `src/unit_4FE30.c` | `src/track_obj.c` |
| `src/unit_50510.c` | `src/save.c` |
| `src/unit_53B30.c` | `src/menu.c` |
| `src/unit_68D10.c` | `src/menu_input.c` |
| `src/unit_699E0.c` | `src/menu_font.c` |
| `src/unit_69E80.c` | `src/menu_fsm.c` |
| `src/unit_6ADC0.c` | `src/pause.c` |
| `src/unit_6AE90.c` | `src/pause_ui.c` |
| `src/unit_6C240.c` | `src/pause_menu.c` |
| `src/unit_6E0C0.c` | `src/boot.c` |
| `src/unit_6E200.c` | `src/audio_task.c` |
| `src/unit_6E480.c` | `src/snd_alloc_global.c` |
| `src/unit_6E4B0.c` | `src/snd_play.c` |
| `src/unit_6E4F0.c` | `src/audio_task_cb.c` |
| `src/unit_6E530.c` | `src/audio_task_event.c` |
| `src/unit_6E5A0.c` | `src/snd_mem.c` |
| `src/unit_6E610.c` | `src/snd_driver.c` |

## Verification after each task

macOS `make` tracks time to the second: delete the ELF and the ROM first, or a stale build
can pass.

```sh
rm -f build/hotwheelsturbo.elf build/hotwheelsturbo.z64
make                                         # SHA-1 check
python3 tools/match/verify_funcs.py
python3 tools/check_no_asm.py
python3 tools/check_shiftability.py --fail-on medium
python3 tools/objdiff_report.py              # never below the previous percentage
python3 tools/legibility_report.py --nonzero  # counts left per file (from L0 on)
```

After changing `symbol_addrs.txt` or `hotwheelsturbo.yaml`: try `make split` in a scratch
copy first, then run `rm -rf asm/nonmatchings asm/data && make split` in the tree.

Before each commit the agent runs `make clean && make` itself (approved by the user on
2026-12-01); the commit needs no further confirmation.

## Commits

- One commit per finished task, after `make clean && make` passes.
- English messages; trailer `Co-Authored-By: Claude <noreply@anthropic.com>`; author
  Orymizak.
- Stage files by name. Never commit `tools/` except the build and verification scripts
  listed in `.gitignore`; custom tools (viewers, exporters, permuter helpers) stay local.
- The user may add `TODO (Clean version)` comments in `src/`: never overwrite them; include
  them in the commit and mention them.

## Logs

- `SESSION.md`: a short entry per session (what changed, verification, objdiff %).
- `MATCH_LOG.md`: an entry per newly matched function (libc, libultra).
- `METRICS.md`: objdiff is the only source of percentages.
