"""Read a results file the Saturn bench wrote to the Satiator's SD card.

EXP-0035, Task 12.

The file is text with LF line ends, at most 192 KiB:

* line 1: ``SORB1 <image name> <flags>``;
* free-form report lines (any line not starting with ``F ``, ``H `` or ``END ``);
* ``F <frame> <step> <convert> <vblanks>`` lines in decimal, frames 1, 2, 3, ...;
* optional ``H <address hex without 0x> <count>`` lines;
* ``TRUNCATED`` as the line before the end line when the writer left out
  ``F`` or ``H`` lines that did not fit (``saturn/card/card_bench.c``);
* last line ``END <crc32>``: eight lowercase hex digits, the CRC-32 (IEEE, as
  ``zlib.crc32``) of every byte before the ``E`` of ``END``.

``check_probe`` and ``probe_bytes`` describe the probe image's fixed file
(``SORP1 `` header, 40 KiB pattern, end line); ``saturn/card/card_text.c``
holds the same pattern in C.

Usage: ``python -m tools.saturn.card_result FILE [--windows 360,1100,1920,2580]``
or ``python -m tools.saturn.card_result --probe FILE`` for the probe's file.
"""

from __future__ import annotations

import argparse
import re
import sys
import zlib
from dataclasses import dataclass, field
from pathlib import Path

MAX_FILE_BYTES = 192 * 1024
SKIPPED = 65535  # convert value of a frame that pacing did not show
DEFAULT_WINDOWS = (360, 1100, 1920, 2580)
PROBE_BLOCK = 2048

_END_RE = re.compile(rb"END ([0-9a-f]{8})")
_FRAME_RE = re.compile(r"F (\d+) (\d+) (\d+) (\d+)")
_HIST_RE = re.compile(r"H ([0-9A-Fa-f]+) (\d+)")


@dataclass
class CardResult:
    """A parsed and verified results file."""

    image: str
    flags: str
    report: list[str] = field(default_factory=list)
    frames: list[tuple[int, int, int, int]] = field(default_factory=list)
    histogram: dict[int, int] = field(default_factory=dict)
    truncated: bool = False


def _split_end(data: bytes) -> bytes:
    """Return the bytes before the end line after checking its CRC."""
    if len(data) > MAX_FILE_BYTES:
        raise ValueError(f"file is {len(data)} bytes, over the {MAX_FILE_BYTES} limit")
    if not data.endswith(b"\n"):
        raise ValueError("missing end line")
    start = data.rfind(b"\n", 0, len(data) - 1) + 1
    match = _END_RE.fullmatch(data[start:-1])
    if match is None:
        raise ValueError("missing end line")
    body = data[:start]
    expected = f"{zlib.crc32(body):08x}"
    if match.group(1).decode("ascii") != expected:
        said = match.group(1).decode("ascii")
        raise ValueError(f"wrong end line: file says {said}, bytes give {expected}")
    return body


def parse(data: bytes) -> CardResult:
    """Parse a results file; raise ValueError if it is damaged or malformed."""
    body = _split_end(data)
    lines = body.decode("utf-8").split("\n")[:-1]
    if not lines:
        raise ValueError("no first line")
    head = lines[0].split(" ", 2)
    if head[0] != "SORB1" or len(head) < 2 or not head[1]:
        raise ValueError(f"wrong first-line tag: {lines[0][:40]!r}")
    result = CardResult(image=head[1], flags=head[2] if len(head) > 2 else "")
    for number, line in enumerate(lines[1:], start=2):
        if result.truncated:
            raise ValueError(f"line {number}: line after TRUNCATED")
        if line == "TRUNCATED":
            result.truncated = True
        elif line.startswith("F "):
            match = _FRAME_RE.fullmatch(line)
            if match is None:
                raise ValueError(f"line {number}: malformed F line")
            frame, step, convert, vblanks = (int(v) for v in match.groups())
            if frame != len(result.frames) + 1:
                raise ValueError(
                    f"line {number}: frame {frame} after {len(result.frames)} frames"
                )
            result.frames.append((frame, step, convert, vblanks))
        elif line.startswith("H "):
            match = _HIST_RE.fullmatch(line)
            if match is None:
                raise ValueError(f"line {number}: malformed H line")
            address = int(match.group(1), 16)
            if address in result.histogram:
                raise ValueError(f"line {number}: address {address:x} repeated")
            result.histogram[address] = int(match.group(2))
        elif line.startswith("END "):
            raise ValueError(f"line {number}: END before the last line")
        else:
            result.report.append(line)
    return result


