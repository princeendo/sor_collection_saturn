"""Per-frame timing of a BENCH_FRAMES=1 route benchmark (EXP-0067).

The image writes four 16-bit words per frame (68000 step, video conversion
and whole-frame FRT/128 ticks, and the VBlanks since the previous frame) to
the RAM cartridge's upper 2 MiB, behind a 16-byte header: "SFR1", the frame
count and the final work RAM digest. Run it with MEDNAFEN_ARGS containing
`-autosave 1`: Mednafen then saves a state on exit (`mcs/*.mca`, gzip), and
the state holds the cartridge's RAM.

    python -m tools.saturn.frame_records summary STATE [--ends 1860,3300,...]
    python -m tools.saturn.frame_records csv STATE > frames.csv

`summary` prints, per window, the frames, the refreshes they used, the frames
over budget and the longest frame, then the slowdown episodes (runs of
frames that took more than one refresh, joined across gaps of fewer than
`--gap` frames) ranked by the refreshes they lost. Frame numbers count from
1 at the route's first frame, as run_mdrt's --frame-stats rows do.
"""

from __future__ import annotations

import argparse
import gzip
import struct
import sys
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

BUDGET_TICKS = 3507
MAGIC_WORDS = (0x5346, 0x5231)  # "SF", "R1"
HEADER_BYTES = 16
RECORD_WORDS = 4
SKIPPED = 0xFFFF  # conversion of a frame pacing did not show


@dataclass(frozen=True)
class Frame:
    number: int
    step: int
    conv: int  # SKIPPED when pacing dropped the frame
    total: int
    vblanks: int


def state_sections(data: bytes) -> dict[str, dict[str, bytes]]:
    """Variables of an uncompressed Mednafen save state, by section."""
    if data[:8] != b"MDFNSVST":
        raise ValueError("not a Mednafen save state")
    sections: dict[str, dict[str, bytes]] = {}
    pos = 32
    while pos + 36 <= len(data):
        name = data[pos : pos + 32].split(b"\0", 1)[0].decode("latin-1")
        (size,) = struct.unpack_from("<I", data, pos + 32)
        at, end = pos + 36, pos + 36 + size
        variables: dict[str, bytes] = {}
        while at < end:
            length = data[at]
            var = data[at + 1 : at + 1 + length].decode("latin-1")
            (vsize,) = struct.unpack_from("<I", data, at + 1 + length)
            start = at + 5 + length
            variables[var] = data[start : start + vsize]
            at = start + vsize
        sections[name] = variables
        pos = end
    return sections


def read_state(path: Path) -> dict[str, dict[str, bytes]]:
    raw = path.read_bytes()
    if raw[:2] == b"\x1f\x8b":
        raw = gzip.decompress(raw)
    return state_sections(raw)


def _words(blob: bytes, little: bool, count: int, start: int = 0) -> tuple[int, ...]:
    fmt = ("<" if little else ">") + f"{count}H"
    return struct.unpack_from(fmt, blob, start)


def parse_records(blob: bytes, partial: bool = False) -> tuple[int, list[Frame]]:
    """(work RAM digest, frames) from the cartridge's upper 2 MiB.

    With partial, a run stopped before the route ended (no header yet) gives
    the records written so far, read as little-endian words (Mednafen's
    state order), and a digest of 0.
    """
    for little in (False, True):
        head = _words(blob, little, 8)
        if head[:2] == MAGIC_WORDS:
            break
    else:
        if not partial:
            raise ValueError(
                "no SFR1 header: not a BENCH_FRAMES=1 run, or the route did not end"
            )
        little, count = True, 0
        while blob[HEADER_BYTES + 8 * count : HEADER_BYTES + 8 * count + 8].strip(
            b"\0"
        ):
            count += 1
        head = (0, 0, count >> 16, count & 0xFFFF, 0, 0)
    count = head[2] << 16 | head[3]
    digest = head[4] << 16 | head[5]
    words = _words(blob, little, RECORD_WORDS * count, HEADER_BYTES)
    frames = [
        Frame(n + 1, *words[RECORD_WORDS * n : RECORD_WORDS * n + RECORD_WORDS])
        for n in range(count)
    ]
    return digest, frames


