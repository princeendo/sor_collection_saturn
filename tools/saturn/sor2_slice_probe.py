"""Read the M2.2b slice SOR2.BIN's probe from a Mednafen save state.

The slice (src/sor2/saturn/sor2_sat_main.c) keeps a probe block in High
WRAM (``sor2_probe_t``, sor2_sat.h; magic "S2PROBE1"): its frame count, its
route position, where it stopped, and the addresses of the frame log (the
last SOR2_FRAME_RING frames' ``sor2_frame_rec_t``: eight 16-bit words in
version 1, ten from version 2; version 6 adds a list of heavy frames with
eight more words, ``tiles``, ``commit``, ``maps``, ``data``, ``fills``,
``dma``, ``spin``, ``events``); FRT ticks of 128 SH-2 cycles), per-frame busy
shares (and, version 2, VDP1 plot ends) for the first frames, and the
Genesis work RAM (``g_wram``). Run the image with ``-autosave 1``: Mednafen
saves a state on exit (``mcs/*.mca``), which holds High WRAM.

    python -m tools.saturn.sor2_slice_probe summary STATE [--from F] [--to F]
    python -m tools.saturn.sor2_slice_probe frames STATE [--heavy] > frames.csv
    python -m tools.saturn.sor2_slice_probe span STATE FROM TO [--at F ...]
    python -m tools.saturn.sor2_slice_probe wram STATE OUT.bin

``summary`` prints the probe, then per-field statistics over the frame log
(frames FROM..TO if given), the frames whose commit missed its VBlank, the
busiest frames and (version 2) the frame timeline: how old the pad sample
is when the logic starts, and when each frame's VDP1 plot ends against the
VBlank-in that shows it. ``frames`` writes the log as CSV. ``span`` reads
the per-frame arrays over frames FROM..TO (any frames of the run, not only
the log's last 2,048): busy mean and maximum, frames at 100% or more, and
(version 2) the VDP1 plot slack, also at each ``--at`` frame. ``wram``
writes the 64 KiB work RAM image ($FF0000 at offset 0, the layout of
run_mdrt --wram-final) of a SOR2_STOP_TICK build that reached its stop
tick; that image is the CANDIDATE of tools/decomp/sor2_m22b.sh.

Version 2 timeline. Lines are NTSC scanlines (263 a frame, 13.33 FRT
ticks each); VBlank-in is line 224 (VDP2 VCNT). V(n) is the VBlank-in a
frame starts after. ``smpc`` gives the line of the SMPC interrupt that
delivered the pad step's data; before V(n) when the line is under 224.
``v1_end`` gives the line and the VBlank-ins since the commit began of the
frame's first VDP1 plot end; ``plot`` is that end in lines from V(n+1)
(negative: the plot ended before the VBlank-in that changes the frame
buffers).
"""

from __future__ import annotations

import argparse
import struct
import sys
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

from tools.saturn.frame_records import read_state as read_state

