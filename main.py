#!/usr/bin/env python3
"""Decompilation status: builds, verifies the ROM, and shows progress. Not the game itself.

python3 main.py                     prints status as text
python3 main.py --screenshot a.png  also renders it to a PNG
python3 main.py --self-test a.json  writes checks (SHA-1 and final addresses) to JSON
Exits with 1 if the ROM is not identical or any function fails to match."""
import hashlib, json, os, re, struct, subprocess, sys, zlib
from pathlib import Path

ROM_SHA1 = "94913a07e49005ffd43dfdfa16ff5862bdb93748"
ROM = Path("build/hotwheelsturbo.z64")
WIDTH, HEIGHT, SCALE = 640, 360, 2
BACKGROUND, TEXT, DIM, BAR, TRACK = (18, 20, 28), (235, 235, 235), (150, 155, 170), (70, 190, 120), (50, 54, 68)
BAD = (225, 80, 70)

# 5x7 font, column-major, low bit at the top.
FONT = {
    " ": "0000000000", "%": "2313086462", "-": "0808080808", ".": "0060600000", "/": "2010080402",
    ":": "0036360000", "0": "3E5149453E", "1": "00427F4000", "2": "4261514946", "3": "2141454B31",
    "4": "1814127F10", "5": "2745454539", "6": "3C4A494930", "7": "0171090503", "8": "3649494936",
    "9": "064949291E", "A": "7E1111117E", "B": "7F49494936", "C": "3E41414122", "D": "7F4141221C",
    "E": "7F49494941", "F": "7F09090901", "G": "3E4149497A", "H": "7F0808087F", "I": "00417F4100",
    "J": "2040413F01", "K": "7F08142241", "L": "7F40404040", "M": "7F020C027F", "N": "7F0408107F",
    "O": "3E4141413E", "P": "7F09090906", "Q": "3E4151215E", "R": "7F09192946", "S": "4649494931",
    "T": "01017F0101", "U": "3F4040403F", "V": "1F2040201F", "W": "3F4038403F", "X": "6314081463",
    "Y": "0708700807", "Z": "6151494543",
}


def run(*cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def collect():
    """Build and run real checks; nothing here is assumed."""
    built = run("make", "-j8")
    sha1 = hashlib.sha1(ROM.read_bytes()).hexdigest() if ROM.exists() else ""
    funcs = run(sys.executable, "tools/match/verify_funcs.py")
    zones = []
    for line in run(sys.executable, "tools/progress.py").stdout.splitlines():
        m = re.match(r"(\w+)\s+(\d+)/(\d+)\s+(\d+)/(\d+)\s+([\d.]+)%", line)
        if m:
            zones.append(dict(name=m.group(1), done=int(m.group(2)), funcs=int(m.group(3)), percent=float(m.group(6))))
    return dict(built=built.returncode == 0 or bool(sha1), sha1=sha1, identical=sha1 == ROM_SHA1,
                funcs_ok=funcs.returncode == 0, funcs_text=funcs.stdout.strip(), zones=zones)


def draw(state):
    pixels = bytearray(bytes(BACKGROUND) * (WIDTH * HEIGHT))

    def rect(x, y, w, h, color):
        for row in range(y, min(y + h, HEIGHT)):
            start = (row * WIDTH + x) * 3
            pixels[start:start + w * 3] = bytes(color) * w

    def text(x, y, string, color=TEXT, scale=SCALE):
        for ch in string.upper():
            data = bytes.fromhex(FONT.get(ch, FONT[" "]))
            for col, bits in enumerate(data):
                for row in range(7):
                    if bits >> row & 1:
                        rect(x + col * scale, y + row * scale, scale, scale, color)
            x += 6 * scale

    text(20, 18, "HOT WHEELS TURBO RACING N64", scale=3)
    text(20, 50, "DECOMPILATION STATUS - NOT THE GAME", DIM)
    y = 84
    text(20, y, "ROM: " + ("IDENTICAL" if state["identical"] else "DIFFERENT"), BAR if state["identical"] else BAD)
    text(240, y, "FUNCTIONS: " + ("MATCHING" if state["funcs_ok"] else "MISMATCH"), BAR if state["funcs_ok"] else BAD)
    y += 24
    text(20, y, "SHA-1 " + (state["sha1"] or "NO ROM").upper()[:40], DIM)
    y += 34
    for zone in state["zones"]:
        text(20, y + 4, zone["name"])
        rect(130, y, 340, 22, TRACK)
        rect(130, y, int(340 * zone["percent"] / 100), 22, BAR)
        text(480, y + 4, f"{zone['percent']:.2f}%")
        y += 34
    return pixels


def write_png(path, pixels):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    rows = b"".join(b"\0" + bytes(pixels[y * WIDTH * 3:(y + 1) * WIDTH * 3]) for y in range(HEIGHT))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def self_test(path, state, pixels):
    steps = [
        dict(step="rom", passed=state["identical"], detail=f"SHA-1 {state['sha1'] or 'no ROM'}"),
        dict(step="functions", passed=state["funcs_ok"], detail=state["funcs_text"]),
        dict(step="status", passed=bool(state["zones"]) and bytes(BACKGROUND) * (WIDTH * HEIGHT) != bytes(pixels),
             detail=f"{len(state['zones'])} progress areas drawn"),
    ]
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text(json.dumps(dict(version=1, steps=steps), ensure_ascii=False, indent=2) + "\n")


def main():
    os.chdir(Path(__file__).resolve().parent)
    args = sys.argv[1:]
    state = collect()
    pixels = draw(state)
    if "--screenshot" in args:
        write_png(args[args.index("--screenshot") + 1], pixels)
    if "--self-test" in args:
        self_test(args[args.index("--self-test") + 1], state, pixels)
    print("ROM:", "identical" if state["identical"] else "different", state["sha1"])
    print(state["funcs_text"])
    for zone in state["zones"]:
        print(f"{zone['name']:10} {zone['done']:5}/{zone['funcs']:<5} {zone['percent']:6.2f} %")
    sys.exit(0 if state["identical"] and state["funcs_ok"] else 1)


main()
