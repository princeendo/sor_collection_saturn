"""How much of the white noise a PSG effect plays (USA; the others have the same).

    OUT=/new/folder ./invenv.sh python research/m4.1e-probes/noise.py

The chip starts its noise again at every write of the noise register. So for each effect
that makes noise: the most shifts between such a write and the last moment with sound
before the next, at the rate then set (clock / 32, by 16, 32, 64 or tone 3's period).
"""

import os
import subprocess
from pathlib import Path

from tools.pack.render_bgm_streams import read_log, tools_dir

ROOT = Path(__file__).resolve().parents[2]
ROM = ROOT / "local/inputs/streets-of-rage-3-usa.md"
FRAMES = 3000


def shifts(log: list[tuple[int, int, int]]) -> tuple[int, int, float]:
    """The most shifts with sound after a start; starts; seconds heard."""
    most = starts = latch = 0
    period, level, mode, ran, heard, before = 1, 15, 0, 0.0, 0.0, log[0][0]
    for at, port, value in log:
        if port != 4:
            continue
        n = period if mode & 3 == 3 else 16 << (mode & 3)
        ran += (at - before) / 15 / 32 / max(n, 1)
        if level < 15:
            most, heard = max(most, int(ran) + 1), heard + at - before
        before = at
        if value & 0x80:
            latch = value >> 4 & 7
        if latch == 4:
            low = value & 15 if value & 0x80 else period & 15
            high = period >> 4 if value & 0x80 else value & 63
            period = high << 4 | low
        elif latch == 6:
            mode, ran, starts = value & 7, 0.0, starts + 1
        elif latch == 7:
            level = value & 15
    return most, starts, heard / 53_693_175


def main() -> None:
    out = Path(os.environ["OUT"])
    tool = tools_dir(out) / "sor3_sound_log"
    rom, rows = ROM.read_bytes(), []
    for n in range(0xA0, 0x100):
        if not any(rom[0x1AA6E4 + 4 * n :][:4]):
            continue
        log = out / "noise.snd"
        run = [str(tool), str(ROM), str(FRAMES), str(log), f"60:{0x400 + n:X}"]
        subprocess.run(run, check=True, capture_output=True)
        most, starts, heard = shifts(read_log(log))
        if starts:
            rows.append((most, f"{0x400 + n:X}", starts, heard))
    for most, name, starts, heard in sorted(rows, reverse=True):
        print(f"${name}: {most:6} samples, {starts} starts, {heard:.2f} s heard")


if __name__ == "__main__":
    main()
