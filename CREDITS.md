# Original Files

This working copy uses files from the original game, extracted from the owner's copy of the ROM. None of them are tracked in git: `.gitignore` excludes them. Game paths are relative to the repository root.

| File in this working copy | Source | Usage |
|---|---|---|
| `baserom.z64` | `baserom.z64` (SHA-1 `94913a07e49005ffd43dfdfa16ff5862bdb93748`) | Reference ROM: the build must match it byte-for-byte |
| `asm/` | Extracted from `baserom.z64` with `make split` (splat) | Code and data not yet converted to C |
| `assets/ipl3.bin`, `assets/padding.bin`, `assets/rsp_text.bin` | Extracted from `baserom.z64` | Boot header, padding, and RSP microcode, linked as-is |
| `assets/rom_files/` | Extracted from `baserom.z64` | The 201 game files, linked as-is |
| `assets/files/` | Decompressed from those 201 files with `make extract` | Reading `Tuning.prm`, `.CWH`, and `.DUP` for `MECHANICS.md` |
| `build/hotwheelsturbo.z64` | Built from this working copy | Recompiled ROM, identical to the original |
| `ghidra_work/` | Exported with Ghidra from the original project | Type context for m2c and reference pseudocode |

Third-party tools used unmodified and untracked: GCC 2.7.2 and binutils 2.6 from decompals, in `tools/gcc_2.7.2/`.

Controller glyphs in `tools/input_prompts/` (used by the car viewer): Kenney "Input Prompts" 1.1, www.kenney.nl, CC0 1.0 (see `tools/input_prompts/LICENSE.txt`).
