"""Is each sound that a Sound Room script plays alone heard, and is it one of its own?

    python -m tools.saturn.room_heard CAPTURE.wav SCRIPT.pad

SCRIPT.pad (saturn/disc/gates/m13_games.pad) has sections that begin at a comment
"# alone" and end at the next press of A: the song is stopped, and each press of X
plays one sound of the list. In the recording (exec_gate run ... --wav) each press must
have silence just before it and a sound after it, and no two sounds of a section may
have the same length, zero crossings and peak. That does not say that a sound is the
right one: tests/c/test_sor?_sat_provider.c has the request of each place in the list.
"""

import argparse
import itertools
import sys
from collections.abc import Sequence
from pathlib import Path

from tools.saturn.audio_gate import RATE
from tools.saturn.heard_check import FRAME, Channels, open_wav

BLOCK = 441  # 10 ms
SILENT = 60  # peak
AFTER = 60  # blocks in which a sound must begin: one of SoR2's starts 0.5 s late
MOST = 240  # blocks to the next press


def sections(script: str) -> list[list[int]]:
    """The polls at which X goes down, by section."""
    out: list[list[int]] = []
    polls, alone = 0, False
    for line in script.splitlines():
        spans, _, note = line.partition("#")
        if note.strip().startswith("alone"):
            alone = True
            out.append([])
        for span in spans.split():
            ticks, held = span.split(":")
            alone &= held != "A"
            if alone and held == "X":
                out[-1].append(polls)
            polls += int(ticks)
    return out


def sounds(cap: Channels, presses: Sequence[int]) -> list[tuple[int, int, int] | None]:
    """Each press's sound: length in ms, crossings in its first 250 ms, peak."""
    n = len(cap[0]) // BLOCK
    peak = [
        max(max(map(abs, c[k * BLOCK : (k + 1) * BLOCK])) for c in cap)
        for k in range(n)
    ]

    def at(zero: int, press: int) -> int:
        return zero + round(press * FRAME / BLOCK)

    def heard(zero: int, press: int) -> bool:
        k = at(zero, press)
        return (
            k >= 6
            and k + AFTER < n
            and max(peak[k - 6 : k + 1]) <= SILENT < max(peak[k + 2 : k + AFTER])
        )

    # The script's first poll is somewhere in the launcher's start.
    zero = max(range(-1000, 6000), key=lambda z: sum(heard(z, p) for p in presses))
    out: list[tuple[int, int, int] | None] = []
    for press in presses:
        if not heard(zero, press):
            out.append(None)
            continue
        n0 = at(zero, press) * BLOCK
        c = max(cap, key=lambda c: max(map(abs, c[n0 : n0 + MOST * BLOCK])))
        x = c[n0 : n0 + MOST * BLOCK]
        loud = [i for i, v in enumerate(x) if abs(v) > SILENT]
        first = x[loud[0] : min(loud[-1], loud[0] + RATE // 4)]
        crossings = sum((a < 0) != (b < 0) for a, b in itertools.pairwise(first))
        out.append(((loud[-1] - loud[0]) * 1000 // RATE, crossings, max(map(abs, x))))
    return out


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    ap.add_argument("capture", type=Path)
    ap.add_argument("script", type=Path)
    a = ap.parse_args(argv)
    cap, ok = open_wav(a.capture), True
    for i, presses in enumerate(sections(a.script.read_text())):
        found = sounds(cap, presses)
        silent = [n for n, s in enumerate(found) if s is None]
        ways = len({s for s in found if s is not None})
        print(
            f"section {i}: {len(presses)} sounds asked for alone, "
            f"{len(presses) - len(silent)} heard, {ways} different; not heard: {silent}"
        )
        print("  ms, crossings, peak:", *found)
        ok &= bool(presses) and ways == len(presses)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
