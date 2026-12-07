#!/usr/bin/env python3
"""cc.py <-O2|-O0|...> <src.c> <out.o>: compiles with GCC 2.7.2 without duplicating .rodata.

The ROM links its .rodata from asm/data/*.rodata.s, so anything the compiler emits on its own
(doubles such as 2^32 for u32 -> f64 and switch jump tables) must not be emitted again:
each converted function points to the existing symbols, per rodata_refs.txt.

- `li.d $f,VALUE` becomes `l.d $f,D_xxx`, after verifying the ROM stores that value at D_xxx.
- Switch tables are stripped and their labels take the global name (jtbl_Lxxx) expected by the ROM table.

A function without an entry in rodata_refs.txt is left untouched."""
import os, re, struct, subprocess, sys, tempfile
from pathlib import Path

TC = "tools/gcc_2.7.2/"
FLAGS = ["-G0", "-mips3", "-mgp32", "-mfp32", "-Iinclude", "-Itools/ultralib/include", "-Itools/ultralib/include/PR",
         "-Itools/ultralib/include/compiler/gcc", "-Itools/ultralib/src",
         "-D_LANGUAGE_C", "-D_MIPS_SZLONG=32", "-DBUILD_VERSION=VERSION_K", "-DNDEBUG", "-DF3DEX_GBI_2"]
REFS = Path("rodata_refs.txt")
ROM_PATH = Path("baserom.z64")
R = lambda v: v - 0x80060400 + 0x1000


class Refs:
    def __init__(self):
        self.refs = {}
        if REFS.exists():
            for line in REFS.read_text().splitlines():
                p = line.split()
                if p and not p[0].startswith("#"):
                    self.refs[p[0]] = p[1:]
        self.rom = None
        self.tables = None

    def double_at(self, sym):
        if self.rom is None:
            self.rom = ROM_PATH.read_bytes()
        return struct.unpack_from(">d", self.rom, R(int(sym[2:], 16)))[0]

    def bytes_at(self, sym, n):
        if self.rom is None:
            self.rom = ROM_PATH.read_bytes()
        a = R(int(sym[2:], 16))
        return self.rom[a:a + n]

    def table(self, sym):
        if self.tables is None:
            self.tables = {}
            for path in Path("asm/data").rglob("*.rodata.s"):
                current = None
                for line in path.read_text().splitlines():
                    m = re.match(r"dlabel (\S+)", line)
                    if m:
                        current = self.tables.setdefault(m.group(1), [])
                        continue
                    if line.startswith("enddlabel"):
                        current = None
                    m = re.search(r"\.word (\S+)", line)
                    if m and current is not None:
                        current.append(m.group(1))
        return self.tables.get(sym, [])


def rewrite_function(lines, name, refs, db, blocks=None, used=None):
    """Return the function's lines with its .rodata references resolved."""
    blocks = blocks if blocks is not None else {}
    used = used if used is not None else set()
    out, i, aliases, tables, k = [], 0, {}, {}, 0
    # First, switch tables.
    body = []
    while k < len(lines):
        line = lines[k]
        if line.strip().startswith(".section") and ".rodata" in line:
            j = k + 1
            while lines[j].strip() != ".text":
                j += 1
            block = lines[k + 1:j]
            words = [re.match(r"\s*\.word\s+(\.L\w+)", l) for l in block]
            words = [w.group(1) for w in words if w]
            label = next((re.match(r"(\.L\w+):", l).group(1) for l in block if re.match(r"\.L\w+:", l)), None)
            if words and label:
                tables[label] = words
                k = j + 1
                continue
        body.append(line)
        k += 1
    for line in body:
        m = re.match(r"\s*li\.d\s+(\$f?\d+),(\S+)", line)
        if m and float(m.group(2)) != 0.0:
            if i >= len(refs):
                raise SystemExit(f"{name}: li.d {m.group(2)} missing reference in rodata_refs.txt")
            sym = refs[i]
            if not sym.startswith("D_") or db.double_at(sym) != float(m.group(2)):
                raise SystemExit(f"{name}: li.d {m.group(2)} does not match {sym}")
            # On integer registers ($n,$n+1 pair) the assembler expands this to two lws with one lui.
            out.append(f"\t{'l.d' if m.group(1).startswith('$f') else 'ld'}\t{m.group(1)},{sym}")
            i += 1
            continue
        m = re.match(r"\s*l\.d\s+\$f\d+,(D_[0-9A-F]{8})\b", line)
        if m and i < len(refs) and refs[i] == m.group(1):
            i += 1
        # Initialized local table (e.g. an array of doubles): gcc copies it from .LCn; use the ROM's copy.
        m = re.match(r"(\s*la\s+\$\d+,)(\.LC\d+)\s*$", line)
        if m and m.group(2) in blocks:
            if i >= len(refs) or not refs[i].startswith("D_"):
                raise SystemExit(f"{name}: table {m.group(2)} missing reference in rodata_refs.txt")
            sym = refs[i]
            data = blocks[m.group(2)]
            if db.bytes_at(sym, len(data)) != data:
                raise SystemExit(f"{name}: {m.group(2)} does not match {sym}")
            used.add(m.group(2))
            i += 1
            out.append(f"{m.group(1)}{sym}")
            continue
        # When the table base is hoisted out of the loop, gcc loads it with `la $r,.Ln` instead of `lw $r,.Ln($x)`.
        m = re.match(r"(\s*la\s+\$\d+,)(\.L\w+)()\s*$", line)
        if not (m and m.group(2) in tables):
            m = re.match(r"(\s*lw\s+\$\d+,)(\.L\w+)(\(\$\d+\))", line)
        if m and m.group(2) in tables:
            if i >= len(refs) or not refs[i].startswith("jtbl_"):
                raise SystemExit(f"{name}: jump table missing reference in rodata_refs.txt")
            sym = refs[i]
            i += 1
            rom_table = db.table(sym)
            words = tables[m.group(2)]
            if len(rom_table) < len(words):
                raise SystemExit(f"{name}: table {sym} has {len(rom_table)} entries, switch has {len(words)}")
            for ours, theirs in zip(words, rom_table):
                if aliases.setdefault(ours, theirs) != theirs:
                    raise SystemExit(f"{name}: table {sym} does not match switch shape")
            out.append(f"{m.group(1)}{sym}{m.group(3)}")
            continue
        out.append(line)
    result = []
    for line in out:
        result.append(line)
        m = re.match(r"(\.L\w+):", line)
        if m and m.group(1) in aliases:
            result += [f"\t.globl\t{aliases[m.group(1)]}", f"{aliases[m.group(1)]}:"]
    return result