MAGIC = b"S2PROBE1"
HIGH_WRAM = 0x06000000
HIGH_WRAM_SIZE = 0x100000
FRAME_TICKS = 3507
FRAME_LINES = 263
VBLANK_LINE = 224
TICKS_PER_LINE = FRAME_TICKS / FRAME_LINES
TICK_US = (
    128 / 26.874
)  # one FRT/128 tick in microseconds (SH-2 at 26.87 MHz, NTSC 320 dots)
WRAM_SIZE = 0x10000
LATE_LIST = 64
MUSIC_LIST = 8
PROBE_FIELDS_V1 = (
    "magic0",
    "magic1",
    "version",
    "frames",
    "route_ticks",
    "stop_tick",
    "stopped_at",
    "wram_addr",
    "ring_addr",
    "ring_size",
    "load_addr",
    "load_size",
    "stop_why",
    "stop_addr",
    "late",
    *(f"late_first{i}" for i in range(16)),
    "busy_max",
    "busy_max_frame",
    "music_starts",
    "vblank_in",
    "pad_ready_ticks",
    "self",
)
PROBE_FIELDS_V2 = (
    *PROBE_FIELDS_V1,
    "v1_addr",
    "vin_vcnt",
    "smpc_irqs",
    "v1_ends",
    *(f"late_list{i}" for i in range(LATE_LIST)),
)
PROBE_FIELDS_V3 = (
    *PROBE_FIELDS_V2,
    *(f"music_at{i}" for i in range(MUSIC_LIST)),
    "v1_dropped",
    *(f"drop_list{i}" for i in range(LATE_LIST)),
)
AUDIO_FIELDS = (
    "playing",
    "wraps",
    "rejoins",
    "starves",
    "late",
    "min_lead",
    "pos",
    "fifo_min",
    "cd_restarts",
    "sectors",
    "max_frame_sectors",
    "cd_errors",
    "start_frames",
)
PROBE_FIELDS_V4 = (*PROBE_FIELDS_V3, *(f"audio_{n}" for n in AUDIO_FIELDS))
PROBE_FIELDS_V5 = (
    *PROBE_FIELDS_V4,
    "lost",
    *(f"lost_list{i}" for i in range(LATE_LIST)),
)
PROBE_FIELDS_V6 = (*PROBE_FIELDS_V5, "heavy", "heavy_addr")
STAGE_SLOTS = 10  # SOR2_STAGE_SLOTS: stages 1-8, the ending, any other
PROBE_FIELDS_V7 = (
    *PROBE_FIELDS_V6,
    "v1_slack_min",
    "v1_slack_min_frame",
    "v1_overruns",
    "late_display_on",
    *(f"stage_busy_max{i}" for i in range(STAGE_SLOTS)),
    *(f"stage_busy_frame{i}" for i in range(STAGE_SLOTS)),
)
RES_FIELDS = (
    "res_loads",
    "res_copies",
    "res_bytes",
    "res_misses",
    "res_failures",
    "res_last_fail",
    "res_requests",
    "res_waits",
    "pak_buffer_min",
    "res_slot_hits",
    "cache_packs",
    "cache_hits",
    "cache_fallbacks",
    "heap_high_water",
)
PROBE_FIELDS_V8 = (*PROBE_FIELDS_V7, *RES_FIELDS)
HEAVY_LIST = 64
REC_FIELDS = {
    1: ("logic", "dec_logic", "pad_at", "vblank", "dec_vbl", "sound", "build", "flags"),
    2: (
        "logic",
        "dec_logic",
        "pad_at",
        "vblank",
        "dec_vbl",
        "sound",
        "build",
        "flags",
        "smpc",
        "v1_end",
    ),
}
HEAVY_EXTRA = ("tiles", "commit", "maps", "data", "fills", "dma", "spin", "events")
FL_LATE, FL_MUSIC, FL_V1_DONE_T0, FL_V1_DONE_T3, FL_WAITS, FL_V1_DROP, FL_LOST = (
    1,
    2,
    4,
    8,
    16,
    32,
    64,
)
V1_NONE = -128
STOPS = ("running", "outside the slice", "no pack", "device", "logic ended", "boot")


@dataclass(frozen=True)
class Probe:
    fields: dict[str, int]
    ram: bytes  # High WRAM, big-endian bytes

    @property
    def version(self) -> int:
        return self.fields["version"]

    def at(self, addr: int, size: int) -> bytes:
        off = addr - HIGH_WRAM
        if not 0 <= off <= len(self.ram) - size:
            raise ValueError(f"${addr:08X}+{size} is outside High WRAM")
        return self.ram[off : off + size]


def _swap16(blob: bytes) -> bytes:
    out = bytearray(blob)
    out[0::2], out[1::2] = blob[1::2], blob[0::2]
    return bytes(out)


