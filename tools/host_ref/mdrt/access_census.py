"""Census of a routine's instructions and memory accesses in an access log.

The log comes from a ``-DMDRT_TRACE_HOOK`` build of ``run_mdrt`` run with
``--access-log FILE FIRST LAST`` (EXP-0037). It is a flat file of 9-byte
little-endian records ``{u32 pc, u32 addr, u8 kind}``:

- kind 0, instruction start: ``addr`` holds the low 32 bits of the 68000
  cycle count when the instruction starts.
- kind 1/2, data read/write at or above ``$A00000`` by the instruction at
  ``pc``: bits 0-23 of ``addr`` hold the address, bits 24-31 the size in bytes.
- kind 3, frame start: ``pc`` holds the 1-based frame number.
- kind 4, cartridge data read (below ``$400000``, M2.1a): as kind 1, by the
  instruction at ``pc`` or, inside a native routine, by its entry address.
  Instruction fetches are not logged.

A call to ``entry`` starts at an instruction at ``entry`` whose previous
instruction wrote to memory (the pushed return address; its lowest byte is the
return slot). It ends after the first later instruction that reads that slot
(the matching ``RTS``), so nested calls stay inside it.

The command line needs a log made from the cartridge, which is not tracked:

    ./invenv.sh python -m tools.host_ref.mdrt.access_census \\
        LOG --entry 72914 [--idle PC,...]
"""

from __future__ import annotations

import argparse
import struct
import sys
from collections import Counter
from collections.abc import Iterable, Iterator, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import NamedTuple

INSN = 0
READ = 1
WRITE = 2
FRAME = 3
ROM_READ = 4

ADDR_MASK = 0xFFFFFF
WRAM_START = 0xFF0000
SOUND_PORTS = {
    0xA04000: "YM2612 port 0 address",
    0xA04001: "YM2612 port 0 data",
    0xA04002: "YM2612 port 1 address",
    0xA04003: "YM2612 port 1 data",
    0xC00011: "PSG",
}
_RECORD = struct.Struct("<IIB")


class Record(NamedTuple):
    pc: int
    addr: int
    kind: int


def address(r: Record) -> int:
    return r.addr & ADDR_MASK


def size(r: Record) -> int:
    return (r.addr >> 24) or 1


def load_records(path: Path) -> Iterator[Record]:
    data = path.read_bytes()
    if len(data) % _RECORD.size:
        raise ValueError(f"{path}: size is not a multiple of {_RECORD.size}")
    for pc, addr, kind in _RECORD.iter_unpack(data):
        yield Record(pc, addr, kind)


def call_spans(records: Iterable[Record], entry: int) -> list[tuple[int, int]]:
    """Half-open record index ranges inside each finished call to ``entry``."""
    spans: list[tuple[int, int]] = []
    cur_min: int | None = None  # lowest address the current instruction wrote
    start = -1
    slot = -1
    returned = False
    for i, r in enumerate(records):
        if r.kind == INSN:
            if start >= 0 and returned:
                spans.append((start, i))
                start = -1
            prev_min, cur_min = cur_min, None
            if start < 0 and r.pc == entry and prev_min is not None:
                start, slot, returned = i, prev_min, False
        elif r.kind == WRITE:
            a = address(r)
            cur_min = a if cur_min is None else min(cur_min, a)
        elif r.kind == READ and start >= 0 and address(r) == slot:
            returned = True
    return spans


def _inside_flags(
    records: Sequence[Record], spans: Sequence[tuple[int, int]]
) -> Iterator[bool]:
    it = iter(sorted(spans))
    nxt = next(it, None)
    for i in range(len(records)):
        while nxt is not None and i >= nxt[1]:
            nxt = next(it, None)
        yield nxt is not None and nxt[0] <= i


@dataclass
class Census:
    insns_inside: int = 0
    insns_outside: int = 0
    read_inside: set[int] = field(default_factory=set)
    write_inside: set[int] = field(default_factory=set)
    read_outside: set[int] = field(default_factory=set)
    write_outside: set[int] = field(default_factory=set)


