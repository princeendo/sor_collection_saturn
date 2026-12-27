"""Replays the routes of M4.1c and says what they reach.

replay.py [NAME...] (no name: all) runs each script of research/m4.1c-routes with
$OUT/run, twice, and compares the work RAM at the end with the script's own header.
Then, with $OUT/used (research/m4.1b-probes/used.c: run_mdrt that also answers the sound
driver), it gathers what ran in $OUT/NAME.cover. cover.py counts it.
"""

from __future__ import annotations

import hashlib
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ROUTES = ROOT / "research/m4.1c-routes"
ROMS = {
    "ntsc-u": "streets-of-rage-3-usa.md",
    "ntsc-j": "bare-knuckle-3-japan.md",
    "pal": "streets-of-rage-3-europe.md",
}
HEAD = re.compile(r"# options: (.*)\n# end: (\d+) frames, work RAM (\w{8})\n")


def header(text: str) -> tuple[list[str], int, str]:
    """A script's options, frames and work RAM hash."""
    found = HEAD.search(text)
    if not found:
        raise ValueError("no header")
    return found[1].split(), int(found[2]), found[3]


def run(tool: str, name: str, *more: str) -> tuple[str, str]:
    """One replay: run_mdrt's line and the hash of the work RAM at the end."""
    out, script = Path(os.environ["OUT"]), ROUTES / f"{name}.txt"
    *options, region = header(script.read_text())[0]
    ram, folder = out / f"{name}.{tool}.ram", out / f"{name}.{tool}.dir"
    subprocess.run(["rm", "-rf", str(folder)], check=True)
    rom = str(ROOT / "local/inputs" / ROMS[region])
    command = [str(out / tool), "--no-ppm", "--script", str(script), *options]
    command += ["--wram-final", str(ram), *more, region, rom, str(folder)]
    env = dict(os.environ, USED_OUT=os.devnull)
    done = subprocess.run(command, capture_output=True, text=True, env=env)
    lines = [x for x in done.stdout.splitlines() if x.startswith("mdrt")]
    line = lines[-1] if lines else done.stderr
    return line, hashlib.sha256(ram.read_bytes()).hexdigest()[:8]


def apart(name: str) -> int:
    """Bytes of work RAM in which the two tools differ at the end, but for the sound
    driver's own ($FF9F00 to $FFA7FF), the queue to it and the stack."""
    out = Path(os.environ["OUT"])
    a, b = ((out / f"{name}.{tool}.ram").read_bytes() for tool in ("run", "used"))
    ours = {*range(0x9F00, 0xA800), 0xF52A, 0xF52B, *range(0xF790, 0xF7B0)}
    ours |= set(range(0xFC00, 0xFF00))
    return sum(a[i] != b[i] for i in range(0x10000) if i not in ours)


def check(name: str) -> str:
    _, frames, want = header((ROUTES / f"{name}.txt").read_text())
    runs = [run("run", name) for _ in range(2)]
    cover = str(Path(os.environ["OUT"]) / f"{name}.cover")
    line, _ = run("used", name, "--pc-cover", cover)
    wanted = (r"(\d+) frames", r"vdp=(\w+)", r"faulted=(\d)", r"giveups=(\d+)")
    found = [re.search(pattern, runs[0][0]) for pattern in wanted]
    got = [m[1] if m else "?" for m in found]
    same = runs[0] == runs[1] and runs[0][1] == want and got[0] == str(frames)
    sound = "no fault" if "faulted=0" in line else "FAULT"
    says = f"{name:16} {'the same' if same else 'DIFFERS'} {want}"
    return f"{says} {' '.join(got)} | {sound}, {apart(name)}"


if __name__ == "__main__":
    names = sys.argv[1:] or sorted(p.stem for p in ROUTES.glob("*.txt"))
    print(
        "name, replay, work RAM, frames, VDP, faults, giveups | with the sound driver"
    )
    print("answered: fault, bytes of work RAM that differ outside the driver's")
    with ThreadPoolExecutor(4) as pool:
        for line in pool.map(check, names):
            print(line, flush=True)
