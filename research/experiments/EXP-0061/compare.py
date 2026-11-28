"""Compare the Z80 sample driver's mailbox in the reference and in mdrt (EXP-0061).

Inputs (all derived from the cartridge; keep them out of git):

- ``--ref-snd``: the instrumented reference core's log (``instrument.py``)
- ``--ref-wram`` / ``--mdrt-wram``: ``FRAME HEX`` lines, work RAM
  ``$FFA514``-``$FFA533`` at the end of each frame (``wram_pick.py``)
- ``--mdrt-bus``: ``run_mdrt --bus-log`` (``W FRAME CYCLES ADDR SIZE VALUE``)
- ``--mdrt-dac``: ``run_mdrt --dac-log`` (``FRAME MCLK VALUE [REQUEST]``)

Prints the request counts, the frames whose requests differ, the frames
whose ``$FFA52D`` differs, drum requests made while a voice plays, and the
play lengths of the two runs side by side.
"""

from __future__ import annotations

import argparse
import difflib
from collections import defaultdict
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

FRAME_MCLK = 262 * 3420
FLAG_OFFSET = 0x19  # $FFA52D in the $FFA514 block


@dataclass
class Play:
    request: int
    start: int  # master clocks since power-on, first DAC write
    end: int  # last DAC write
    writes: int


def kind(request: int) -> str:
    if 0x81 <= request <= 0x85:
        return "drum"
    if request >= 0x86:
        return "voice"
    return "other"


def read_wram(path: Path) -> tuple[dict[int, bytes], dict[int, str]]:
    """The sample channel block and the CRC of the rest, per frame."""
    block, rest = {}, {}
    for line in path.read_text().split("\n"):
        if line:
            f, h, c = line.split()
            block[int(f)] = bytes.fromhex(h)
            rest[int(f)] = c
    return block, rest


def read_ref(path: Path) -> tuple[dict[int, list[int]], list[Play], list[tuple[int, int]]]:
    """Requests per frame, plays, and Z80 writes of $1FF6 (time, value)."""
    requests: dict[int, list[int]] = defaultdict(list)
    plays: list[Play] = []
    flag: list[tuple[int, int]] = []
    cur: Play | None = None
    with path.open() as fh:
        for line in fh:
            p = line.split()
            f = int(p[1])
            t = (f - 1) * FRAME_MCLK + int(p[2])
            if p[0] == "M" and p[3] == "1FFF":
                requests[f].append(int(p[4], 16))
            elif p[0] == "Z" and p[4] == "1FFF":
                # The driver replaces the request by its index on pick-up.
                if cur is not None and cur.writes:
                    plays.append(cur)
                cur = Play(int(p[5], 16) + 0x81, 0, 0, 0)
            elif p[0] == "Z" and p[4] == "1FF6":
                flag.append((t, int(p[5], 16)))
            elif p[0] == "D" and cur is not None:
                if cur.writes == 0:
                    cur.start = t
                cur.end = t
                cur.writes += 1
    if cur is not None and cur.writes:
        plays.append(cur)
    return requests, plays, flag


def read_mdrt_bus(path: Path) -> dict[int, list[int]]:
    requests: dict[int, list[int]] = defaultdict(list)
    with path.open() as fh:
        for line in fh:
            if line.startswith("W ") and " A01FFF " in line:
                p = line.split()
                requests[int(p[1])].append(int(p[5], 16))
    return requests


def read_mdrt_dac(path: Path) -> list[Play]:
    plays: list[Play] = []
    with path.open() as fh:
        for line in fh:
            p = line.split()
            t = (int(p[0]) - 1) * FRAME_MCLK + int(p[1])
            if len(p) > 3:
                plays.append(Play(int(p[3], 16), t, t, 0))
            plays[-1].end = t
            plays[-1].writes += 1
    return plays


def read_mdrt_flag(path: Path) -> list[tuple[int, int]]:
    """The DAC model's $1FF6 changes (instrument.py mdrt): (time, value)."""
    out = []
    with path.open() as fh:
        for line in fh:
            if line.startswith("F "):
                _, t, v = line.split()
                out.append((int(t), int(v, 16)))
    return out


def flag_spans(events: list[tuple[int, int]], last: int) -> list[tuple[int, int, int]]:
    """(value, start, end) for each time $1FF6 turned nonzero, up to time `last`."""
    spans = []
    for i, (t, v) in enumerate(events):
        if v == 0 or t >= last:
            continue
        end = events[i + 1][0] if i + 1 < len(events) else last
        spans.append((v, t, end))
    return spans


