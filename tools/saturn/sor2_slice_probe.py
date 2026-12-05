"""Read the M2.2b slice SOR2.BIN's probe from a Mednafen save state.

The slice (src/sor2/saturn/sor2_sat_main.c) keeps a probe block in High
WRAM (``sor2_probe_t``, sor2_sat.h; magic "S2PROBE1"): its frame count, its
route position, where it stopped, and the addresses of the frame log (the
last SOR2_FRAME_RING frames' ``sor2_frame_rec_t``: eight 16-bit words, FRT
ticks of 128 SH-2 cycles), a per-frame busy share for the first frames, and
the Genesis work RAM (``g_wram``). Run the image with ``-autosave 1``:
Mednafen saves a state on exit (``mcs/*.mca``), which holds High WRAM.

    python -m tools.saturn.sor2_slice_probe summary STATE [--from F] [--to F]
    python -m tools.saturn.sor2_slice_probe frames STATE > frames.csv
    python -m tools.saturn.sor2_slice_probe wram STATE OUT.bin

``summary`` prints the probe, then per-field statistics over the frame log
(frames FROM..TO if given), the frames whose commit missed its VBlank, and
the busiest frames. ``frames`` writes the log as CSV. ``wram`` writes the 64
KiB work RAM image ($FF0000 at offset 0, the layout of run_mdrt
--wram-final) of a SOR2_STOP_TICK build that reached its stop tick; that
image is the CANDIDATE of tools/decomp/sor2_m22b.sh.
"""

from __future__ import annotations

import argparse
import struct
import sys
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

from tools.saturn.frame_records import read_state

MAGIC = b"S2PROBE1"
HIGH_WRAM = 0x06000000
HIGH_WRAM_SIZE = 0x100000
FRAME_TICKS = 3507
TICK_US = 128 / 26.874  # one FRT/128 tick in microseconds (SH-2 at 26.87 MHz, NTSC 320 dots)
WRAM_SIZE = 0x10000
PROBE_FIELDS = (
    "magic0", "magic1", "version", "frames", "route_ticks", "stop_tick", "stopped_at", "wram_addr",
    "ring_addr", "ring_size", "load_addr", "load_size", "stop_why", "stop_addr", "late",
    *(f"late_first{i}" for i in range(16)),
    "busy_max", "busy_max_frame", "music_starts", "vblank_in", "pad_ready_ticks", "self",
)
REC_FIELDS = ("logic", "dec_logic", "pad_at", "vblank", "dec_vbl", "sound", "build", "flags")
FL_LATE, FL_MUSIC, FL_V1_DONE_T0, FL_V1_DONE_T3, FL_WAITS = 1, 2, 4, 8, 16
STOPS = ("running", "outside the slice", "no pack", "device", "logic ended", "boot")


@dataclass(frozen=True)
class Probe:
    fields: dict[str, int]
    ram: bytes  # High WRAM, big-endian bytes

    def at(self, addr: int, size: int) -> bytes:
        off = addr - HIGH_WRAM
        if not 0 <= off <= len(self.ram) - size:
            raise ValueError(f"${addr:08X}+{size} is outside High WRAM")
        return self.ram[off:off + size]


def _swap16(blob: bytes) -> bytes:
    out = bytearray(blob)
    out[0::2], out[1::2] = blob[1::2], blob[0::2]
    return bytes(out)


def find_probe(state: dict[str, dict[str, bytes]]) -> Probe:
    """The probe in the state's High WRAM (either byte order), checked
    against its own address."""
    size = 4 * len(PROBE_FIELDS)
    for variables in state.values():
        for blob in variables.values():
            if len(blob) != HIGH_WRAM_SIZE:
                continue
            for ram in (blob, _swap16(blob)):
                at = ram.find(MAGIC)
                while at >= 0:
                    words = struct.unpack_from(f">{len(PROBE_FIELDS)}I", ram, at)
                    f = dict(zip(PROBE_FIELDS, words))
                    # The magic is also in the code's literal pool: the block
                    # is the one that names its own address.
                    if f["version"] == 1 and f["self"] == HIGH_WRAM + at:
                        return Probe(f, ram)
                    at = ram.find(MAGIC, at + 1)
    if any(len(b) == HIGH_WRAM_SIZE for v in state.values() for b in v.values()):
        raise SystemExit("no S2PROBE1 block in High WRAM: not a slice SOR2.BIN, or it had not booted")
    raise SystemExit("no 1 MiB High WRAM blob in the state")


def records(p: Probe) -> list[tuple[int, dict[str, int]]]:
    """(frame, record) for the frames the ring still holds, oldest first."""
    n, ring = p.fields["frames"], p.fields["ring_size"]
    blob = p.at(p.fields["ring_addr"], 16 * ring)
    out = []
    for frame in range(max(1, n - ring + 1), n + 1):
        words = struct.unpack_from(">8H", blob, 16 * ((frame - 1) % ring))
        out.append((frame, dict(zip(REC_FIELDS, words))))
    return out


def busy(r: dict[str, int]) -> int:
    return r["logic"] + r["vblank"] + r["dec_vbl"] + r["sound"] + r["build"]


def ends_at(r: dict[str, int]) -> int:
    """When the frame's work ends, after t0 (the pads are read at pad_at)."""
    return max(r["logic"], r["pad_at"]) + r["vblank"] + r["dec_vbl"] + r["sound"] + r["build"]


