#!/usr/bin/env python3
"""Shows how much code is in C, by bytes and functions. Requires a build (make)."""
import glob
import re
import subprocess
import sys
from pathlib import Path

ELF = "build/hotwheelsturbo.elf"
NM = "mips-linux-gnu-nm"

ZONES = [
    ("juego", 0x80060450, 0x800CD600),
    ("audio", 0x800CD600, 0x800D5560),
    ("sistema", 0x800D5560, 0x800D7CB0),
    ("libultra", 0x800D7CB0, 0x800E6990),
    ("libc", 0x800E6990, 0x800E7AA0),
]
CODE_START = ZONES[0][1]
CODE_END = ZONES[-1][2]


def c_functions():
    """Functions written in C: ELF symbols without a sibling NON_MATCHING symbol from INCLUDE_ASM."""
    names, asm = set(), set()
    for line in subprocess.check_output([NM, ELF], text=True).splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in "Tt":
            if parts[2].endswith(".NON_MATCHING"):
                asm.add(parts[2][: -len(".NON_MATCHING")])
            else:
                names.add(parts[2])
    return names - asm


def main():
    symbols = []
    for line in subprocess.check_output([NM, "-n", ELF], text=True).splitlines():
        parts = line.split()
        # nonmatching adds a second symbol per function; jtbl_L are jump-table labels
        if len(parts) == 3 and parts[1] == "T" and "NON_MATCHING" not in parts[2] and not parts[2].startswith("jtbl_L") and CODE_START <= int(parts[0], 16) < CODE_END:
            symbols.append((int(parts[0], 16), parts[2]))

    done = c_functions()
    table_es = ["| Zona | Funciones | Bytes de código | Avance |", "|---|---|---|---|"]
    table_en = ["| Area | Functions | Code bytes | Progress |", "|---|---|---|---|"]
    table_pt = ["| Área | Funções | Bytes de código | Progresso |", "|---|---|---|---|"]
    english = {"juego": "game", "sistema": "system"}
    portuguese = {"juego": "jogo"}
    print(f"{'area':10} {'functions':>13} {'bytes':>17} {'progress':>8}")
    rows = [("total", CODE_START, CODE_END)] + ZONES
    for name, start, end in rows:
        funcs = c_funcs = c_bytes = 0
        for i, (addr, symbol) in enumerate(symbols):
            if start <= addr < end:
                funcs += 1
                if symbol in done:
                    c_funcs += 1
                    next_addr = symbols[i + 1][0] if i + 1 < len(symbols) else CODE_END
                    c_bytes += next_addr - addr
        size = end - start
        print(f"{english.get(name, name):10} {c_funcs:5}/{funcs:<7} {c_bytes:8}/{size:<8} {c_bytes / size * 100:7.2f}%")
        table_es.append(f"| {name} | {c_funcs}/{funcs} | {c_bytes}/{size} | {c_bytes / size * 100:.2f} % |")
        table_en.append(f"| {english.get(name, name)} | {c_funcs}/{funcs} | {c_bytes}/{size} | {c_bytes / size * 100:.2f}% |")
        table_pt.append(f"| {portuguese.get(name, name)} | {c_funcs}/{funcs} | {c_bytes}/{size} | {c_bytes / size * 100:.2f}% |")

    if "--readme" in sys.argv:
        for path, rows_ in (("README.md", table_en), ("README.es.md", table_es), ("README.pt-BR.md", table_pt)):
            readme = Path(path)
            if not readme.exists():
                continue
            text = readme.read_text()
            block = "<!-- progress -->\n" + "\n".join(rows_) + "\n<!-- /progress -->"
            readme.write_text(re.sub(r"<!-- progress -->.*?<!-- /progress -->", block, text, flags=re.S))


if __name__ == "__main__":
    main()
