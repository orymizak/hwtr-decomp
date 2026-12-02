#!/usr/bin/env python3
"""Report what would break if code or data changed size or address (shiftability).

The build must be up to date (`make`). The check is static: it reads the
relocations of every object the linker script lists, so a value counts as a
pointer only if the linker did not patch it.

Findings:
  HIGH    unrelocated `lui` of a main-segment address (text)
  HIGH    unrelocated word holding a main-segment address (data/rodata)
  HIGH    absolute symbol (undefined_syms*.txt) inside a segment that moves
  MEDIUM  unrelocated word equal to a file's ROM start/end (data/rodata)
  HIGH    0x80xxxxxx literal in C that points inside the main segment
  LOW     other 0x80xxxxxx literals in C (fixed memory map above the segment)

Usage: python3 tools/check_shiftability.py [--verbose] [--fail-on high|medium|low]
Exit status is 1 when a finding at or above --fail-on exists (default: never).
"""
import argparse
import re
import struct
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ELF = ROOT / "build" / "hotwheelsturbo.elf"
LD_SCRIPT = ROOT / "hotwheelsturbo.ld"
ABS_FILES = ["undefined_syms.txt", "undefined_syms_auto.txt"]
SEVERITIES = ["HIGH", "MEDIUM", "LOW"]

SHT_SYMTAB, SHT_REL, SHN_ABS = 2, 9, 0xFFF1


