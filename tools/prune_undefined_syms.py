#!/usr/bin/env python3
"""Drop from undefined_syms_auto.txt the symbols that are defined somewhere else.

splat lists there every symbol from symbol_addrs.txt it found referenced, as
`name = 0x800F20F5;`, even when asm/data already defines it with a label. A linker
script assignment wins over the label, so the symbol would stay at its original
address if code or data before it changed size. Symbols that undefined_syms.txt
defines (for example as an expression of another symbol) are dropped too, because
the auto file is linked after it and would override them.

Runs after `make split`; the matching ROM does not change.
"""
import glob
import re

AUTO = "undefined_syms_auto.txt"
MANUAL = "undefined_syms.txt"

defined = set()
for path in glob.glob("asm/**/*.s", recursive=True):
    if "/nonmatchings/" in path:  # not linked unless a C file includes it
        continue
    with open(path) as f:
        defined.update(re.findall(r"^\s*(?:dlabel|glabel|alabel)\s+(\w+)", f.read(), re.M))
with open(MANUAL) as f:
    defined.update(re.findall(r"^\s*(\w+)\s*=", f.read(), re.M))

with open(AUTO) as f:
    lines = f.readlines()
kept = [l for l in lines if not (m := re.match(r"\s*(\w+)\s*=", l)) or m.group(1) not in defined]
with open(AUTO, "w") as f:
    f.writelines(kept)
print(f"{AUTO}: dropped {len(lines) - len(kept)} symbols defined elsewhere")
