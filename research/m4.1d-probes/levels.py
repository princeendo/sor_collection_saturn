"""Size, length and level of the rendered streams.

./invenv.sh python research/m4.1d-probes/levels.py OUT_DIR   (render's OUT_DIR)
"""

import json
import sys
from itertools import groupby
from pathlib import Path

from tools.pack import adp
from tools.pack.render_bgm_streams import TABLES

total = 0
for track in json.loads(TABLES.read_text())["sor3"]["tracks"]:
    path = Path(sys.argv[1]) / "AUDIO" / f"{track['name']}.ADP"
    data = path.read_bytes()
    report = json.loads(path.with_suffix(".json").read_text())
    _, _, body = adp.parse(data)
    sides = adp.decode_stereo(body, adp.ChannelState(), adp.ChannelState())
    peak = max(max(map(abs, side)) for side in sides)
    half = [
        max(max(map(abs, side[i : i + 16000])) for side in sides)
        for i in range(0, len(sides[0]), 16000)
    ]
    quiet = max(
        (len(list(g)) for q, g in groupby(p < 100 for p in half) if q), default=0
    )
    total += len(data)
    loop, clipped = report.get("loop_seconds", 0), report["render"]["gain_clipped"]
    print(
        f"{track['name']} {track['label']:>8} {len(data):>10,} B",
        f"{len(sides[0]) / 32000:6.1f} s, loop {loop:6.1f} s, peak {peak:5},",
        f"quiet {quiet / 2} s, clipped {clipped}",
        flush=True,
    )
print(f"{total:,} B, {total / 2**20:.1f} MiB")