def data_blocks(lines):
    """{.LCn: bytes} for .word/.byte blocks emitted by gcc to initialize local arrays."""
    blocks, current = {}, None
    for line in lines:
        m = re.match(r"(\.LC\d+):\s*$", line)
        if m:
            current = blocks.setdefault(m.group(1), bytearray())
            continue
        w = re.match(r"\s*\.word\s+(0x[0-9a-fA-F]+|-?\d+)\b", line)
        if current is not None and w:
            current += struct.pack(">I", int(w.group(1), 0) & 0xFFFFFFFF)
            continue
        b = re.match(r"\s*\.byte\s+(0x[0-9a-fA-F]+|-?\d+)\s*$", line)
        if current is not None and b:
            current.append(int(b.group(1), 0) & 0xFF)
            continue
        h = re.match(r"\s*\.half\s+(0x[0-9a-fA-F]+|-?\d+)\s*$", line)
        if current is not None and h:
            current += struct.pack(">H", int(h.group(1), 0) & 0xFFFF)
            continue
        z = re.match(r"\s*\.space\s+(\d+)\s*$", line)
        if current is not None and z:
            current += bytes(int(z.group(1)))
            continue
        current = None
    return {k: bytes(v) for k, v in blocks.items() if v}


def rewrite(text, db):
    lines, out, k = text.split("\n"), [], 0
    blocks, used = data_blocks(lines), set()
    while k < len(lines):
        m = re.match(r"\s*\.ent\s+(\w+)", lines[k])
        if not m or m.group(1) not in db.refs:
            out.append(lines[k])
            k += 1
            continue
        end = k
        while not re.match(r"\s*\.end\s+%s\b" % m.group(1), lines[end]):
            end += 1
        out += rewrite_function(lines[k:end], m.group(1), db.refs[m.group(1)], db, blocks, used)
        k = end
    if used:
        kept, skip = [], False
        for line in out:
            m = re.match(r"(\.LC\d+):\s*$", line)
            if m:
                skip = m.group(1) in used
                if skip:
                    continue
            elif skip and re.match(r"\s*\.(word|byte)\s", line):
                continue
            else:
                skip = False
            kept.append(line)
        out = kept
    return "\n".join(out)


def compile_c(opt, src, obj, db=None):
    """Return (exit_code, stderr)."""
    db = db or Refs()
    fd, tmp = tempfile.mkstemp(suffix=".s", dir=os.path.dirname(os.path.abspath(obj)))
    os.close(fd)
    try:
        cmd = [TC + "gcc", "-B" + TC, opt, *FLAGS]
        r = subprocess.run(cmd + ["-S", "-o", tmp, str(src)], capture_output=True, text=True)
        if r.returncode:
            return r.returncode, r.stderr
        try:
            Path(tmp).write_text(rewrite(Path(tmp).read_text(), db))
        except SystemExit as e:
            return 1, str(e)
        r = subprocess.run(cmd + ["-c", "-o", str(obj), tmp], capture_output=True, text=True)
        return r.returncode, r.stderr
    finally:
        # gcc deletes its output on failure
        if os.path.exists(tmp):
            os.unlink(tmp)


def main():
    opt, src, obj = sys.argv[1:4]
    code, err = compile_c(opt, src, obj)
    sys.stderr.write(err + ("\n" if err and not err.endswith("\n") else ""))
    sys.exit(code)


if __name__ == "__main__":
    main()