def find_probe(state: dict[str, dict[str, bytes]]) -> Probe:
    """The probe in the state's High WRAM (either byte order), checked
    against its own address."""
    for variables in state.values():
        for blob in variables.values():
            if len(blob) != HIGH_WRAM_SIZE:
                continue
            for ram in (blob, _swap16(blob)):
                at = ram.find(MAGIC)
                while at >= 0:
                    version = struct.unpack_from(">I", ram, at + 8)[0]
                    names = {
                        1: PROBE_FIELDS_V1,
                        2: PROBE_FIELDS_V2,
                        3: PROBE_FIELDS_V3,
                        4: PROBE_FIELDS_V4,
                        5: PROBE_FIELDS_V5,
                        6: PROBE_FIELDS_V6,
                        7: PROBE_FIELDS_V7,
                        8: PROBE_FIELDS_V8,
                    }.get(version)
                    if names is not None and at + 4 * len(names) <= len(ram):
                        f = dict(
                            zip(
                                names,
                                struct.unpack_from(f">{len(names)}I", ram, at),
                                strict=True,
                            )
                        )
                        # The magic is also in the code's literal pool: the
                        # block is the one that names its own address.
                        if f["self"] == HIGH_WRAM + at:
                            return Probe(f, ram)
                    at = ram.find(MAGIC, at + 1)
    if any(len(b) == HIGH_WRAM_SIZE for v in state.values() for b in v.values()):
        raise SystemExit(
            "no S2PROBE1 block in High WRAM: not a slice SOR2.BIN, or it had not booted"
        )
    raise SystemExit("no 1 MiB High WRAM blob in the state")


def rec_fields(p: Probe) -> tuple[str, ...]:
    return REC_FIELDS[min(p.version, 2)]


def records(p: Probe) -> list[tuple[int, dict[str, int]]]:
    """(frame, record) for the frames the ring still holds, oldest first."""
    names = rec_fields(p)
    size = 2 * len(names)
    n, ring = p.fields["frames"], p.fields["ring_size"]
    blob = p.at(p.fields["ring_addr"], size * ring)
    out = []
    for frame in range(max(1, n - ring + 1), n + 1):
        words = struct.unpack_from(f">{len(names)}H", blob, size * ((frame - 1) % ring))
        out.append((frame, dict(zip(names, words, strict=True))))
    return out


def heavy(p: Probe) -> list[tuple[int, dict[str, int]]]:
    """Version 6: (frame, record) of the first heavy frames from frame 1,770
    (late, lost, or busy from 75% of a frame), kept outside the ring, with
    ``tiles``, ``commit``, ``maps``, ``data``, ``fills``, ``dma``, ``spin``
    and ``events``."""
    if p.version < 6:
        return []
    names = (*rec_fields(p), *HEAVY_EXTRA)
    size = 4 + 2 * len(names)
    n = min(p.fields["heavy"], HEAVY_LIST)
    blob = p.at(p.fields["heavy_addr"], size * n)
    out = []
    for i in range(n):
        frame = struct.unpack_from(">I", blob, size * i)[0]
        out.append(
            (
                frame,
                dict(
                    zip(
                        names,
                        struct.unpack_from(f">{len(names)}H", blob, size * i + 4),
                        strict=True,
                    )
                ),
            )
        )
    return out


def busy(r: dict[str, int], version: int) -> int:
    work = r["logic"] + r["vblank"] + r["dec_vbl"] + r["sound"] + r["build"]
    return work + r["pad_at"] if version >= 2 else work


def ends_at(r: dict[str, int], version: int) -> int:
    """When the frame's work ends, after t0. Version 1 waited for the pads
    (read at pad_at) after the logic; version 2 runs back to back."""
    if version >= 2:
        return busy(r, version)
    return (
        max(r["logic"], r["pad_at"])
        + r["vblank"]
        + r["dec_vbl"]
        + r["sound"]
        + r["build"]
    )


def line_of(vcnt: int, vin_vcnt: int) -> int:
    """A VCNT reading as a scanline: VCNT counts lines in this mode when
    the VBlank-in callback reads about 224; halve it if that read about
    448."""
    v = vcnt & 0x3FF
    return v // 2 if vin_vcnt >= 2 * VBLANK_LINE - 8 else v


