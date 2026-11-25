"""Compare per-frame 68000 work RAM traces from two Mega Drive runtimes.

A trace is a flat file of consecutive 64 KiB frames in big-endian bus order,
as written by ``step_core --wram-trace`` and ``run_mdrt --wram-trace``.
Frame numbers in reports are 1-based to match the drivers' convention.
"""

from __future__ import annotations

import argparse
import sys
from collections.abc import Iterable, Sequence
from dataclasses import dataclass
from pathlib import Path

FRAME_SIZE = 0x10000
CHUNK = 64


@dataclass(frozen=True)
class Range:
    start: int
    end: int  # exclusive

    def __contains__(self, addr: int) -> bool:
        return self.start <= addr < self.end


def parse_range(text: str) -> Range:
    """Parse ``START-END`` (inclusive end, hex) into a half-open range."""
    start_text, sep, end_text = text.partition("-")
    if not sep:
        raise argparse.ArgumentTypeError(f"expected START-END, got {text!r}")
    start = int(start_text, 16)
    end = int(end_text, 16) + 1
    if not 0 <= start < end <= FRAME_SIZE:
        raise argparse.ArgumentTypeError(f"range out of bounds: {text!r}")
    return Range(start, end)


def load_frames(path: Path) -> list[bytes]:
    data = path.read_bytes()
    if len(data) % FRAME_SIZE:
        raise ValueError(f"{path}: size {len(data)} is not a multiple of 64 KiB")
    return [data[i : i + FRAME_SIZE] for i in range(0, len(data), FRAME_SIZE)]


def mask_frame(frame: bytes, exclude: Sequence[Range]) -> bytes:
    if not exclude:
        return frame
    buf = bytearray(frame)
    for r in exclude:
        buf[r.start : r.end] = bytes(r.end - r.start)
    return bytes(buf)


def diff_addresses(a: bytes, b: bytes) -> list[int]:
    out: list[int] = []
    for base in range(0, FRAME_SIZE, CHUNK):
        ca = a[base : base + CHUNK]
        cb = b[base : base + CHUNK]
        if ca != cb:
            out.extend(base + i for i in range(CHUNK) if ca[i] != cb[i])
    return out


def diff_count(a: bytes, b: bytes) -> int:
    if a == b:
        return 0
    return len(diff_addresses(a, b))


def group_ranges(addrs: Iterable[int]) -> list[Range]:
    ranges: list[Range] = []
    for addr in addrs:
        if ranges and ranges[-1].end == addr:
            ranges[-1] = Range(ranges[-1].start, addr + 1)
        else:
            ranges.append(Range(addr, addr + 1))
    return ranges


def first_divergence(a: Sequence[bytes], b: Sequence[bytes]) -> int | None:
    """Return the 1-based first frame whose RAM differs, or None."""
    for index, (fa, fb) in enumerate(zip(a, b, strict=False)):
        if fa != fb:
            return index + 1
    return None


@dataclass(frozen=True)
class Segment:
    first: int  # 1-based frame in trace A
    last: int
    offset: int | None  # B frame minus A frame for exact matches; None if none


def align(a: Sequence[bytes], b: Sequence[bytes], window: int) -> list[Segment]:
    """Find, for each frame of A, an exactly equal frame of B within +-window.

    Prefers the offset used by the previous frame, then the smallest absolute
    offset. Consecutive frames with the same result form one segment.
    """
    index: dict[bytes, list[int]] = {}
    for j, frame in enumerate(b):
        index.setdefault(frame, []).append(j)

    segments: list[Segment] = []
    previous: int | None = None
    for i, frame in enumerate(a):
        candidates = [j - i for j in index.get(frame, ()) if abs(j - i) <= window]
        if not candidates:
            offset = None
        elif previous in candidates:
            offset = previous
        else:
            offset = min(candidates, key=lambda d: (abs(d), d))
        if segments and segments[-1].offset == offset and segments[-1].last == i:
            segments[-1] = Segment(segments[-1].first, i + 1, offset)
        else:
            segments.append(Segment(i + 1, i + 1, offset))
        if offset is not None:
            previous = offset
    return segments


def cmd_compare(args: argparse.Namespace) -> int:
    a = [mask_frame(f, args.exclude) for f in load_frames(args.trace_a)]
    b = [mask_frame(f, args.exclude) for f in load_frames(args.trace_b)]
    print(f"frames: A={len(a)} B={len(b)}")
    first = first_divergence(a, b)
    if first is None:
        print("first divergence: none")
    else:
        count = diff_count(a[first - 1], b[first - 1])
        print(f"first divergence: frame {first} ({count} bytes differ)")
    for seg in align(a, b, args.window):
        label = "no match" if seg.offset is None else f"B = A {seg.offset:+d}"
        print(f"  A {seg.first:6d}..{seg.last:6d}: {label}")
    return 0


def cmd_diff(args: argparse.Namespace) -> int:
    a = load_frames(args.trace_a)
    b = load_frames(args.trace_b)
    fa = mask_frame(a[args.frame_a - 1], args.exclude)
    fb = mask_frame(b[args.frame_b - 1], args.exclude)
    ranges = group_ranges(diff_addresses(fa, fb))
    print(f"A frame {args.frame_a} vs B frame {args.frame_b}: {len(ranges)} ranges")
    for r in ranges[: args.limit]:
        size = r.end - r.start
        shown = min(size, 16)
        print(
            f"  FF{r.start:04X}..FF{r.end - 1:04X} ({size:4d})"
            f"  A={fa[r.start : r.start + shown].hex()}"
            f"  B={fb[r.start : r.start + shown].hex()}"
        )
    return 0


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)

    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("trace_a", type=Path)
    common.add_argument("trace_b", type=Path)
    common.add_argument(
        "--exclude",
        type=parse_range,
        action="append",
        default=[],
        help="hex WRAM offset range START-END (inclusive) to ignore",
    )

    compare = sub.add_parser("compare", parents=[common])
    compare.add_argument("--window", type=int, default=8)
    compare.set_defaults(func=cmd_compare)

    diff = sub.add_parser("diff", parents=[common])
    diff.add_argument("frame_a", type=int)
    diff.add_argument("frame_b", type=int)
    diff.add_argument("--limit", type=int, default=40)
    diff.set_defaults(func=cmd_diff)

    args = parser.parse_args(argv)
    result: int = args.func(args)
    return result


if __name__ == "__main__":
    sys.exit(main())
