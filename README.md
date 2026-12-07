# Hot Wheels Turbo Racing (N64, USA): decompilation

**English** | [Español](README.es.md) | [Português (Brasil)](README.pt-BR.md)

[![Progress](https://bytematch.dev/orymizak/hwtr-decomp.svg)](https://bytematch.dev/orymizak/hwtr-decomp)

[<img src="report/us/units.svg" width="1024" height="320" alt="Progress treemap: one tile per function, grouped by unit; green is matched C, gray is still assembly">](https://bytematch.dev/orymizak/hwtr-decomp)

A C reconstruction of the code of *Hot Wheels Turbo Racing* for the Nintendo 64. The goal is for the
code to compile into a ROM that is byte-for-byte identical to the original.

**This repository does not contain the ROM, game assets or any compiled game code.** You need your own
legally obtained copy of the ROM: everything else is extracted from it on your machine. Do not share the
ROM, `assets/`, `asm/` or `build/`.

## Status

The ROM rebuilds byte-for-byte identically, and all 236 units (1,965 functions) match 100.00% in objdiff.

<!-- progress -->
| Area | Functions | Code bytes | Progress |
|---|---|---|---|
| total | 1914/1914 | 554576/554576 | 100.00% |
| game | 1373/1373 | 446896/446896 | 100.00% |
| audio | 188/188 | 32608/32608 | 100.00% |
| system | 87/87 | 10064/10064 | 100.00% |
| libultra | 239/239 | 60640/60640 | 100.00% |
| libc | 27/27 | 4368/4368 | 100.00% |
<!-- /progress -->

`make progress` updates this table.

- **Compiler:** a KMC-compatible GCC 2.7.2 reproduces the tested functions exactly. Optimization flags vary
  per file (`-O2`, `-O3` for most of libultra, `-O0` in a few places).
- **Libraries:** libultra (SDK 2.0K/L), libc and an audio driver are separated from the game in the ROM map.
  libultra and libaudio functions were identified by compiling [ultralib](https://github.com/decompals/ultralib)
  and comparing. ultralib is not included: `make toolchain` clones it into `tools/ultralib` and the C code
  uses its SDK headers (`PR/ultratypes.h`, …).
- **.rodata:** starts at ROM offset `0x9F3B0` and is split per unit in `asm/data/`. `tools/cc.py` makes the C
  code use those symbols instead of emitting duplicates.
- **Legacy 1.0 complete:** game, audio, system, libc (C + KMC runtime `ll.s`), and libultra (ultralib `.s` + C) all match 100%.
- **Shiftable:** pointers and ROM offsets go through symbols, so code can change size; see
  [docs/SHIFTABILITY.md](docs/SHIFTABILITY.md).

## Required ROM

| | |
|---|---|
| File | `baserom.z64` (big-endian) |
| Size | 12,582,912 bytes |
| SHA-1 | `94913a07e49005ffd43dfdfa16ff5862bdb93748` |
| Internal ID | `NHWE` |

## Requirements

- Python 3 with the dependencies in `requirements.txt`, e.g. in a virtual environment
- GNU Make and `curl`
- MIPS binutils:
  - macOS: `brew install mips-linux-gnu-binutils`
  - Debian/Ubuntu: `apt install binutils-mips-linux-gnu`
- GCC 2.7.2 for MIPS, binutils 2.6 and the ultralib headers, installed by `make toolchain`

On Apple Silicon Macs the compiler is an x86_64 binary and needs Rosetta:
`softwareupdate --install-rosetta`.

## Building

```sh
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
cp /path/to/your/rom.z64 baserom.z64
make toolchain
make split
make
```

`make` builds `build/hotwheelsturbo.z64` and checks its SHA-1.

`python3 main.py` builds, checks the ROM and every C function, and prints the progress. It is not the game.

To extract and decompress the game's 201 files into `assets/files/`:

```sh
make extract
```

## Layout

| Path | Contents |
|---|---|
| `src/` | reconstructed C code |
| `include/` | headers and assembler macros |
| `hotwheelsturbo.yaml` | ROM map for [splat](https://github.com/ethteck/splat) |
| `symbol_addrs.txt` | identified symbols |
| `tools/extract_files.py` | file extractor and decompressor |
| `tools/check_no_asm.py`, `tools/check_shiftability.py`, `tools/match/verify_funcs.py` | build checks |
| `docs/` | technical notes |

`make split` generates `asm/`, `assets/` and the linker script from your ROM. None of that is versioned.

## License

The original tooling, build scripts and documentation in this repository are released under the [MIT License](LICENSE).
Decompiled code is provided for preservation and research purposes; the game and the Nintendo 64 SDK remain the property of their respective owners.
No ROM or game assets are included: you need your own legally obtained copy of the game to build it.
