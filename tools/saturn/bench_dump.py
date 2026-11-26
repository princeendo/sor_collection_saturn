"""Read the per-frame timing dump of a ``BENCH_DUMP=1`` route benchmark.

The benchmark writes its records over the Saturn's internal backup RAM, which
Mednafen saves as a raw 32 KiB ``.bkr`` file on exit. The dump starts with
``SBD1``, a 16-bit frame count and a 16-bit field count, then one big-endian
16-bit value per field and frame, in FRT/128 ticks (EXP-0025). ``SBD2`` dumps
add the run's instruction and cycle counts and its work RAM and VDP2 map
digests after the header, so a dump also shows whether the emulation still
matched the reference. ``SBD4`` dumps end each frame record with the number
of VBlanks since the previous frame ended (EXP-0027): their sum over a window
is the refreshes it used, exactly. The FRT tick total only estimates it,
because one refresh is slightly more than ``BUDGET_TICKS`` ticks.

``summary`` prints the distribution of frame times per route window.
``fit`` joins the dump with ``run_mdrt --frame-stats`` event counts from the
host (the emulation is identical, so frame N is the same work on both) and
fits a cost per event by least squares.
"""

from __future__ import annotations

import argparse
import csv
import sys
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

HEADER_SIZE = 8
TOTALS = ("insns", "cycles", "wram", "vdp2")
# SBD3 adds the tile store mismatch count and the per-frame video digest
# (the digest stays at its start value unless the build set BENCH_VERIFY).
VIDEO_TOTALS = ("tiles_bad", "vseq")
# The SoR1 World USA route (EXP-0022): what every correct run ends with.
ROUTE_TOTALS = {
    "insns": 22456593,
    "cycles": 245660658,
    "wram": 0xB1484E6F,
    "vdp2": 0x828B1255,
}
COMBAT_ROUTE_TOTALS = {
    "insns": 29947588,
    "cycles": 330144588,
    "wram": 0x20D29C91,
    "vdp2": 0x61F5428E,
}
BASE_FIELDS = ("step", "conv", "total")
PROFILE_FIELDS = ("run", "aot", "idle", "interp", "vdpw")
BUDGET_TICKS = 3507
# Conversion time recorded for a frame that pacing did not show (BENCH_PACED).
SKIPPED = 0xFFFF
# Route windows as (name, first frame, last frame), frames 1-based.
WINDOWS = (
    ("boot", 1, 360),
    ("title", 361, 1100),
    ("stage1", 1101, 1920),
    ("combat", 1921, 2580),
)
SUB_WINDOWS = (("load", 1304, 1357), ("busy", 1693, 1808))
DEFAULT_TERMS = (
    "aot_insns",
    "step_insns",
    "aot_calls",
    "idle_calls",
    "runs",
    "vdp_data",
    "vdp_ctrl",
    "dma_bytes",
)


@dataclass(frozen=True)
class Dump:
    fields: tuple[str, ...]
    frames: tuple[tuple[int, ...], ...]
    totals: dict[str, int] | None = None

    def column(self, name: str) -> list[int]:
        index = self.fields.index(name)
        return [frame[index] for frame in self.frames]


def parse_dump(data: bytes) -> Dump:
    """Decode a backup RAM image holding a benchmark dump."""
    if data[:4] not in (b"SBD1", b"SBD2", b"SBD3", b"SBD4"):
        raise ValueError("no SBD benchmark dump in this backup RAM image")
    count = int.from_bytes(data[4:6], "big")
    width = int.from_bytes(data[6:8], "big")
    header = HEADER_SIZE
    totals = None
    if data[:4] != b"SBD1":
        names = TOTALS + (VIDEO_TOTALS if data[:4] in (b"SBD3", b"SBD4") else ())
        totals = {
            name: int.from_bytes(data[header + 4 * k : header + 4 * k + 4], "big")
            for k, name in enumerate(names)
        }
        header += 4 * len(names)
    fields: tuple[str, ...]
    counted = data[:4] == b"SBD4"
    if counted:
        width -= 1
    if width == len(BASE_FIELDS):
        fields = BASE_FIELDS
    elif width == len(BASE_FIELDS) + len(PROFILE_FIELDS):
        fields = BASE_FIELDS + PROFILE_FIELDS
    else:
        raise ValueError(f"unsupported field count {width}")
    if counted:
        fields += ("vblanks",)
        width += 1
    end = header + count * width * 2
    if end > len(data):
        raise ValueError("benchmark dump is truncated")
    frames = []
    for frame in range(count):
        base = header + frame * width * 2
        frames.append(
            tuple(
                int.from_bytes(data[base + 2 * k : base + 2 * k + 2], "big")
                for k in range(width)
            )
        )
    return Dump(fields, tuple(frames), totals)


