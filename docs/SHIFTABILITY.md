# Shiftability audit

Can code or data change size without breaking the game? **Yes, within the headroom
below.** Every pointer and ROM offset that the matching build kept as a number now
resolves through a symbol, so it follows its target. The ROM is unchanged
(SHA-1 `94913a07…`).

## Method

The check is static and needs an up-to-date `make`. It reads the relocations of every
linked object: a value the linker patches moves with its target; a value it does not
patch stays where it is. It reports:

| Severity | Finding |
|---|---|
| HIGH | `lui` of a main-segment address without a HI16 relocation |
| HIGH | data/rodata word holding a main-segment address without a relocation |
| HIGH | absolute symbol (`undefined_syms*.txt`) that a linked object uses and that falls inside the main segment (virtual or physical) or the file area |
| HIGH | `0x80xxxxxx` literal in C inside the main segment |
| MEDIUM | data word equal to a file's ROM start/end (`rom_files_*_ROM_START/END`) without a relocation |
| LOW | other `0x80xxxxxx` literals in C (fixed memory map above the segment) |

Raw asset blobs under `build/assets/` are skipped: they are data loaded at run time,
and their bytes do not move with the code.

```sh
make && python3 tools/check_shiftability.py            # summary
python3 tools/check_shiftability.py --verbose          # every finding
python3 tools/check_shiftability.py --fail-on high     # exit 1 if any HIGH remains
```

## Findings and fixes (2026-12-01)

Main segment: RAM `0x80060450–0x8014ECD0`, ROM `0x1050–0xA2A70`; file area ROM
`0xA2A70–0xBCFAC0`. No unrelocated `lui` was found in code. Every fix keeps the
matching ROM: a number becomes a symbol with the same value.

| # | Was | Count | Fix |
|---|---|---|---|
| 1 | `gFileTable` stored each file's ROM start/end as literals | 402 | `src/file_table.c` builds the table from the `ROM_FILES` X-macro with the splat symbols `rom_files_<file>_ROM_START/END` |
| 2 | Labels that `asm/data` defines were also assigned fixed addresses in `undefined_syms_auto.txt`; the linker script assignment wins | 102 | `tools/prune_undefined_syms.py` runs after `make split` and drops symbols defined by a label or by `undefined_syms.txt` |
| 3 | Display lists passed as physical (segment 0) addresses: `D_F1CF8`, `D_F1EB8`, `D_F1F20` | 3 | `undefined_syms.txt` defines them as `D_800F1CF8 - 0x80000000`, etc.; the display lists got labels in `symbol_addrs.txt` |
| 4 | Microcode table `D_800F1CC8` held text addresses inside the `rsp_text` blob as numbers; `D_800E7AA0`, `D_800E7B70` were absolute | 8 | Labels in `symbol_addrs.txt`, defined in `undefined_syms.txt` as offsets from `_binary_assets_rsp_text_bin_start` |
| 5 | Last entry of the track-name table `D_800F9FE0` was split into bytes by a false label `D_800FA00F` (from `D_800FA010[track - 1]`) | 1 | `D_800F9FE0` has `size:0x30`; the entry is `.word D_80101100` again |
| 6 | `__osCleanupThread = 0x800E3AA8`, a label inside the `__osException` assembly | 1 | `__osException + 0x958`; libultra itself is untouched |
| 7 | Fixed memory map: frame buffers, heaps and the Z-buffer at `0x80200000` and above, plus `0x80000000`-based masks | 47 (LOW) | Kept. Collect them in one header when a build needs to move them |

**Headroom:** the lowest fixed address above the segment is `0x80200000`, `0xB1330`
bytes (about 708 KB) after `main_BSS_END`. Code, data and BSS can grow by at most that
much before they overwrite fixed buffers.

### Shift test

A function of 0x70 bytes was added at the end of `src/unit_01050.c` in a scratch
copy. Everything after it moved by 0x70, and the linked ROM was checked word by word:
the microcode table, the physical display-list address, the track-name table, the
first and last file-table entries and `__osCleanupThread` all pointed to the moved
targets.

## CI

The ROM cannot be distributed, so GitHub CI cannot build or check the SHA-1
(`report.yml` already uploads a report generated locally). The workflow that exists,
`check-asm.yml`, needs no ROM. The shiftability check, `verify_funcs.py` and the SHA-1
run locally before each commit:

```sh
make && python3 tools/match/verify_funcs.py && python3 tools/check_no_asm.py \
  && python3 tools/check_shiftability.py
```

A self-hosted runner with the ROM would allow the full check on every push. That is
the user's decision.
