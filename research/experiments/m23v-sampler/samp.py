"""Experiment: read g_exp_samp (S2SAMPL0) from a state.

Per slow frame, prints samples by function and phase.
"""

import bisect
import os
import struct
import sys
from collections import Counter
from pathlib import Path

from tools.saturn.frame_records import read_state
from tools.saturn.sor2_slice_probe import HIGH_WRAM, HIGH_WRAM_SIZE, _swap16

state = read_state(Path(sys.argv[1]))
with open(sys.argv[2]) as sym_file:
    syms = sorted(
        (int(a, 16), n.lstrip("_"))
        for a, t, n in (line.split()[:3] for line in sym_file if len(line.split()) >= 3)
        if t in "tTwW"
    )
keys = [a for a, _ in syms]


def fn(pc):
    pc = (pc & 0x1FFFFFFF) | 0x06000000 if (pc & 0x0FF00000) == 0x06000000 else pc
    i = bisect.bisect_right(keys, pc) - 1
    return syms[i][1] if i >= 0 else f"{pc:08X}"


for v in state.values():
    for blob in v.values():
        if len(blob) != HIGH_WRAM_SIZE:
            continue
        for ram in (blob, _swap16(blob)):
            at = ram.find(b"S2SAMPL0")
            while at >= 0:
                self_, n = struct.unpack_from(">II", ram, at + 8)
                if self_ & 0x0FFFFFFF == (HIGH_WRAM + at):
                    pcs = struct.unpack_from(f">{n}I", ram, at + 20)
                    frames = {}
                    cur = None
                    phase = "logic"
                    for x in pcs:
                        if x >> 28 == 0xF:
                            cur = x & 0xFFFFFFF
                            phase = "logic"
                            frames[cur] = {
                                "logic": Counter(),
                                "vbl": Counter(),
                                "build": Counter(),
                            }
                        elif x >> 28 == 0xE:
                            phase = "vbl"
                        elif x >> 28 == 0xD:
                            phase = "build"
                        elif cur is not None:
                            frames[cur][phase][fn(x)] += 1
                    want = [int(a) for a in sys.argv[3:]] or list(frames)
                    for f in want:
                        if f not in frames:
                            continue
                        for ph, c in frames[f].items():
                            tot = sum(c.values())
                            if tot:
                                print(
                                    f"{f} {ph} {tot} samples (x16 ticks): "
                                    + ", ".join(
                                        f"{k} {v}"
                                        for k, v in c.most_common(
                                            int(os.environ.get("TOP", "10"))
                                        )
                                    )
                                )
                    sys.exit(0)
                at = ram.find(b"S2SAMPL0", at + 1)
print("no samples block")
