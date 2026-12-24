"""One held tick of sor1_picture_check.sh: its recorded frames and the host's pictures.

    python -m tools.saturn.sor1_picture_check WORK_DIR TICK

reads WORK_DIR/{smooth,original}-TICK.ppm and WORK_DIR/rec/f/*.ppm and prints one line,
which ends in PASS when every frame is one of the two pictures and both are seen, else
in FAIL.
"""

from __future__ import annotations

import sys
from collections import Counter
from collections.abc import Sequence
from pathlib import Path

from tools.saturn.picture_compare import Image, compare, diff_image
from tools.saturn.ppm_tools import read_ppm, write_png

OFFSET = (0, 8)
MIN_FRAMES = 60


def judge(smooth: Image, original: Image, frames: Sequence[Image]) -> tuple[str, bool]:
    """The line for one tick, and whether it passes."""
    off = {
        f: (n, compare(smooth, f, OFFSET), compare(original, f, OFFSET))
        for f, n in Counter(frames).items()
    }
    best_smooth = min((s for _, s, _ in off.values()), default=-1)
    best_original = min((o for _, _, o in off.values()), default=-1)
    strange = sum(n for n, s, o in off.values() if s and o)
    ok = (
        len(frames) >= MIN_FRAMES and best_smooth == best_original == 0 and strange == 0
    )
    same = "same" if smooth == original else "different"
    text = (
        f"{len(frames)} frames; Smooth {best_smooth} and Original {best_original} dots "
        f"wrong at best (the two are {same}); {strange} frames are neither"
    )
    return text, ok


def main(argv: Sequence[str]) -> int:
    work, tick = Path(argv[0]), argv[1]
    smooth = read_ppm(work / f"smooth-{tick}.ppm")
    original = read_ppm(work / f"original-{tick}.ppm")
    frames = [read_ppm(p) for p in sorted((work / "rec/f").glob("*.ppm"))]
    text, ok = judge(smooth, original, frames)
    print(f"{tick}: {text}: {'PASS' if ok else 'FAIL'}")
    if not ok and frames:
        for name, host in (("smooth", smooth), ("original", original)):
            off = {f: compare(host, f, OFFSET) for f in set(frames)}
            best = min(off, key=off.__getitem__)
            diff = diff_image(host, best, OFFSET)
            write_png(work / f"diff-{name}-{tick}.png", host[0], host[1], diff)
            write_png(work / f"saturn-{name}-{tick}.png", *best)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