def census(records: Sequence[Record], spans: Sequence[tuple[int, int]]) -> Census:
    """Instruction counts and byte addresses read/written inside and outside."""
    c = Census()
    for r, inside in zip(records, _inside_flags(records, spans), strict=True):
        if r.kind == INSN:
            if inside:
                c.insns_inside += 1
            else:
                c.insns_outside += 1
        elif r.kind in (READ, WRITE):
            if r.kind == READ:
                target = c.read_inside if inside else c.read_outside
            else:
                target = c.write_inside if inside else c.write_outside
            a = address(r)
            target.update(range(a, a + size(r)))
    return c


def overlap(c: Census) -> dict[str, list[int]]:
    return {
        "inside writes / outside reads": sorted(c.write_inside & c.read_outside),
        "outside writes / inside reads": sorted(c.write_outside & c.read_inside),
        "both write": sorted(c.write_inside & c.write_outside),
    }


def touchers(
    records: Sequence[Record],
    spans: Sequence[tuple[int, int]],
    addresses: Iterable[int],
) -> dict[int, dict[str, set[int]]]:
    """PCs that touch each byte address, keyed "inside read", "outside write"..."""
    wanted = set(addresses)
    out: dict[int, dict[str, set[int]]] = {a: {} for a in wanted}
    for r, inside in zip(records, _inside_flags(records, spans), strict=True):
        if r.kind not in (READ, WRITE):
            continue
        key = ("inside " if inside else "outside ") + (
            "read" if r.kind == READ else "write"
        )
        a = address(r)
        for b in range(a, a + size(r)):
            if b in wanted:
                out[b].setdefault(key, set()).add(r.pc)
    return out


def frame_shares(
    records: Sequence[Record],
    spans: Sequence[tuple[int, int]],
    idle: frozenset[int] = frozenset(),
) -> list[tuple[int, int, int, int, int]]:
    """Per frame: (frame, insns inside, insns, cycles inside, cycles).

    An instruction's cycles run from its start to the next instruction's
    start, so they include interrupt acknowledges and bus halts; the log's
    last instruction has none. Instructions outside the spans at a PC in
    ``idle`` (a wait loop) count in no column. Instructions before the first
    frame mark are skipped.
    """
    rows: list[list[int]] = []
    last: tuple[int, int, bool] | None = None  # (row, start cycle, inside)
    for r, inside in zip(records, _inside_flags(records, spans), strict=True):
        if r.kind == FRAME:
            rows.append([r.pc, 0, 0, 0, 0])
        elif r.kind == INSN:
            if last is not None:
                row, cyc, was_inside = last
                delta = (r.addr - cyc) & 0xFFFFFFFF
                rows[row][4] += delta
                if was_inside:
                    rows[row][3] += delta
                last = None
            if not rows or (not inside and r.pc in idle):
                continue
            rows[-1][2] += 1
            if inside:
                rows[-1][1] += 1
            last = (len(rows) - 1, r.addr, inside)
    return [(a, b, c, d, e) for a, b, c, d, e in rows]


def group_ranges(addresses: Iterable[int]) -> list[tuple[int, int]]:
    """Inclusive (first, last) runs of consecutive addresses."""
    runs: list[tuple[int, int]] = []
    for a in sorted(set(addresses)):
        if runs and a == runs[-1][1] + 1:
            runs[-1] = (runs[-1][0], a)
        else:
            runs.append((a, a))
    return runs


def _fmt_ranges(addresses: Iterable[int]) -> str:
    parts = [
        f"{a:06X}" if a == b else f"{a:06X}-{b:06X}" for a, b in group_ranges(addresses)
    ]
    return " ".join(parts) if parts else "(none)"


def _stats(values: Sequence[float]) -> str:
    if not values:
        return "n/a"
    mean = sum(values) / len(values)
    return f"mean {mean:.4f} min {min(values):.4f} max {max(values):.4f}"


