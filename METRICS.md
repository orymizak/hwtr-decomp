# Progress metrics

**Official reference: objdiff (ByteMatch).** `make report` (tools/objdiff_report.py) writes
`report/us/report.json`; its `measures.matched_code_percent` is the number to quote.
Do not compare figures across metrics: only compare two objdiff runs with each other.

| Tool | What it counts | Total | Matched | % |
|------|----------------|-------|---------|---|
| objdiff (official) | bytes of functions whose bytes equal the original, exact symbol sizes | 552,720 B / 1,965 fn | 552,720 B / 1,965 fn | 100.00% |
| `tools/inventory.py` | bytes of functions that have C source (not `INCLUDE_ASM`), size = distance to the next symbol | 554,576 B / 1,914 fn | 554,576 B / 1,914 fn | 100.00% |

(Figures measured on 2026-12-06 by running `make` + `python3 tools/objdiff_report.py`
on the working tree. ROM SHA-1 `94913a07…` OK; `tools/match/verify_funcs.py`:
1,835 C functions, 501,188 B, all at their final address. `NON_MATCHING` is not defined in the build, so reconstructions
guarded by `#ifdef NON_MATCHING` fall back to `INCLUDE_ASM` and contribute 0 B to either row. Complete units: 236/236.)

### Progress to the goal (objdiff)
- Matched: **552,720 B** of 552,720 B = **100.00 %** (1,965 / 1,965 functions, 236 / 236 complete units; session 86 → 105) — **100.00 % across game, audio, system, libultra, and libc!**
- Previous objdiff points (do not mix with inventory.py): 74.77 % (413,280 B, HEAD 31d1fab) → 74.97 % (414,416 B,
  after `Car_ComputeMass`) → 76.74 % (424,184 B, session 41) → 78.00 % (431,168 B) → 78.67 % (434,864 B, session 44) → 78.92 % (session 46 / HEAD 51af82d) → 80.01 % (442,280 B, session 47) → 81.37 % (449,764 B, session 48) → 84.37 % (466,380 B, session 49) → 87.19 % (HEAD 8df6220) → 89.28 % (493,488 B, session 51) → 89.35 % (493,904 B, session 52) → 90.16 % (498,368 B, session 53) → 90.40 % (499,680 B, session 54) → 90.61 % (500,844 B, session 55–57) → 90.96 % (502,780 B, session 58–59) → 91.11 % (503,596 B, session 60) → 91.25 % (504,372 B, session 61) → 91.54 % (505,980 B, sessions 62–63) → 91.70 % (506,872 B, sessions 64–65) → 92.65 % (512,104 B, session 66) → 93.82 % (518,576 B, sessions 67–68) → 94.05 % (519,868 B, sessions 69–75) → 97.07 % (536,540 B, session 76) → 97.83 % (540,784 B, sessions 77–79) → 98.11 % (542,312 B, session 80) → 98.35 % (543,616 B, session 81) → 98.64 % (545,252 / 552,760 B, session 84, libc batch 1) → 98.85 % (546,384 / 552,752 B, session 85, libc batch 2) → **100.00 %** (552,720 / 552,720 B, session 86, U1 libultra `.s` + handwritten runtime asm).

## Why they differ (measured, not assumed)

1. **Size basis.** inventory.py sizes a function as the gap to the next `nm` symbol, so alignment padding is
   attributed to the previous function. objdiff uses the exact symbol size. 228 functions differ, net 2,256 B
   (e.g. `Debug_DrawChars` 316 vs 304).
2. **Symbols counted.** inventory.py includes 8 linker marker symbols (`entry_*`, `main_TEXT_START`, `main_VRAM`);
   objdiff does not, and objdiff has 3 symbols inventory.py lacks (`entrypoint`, `__osPackReadData`,
   `__osPfsCheckRamArea`).
3. **Meaning of "done".** inventory.py: "has C source". objdiff: "bytes match". With a byte-identical ROM they
   agree in practice, but a function listed as done in C that did not match would only show up in objdiff.

## Rules

- Quote objdiff for progress and milestone reporting. Use inventory.py only to list what is pending
  (sizes, units, `INCLUDE_ASM` names, match-debt hits).
- Never write "went from X (inventory) to Y (objdiff)". Re-run the same tool before and after.
- Older numbers in SESSION.md / commit messages (e.g. 74.77 %) are objdiff figures; the 72.9x / 74.87 % values
  in older notes may come from `tools/progress.py` (its own base, 554,576 B) and are not comparable.
- Baseline objdiff at HEAD 31d1fab: 413,280 / 552,760 B (74.77 %), 1,774 functions.
- Final `legacy-1.0` objdiff: 552,720 / 552,720 B (100.00 %), 1,965 functions across 236 complete units.
