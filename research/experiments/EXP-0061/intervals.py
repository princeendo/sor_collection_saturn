"""DAC write intervals per request, reference against mdrt (EXP-0061).

Prints, for each request byte, the most common intervals between the DAC
writes of one play (in Z80 T-states, 15 master clocks each) in the
instrumented reference log and in an mdrt ``--dac-log``.

Usage: python intervals.py REF_SND MDRT_DAC
"""

from __future__ import annotations

import sys
from collections import Counter, defaultdict

FRAME_MCLK = 262 * 3420


def main() -> int:
    ref: dict[int, Counter[int]] = defaultdict(Counter)
    cur = None
    last = None
    with open(sys.argv[1]) as fh:
        for line in fh:
            p = line.split()
            if p[0] == "Z" and p[4] == "1FFF":
                cur = int(p[5], 16) + 0x81
                last = None
            elif p[0] == "D" and cur is not None:
                t = (int(p[1]) - 1) * FRAME_MCLK + int(p[2])
                if last is not None:
                    ref[cur][(t - last) // 15] += 1
                last = t
    mdrt: dict[int, Counter[int]] = defaultdict(Counter)
    cur = None
    last = None
    with open(sys.argv[2]) as fh:
        for line in fh:
            p = line.split()
            t = (int(p[0]) - 1) * FRAME_MCLK + int(p[1])
            if len(p) > 3:
                cur = int(p[3], 16)
                last = None
            if last is not None:
                mdrt[cur][(t - last) // 15] += 1
            last = t
    for r in sorted(set(ref) | set(mdrt)):
        top_r = " ".join(f"{k}:{v}" for k, v in ref[r].most_common(6))
        top_m = " ".join(f"{k}:{v}" for k, v in mdrt[r].most_common(6))
        print(f"{r:02X} ref  {top_r}\n   mdrt {top_m}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