def window_table(result: CardResult, ends: tuple[int, ...]) -> list[str]:
    """One line per non-empty window: frames, mean/max step, mean convert, vblanks.

    Window k covers frames after the previous end up to ``ends[k]``; the first
    starts at frame 1. Mean convert skips frames marked SKIPPED.
    """
    lines: list[str] = []
    first = 1
    for last in ends:
        rows = [row for row in result.frames if first <= row[0] <= last]
        first = last + 1
        if not rows:
            continue
        shown = [row[2] for row in rows if row[2] != SKIPPED]
        mean_conv = f"{sum(shown) / len(shown):.1f}" if shown else "-"
        lines.append(
            f"frames {rows[0][0]}-{rows[-1][0]}: n={len(rows)} "
            f"step mean {sum(r[1] for r in rows) / len(rows):.1f} "
            f"max {max(r[1] for r in rows)} "
            f"convert mean {mean_conv} (n={len(shown)}) "
            f"vblanks {sum(r[3] for r in rows)}"
        )
    return lines


def probe_bytes(pieces: int = 20) -> bytes:
    """The probe's fixed pattern: ``pieces`` blocks of 2048 printable bytes.

    Byte i of block n is 0x20 + ((n*31 + i*7 + (i >> 8)) & 0xFF) % 95; the last
    byte of each block is a line feed.
    """
    out = bytearray()
    for n in range(pieces):
        block = bytearray(
            0x20 + ((n * 31 + i * 7 + (i >> 8)) & 0xFF) % 95 for i in range(PROBE_BLOCK)
        )
        block[-1] = 0x0A
        out += block
    return bytes(out)


def check_probe(data: bytes) -> None:
    """Raise ValueError unless data is a ``SORP1 `` line, the pattern, a good end."""
    body = _split_end(data)
    newline = body.find(b"\n")
    if newline < 0 or not body.startswith(b"SORP1 "):
        raise ValueError("wrong first-line tag: expected SORP1")
    pattern = body[newline + 1 :]
    expected = probe_bytes()
    if len(pattern) != len(expected):
        raise ValueError(
            f"probe pattern is {len(pattern)} bytes, expected {len(expected)}"
        )
    if pattern != expected:
        pairs = enumerate(zip(pattern, expected, strict=True))
        offset = next(i for i, (a, b) in pairs if a != b)
        raise ValueError(f"probe pattern differs at byte {offset}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Check a bench results file.")
    parser.add_argument("file", type=Path)
    parser.add_argument(
        "--probe",
        action="store_true",
        help="check the card probe's SORP file (check_probe) instead",
    )
    parser.add_argument(
        "--windows",
        default=",".join(str(w) for w in DEFAULT_WINDOWS),
        help="comma-separated last frame of each window (default %(default)s)",
    )
    args = parser.parse_args(argv)
    if args.probe:
        try:
            data = args.file.read_bytes()
            check_probe(data)
        except (ValueError, OSError) as exc:
            print(f"error: {exc}", file=sys.stderr)
            return 1
        header = data[: data.find(b"\n")].decode("ascii", "replace")
        print(f"probe OK: {len(data)} bytes, {header}")
        return 0
    try:
        ends = tuple(int(w) for w in args.windows.split(","))
        result = parse(args.file.read_bytes())
    except (ValueError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    print(f"image {result.image} flags {result.flags}")
    for line in window_table(result, ends):
        print(line)
    if result.histogram:
        print(f"histogram {len(result.histogram)} buckets")
    if result.truncated:
        print("TRUNCATED: the writer left out lines that did not fit")
    return 0


if __name__ == "__main__":
    sys.exit(main())