def records_from_state(path: Path, partial: bool = False) -> tuple[int, list[Frame]]:
    sections = read_state(path)
    cart = sections.get("CART_EXTRAM")
    if cart is None or "HI" not in cart:
        raise ValueError(
            "the state has no extended RAM cartridge (run with -ss.cart extram4)"
        )
    return parse_records(cart["HI"], partial)


@dataclass(frozen=True)
class Episode:
    first: int
    last: int
    lost: int  # refreshes beyond one a frame
    worst: Frame


def episodes(frames: Sequence[Frame], gap: int = 30) -> list[Episode]:
    """Runs of frames using more than one refresh, joined across short gaps."""
    found: list[Episode] = []
    current: list[Frame] = []
    last_slow = -gap - 1
    for frame in frames:
        if frame.vblanks <= 1:
            continue
        if current and frame.number - last_slow > gap:
            found.append(_episode(current))
            current = []
        current.append(frame)
        last_slow = frame.number
    if current:
        found.append(_episode(current))
    return sorted(found, key=lambda e: (-e.lost, e.first))


def _episode(slow: Sequence[Frame]) -> Episode:
    return Episode(
        slow[0].number,
        slow[-1].number,
        sum(f.vblanks - 1 for f in slow),
        max(slow, key=lambda f: f.total),
    )


def windows(frames: Sequence[Frame], ends: Sequence[int]) -> list[dict[str, int]]:
    rows = []
    start = 0
    for end in [*ends, len(frames)] if not ends or ends[-1] < len(frames) else ends:
        part = frames[start:end]
        if not part:
            break
        rows.append(
            {
                "first": start + 1,
                "last": start + len(part),
                "frames": len(part),
                "refreshes": sum(f.vblanks for f in part),
                "over": sum(f.total > BUDGET_TICKS for f in part),
                "mean": sum(f.step + (0 if f.conv == SKIPPED else f.conv) for f in part)
                // len(part),
                "max": max(f.total for f in part),
            }
        )
        start = end
    return rows


def summary(
    digest: int, frames: Sequence[Frame], ends: Sequence[int], gap: int, top: int
) -> str:
    out = [
        f"{len(frames)} frames, work RAM digest {digest:08X}",
        "window        frames refreshes speed  over  mean   max",
    ]
    for row in windows(frames, ends):
        speed = 100.0 * row["frames"] / row["refreshes"] if row["refreshes"] else 0.0
        out.append(
            f"{row['first']:6}-{row['last']:<6} {row['frames']:6} {row['refreshes']:9}"
            f" {speed:5.1f}% {row['over']:5} {row['mean']:5} {row['max']:5}"
        )
    eps = episodes(frames, gap)
    out.append(
        f"{len(eps)} slowdown episodes, "
        f"{sum(e.lost for e in eps)} refreshes lost; worst {top}:"
    )
    out.append("  first   last  lost  worst frame (step conv total)")
    for e in eps[:top]:
        w = e.worst
        out.append(
            f"{e.first:7}{e.last:7}{e.lost:6}  {w.number} ({w.step} {w.conv} {w.total})"
        )
    return "\n".join(out) + "\n"


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    summ = sub.add_parser("summary")
    summ.add_argument("state", type=Path)
    summ.add_argument("--ends", default="", help="window end frames, comma-separated")
    summ.add_argument("--gap", type=int, default=30)
    summ.add_argument("--top", type=int, default=25)
    summ.add_argument(
        "--partial", action="store_true", help="read a run stopped mid-route"
    )
    csv = sub.add_parser("csv")
    csv.add_argument("state", type=Path)
    args = parser.parse_args(argv)
    digest, frames = records_from_state(args.state, getattr(args, "partial", False))
    if args.command == "csv":
        sys.stdout.write("frame,step,conv,total,vblanks\n")
        for f in frames:
            sys.stdout.write(f"{f.number},{f.step},{f.conv},{f.total},{f.vblanks}\n")
        return 0
    ends = [int(x) for x in args.ends.split(",") if x]
    sys.stdout.write(summary(digest, frames, ends, args.gap, args.top))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
