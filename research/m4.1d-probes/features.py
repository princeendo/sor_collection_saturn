"""The YM2612 and PSG features that SoR3's songs and effects use, from their writes.

    OUT=/new/folder ./invenv.sh python research/m4.1d-probes/features.py

Each song runs for 30,000 frames ($11E: 52,000), each effect for 3,000, alone.
"""

import collections
import os
import subprocess
from pathlib import Path

from tools.pack.render_bgm_streams import FRAME_MCLK, tools_dir

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(os.environ["OUT"])
ROM = ROOT / "local/inputs/streets-of-rage-3-usa.md"
TABLE = 0x1AA6E4


def scan(path: Path) -> tuple[dict, dict]:
    """(feature: writes or key-ons, {register group: values}) of one log."""
    found, values = collections.Counter(), collections.defaultdict(set)
    reg, mem = [0, 0], [{}, {}]
    since = last = special = 0  # register $27's channel 3 mode
    tick, kept = 0, collections.Counter()
    for line in path.open():
        mclk, port, byte = line.split()
        p, v = int(port), int(byte, 16)
        if p == 4 and v & 0xF0 == 0xE0:
            values["PSG noise"].add(v & 7)
        if p == 7:  # a tick's FM writes begin
            tick = int(mclk) // FRAME_MCLK
        if p in (0, 2):
            reg[p // 2] = v
        if p not in (1, 3):
            continue
        half, a = p // 2, reg[p // 2]
        mem[half][a] = v
        if a == 0x22 and v & 8:
            found["LFO on"] += 1
            values["LFO rate"].add(v & 7)
        elif a == 0x27:
            found["CSM"] += v & 0xC0 == 0x80
            special += int(mclk) - last if since else 0
            last, since = int(mclk), v & 0x40
            kept[tick] = bool(since)
            found["channel 3 special mode"] += bool(since)
        elif 0x60 <= a < 0x70 and v & 0x80:
            found["AM bit"] += 1
        elif 0x90 <= a < 0xA0:
            found["SSG-EG"] += 1
        elif 0xB4 <= a < 0xB7 and v & 0x37:
            found[f"AMS {v >> 4 & 3} PMS {v & 7}"] += 1
        elif a in (0x21, 0x24, 0x25, 0x26, 0x2C):
            found[f"register ${a:02X}"] += 1
        elif a == 0x28 and v & 0xF0:
            c, part = v & 3, mem[v >> 2 & 1]
            found["key-ons"] += 1
            found["key-ons, not all operators"] += v & 0xF0 != 0xF0
            values["algorithm"].add(part.get(0xB0 + c, 0) & 7)
            values["feedback"].add(part.get(0xB0 + c, 0) >> 3 & 7)
            for op in range(4):
                values["detune"].add(part.get(0x30 + 4 * op + c, 0) >> 4 & 7)
    if special:
        found["special mode, frames up to the last $27"] = round(special / FRAME_MCLK)
        found["special mode, ticks that leave it on"] = kept.total()
    return +found, values


def main() -> None:
    rom = ROM.read_bytes()
    tools = tools_dir(OUT)
    used = [n for n in range(256) if any(rom[TABLE + 4 * n : TABLE + 4 * n + 4])]
    for title, numbers in (
        ("songs", [0x100 + n for n in used if n < 0x40]),
        ("effects", [(0x400 if n >= 0xA0 else 0x300) + n for n in used if n >= 0x40]),
    ):
        total, values = collections.Counter(), collections.defaultdict(set)
        who = collections.defaultdict(list)
        for n in numbers:
            frames = 3000 if title == "effects" else 52000 if n == 0x11E else 30000
            log = OUT / "one.snd"
            run = [str(tools / "sor3_sound_log"), str(ROM), str(frames), str(log)]
            subprocess.run([*run, f"60:{n:X}"], check=True, capture_output=True)
            found, seen = scan(log)
            total += found
            for k in found:
                who[k].append(f"{n:X}:{found[k]}")
            for k, v in seen.items():
                values[k] |= v
        print(f"{len(numbers)} {title}")
        for k, v in sorted(values.items()):
            print(f"  {k}: {sorted(v)}")
        for k, v in sorted(total.items()):
            names = " ".join(who[k]) if len(who[k]) < 12 else ""
            print(f"  {k}: {v:,} in {len(who[k])} {names}")


main()
