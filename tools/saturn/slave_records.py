"""Sprite-list split counters of a SLAVE_SPRITES=1 route run (EXP-0081).

With ``BENCH_FRAMES=1`` the image also writes, after the frame records in
the RAM cartridge's upper 2 MiB, one 16-bit word per frame: the high byte
is the list build's FRT/128 ticks / 2 (the master's in modes A and B, the
slave's own in C), the low byte the plane and scroll conversion's ticks / 2
(A, B) or the master's wait for the slave after it (C). 0xFF means nothing
was built (the list was reused, retargeted or the display was off); 0xFE
is saturated; a word of 0xFFFF marks a frame whose display was skipped. A
block at offset 0x1FF000 holds "SLV1", the mode, the slave's signature,
where the words are and the totals (``saturn_video_slave_stats_t``).

    python -m tools.saturn.slave_records STATE [--ranges 103081-105862,...]
"""

from __future__ import annotations

import argparse
import struct
import sys
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

from tools.saturn.frame_records import read_state

BLOCK_OFF = 0x1FF000
MAGIC = 0x534C5631  # "SLV1"
HEAD = ("magic", "mode", "signature", "rec_off", "rec_frames")
STATS = (
    "presents_shown",
    "rebuilds",
    "retargets",
    "reuses",
    "display_off",
    "cmds",
    "build_ticks",
    "build_max",
    "plane_ticks",
    "overlap_ticks",
    "publish_ticks",
    "join_ticks",
    "join_max",
    "join_zero",
    "jobs_done",
    "dma_busy",
    "v1seq",
    "rt0_ticks",
    "rt0_n",
    "rt1_ticks",
    "rt1_n",
)
NONE = 0xFF
SKIPPED = 0xFFFF


@dataclass(frozen=True)
class SlaveRun:
    values: dict[str, int]
    words: list[int]  # one per frame, frame 1 first

    @property
    def mode(self) -> str:
        return chr(self.values["mode"])


def _u16s(blob: bytes, little: bool, start: int, count: int) -> tuple[int, ...]:
    return struct.unpack_from(("<" if little else ">") + f"{count}H", blob, start)


def parse(blob: bytes) -> SlaveRun:
    names = HEAD + STATS
    for little in (True, False):
        raw = _u16s(blob, little, BLOCK_OFF, 2 * len(names))
        values = {n: raw[2 * i] << 16 | raw[2 * i + 1] for i, n in enumerate(names)}
        if values["magic"] == MAGIC:
            break
    else:
        raise ValueError(
            "no SLV1 block: not a SLAVE_SPRITES=1 BENCH_FRAMES=1 run, or it did not end"
        )
    words = list(_u16s(blob, little, values["rec_off"], values["rec_frames"]))
    return SlaveRun(values, words)


def from_state(path: Path) -> SlaveRun:
    cart = read_state(path).get("CART_EXTRAM")
    if cart is None or "HI" not in cart:
        raise ValueError(
            "the state has no extended RAM cartridge (run with -ss.cart extram4)"
        )
    return parse(cart["HI"])


def _pct(sorted_vals: Sequence[int], p: float) -> int:
    if not sorted_vals:
        return 0
    return sorted_vals[min(len(sorted_vals) - 1, int(p * len(sorted_vals)))]


def range_stats(run: SlaveRun, first: int, last: int) -> dict[str, float]:
    """Rebuilt frames in [first, last]: build, planes or join, and their minimum."""
    builds, waits, mins = [], [], []
    for word in run.words[first - 1 : last]:
        if word == SKIPPED or word >> 8 == NONE:
            continue
        b, w = 2 * (word >> 8), 2 * (word & 0xFF)
        builds.append(b)
        waits.append(w)
        mins.append(min(b, w))
    out: dict[str, float] = {"frames": last - first + 1, "rebuilt": len(builds)}
    for name, vals in (("build", builds), ("wait", waits), ("min", mins)):
        vals.sort()
        out[f"{name}_mean"] = sum(vals) / len(vals) if vals else 0.0
        out[f"{name}_p95"] = _pct(vals, 0.95)
        out[f"{name}_p99"] = _pct(vals, 0.99)
        out[f"{name}_max"] = vals[-1] if vals else 0
    return out


def _dist(s: dict[str, float], name: str, keys: Sequence[str]) -> str:
    return f"{s[name + '_mean']:6.1f}/" + "/".join(f"{s[name + k]:.0f}" for k in keys)


def summary(run: SlaveRun, ranges: Sequence[tuple[int, int]]) -> str:
    v = run.values
    per = max(v["rebuilds"], 1)
    rt0 = v["rt0_ticks"] / max(v["rt0_n"], 1)
    rt1 = v["rt1_ticks"] / max(v["rt1_n"], 1)
    lines = [
        f"mode {run.mode} signature {v['signature']:08X} frames {v['rec_frames']}",
        f"presents {v['presents_shown']} rebuilds {v['rebuilds']}"
        f" retargets {v['retargets']} reuses {v['reuses']}"
        f" display off {v['display_off']} commands {v['cmds']}",
        f"build {v['build_ticks']} ticks ({v['build_ticks'] / per:.1f}/rebuild,"
        f" max {v['build_max']}) planes {v['plane_ticks']}"
        f" ({v['plane_ticks'] / per:.1f}/rebuild)",
        f"overlap estimate {v['overlap_ticks']} publish {v['publish_ticks']}"
        f" join {v['join_ticks']} (max {v['join_max']},"
        f" already done {v['join_zero']}) jobs done {v['jobs_done']}"
        f" dma busy {v['dma_busy']} v1seq {v['v1seq']:08X}",
        f"round trips (E): empty {rt0:.1f} x{v['rt0_n']},"
        f" 256 slave ticks {rt1:.1f} x{v['rt1_n']}",
        "range             frames rebuilt build mean/p95/p99/max"
        "   wait mean/p95/p99/max    min mean/p95/p99",
    ]
    for first, last in ranges:
        s = range_stats(run, first, last)
        lines.append(
            f"{first:7}-{last:<7} {s['frames']:7.0f} {s['rebuilt']:7.0f}"
            f" {_dist(s, 'build', ('_p95', '_p99', '_max'))}"
            f"   {_dist(s, 'wait', ('_p95', '_p99', '_max'))}"
            f"   {_dist(s, 'min', ('_p95', '_p99'))}"
        )
    return "\n".join(lines) + "\n"


def _ranges(text: str, frames: int) -> list[tuple[int, int]]:
    out = [(1, frames)]
    for part in filter(None, text.split(",")):
        a, b = part.split("-")
        out.append((int(a), int(b)))
    return out


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    parser.add_argument("state", type=Path)
    parser.add_argument(
        "--ranges", default="", help="first-last frame ranges, comma-separated"
    )
    args = parser.parse_args(argv)
    try:
        run = from_state(args.state)
    except ValueError as error:
        print(error, file=sys.stderr)
        return 1
    sys.stdout.write(summary(run, _ranges(args.ranges, len(run.words))))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
