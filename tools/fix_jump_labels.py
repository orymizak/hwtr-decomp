#!/usr/bin/env python3
"""Prepares splat-generated jump table labels for binutils 2.6.

binutils 2.6 treats every .L symbol as local even when marked .global, and rodata tables
end up in a different object when their function is included from C via INCLUDE_ASM.
So they are renamed and jlabel becomes global; splat regenerates include/labels.inc on each split.
"""
import glob
import re

files = glob.glob("asm/**/*.s", recursive=True)
sources = {path: open(path).read() for path in files}

labels = set()
for source in sources.values():
    labels.update(re.findall(r"^\s*jlabel (\.L\w+)", source, re.M))
    # A function already in C has no jlabel, but the ROM table still names its labels.
    labels.update(re.findall(r"\.word (\.L\w+)", source))

pattern = re.compile(r"\.L\w+")
for path, source in sources.items():
    fixed = pattern.sub(lambda m: "jtbl_" + m.group(0)[1:] if m.group(0) in labels else m.group(0), source)
    if fixed != source:
        with open(path, "w") as f:
            f.write(fixed)

with open("include/labels.inc") as f:
    labels_inc = f.read()
with open("include/labels.inc", "w") as f:
    f.write(labels_inc.replace(".macro jlabel label, visibility=local", ".macro jlabel label, visibility=global"))