def compare_flags(rflag: list[tuple[int, int]], mflag: list[tuple[int, int]], last: int) -> None:
    """The reference's $1FF6 spans against the model's, aligned by value."""
    rs, ms = flag_spans(rflag, last), flag_spans(mflag, last)
    sm = difflib.SequenceMatcher(a=[s[0] for s in rs], b=[s[0] for s in ms], autojunk=False)
    matched = within_len = within_end = 0
    worst_len = worst_end = 0
    for a, b, n in sm.get_matching_blocks():
        for k in range(n):
            r, m = rs[a + k], ms[b + k]
            matched += 1
            dl = abs((r[2] - r[1]) - (m[2] - m[1]))
            de = abs(r[2] - m[2])
            within_len += dl <= FRAME_MCLK
            within_end += de <= FRAME_MCLK
            worst_len = max(worst_len, dl)
            worst_end = max(worst_end, de)
    print(f"$1FF6 nonzero spans before frame {last // FRAME_MCLK + 1}: reference {len(rs)},"
          f" model {len(ms)}, matched {matched}; length within one frame {within_len},"
          f" end within one frame {within_end}; worst length {worst_len / FRAME_MCLK:.3f}"
          f" frames, worst end {worst_end / FRAME_MCLK:.3f} frames")


def flag_at(flag: list[tuple[int, int]], t: int) -> int:
    v = 0
    for ft, fv in flag:
        if ft > t:
            break
        v = fv
    return v


