"""Songs that play notes before their first instrument, alone and after another song.

    OUT=/new/folder ./invenv.sh python research/m4.1d-probes/after.py

ymfm, USA, the driver alone. Printed: the largest swing (highest less lowest sample
within 0.1 s) in the seconds given after the request, without the first 0.2.
"""

import os
import subprocess
from pathlib import Path

from tools.pack.render_bgm_streams import FRAME_MCLK, MCLK_HZ, render_pcm, tools_dir

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(os.environ["OUT"])
ROM = ROOT / "local/inputs/streets-of-rage-3-usa.md"
# The song, the seconds that its notes without an instrument last at least.
SONGS = (("119", 5.5), ("11A", 30), ("121", 17), ("123", 2.8))
BEFORE = (
    ("alone", "", 60),
    ("after 101", "60:101", 1000),
    ("107", "60:107", 1000),
    ("10B", "60:10B", 1000),
    ("117", "60:117", 1500),
    ("118", "60:118", 1500),
    ("117 faded out", "60:117 1200:1", 1500),
)


def main() -> None:
    tools = tools_dir(OUT)
    log, raw = OUT / "one.snd", OUT / "one.raw"
    for song, seconds in SONGS:
        found = []
        for title, before, at in BEFORE:
            frames = str(at + int(seconds * 60) + 60)
            run = [str(tools / "sor3_sound_log"), str(ROM), frames, str(log)]
            requests = [*before.split(), f"{at}:{song}"]
            subprocess.run([*run, *requests], check=True, capture_output=True)
            length, step = int(seconds * 32000), MCLK_HZ // 1000
            sides = render_pcm(tools, log, at * FRAME_MCLK, length, step, 32, raw)[:2]
            blocks = [
                side[i : i + 3200] for side in sides for i in range(6400, length, 3200)
            ]
            found.append(f"{title} {max(max(b) - min(b) for b in blocks)}")
        print(f"${song}, {seconds} s: {', '.join(found)}", flush=True)


main()
