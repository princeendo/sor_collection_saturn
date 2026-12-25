"""Every late frame of a SOR1.BIN check build, beside the cartridge's own time.

A build with SOR1_LATE_TABLE (sor1_sat_main.c) lists them in High WRAM. `write_csv`
takes the table out of a save state and joins it with what run_mdrt says of the same
ticks: ref.time, ref.lit and ref.regs in the run's folder, which
tools/saturn/sor1_slice_check.sh makes.
"""

import csv
import struct
from pathlib import Path

from tools.saturn.sor2_slice_probe import (
    FRAME_TICKS,
    HIGH_WRAM,
    HIGH_WRAM_SIZE,
    _swap16,
    read_state,
)

ROW = struct.Struct(">2I6H4B")
ROW_NAMES = [
    *("tick", "logic", "frames", "sound", "pads", "handler", "build", "commit"),
    *("mode", "dark", "list_dropped", "waits_in"),
]
COLUMNS = [
    *("tick", "mode", "frames"),
    *("sound", "pads", "logic", "handler", "build", "commit"),
    *("intback_wait_in", "list_dropped", "dark"),
    *("cartridge_frames", "cartridge_display", "cartridge_lit_before"),
]
STEPS = ("sound", "pads", "logic", "handler", "build", "commit")
CARTRIDGE_FRAME = 127840  # cycles


def rows(ram: bytes) -> list[dict[str, int]]:
    """The table in a High WRAM image; it knows its own address."""
    at = ram.find(b"S1LATE01")
    while at >= 0:
        own, late, room = struct.unpack_from(">3I", ram, at + 8)
        if own == HIGH_WRAM + at:
            data = ram[at + 20 : at + 20 + late * ROW.size]
            table = [
                dict(zip(ROW_NAMES, r, strict=True)) for r in ROW.iter_unpack(data)
            ]
            ticks = [r["tick"] for r in table]
            if (
                late > room
                or ticks != sorted(set(ticks))
                or any(r["frames"] < 2 for r in table)
            ):
                raise ValueError(
                    f"{late} late frames do not fit the build's SOR1_LATE_TABLE"
                )
            return table
        at = ram.find(b"S1LATE01", at + 1)
    raise ValueError("no late table: not a build with SOR1_LATE_TABLE")


def of_state(path: Path) -> list[tuple[int, int]]:
    """Each late tick and the frames it took, from a save state."""
    return [(r["tick"], r["frames"]) for r in rows(_high_wram(read_state(path)))]


def join(
    table: list[dict[str, int]], time: list[str], lit: list[str], regs: list[str]
) -> list[dict[str, object]]:
    """The rows to print: steps in % of a frame, and the cartridge's figures.

    Line n of each file is frame n; tick n's cycles are in frame n + 1's line, its
    display in frame n's.
    """
    out: list[dict[str, object]] = []
    for r in table:
        n = r["tick"]
        row: dict[str, object] = {**r, "mode": f"{r['mode']:02X}"}
        row |= {k: round(100 * r[k] / FRAME_TICKS) for k in STEPS}
        del row["waits_in"]
        row["intback_wait_in"] = "+".join(
            s for i, s in enumerate(STEPS) if r["waits_in"] >> i & 1
        )
        if n < len(time):  # the run's last tick has no later line
            stall, run = map(int, time[n].split()[1:3])
            row["cartridge_frames"] = f"{(stall + run) / CARTRIDGE_FRAME:.2f}"
        row["cartridge_display"] = int(
            bool(int(regs[n - 1].split()[1][2:4], 16) & 0x40)
        )
        row["cartridge_lit_before"] = lit[n - 2].split()[1] if n > 1 else 0
        out.append(row)
    return out


def _high_wram(state: dict[str, dict[str, bytes]]) -> bytes:
    blobs = [b for v in state.values() for b in v.values() if len(b) == HIGH_WRAM_SIZE]
    return next(b for blob in blobs for b in (blob, _swap16(blob)) if b"S1LATE01" in b)


def byte_of(state: dict[str, dict[str, bytes]], symbols: Path, name: str) -> int:
    """The byte at a symbol of the build, such as the renderer's display mode."""
    for line in symbols.read_text().splitlines():
        at, _, *symbol = line.split()
        if symbol == [name]:
            return _high_wram(state)[int(at, 16) - HIGH_WRAM]
    raise ValueError(f"no {name} in {symbols}")


def write_csv(state: dict[str, dict[str, bytes]], out: Path) -> int:
    ram = _high_wram(state)
    files = [
        (out / f"ref.{k}").read_text().splitlines() for k in ("time", "lit", "regs")
    ]
    table = join(rows(ram), *files)
    with (out / "late.csv").open("w", newline="") as f:
        writer = csv.DictWriter(f, COLUMNS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(table)
    return len(table)