def drums_over_voices(plays: list[Play], requests: dict[int, list[int]], name: str) -> None:
    """Plays of a voice whose DAC writes were cut by a drum request."""
    cut = 0
    voices = 0
    for i, p in enumerate(plays):
        if kind(p.request) != "voice":
            continue
        voices += 1
        if i + 1 < len(plays) and kind(plays[i + 1].request) == "drum":
            cut += 1
    print(f"{name}: {voices} voice plays, {cut} followed directly by a drum play")


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--ref-snd", type=Path, required=True)
    ap.add_argument("--ref-wram", type=Path, required=True)
    ap.add_argument("--mdrt-bus", type=Path, required=True)
    ap.add_argument("--mdrt-wram", type=Path, required=True)
    ap.add_argument("--mdrt-dac", type=Path, required=True)
    ap.add_argument("--mdrt-flag", type=Path, help="the model's $1FF6 changes")
    ap.add_argument("--flag-until", type=int, default=0,
                    help="compare $1FF6 spans before this frame (default: the first frame"
                         " whose work RAM outside the sound driver stays different)")
    ap.add_argument("--show", type=int, default=12, help="differences to list")
    args = ap.parse_args(argv)

    rreq, rplays, rflag = read_ref(args.ref_snd)
    mreq = read_mdrt_bus(args.mdrt_bus)
    mplays = read_mdrt_dac(args.mdrt_dac)
    rw, rrest = read_wram(args.ref_wram)
    mw, mrest = read_wram(args.mdrt_wram)
    frames = sorted(set(rw) & set(mw))

    for name, req in (("reference", rreq), ("mdrt", mreq)):
        counts: dict[str, int] = defaultdict(int)
        for f in frames:
            for r in req.get(f, []):
                counts[kind(r)] += 1
        print(f"{name} requests: " + ", ".join(f"{k} {counts[k]}" for k in ("drum", "voice", "other")))

    diff_frames = [f for f in frames if rreq.get(f, []) != mreq.get(f, [])]
    print(f"frames whose requests differ: {len(diff_frames)} of {len(frames)}")
    for f in diff_frames[: args.show]:
        print(f"  {f}: reference {[f'{r:02X}' for r in rreq.get(f, [])]}"
              f" mdrt {[f'{r:02X}' for r in mreq.get(f, [])]}"
              f" $FFA52D {rw[f][FLAG_OFFSET]:02X}/{mw[f][FLAG_OFFSET]:02X}")

    def voices(req: dict[int, list[int]], f: int) -> list[int]:
        return [r for r in req.get(f, []) if kind(r) == "voice"]

    voice_diff = [f for f in frames if voices(rreq, f) != voices(mreq, f)]
    print(f"frames whose voice requests differ: {len(voice_diff)}"
          + (f" (first {voice_diff[0]})" if voice_diff else ""))
    flag_diff = [f for f in frames if rw[f][FLAG_OFFSET] != mw[f][FLAG_OFFSET]]
    print(f"frames whose $FFA52D differs: {len(flag_diff)}"
          + (f" (first {flag_diff[0]})" if flag_diff else ""))
    rest_diff = [f for f in frames if rrest[f] != mrest[f]]
    print(f"frames whose work RAM outside the sound driver differs: {len(rest_diff)}"
          + (f" (first {rest_diff[0]})" if rest_diff else ""))
    rest_set = set(rest_diff)
    apart = next((f for f in rest_diff if all(f + k in rest_set for k in range(60))),
                 frames[-1] + 1)
    print(f"the game's work RAM stays different from frame {apart}")
    before = [f for f in frames if f < apart]
    print(f"  before it: frames whose requests differ"
          f" {sum(rreq.get(f, []) != mreq.get(f, []) for f in before)},"
          f" frames whose $FFA52D differs"
          f" {sum(rw[f][FLAG_OFFSET] != mw[f][FLAG_OFFSET] for f in before)}")
    block_diff = [f for f in frames if rw[f] != mw[f]]
    print(f"frames whose $FFA514-$FFA533 differs: {len(block_diff)}"
          + (f" (first {block_diff[0]})" if block_diff else ""))

    # In the reference: drum requests while the Z80's $1FF6 was nonzero.
    held = 0
    with args.ref_snd.open() as fh:
        for line in fh:
            p = line.split()
            if p[0] == "M" and p[3] == "1FFF" and kind(int(p[4], 16)) == "drum":
                t = (int(p[1]) - 1) * FRAME_MCLK + int(p[2])
                if flag_at(rflag, t) != 0:
                    held += 1
    print(f"reference drum requests while $1FF6 was nonzero: {held}")

    if args.mdrt_flag is not None:
        until = args.flag_until or apart
        compare_flags(rflag, read_mdrt_flag(args.mdrt_flag), (until - 1) * FRAME_MCLK)

    drums_over_voices(rplays, rreq, "reference")
    drums_over_voices(mplays, mreq, "mdrt")

    # md_dac_run's plays (--dac-log), aligned by request byte, before the
    # game's work RAM stays different.
    last = (apart - 1) * FRAME_MCLK
    rplays = [p for p in rplays if p.start < last]
    mplays = [p for p in mplays if p.start < last]
    sm = difflib.SequenceMatcher(a=[p.request for p in rplays], b=[p.request for p in mplays],
                                 autojunk=False)
    matched = 0
    within = 0
    same_writes = 0
    worst = (0, None, None)
    ratios: dict[str, list[float]] = defaultdict(list)
    for a, b, n in sm.get_matching_blocks():
        for k in range(n):
            rp, mp = rplays[a + k], mplays[b + k]
            matched += 1
            same_writes += abs(rp.writes - mp.writes) <= 2
            if rp.writes == mp.writes and rp.writes > 100:
                # Whole plays in both: the reference's time per write against the model's.
                ratios[kind(rp.request)].append((rp.end - rp.start) / (mp.end - mp.start))
            d = abs((rp.end - rp.start) - (mp.end - mp.start))
            if d <= FRAME_MCLK:
                within += 1
            if d > worst[0]:
                worst = (d, rp, mp)
    print(f"DAC log plays before frame {apart}: reference {len(rplays)}, mdrt {len(mplays)},"
          f" matched by request {matched}, writes within two {same_writes},"
          f" length within one frame {within}")
    for k, v in sorted(ratios.items()):
        v.sort()
        print(f"  {k}: {len(v)} equal-length plays, reference/mdrt duration min {v[0]:.4f}"
              f" median {v[len(v) // 2]:.4f} max {v[-1]:.4f}")
    if worst[1] is not None:
        rp, mp = worst[1], worst[2]
        print(f"  worst: {rp.request:02X} reference {rp.writes} writes"
              f" {(rp.end - rp.start) / FRAME_MCLK:.2f} frames from frame {rp.start // FRAME_MCLK + 1},"
              f" mdrt {mp.writes} writes {(mp.end - mp.start) / FRAME_MCLK:.2f} frames"
              f" from frame {mp.start // FRAME_MCLK + 1}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