def totals_line(dump: Dump) -> str:
    """One line stating whether the run ended like the reference route."""
    if dump.totals is None:
        return "totals: not recorded (SBD1 dump)"
    text = (
        f"insns {dump.totals['insns']} cycles {dump.totals['cycles']} "
        f"wram {dump.totals['wram']:08X} vdp2 {dump.totals['vdp2']:08X}"
    )
    expected = COMBAT_ROUTE_TOTALS if len(dump.frames) == 2580 else ROUTE_TOTALS
    same = all(dump.totals[name] == value for name, value in expected.items())
    verdict = "MATCH" if same else "MISMATCH"
    line = f"totals: {text} -> {verdict} with the reference route"
    if "tiles_bad" in dump.totals:
        line += (
            f"\nvideo: {dump.totals['tiles_bad']} tile store mismatches, "
            f"frame digest {dump.totals['vseq']:08X}"
        )
    return line


def load_frame_stats(path: Path) -> list[dict[str, int]]:
    """Read ``run_mdrt --frame-stats`` rows, ordered by frame."""
    with path.open(newline="", encoding="utf-8") as handle:
        rows = [{k: int(v) for k, v in row.items()} for row in csv.DictReader(handle)]
    for index, row in enumerate(rows, start=1):
        if row["frame"] != index:
            raise ValueError(f"frame stats row {index} is frame {row['frame']}")
    return rows


def percentile(values: Sequence[int], fraction: float) -> int:
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int(len(ordered) * fraction))]


def solve_least_squares(
    rows: Sequence[Sequence[float]], targets: Sequence[float]
) -> list[float]:
    """Solve min |Ax - b| through the normal equations (few, scaled columns)."""
    width = len(rows[0])
    scale = [max(abs(row[k]) for row in rows) or 1.0 for k in range(width)]
    ata = [[0.0] * width for _ in range(width)]
    atb = [0.0] * width
    for row, target in zip(rows, targets, strict=True):
        scaled = [row[k] / scale[k] for k in range(width)]
        for i in range(width):
            atb[i] += scaled[i] * target
            for j in range(width):
                ata[i][j] += scaled[i] * scaled[j]
    for col in range(width):
        pivot = max(range(col, width), key=lambda r: abs(ata[r][col]))
        if abs(ata[pivot][col]) < 1e-12:
            raise ValueError("singular fit: drop a constant or duplicate term")
        ata[col], ata[pivot] = ata[pivot], ata[col]
        atb[col], atb[pivot] = atb[pivot], atb[col]
        for r in range(width):
            if r != col:
                factor = ata[r][col] / ata[col][col]
                atb[r] -= factor * atb[col]
                for c in range(col, width):
                    ata[r][c] -= factor * ata[col][c]
    return [atb[k] / ata[k][k] / scale[k] for k in range(width)]


def window_frames(first: int, last: int, count: int) -> range:
    return range(first - 1, min(last, count))


def _speed(dump: Dump, frames: range) -> str:
    """Refreshes used by a window and its speed, counted by VBlank if recorded."""
    total = dump.column("total")
    estimate = sum(total[f] for f in frames) / BUDGET_TICKS
    if "vblanks" not in dump.fields:
        return f"{estimate:.0f} refreshes, speed {100.0 * len(frames) / estimate:.1f}%"
    vblanks = dump.column("vblanks")
    counted = sum(vblanks[f] for f in frames)
    return (
        f"{counted} refreshes (VBlanks), speed {100.0 * len(frames) / counted:.1f}% "
        f"(exact {len(frames)}/{counted}; tick estimate "
        f"{100.0 * len(frames) / estimate:.3f}%)"
    )


