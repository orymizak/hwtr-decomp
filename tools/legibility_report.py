#!/usr/bin/env python3
"""Legibility report for the closing stage (see AGENTS.md, "Definition of done").

Counts, per file in src/ and include/:
  D_     distinct D_80xxxxxx data symbols used in code
  func_  distinct func_80xxxxxx symbols used in code
  unk    distinct unkXX struct fields used in code
  debt   TODO(match-debt) comments
  todo   other TODO comments (including the user's "TODO (Clean version)")
  es     comments written in Spanish (heuristic)

Usage:
  python3 tools/legibility_report.py                 # table for every file
  python3 tools/legibility_report.py src/unit_22440.c include/car.h
  python3 tools/legibility_report.py --sort unk --nonzero
  python3 tools/legibility_report.py --json
  python3 tools/legibility_report.py --check         # exit 1 unless the hard
                                                     # done-criteria are met
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KEYS = ("D_", "func_", "unk", "debt", "todo", "es")

RE_D = re.compile(r"\bD_[0-9A-Fa-f]{8}\b")
RE_FUNC = re.compile(r"\bfunc_[0-9A-Fa-f]{8}\b")
RE_UNK = re.compile(r"\bunk_?[0-9A-Fa-f]+(?:_[0-9A-Za-z]+)?\b")
RE_DEBT = re.compile(r"TODO\s*\(\s*match-debt\s*\)")
RE_TODO = re.compile(r"\bTODO\b")
RE_ACCENT = re.compile(r"[áéíóúñÁÉÍÓÚÑ¿¡]")
RE_WORD = re.compile(r"[A-Za-záéíóúñÁÉÍÓÚÑ]+")
ES_WORDS = {
    "que", "para", "los", "las", "del", "una", "cuando", "pero", "porque",
    "esta", "este", "sin", "con", "el", "la", "se", "por", "como", "debe",
    "puede", "mantiene", "valor", "si", "no", "al", "lo", "su", "sus",
}
ES_MIN_WORDS = 3

# Comments, string/char literals, or a run of other code.
RE_TOKEN = re.compile(
    r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'',
    re.S,
)


def split_code_comments(text):
    """Return (code without comments or strings, list of comment texts)."""
    code, comments, pos = [], [], 0
    for m in RE_TOKEN.finditer(text):
        code.append(text[pos:m.start()])
        tok = m.group(0)
        if tok.startswith(("//", "/*")):
            comments.append(tok)
            code.append("\n" * tok.count("\n"))
        else:
            code.append('""')
        pos = m.end()
    code.append(text[pos:])
    return "".join(code), comments


def is_spanish(comment):
    if RE_ACCENT.search(comment):
        return True
    words = [w.lower() for w in RE_WORD.findall(comment)]
    hits = sum(1 for w in words if w in ES_WORDS)
    return hits >= ES_MIN_WORDS and hits * 6 >= len(words)


def scan(path):
    text = path.read_text(encoding="utf-8", errors="replace")
    code, comments = split_code_comments(text)
    debt = todo = es = 0
    for c in comments:
        n_debt = len(RE_DEBT.findall(c))
        debt += n_debt
        todo += len(RE_TODO.findall(c)) - n_debt
        es += is_spanish(c)
    return {
        "D_": len(set(RE_D.findall(code))),
        "func_": len(set(RE_FUNC.findall(code))),
        "unk": len(set(RE_UNK.findall(code))),
        "debt": debt,
        "todo": todo,
        "es": es,
    }


def default_files():
    return sorted((ROOT / "src").glob("**/*.c")) + sorted((ROOT / "include").glob("**/*.h"))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("files", nargs="*", help="files to scan (default: src/ and include/)")
    ap.add_argument("--sort", choices=KEYS, help="sort by a column, largest first")
    ap.add_argument("--nonzero", action="store_true", help="hide files with nothing to report")
    ap.add_argument("--json", action="store_true", help="print JSON instead of a table")
    ap.add_argument("--check", action="store_true",
                    help="fail if any func_, any src/unit_*.c or any unk in include/ remains")
    args = ap.parse_args()

    files = [Path(f).resolve() for f in args.files] or default_files()
    rows = []
    for f in files:
        rel = f.relative_to(ROOT).as_posix() if f.is_relative_to(ROOT) else str(f)
        rows.append((rel, scan(f)))

    totals = {k: sum(r[k] for _, r in rows) for k in KEYS}
    unit_files = [rel for rel, _ in rows if re.match(r"src/unit_[0-9A-Fa-f]+\.c$", rel)]

    if args.sort:
        rows.sort(key=lambda r: (-r[1][args.sort], r[0]))
    shown = [r for r in rows if not args.nonzero or any(r[1].values())]

    if args.json:
        json.dump({"files": dict(rows), "totals": totals, "unit_files": len(unit_files)},
                  sys.stdout, indent=1)
        print()
    else:
        width = max([len(rel) for rel, _ in shown] + [5])
        print(f"{'file':<{width}} " + " ".join(f"{k:>6}" for k in KEYS))
        for rel, r in shown:
            print(f"{rel:<{width}} " + " ".join(f"{r[k]:>6}" for k in KEYS))
        print(f"{'total':<{width}} " + " ".join(f"{totals[k]:>6}" for k in KEYS))
        print(f"\n{len(rows)} files scanned, {len(unit_files)} still named src/unit_*.c")
        print("D_/func_/unk count distinct names per file; a name used in several files "
              "counts once in each.")

    if args.check:
        problems = []
        if totals["func_"]:
            problems.append(f"{totals['func_']} func_ names")
        if unit_files:
            problems.append(f"{len(unit_files)} src/unit_*.c files")
        inc_unk = sum(r["unk"] for rel, r in rows if rel.startswith("include/"))
        if inc_unk:
            problems.append(f"{inc_unk} unk fields in include/")
        if problems:
            print("check: FAIL: " + ", ".join(problems), file=sys.stderr)
            return 1
        print("check: OK", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