def smpc_lines(r: dict[str, int], vin_vcnt: int) -> int | None:
    """The pad step's SMPC data: its interrupt in lines from V(n) (negative:
    before it); None when no new results came since the last frame."""
    if (r["smpc"] >> 12) & 7 == 0:
        return None
    line = line_of(r["smpc"], vin_vcnt)
    return line - VBLANK_LINE


def plot_lines(r: dict[str, int], vin_vcnt: int) -> int | None:
    """The frame's first VDP1 plot end in lines from V(n+1); None if none
    was seen."""
    if r["v1_end"] == 0xFFFF:
        return None
    line = line_of(r["v1_end"], vin_vcnt)
    delta = (r["v1_end"] >> 12) & 7
    after = (
        line - VBLANK_LINE if line >= VBLANK_LINE else line + FRAME_LINES - VBLANK_LINE
    )
    # A line in the VBlank before the callback's own line came before the
    # callback counted that VBlank-in.
    vb = delta + (1 if VBLANK_LINE <= line < line_of(vin_vcnt, vin_vcnt) else 0)
    return (vb - 1) * FRAME_LINES + after


def pct(ticks: float) -> float:
    return 100.0 * ticks / FRAME_TICKS


def _stats(vals: list[float]) -> str:
    s = sorted(vals)
    return (
        f"mean {sum(vals) / len(vals):.1f} p50 {s[len(s) // 2]:.1f} "
        f"p99 {s[min(len(s) - 1, len(s) * 99 // 100)]:.1f} "
        f"min {s[0]:.1f} max {s[-1]:.1f}"
    )


def timeline(p: Probe, recs: list[tuple[int, dict[str, int]]]) -> None:
    """Version 2: the pad sample's age and the VDP1 plot ends."""
    vin = p.fields["vin_vcnt"]
    print(
        f"VBlank-in callback VCNT {vin} (line {line_of(vin, vin)}); "
        f"SMPC interrupts {p.fields['smpc_irqs']}, "
        f"VDP1 plot ends {p.fields['v1_ends']}"
    )
    smpc = [(n, r, smpc_lines(r, vin)) for n, r in recs]
    fresh = [(n, r, s) for n, r, s in smpc if s is not None]
    print(f"pads: new SMPC results at {len(fresh)} of {len(recs)} pad steps")
    if fresh:
        print("  SMPC results, lines from V(n): " + _stats([s for _, _, s in fresh]))
        ages = [r["pad_at"] - s * TICKS_PER_LINE for _, r, s in fresh]
        print("  sample age at the logic's start, ticks: " + _stats(ages))
        # Planes latch at V(n+1): FRAME_TICKS after V(n).
        lat = [FRAME_TICKS - s * TICKS_PER_LINE for _, _, s in fresh]
        print(
            "  sample to V(n+1) (plane latch), ticks: "
            + _stats(lat)
            + f"  = {sum(lat) / len(lat) / FRAME_TICKS:.2f} frames"
        )
    plots = [(n, plot_lines(r, vin)) for n, r in recs]
    seen = [(n, v) for n, v in plots if v is not None]
    print(f"VDP1: first plot end seen for {len(seen)} of {len(recs)} frames")
    if seen:
        before = [v for _, v in seen if v < 0]
        print("  plot end, lines from V(n+1): " + _stats([v for _, v in seen]))
        slack_lines = -max(before) if before else 0
        print(
            f"  ended before V(n+1) in {len(before)} frames; least slack "
            f"{slack_lines} lines ({slack_lines * TICKS_PER_LINE:.0f} ticks)"
        )
        late = [n for n, v in seen if v >= 0]
        if late:
            print(f"  ended at or after V(n+1): {len(late)} frames, first {late[:12]}")


