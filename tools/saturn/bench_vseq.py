"""Read a route benchmark's per-frame video digest (VSEQ) from a Mednafen save state.

A ``BENCH_VERIFY=1`` image folds every frame's video output into a running
digest and prints it on its report as ``VSEQ``. Unpaced runs (no
``BENCH_PACED``) give the same sequence however long conversion takes, so
it checks that a conversion change leaves the picture alone (EXP-0079). An
unpaced run's video capture grows to tens of gigabytes, so this reads the
digest from the save state instead (``NO_CAPTURE=1`` and ``-autosave 1``).

The report's result (``bench_result_t`` in saturn/port/main.c) keeps the
frame count, the work RAM digest and the video digest one after the other.
Given the frame count and the work RAM digest every correct run ends with,
the video digest is the word after them. Mednafen stores High WRAM as
little-endian 16-bit words.
"""

from __future__ import annotations

import argparse
import struct
import sys
from collections.abc import Sequence
from pathlib import Path

from tools.saturn.frame_records import read_state


def bus_order(work_ram_h: bytes) -> bytes:
    """High WRAM as the SH-2 sees it, from the state's little-endian words."""
    out = bytearray(len(work_ram_h))
    out[0::2] = work_ram_h[1::2]
    out[1::2] = work_ram_h[0::2]
    return bytes(out)


def find_vseq(memory: bytes, frames: int, wram_digest: int) -> list[int]:
    """Every word following (frames, wram_digest), in memory order."""
    key = struct.pack(">II", frames, wram_digest)
    found = []
    at = memory.find(key)
    while at >= 0:
        if at + 12 <= len(memory):
            found.append(struct.unpack_from(">I", memory, at + 8)[0])
        at = memory.find(key, at + 1)
    return found


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("state", type=Path, help="Mednafen save state (.mca)")
    parser.add_argument("frames", type=int, help="the route's frame count")
    parser.add_argument(
        "wram", type=lambda v: int(v, 16), help="its final work RAM digest (hex)"
    )
    args = parser.parse_args(argv)
    memory = bus_order(read_state(args.state)["MAIN"]["WorkRAMH"])
    # The result struct holds a nonzero digest; other copies of the pair may not.
    found = [v for v in find_vseq(memory, args.frames, args.wram) if v != 0]
    if not found:
        print("no result with that frame count and work RAM digest", file=sys.stderr)
        return 1
    for value in found:
        print(f"VSEQ {value:08X}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