def pct(ticks: float) -> float:
    return 100.0 * ticks / FRAME_TICKS


def summary(p: Probe, first: int | None, last: int | None) -> None:
    f = p.fields
    stop = STOPS[f["stop_why"]] if f["stop_why"] < len(STOPS) else str(f["stop_why"])
    print(f"frames {f['frames']}  route ticks {f['route_ticks']}  VBlank-in {f['vblank_in']}")
    print(f"stop: {stop} ${f['stop_addr']:06X}; stop tick {f['stop_tick']} reached at frame {f['stopped_at']}")
    print(f"late commits {f['late']}  first: {[f[f'late_first{i}'] for i in range(min(16, f['late']))]}")
    print(f"busy max {f['busy_max']} ticks ({pct(f['busy_max']):.1f}%) at frame {f['busy_max_frame']}; "
          f"music starts {f['music_starts']}; pads read {f['pad_ready_ticks']} ticks after VBlank-in or later")
    recs = [(n, r) for n, r in records(p) if (first is None or n >= first) and (last is None or n <= last)]
    if not recs:
        print("no frame records in that range")
        return
    print(f"frame log: frames {recs[0][0]}..{recs[-1][0]} ({len(recs)}); ticks of {TICK_US:.2f} us, "
          f"{FRAME_TICKS} a frame")
    print(f"{'field':<10}{'mean':>9}{'p50':>7}{'p99':>7}{'max':>7}{'max %':>8}  at frame")
    cols = {k: [r[k] for _, r in recs] for k in REC_FIELDS if k != "flags"}
    cols["busy"] = [busy(r) for _, r in recs]
    cols["ends_at"] = [ends_at(r) for _, r in recs]
    for name, vals in cols.items():
        s = sorted(vals)
        mx = max(vals)
        at = recs[vals.index(mx)][0]
        print(f"{name:<10}{sum(vals) / len(vals):>9.1f}{s[len(s) // 2]:>7}{s[min(len(s) - 1, len(s) * 99 // 100)]:>7}"
              f"{mx:>7}{pct(mx):>7.1f}%  {at}")
    late = [n for n, r in recs if r["flags"] & FL_LATE]
    music = [n for n, r in recs if r["flags"] & FL_MUSIC]
    waits = sum(1 for _, r in recs if r["flags"] & FL_WAITS)
    v1_t0 = sum(1 for _, r in recs if r["flags"] & FL_V1_DONE_T0)
    v1_t3 = sum(1 for _, r in recs if r["flags"] & FL_V1_DONE_T3)
    print(f"late {len(late)} {late[:20]}; music starts at {music}; extra frame waits {waits}")
    print(f"VDP1 plot ended (EDSR.CEF) at t0 in {v1_t0} of {len(recs)} frames, after build in {v1_t3}")
    modes: dict[int, list[int]] = {}
    for _, r in recs:
        modes.setdefault(r["flags"] >> 8, []).append(busy(r))
    for mode, vals in sorted(modes.items()):
        print(f"mode ${mode:02X}: {len(vals)} frames, busy mean {pct(sum(vals) / len(vals)):.1f}% "
              f"max {pct(max(vals)):.1f}%")
    top = sorted(recs, key=lambda nr: -busy(nr[1]))[:5]
    for n, r in top:
        print(f"busiest {n}: " + " ".join(f"{k}={r[k]}" for k in REC_FIELDS if k != "flags")
              + f" flags={r['flags']:04X} busy={pct(busy(r)):.1f}%")
    load = p.at(f["load_addr"], f["load_size"])[:min(f["frames"], f["load_size"])]
    if load:
        over = [n + 1 for n, v in enumerate(load) if v >= 100]
        print(f"busy share, frames 1..{len(load)}: max {max(load)}%, frames at 100% or more {len(over)}: "
              + " ".join(f"{n}({load[n - 1]}%)" for n in over[:80]))


def write_csv(p: Probe) -> None:
    print("frame," + ",".join(REC_FIELDS) + ",busy,ends_at")
    for n, r in records(p):
        print(f"{n}," + ",".join(str(r[k]) for k in REC_FIELDS) + f",{busy(r)},{ends_at(r)}")


def write_wram(p: Probe, out: Path) -> int:
    f = p.fields
    if f["stop_tick"] == 0 or f["stopped_at"] != f["stop_tick"]:
        print(f"the run did not reach its stop tick (stop tick {f['stop_tick']}, "
              f"held at frame {f['stopped_at']}, {f['frames']} frames run)", file=sys.stderr)
        return 1
    out.write_bytes(p.at(f["wram_addr"], WRAM_SIZE))
    print(f"{out}: work RAM after tick {f['stop_tick']} (route ticks consumed {f['route_ticks']})")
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
    w = sub.add_parser("wram")
    w.add_argument("state", type=Path)
    w.add_argument("out", type=Path)
    args = parser.parse_args(argv)
    probe = find_probe(read_state(args.state))
    if args.cmd == "summary":
        summary(probe, args.first, args.last)
        return 0
    if args.cmd == "frames":
        write_csv(probe)
        return 0
    return write_wram(probe, args.out)


if __name__ == "__main__":
    sys.exit(main())