def _parse_range(text: str) -> tuple[int, int]:
    lo, sep, hi = text.partition("-")
    if not sep:
        raise argparse.ArgumentTypeError(f"expected START-END, got {text!r}")
    return int(lo, 16), int(hi, 16)


def report(
    records: Sequence[Record],
    entry: int,
    stack: tuple[int, int],
    idle: frozenset[int],
    out: list[str],
) -> None:
    spans = call_spans(records, entry)
    flags = list(_inside_flags(records, spans))
    out.append(f"entry {entry:06X}: {len(spans)} finished calls")

    # Callers: the instruction before each span's first record.
    callers: Counter[int] = Counter()
    for start, _end in spans:
        j = start - 1
        while records[j].kind != INSN:
            j -= 1
        callers[records[j].pc] += 1
    for pc, n in sorted(callers.items()):
        out.append(f"  called from {pc:06X}: {n}")

    shares = frame_shares(records, spans)
    per_frame: Counter[int] = Counter()
    frame = 0
    span_iter = iter(spans)
    nxt = next(span_iter, None)
    for i, r in enumerate(records):
        if r.kind == FRAME:
            frame = r.pc
        if nxt is not None and i == nxt[0]:
            per_frame[frame] += 1
            nxt = next(span_iter, None)
    calls_hist = Counter(per_frame.get(row[0], 0) for row in shares)
    out.append(
        "  calls per frame: "
        + ", ".join(f"{k} call(s) in {v} frames" for k, v in sorted(calls_hist.items()))
    )

    # Sound port writes inside and outside.
    sound: Counter[tuple[str, int, int]] = Counter()
    for r, inside in zip(records, flags, strict=True):
        if r.kind == WRITE and address(r) in SOUND_PORTS:
            sound[("inside" if inside else "outside", address(r), r.pc)] += 1
    out.append("sound port writes (side, port, pc: count):")
    for side in ("inside", "outside"):
        total = sum(n for (s, _a, _p), n in sound.items() if s == side)
        out.append(f"  {side}: {total}")
        for (s, a, p), n in sorted(sound.items()):
            if s == side:
                out.append(f"    {a:06X} {SOUND_PORTS[a]}, pc {p:06X}: {n}")

    # Per-frame shares; the last frame lacks its final instruction's cycles.
    for title, rows in (
        ("all instructions", shares),
        (
            "wait loop PCs " + " ".join(f"{p:06X}" for p in sorted(idle)) + " left out",
            frame_shares(records, spans, idle) if idle else [],
        ),
    ):
        full = rows[:-1]
        if not full:
            continue
        out.append(
            f"per-frame shares over {len(full)} frames (last frame left out), {title}:"
        )
        out.append("  insn share  " + _stats([r[1] / r[2] for r in full if r[2]]))
        out.append("  cycle share " + _stats([r[3] / r[4] for r in full if r[4]]))
        out.append("  insns inside  " + _stats([float(r[1]) for r in full]))
        out.append("  insns counted " + _stats([float(r[2]) for r in full]))
        out.append("  cycles inside " + _stats([float(r[3]) for r in full]))
        out.append("  cycles counted " + _stats([float(r[4]) for r in full]))
        out.append(
            f"  totals: insns {sum(r[1] for r in full)} of {sum(r[2] for r in full)}, "
            f"cycles {sum(r[3] for r in full)} of {sum(r[4] for r in full)}"
        )
        top = sorted(full, key=lambda r: r[3], reverse=True)[:5]
        out.append(
            "  frames with the most cycles inside: "
            + ", ".join(f"{r[0]} ({r[3]})" for r in top)
        )

    c = census(records, spans)
    out.append(f"instructions inside {c.insns_inside}, outside {c.insns_outside}")

    def in_wram(a: int) -> bool:
        return a >= WRAM_START

    def in_stack(a: int) -> bool:
        return stack[0] <= a <= stack[1]

    for label, touched in (("reads", c.read_inside), ("writes", c.write_inside)):
        out.append(f"inside {label}, work RAM outside the stack:")
        out.append(
            "  " + _fmt_ranges(a for a in touched if in_wram(a) and not in_stack(a))
        )
        out.append(f"inside {label}, stack {stack[0]:06X}-{stack[1]:06X}:")
        out.append("  " + _fmt_ranges(a for a in touched if in_stack(a)))
        out.append(f"inside {label}, outside work RAM:")
        out.append("  " + _fmt_ranges(a for a in touched if not in_wram(a)))

    lists = overlap(c)
    every = {a for addrs in lists.values() for a in addrs}
    who = touchers(records, spans, every)
    sides = {
        "inside writes / outside reads": ("inside write", "outside read"),
        "outside writes / inside reads": ("outside write", "inside read"),
        "both write": ("inside write", "outside write"),
    }
    for name, addrs in lists.items():
        for label, pick in (
            ("work RAM outside the stack", lambda a: in_wram(a) and not in_stack(a)),
            ("stack", in_stack),
            ("outside work RAM", lambda a: not in_wram(a)),
        ):
            chosen = [a for a in addrs if pick(a)]
            out.append(f"overlap {name}, {label}: {len(chosen)} bytes")
            # One line per run of bytes with the same PCs on each side.
            line_key: tuple[frozenset[int], frozenset[int]] | None = None
            run: list[int] = []
            lines: list[tuple[list[int], tuple[frozenset[int], frozenset[int]]]] = []
            for a in chosen:
                key = (
                    frozenset(who[a].get(sides[name][0], ())),
                    frozenset(who[a].get(sides[name][1], ())),
                )
                if run and key == line_key and a == run[-1] + 1:
                    run.append(a)
                else:
                    if run and line_key is not None:
                        lines.append((run, line_key))
                    run, line_key = [a], key
            if run and line_key is not None:
                lines.append((run, line_key))
            for run_addrs, (left, right) in lines:
                out.append(
                    f"  {_fmt_ranges(run_addrs)}  {sides[name][0]}: "
                    + " ".join(f"{p:06X}" for p in sorted(left))
                    + f" | {sides[name][1]}: "
                    + " ".join(f"{p:06X}" for p in sorted(right))
                )

    # Driver code that also runs outside its calls: any instruction outside
    # the calls whose PC lies between the lowest and highest PC inside them.
    driver_pcs = {
        r.pc for r, f in zip(records, flags, strict=True) if f and r.kind == INSN
    }
    lo, hi = (min(driver_pcs), max(driver_pcs)) if driver_pcs else (1, 0)
    stray: Counter[int] = Counter(
        r.pc
        for r, f in zip(records, flags, strict=True)
        if not f and r.kind == INSN and lo <= r.pc <= hi
    )
    out.append(
        f"driver code: {len(driver_pcs)} distinct PCs inside, {lo:06X}-{hi:06X}; "
        f"executed outside the calls: {sum(stray.values())} times at {len(stray)} PCs"
    )
    for pc, n in sorted(stray.items()):
        out.append(f"  {pc:06X}: {n}")


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Census of one routine's share and memory traffic in an access log "
            "(run_mdrt --access-log, made from the cartridge; EXP-0037)."
        )
    )
    parser.add_argument("log", type=Path)
    parser.add_argument(
        "--entry",
        type=lambda s: int(s, 16),
        required=True,
        help="routine entry address, hex",
    )
    parser.add_argument(
        "--stack",
        type=_parse_range,
        default=(0xFFFE00, 0xFFFFFF),
        help="stack byte range START-END, hex (default FFFE00-FFFFFF)",
    )
    parser.add_argument(
        "--idle",
        default="",
        help="comma-separated wait loop PCs, hex, for a second "
        "set of shares that leaves them out",
    )
    args = parser.parse_args(argv)
    idle = frozenset(int(p, 16) for p in args.idle.split(",") if p)
    records = list(load_records(args.log))
    out: list[str] = []
    report(records, args.entry, args.stack, idle, out)
    sys.stdout.write("\n".join(out) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