class Elf:
    """Minimal big-endian ELF32 reader: sections, symbols, REL relocations."""

    def __init__(self, path):
        self.data = data = Path(path).read_bytes()
        shoff, = struct.unpack_from(">I", data, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from(">HHH", data, 0x2E)
        self.sections = []
        for i in range(shnum):
            f = struct.unpack_from(">IIIIIIIIII", data, shoff + i * shentsize)
            self.sections.append(dict(name_off=f[0], type=f[1], addr=f[3], offset=f[4],
                                      size=f[5], link=f[6], info=f[7], entsize=f[9]))
        strtab = self.sections[shstrndx]
        for s in self.sections:
            s["name"] = self._str(strtab, s["name_off"])

    def _str(self, sec, off):
        start = sec["offset"] + off
        return self.data[start:self.data.index(b"\0", start)].decode()

    def contents(self, sec):
        return self.data[sec["offset"]:sec["offset"] + sec["size"]]

    def symbols(self):
        for s in self.sections:
            if s["type"] != SHT_SYMTAB:
                continue
            strs = self.sections[s["link"]]
            for i in range(s["size"] // 16):
                name, value, size, info, other, shndx = struct.unpack_from(
                    ">IIIBBH", self.data, s["offset"] + i * 16)
                yield self._str(strs, name), value, shndx

    def reloc_offsets(self):
        """{target section index: set of relocated offsets}."""
        out = defaultdict(set)
        for s in self.sections:
            if s["type"] == SHT_REL:
                for i in range(s["size"] // 8):
                    off, = struct.unpack_from(">I", self.data, s["offset"] + i * 8)
                    out[s["info"]].add(off)
        return out


def symbol_map(elf):
    return {name: value for name, value, _ in elf.symbols() if name}


def object_files():
    text = LD_SCRIPT.read_text()
    return sorted(set(re.findall(r"build/[^\s()]+\.o", text)))


def scan_objects(ram, rom_bounds, findings):
    lo, hi = ram
    for rel in object_files():
        path = ROOT / rel
        if rel.startswith("build/assets/") or not path.exists():  # raw blobs, not code
            continue
        elf = Elf(path)
        relocs = elf.reloc_offsets()
        for idx, sec in enumerate(elf.sections):
            name = sec["name"]
            kind = name.split(".")[1] if name.startswith(".") else ""
            if kind not in ("text", "data", "rodata") or sec["size"] == 0 or sec["type"] == 8:
                continue
            body = elf.contents(sec)
            done = relocs.get(idx, set())
            for off in range(0, len(body) - 3, 4):
                if off in done:
                    continue
                word, = struct.unpack_from(">I", body, off)
                where = f"{rel}:{name}+0x{off:X}"
                if kind == "text":
                    if word >> 26 == 0x0F:  # lui
                        imm = word & 0xFFFF
                        if lo >> 16 <= imm <= (hi - 1) >> 16 and imm != 0x8000:
                            findings.append(("HIGH", "lui-unrelocated", where,
                                             f"lui 0x{imm:04X} without HI16 relocation"))
                elif lo <= word < hi:
                    findings.append(("HIGH", "pointer-unrelocated", where,
                                     f"word 0x{word:08X} points into the main segment"))
                elif word in rom_bounds:
                    findings.append(("MEDIUM", "rom-offset-literal", where,
                                     f"word 0x{word:06X} equals {rom_bounds[word]}"))


def undefined_refs():
    """{symbol: [objects that reference it]} over the linked objects."""
    refs = defaultdict(list)
    for rel in object_files():
        path = ROOT / rel
        if rel.startswith("build/assets/") or not path.exists():
            continue
        for name, _, shndx in Elf(path).symbols():
            if name and shndx == 0:
                refs[name].append(rel)
    return refs


def scan_absolute_symbols(ram, rom_main, rom_files, findings):
    refs = undefined_refs()
    # Segment-0 display-list addresses are physical: 0x800F1CF8 is used as 0x000F1CF8.
    phys = (ram[0] & 0x1FFFFFFF, ram[1] & 0x1FFFFFFF)
    regions = [("main RAM", *ram), ("main RAM (physical, segment 0)", *phys),
               ("main ROM", *rom_main), ("file area ROM", *rom_files)]
    for fname in ABS_FILES:
        path = ROOT / fname
        if not path.exists():
            continue
        for line in path.read_text().splitlines():
            m = re.match(r"\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;", line)
            if not m:
                continue
            name, value = m.group(1), int(m.group(2), 16)
            if name not in refs:
                continue  # listed but not linked by anything
            for label, start, end in regions:
                if start <= value < end:
                    users = ", ".join(sorted(set(refs[name])))
                    findings.append(("HIGH", "absolute-symbol", fname,
                                     f"{name} = 0x{value:X} is fixed inside {label} (used by {users})"))
                    break


def scan_sources(ram, findings):
    pat = re.compile(r"\b0x80[0-9A-Fa-f]{6}\b")
    for path in sorted(list((ROOT / "src").rglob("*.c")) + list((ROOT / "include").rglob("*.h"))):
        for n, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
            if "INCLUDE_ASM" in line or line.lstrip().startswith(("/*", "*", "//")):
                continue
            code = re.sub(r"/\*.*?\*/|//.*", "", line)  # addresses in comments are notes
            for lit in pat.findall(code):
                where = f"{path.relative_to(ROOT)}:{n}"
                if ram[0] <= int(lit, 16) < ram[1]:
                    findings.append(("HIGH", "c-literal-in-segment", where,
                                     f"{lit} is an address inside the main segment"))
                else:
                    findings.append(("LOW", "c-literal", where, f"{lit} in source"))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--verbose", action="store_true", help="list every finding")
    ap.add_argument("--fail-on", choices=["high", "medium", "low"])
    args = ap.parse_args()

    if not ELF.exists():
        sys.exit(f"{ELF.relative_to(ROOT)} missing: run make first")
    syms = symbol_map(Elf(ELF))
    ram = (syms["main_VRAM"], syms["main_BSS_END"])
    rom_main = (syms["main_ROM_START"], syms["main_ROM_END"])
    starts = [v for k, v in syms.items() if k.startswith("rom_files_") and k.endswith("_ROM_START")]
    ends = [v for k, v in syms.items() if k.startswith("rom_files_") and k.endswith("_ROM_END")]
    rom_files = (min(starts), max(ends))
    # Exact ROM boundaries of the files: a literal equal to one is a fixed offset.
    rom_bounds = {v: k for k, v in syms.items()
                  if k.startswith("rom_files_") and k.endswith(("_ROM_START", "_ROM_END"))}

    findings = []
    scan_objects(ram, rom_bounds, findings)
    scan_absolute_symbols(ram, rom_main, rom_files, findings)
    scan_sources(ram, findings)

    print(f"main RAM 0x{ram[0]:08X}-0x{ram[1]:08X}, main ROM 0x{rom_main[0]:X}-0x{rom_main[1]:X}, "
          f"file area ROM 0x{rom_files[0]:X}-0x{rom_files[1]:X}")
    fixed = sorted({int(re.search(r"0x[0-9A-Fa-f]+", f[3]).group(0), 16)
                    for f in findings if f[1] == "c-literal"})
    above = [a for a in fixed if a >= ram[1]]
    if above:
        print(f"Headroom: lowest fixed address above the segment is 0x{above[0]:08X} "
              f"(0x{above[0] - ram[1]:X} bytes after main_BSS_END)")
    by_file = defaultdict(lambda: defaultdict(int))
    for sev, cat, where, _ in findings:
        by_file[(sev, cat)][where.split(":")[0]] += 1
    for sev in SEVERITIES:
        cats = sorted({c for s, c in by_file if s == sev})
        for cat in cats:
            files = by_file[(sev, cat)]
            print(f"\n{sev} {cat}: {sum(files.values())} in {len(files)} file(s)")
            for f, n in sorted(files.items(), key=lambda kv: -kv[1]):
                print(f"  {n:5d}  {f}")
    if args.verbose:
        print("\nDetails:")
        for sev, cat, where, msg in sorted(findings):
            print(f"  {sev:6s} {cat:20s} {where}  {msg}")

    if args.fail_on:
        limit = SEVERITIES.index(args.fail_on.upper())
        if any(SEVERITIES.index(f[0]) <= limit for f in findings):
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