def summary(p: Probe, first: int | None, last: int | None) -> None:
    f = p.fields
    v = p.version
    stop = STOPS[f["stop_why"]] if f["stop_why"] < len(STOPS) else str(f["stop_why"])
    print(
        f"probe version {v}; frames {f['frames']}  route ticks {f['route_ticks']}"
        f"  VBlank-in {f['vblank_in']}"
    )
    print(
        f"stop: {stop} ${f['stop_addr']:06X}; stop tick {f['stop_tick']} "
        f"reached at frame {f['stopped_at']}"
    )
    if v >= 2:
        listed = [f[f"late_list{i}"] for i in range(min(LATE_LIST, f["late"]))]
    else:
        listed = [f[f"late_first{i}"] for i in range(min(16, f["late"]))]
    print(f"late commits {f['late']}  listed: {listed}")
    pads = (
        f"pads read {f['pad_ready_ticks']} ticks after VBlank-in or later"
        if v < 2
        else "pad step at the frame's start, before the logic"
    )
    print(
        f"busy max {f['busy_max']} ticks ({pct(f['busy_max']):.1f}%) "
        f"at frame {f['busy_max_frame']}; "
        f"music starts {f['music_starts']}; {pads}"
    )
    if v >= 3:
        print(
            "music requests handled at frames "
            f"{[f[f'music_at{i}'] for i in range(MUSIC_LIST) if f[f'music_at{i}']]}"
        )
        drops = [f[f"drop_list{i}"] for i in range(min(LATE_LIST, f["v1_dropped"]))]
        print(
            "VDP1 lists dropped (the last plot had not ended by V(n)): "
            f"{f['v1_dropped']}  listed: {drops}"
        )
    if v >= 4:
        print("stream: " + " ".join(f"{n} {f['audio_' + n]}" for n in AUDIO_FIELDS))
    if v >= 5:
        lost = [f[f"lost_list{i}"] for i in range(min(LATE_LIST, f["lost"]))]
        print(
            "lost ticks (no logic: the last handler's long display-on stage DMA, "
            f"D-107): {f['lost']}  frames: {lost}"
        )
    if v >= 7:
        slack = (
            f["v1_slack_min"] - (1 << 32)
            if f["v1_slack_min"] >= 1 << 31
            else f["v1_slack_min"]
        )
        shown = (
            "none seen"
            if slack == 0x7FFFFFFF
            else f"{slack} lines at frame {f['v1_slack_min_frame']}"
        )
        print(
            f"lifetime: VDP1 plot slack min {shown}; overruns {f['v1_overruns']}; "
            f"late with display on {f['late_display_on']} (lit pictures only)"
        )
        stages = [f"stage {i + 1}" for i in range(8)] + ["ending", "other"]
        print(
            "busiest frame by stage: "
            + "; ".join(
                f"{stages[i]} {pct(f[f'stage_busy_max{i}']):.1f}% "
                f"at {f[f'stage_busy_frame{i}']}"
                for i in range(STAGE_SLOTS)
                if f[f"stage_busy_max{i}"]
            )
        )
    if v >= 8:
        low = f["pak_buffer_min"]
        low_s = "none" if low == 0xFFFFFFFF else str(low)
        print(
            f"residency: {f['res_loads']} loads ({f['res_bytes']} bytes), "
            f"{f['res_copies']} copies, {f['res_requests']} read over frames "
            f"({f['res_waits']} finished by a miss), {f['res_misses']} misses, "
            f"{f['res_failures']} failures (last {f['res_last_fail']:04X}); "
            f"stream ring + FIFO during pack reads, least: {low_s} bytes; "
            f"map blocks from the slot: {f['res_slot_hits']}; "
            f"cart cache: {f['cache_packs']} packs, "
            f"{f['cache_hits']} loads from it, "
            f"{f['cache_fallbacks']} fell back to the CD; "
            f"heap high water {f['heap_high_water']} bytes"
        )
    recs = [
        (n, r)
        for n, r in records(p)
        if (first is None or n >= first) and (last is None or n <= last)
    ]
    if not recs:
        print("no frame records in that range")
        return
    names = rec_fields(p)
    times = [k for k in names if k not in ("flags", "smpc", "v1_end")]
    print(
        f"frame log: frames {recs[0][0]}..{recs[-1][0]} ({len(recs)}); "
        f"ticks of {TICK_US:.2f} us, {FRAME_TICKS} a frame"
    )
    print(
        f"{'field':<10}{'mean':>9}{'p50':>7}{'p99':>7}{'max':>7}{'max %':>8}  at frame"
    )
    cols = {k: [r[k] for _, r in recs] for k in times}
    cols["busy"] = [busy(r, v) for _, r in recs]
    cols["ends_at"] = [ends_at(r, v) for _, r in recs]
    for name, vals in cols.items():
        s = sorted(vals)
        mx = max(vals)
        at = recs[vals.index(mx)][0]
        p50 = s[len(s) // 2]
        p99 = s[min(len(s) - 1, len(s) * 99 // 100)]
        print(
            f"{name:<10}{sum(vals) / len(vals):>9.1f}{p50:>7}{p99:>7}"
            f"{mx:>7}{pct(mx):>7.1f}%  {at}"
        )
    late = [n for n, r in recs if r["flags"] & FL_LATE]
    music = [n for n, r in recs if r["flags"] & FL_MUSIC]
    waits = sum(1 for _, r in recs if r["flags"] & FL_WAITS)
    v1_t0 = sum(1 for _, r in recs if r["flags"] & FL_V1_DONE_T0)
    v1_t3 = sum(1 for _, r in recs if r["flags"] & FL_V1_DONE_T3)
    print(
        f"late {len(late)} {late[:20]}; music starts at {music}; "
        f"extra frame waits {waits}"
    )
    print(
        f"VDP1 plot ended (EDSR.CEF) at t0 in {v1_t0} of {len(recs)} frames, "
        f"after build in {v1_t3}"
    )
    modes: dict[int, list[int]] = {}
    for _, r in recs:
        modes.setdefault(r["flags"] >> 8, []).append(busy(r, v))
    for mode, vals in sorted(modes.items()):
        print(
            f"mode ${mode:02X}: {len(vals)} frames, "
            f"busy mean {pct(sum(vals) / len(vals)):.1f}% "
            f"max {pct(max(vals)):.1f}%"
        )
    top = sorted(recs, key=lambda nr: -busy(nr[1], v))[:5]
    for n, r in top:
        print(
            f"busiest {n}: "
            + " ".join(f"{k}={r[k]}" for k in times)
            + f" flags={r['flags']:04X} busy={pct(busy(r, v)):.1f}%"
        )
    if v >= 2:
        timeline(p, recs)
    load = p.at(f["load_addr"], f["load_size"])[: min(f["frames"], f["load_size"])]
    if load:
        over = [n + 1 for n, val in enumerate(load) if val >= 100]
        print(
            f"busy share, frames 1..{len(load)}: max {max(load)}%, "
            f"frames at 100% or more {len(over)}: "
            + " ".join(f"{n}({load[n - 1]}%)" for n in over[:80])
        )


def span(p: Probe, first: int, last: int, at: Sequence[int]) -> None:
    f = p.fields
    n = min(f["frames"], f["load_size"])
    last = min(last, n)
    if first > last:
        print(
            f"frames {first}..{last}: none recorded "
            f"(per-frame arrays hold frames 1..{n})"
        )
        return
    load = list(p.at(f["load_addr"], f["load_size"])[first - 1 : last])
    over = [first + i for i, val in enumerate(load) if val >= 100]
    late = [
        x
        for x in (
            [f[f"late_list{i}"] for i in range(min(LATE_LIST, f["late"]))]
            if p.version >= 2
            else []
        )
        if first <= x <= last
    ]
    worst = max(range(len(load)), key=lambda i: load[i])
    print(
        f"frames {first}..{last} ({len(load)}): busy mean {sum(load) / len(load):.1f}% "
        f"max {load[worst]}% at frame {first + worst}; "
        f"at 100% or more {len(over)} {over[:20]}; "
        f"late (listed) {len(late)} {late[:20]}"
    )
    if p.version < 2:
        return
    raw = p.at(f["v1_addr"], f["load_size"])[first - 1 : last]
    v1 = [b - 256 if b >= 128 else b for b in raw]
    seen = [(first + i, 2 * x) for i, x in enumerate(v1) if x != V1_NONE]
    if seen:
        before = [x for _, x in seen if x < 0]
        least = max(seen, key=lambda t: t[1])
        print(
            f"VDP1 plot end, lines from V(n+1) (2-line steps): seen {len(seen)}, "
            f"before V(n+1) {len(before)}; "
            f"mean {sum(x for _, x in seen) / len(seen):.1f}, "
            f"latest {least[1]} at frame {least[0]} "
            f"(slack {-least[1]} lines, {-least[1] * TICKS_PER_LINE:.0f} ticks)"
        )
    for a in at:
        if first <= a <= last:
            x = v1[a - first]
            slack = (
                "none seen"
                if x == V1_NONE
                else f"plot end {2 * x} lines from V(n+1) "
                f"(slack {-2 * x * TICKS_PER_LINE:.0f} ticks, "
                f"{-2 * x / FRAME_LINES * 100:.1f}% of a frame)"
            )
            print(f"frame {a}: busy {load[a - first]}%, {slack}")


def write_csv(p: Probe, heavy_only: bool = False) -> None:
    names = (*rec_fields(p), *HEAVY_EXTRA) if heavy_only else rec_fields(p)
    v = p.version
    extra = ",smpc_lines,plot_lines" if v >= 2 else ""
    print("frame," + ",".join(names) + ",busy,ends_at" + extra)
    vin = p.fields.get("vin_vcnt", 0)
    for n, r in heavy(p) if heavy_only else records(p):
        tail = ""
        if v >= 2:
            s, pl = smpc_lines(r, vin), plot_lines(r, vin)
            tail = f",{'' if s is None else s},{'' if pl is None else pl}"
        print(
            f"{n},"
            + ",".join(str(r[k]) for k in names)
            + f",{busy(r, v)},{ends_at(r, v)}"
            + tail
        )


def write_wram(p: Probe, out: Path) -> int:
    f = p.fields
    if f["stop_tick"] == 0 or f["stopped_at"] != f["stop_tick"]:
        print(
            f"the run did not reach its stop tick (stop tick {f['stop_tick']}, "
            f"held at frame {f['stopped_at']}, {f['frames']} frames run)",
            file=sys.stderr,
        )
        return 1
    out.write_bytes(p.at(f["wram_addr"], WRAM_SIZE))
    print(
        f"{out}: work RAM after tick {f['stop_tick']} "
        f"(route ticks consumed {f['route_ticks']})"
    )
    return 0


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    sub = parser.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("summary")
    s.add_argument("state", type=Path)
    s.add_argument("--from", dest="first", type=int)
    s.add_argument("--to", dest="last", type=int)
    c = sub.add_parser("frames")
    c.add_argument("state", type=Path)
    c.add_argument(
        "--heavy",
        action="store_true",
        help="the heavy frames list (version 6) instead of the ring",
    )
    sp = sub.add_parser("span")
    sp.add_argument("state", type=Path)
    sp.add_argument("first", type=int)
    sp.add_argument("last", type=int)
    sp.add_argument("--at", type=int, nargs="*", default=[])
    w = sub.add_parser("wram")
    w.add_argument("state", type=Path)
    w.add_argument("out", type=Path)
    args = parser.parse_args(argv)
    probe = find_probe(read_state(args.state))
    if args.cmd == "summary":
        summary(probe, args.first, args.last)
        return 0
    if args.cmd == "frames":
        write_csv(probe, args.heavy)
        return 0
    if args.cmd == "span":
        span(probe, args.first, args.last, args.at)
        return 0
    return write_wram(probe, args.out)


if __name__ == "__main__":
    sys.exit(main())