def cmd_summary(dump: Dump, budget: int) -> None:
    step = dump.column("step")
    conv = dump.column("conv")
    total = dump.column("total")
    print(totals_line(dump))
    print(
        "window  frames  field      mean    p50    p75    p90    p99    max  "
        f">{budget}"
    )
    for name, first, last in WINDOWS:
        frames = window_frames(first, last, len(dump.frames))
        if len(frames) == 0:
            continue
        shown = [f for f in frames if conv[f] != SKIPPED]
        work = [step[f] + conv[f] for f in shown]
        print(f"{name:7s} {len(frames):6d}  shown {len(shown)}, {_speed(dump, frames)}")
        for label, values in (
            ("step", [step[f] for f in frames]),
            ("conv", [conv[f] for f in shown]),
            ("step+conv", work),
            ("total", [total[f] for f in frames]),
        ):
            over = sum(1 for value in values if value > budget)
            print(
                f"{name:7s} {len(frames):6d}  {label:9s} "
                f"{sum(values) / len(values):6.0f} {percentile(values, 0.5):6d} "
                f"{percentile(values, 0.75):6d} {percentile(values, 0.9):6d} "
                f"{percentile(values, 0.99):6d} {max(values):6d} {over:5d}"
            )
    if len(dump.frames) >= 1920:
        for name, first, last in SUB_WINDOWS:
            frames = window_frames(first, last, len(dump.frames))
            shown = [f for f in frames if conv[f] != SKIPPED]
            step_mean = sum(step[f] for f in frames) / len(frames)
            print(
                f"{name:7s} {len(frames):6d}  shown {len(shown)}, "
                f"{_speed(dump, frames)}, step {step_mean:.0f}"
            )


def cmd_fit(
    dump: Dump,
    stats: Sequence[dict[str, int]],
    target: str,
    terms: Sequence[str],
    first: int,
    last: int,
) -> None:
    values = dump.column(target)
    frames = [
        f
        for f in window_frames(first, last, min(len(values), len(stats)))
        if values[f] < 0xFFFF
    ]
    rows = [[1.0, *(float(stats[f][term]) for term in terms)] for f in frames]
    targets = [float(values[f]) for f in frames]
    coefs = solve_least_squares(rows, targets)
    mean = sum(targets) / len(targets)
    resid = sum(
        (t - sum(c * x for c, x in zip(coefs, row, strict=True))) ** 2
        for row, t in zip(rows, targets, strict=True)
    )
    spread = sum((t - mean) ** 2 for t in targets)
    r2 = 1.0 - resid / spread if spread else 0.0
    print(
        f"fit of {target} over frames {first}-{last} ({len(frames)} frames), "
        f"R^2 {r2:.4f}, mean {mean:.0f} ticks"
    )
    print("term          ticks/event  SH-2 cyc/event  events/frame  ticks/frame")
    names = ["(constant)", *terms]
    for k, name in enumerate(names):
        per_frame = sum(row[k] for row in rows) / len(rows)
        print(
            f"{name:12s} {coefs[k]:12.4f} {coefs[k] * 128:15.1f} "
            f"{per_frame:13.1f} {coefs[k] * per_frame:12.1f}"
        )


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    summary = sub.add_parser("summary", help="frame-time distribution per window")
    summary.add_argument("bkr", type=Path)
    summary.add_argument("--budget", type=int, default=BUDGET_TICKS)
    export = sub.add_parser("export", help="write the dump as CSV")
    export.add_argument("bkr", type=Path)
    export.add_argument("out", type=Path)
    fit = sub.add_parser("fit", help="fit a cost per host-counted event")
    fit.add_argument("bkr", type=Path)
    fit.add_argument("frame_stats", type=Path)
    fit.add_argument("--target", default="step")
    fit.add_argument("--terms", default=",".join(DEFAULT_TERMS))
    fit.add_argument("--first", type=int, default=1)
    fit.add_argument("--last", type=int, default=1920)
    args = parser.parse_args(argv)

    try:
        dump = parse_dump(args.bkr.read_bytes())
        if args.command == "summary":
            cmd_summary(dump, args.budget)
        elif args.command == "export":
            with args.out.open("w", newline="", encoding="utf-8") as handle:
                writer = csv.writer(handle)
                writer.writerow(["frame", *dump.fields])
                for index, frame in enumerate(dump.frames, start=1):
                    writer.writerow([index, *frame])
        else:
            cmd_fit(
                dump,
                load_frame_stats(args.frame_stats),
                args.target,
                [term for term in args.terms.split(",") if term],
                args.first,
                args.last,
            )
    except (OSError, ValueError, KeyError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
