"""Effects, one after another, through ym_scsp (Saturn) and ymfm (M2.3-audio step 3).

`build` takes the driver write logs of `sor2_sfx_census`-style injected runs
(`reqXXXX.snd`, "MCLK PORT VALUE", the request in frame INJECT) and lays the
effects end to end, YM2612 events only (ports 0-3), with silence between
them. Each effect starts from the register state the game had before the
request (the baseline log's last writes, replayed at the effect's start), so
it sounds as in its own run. Effects are grouped into windows short enough
for `sound_window`'s 20-bit sample index. Per window it writes:

    wN.log   the events (preamble at master clock 0, effects from frame 2)
    wN.snd   the same events packed by `sound_window` (first frame 2)

and `manifest.json` with each effect's window and start frame.

`score` renders each window's log with ymfm at 48 kHz (the recording's rate),
less a render of the preamble alone (ymfm's constant output in the game's
state), finds each window in a Mednafen recording of the sound player
(`KEEP_AUDIO=1 run_bench.sh`, one WAV per window) and reports per effect:
peak (dBFS), sounding time (last sample above |32|, -60 dBFS), level
difference over the effect, `compare_audio`'s loudness r and brightness r
over the effect's span, and the mean zero-crossing rate each side.
The build options are `--seconds CENSUS.json` (each effect's sounding time).

    python -m tools.audio.sfx_compare build LOGDIR BASELINE.snd INJECT OUTDIR REQ...
    python -m tools.audio.sfx_compare score OUTDIR RENDER_STREAM WAV...
"""

from __future__ import annotations

import argparse
import json
import math
import statistics
import struct
import subprocess
import sys
import wave
from collections.abc import Sequence
from pathlib import Path
from typing import Any

from tools.audio import compare_audio as ca
from tools.audio import sound_window as sw

FRAME_MCLK = sw.FRAME_MCLK
MCLK_HZ = 53693175
RATE = 48000  # Mednafen's recorded sound rate (run_bench.sh audio.wav)
MD_FPS = MCLK_HZ / FRAME_MCLK
SAT_FPS = 59.8261  # the player runs one guest frame per Saturn NTSC VBlank
MAX_FRAMES = 1150  # below sound_window's 20-bit limit (about 1,179 frames)
GAP_FRAMES = 45
SILENT = 32
SEARCH_S = 0.15  # per effect, around the window's alignment


def effect_events(
    events: Sequence[tuple[int, int, int]], inject: int
) -> list[tuple[int, int, int]]:
    """YM events from the request's frame on, timed from that frame's start."""
    s = (inject - 1) * FRAME_MCLK
    return [(m - s, p, v) for m, p, v in events if m >= s and p < 4]


def layout(
    effects: dict[str, list[tuple[int, int, int]]],
    seconds: dict[str, float],
    pre_writes: Sequence[tuple[int, int]],
) -> list[tuple[list[tuple[str, int, int]], list[tuple[int, int, int]]]]:
    """Windows of (name, start frame, length) and their event lists."""
    windows: list[list[tuple[str, int, int]]] = []
    cur: list[tuple[str, int, int]] = []
    at = 0
    for name, ev in effects.items():
        last = ev[-1][0] // FRAME_MCLK if ev else 0
        length = max(math.ceil(seconds.get(name, 0) * MD_FPS), last + 2) + GAP_FRAMES
        if cur and at + length > MAX_FRAMES:
            windows.append(cur)
            cur, at = [], 0
        cur.append((name, at, length))
        at += length
    if cur:
        windows.append(cur)
    out = []
    for win in windows:
        ev = [(0, p, v) for p, v in pre_writes]
        for name, start, _ in win:
            base = FRAME_MCLK * (1 + start)
            ev += [(base, p, v) for p, v in pre_writes]
            ev += [(base + m, p, v) for m, p, v in effects[name]]
        out.append((win, ev))
    return out


def build(a: argparse.Namespace) -> int:
    base = sw.parse(a.baseline.read_text().splitlines())
    s = (a.inject - 1) * FRAME_MCLK
    pre_writes = sw.preamble([e for e in base if e[0] < s and e[1] < 4])
    effects, seconds = {}, {}
    for r in a.requests:
        name = f"${r.upper()}"
        effects[name] = effect_events(
            sw.parse((a.logdir / f"req{r.lower()}.snd").read_text().splitlines()),
            a.inject,
        )
    if a.seconds:
        for row in json.loads(a.seconds.read_text())["rows"]:
            if row.get("seconds"):
                seconds[row["request"]] = row["seconds"]
    a.out.mkdir(parents=True, exist_ok=True)
    manifest = []
    for i, (win, ev) in enumerate(layout(effects, seconds, pre_writes)):
        frames = win[-1][1] + win[-1][2]
        (a.out / f"w{i}.log").write_text(
            "".join(f"{m} {p} {v:02x}\n" for m, p, v in ev)
        )
        (a.out / f"w{i}.snd").write_bytes(sw.pack(ev, 2, 1 + frames))
        manifest.append(
            {
                "window": i,
                "frames": frames,
                "effects": [
                    {"request": n, "start": st, "length": ln} for n, st, ln in win
                ],
            }
        )
        print(f"w{i}: {len(win)} effects, {frames} frames, {len(ev)} events")
    (a.out / "manifest.json").write_text(json.dumps(manifest, indent=1) + "\n")
    return 0


def read_wav(path: Path) -> tuple[list[int], list[int]]:
    with wave.open(str(path)) as w:
        if w.getnchannels() != 2 or w.getsampwidth() != 2 or w.getframerate() != RATE:
            raise ValueError(f"{path}: expected 16-bit stereo at {RATE} Hz")
        pcm = struct.unpack(f"<{w.getnframes() * 2}h", w.readframes(w.getnframes()))
    return list(pcm[0::2]), list(pcm[1::2])


def render_raw(tool: Path, log: Path, n: int, out: Path) -> tuple[int, ...]:
    subprocess.run(
        [
            str(tool),
            str(log),
            str(FRAME_MCLK),
            str(n),
            str(MCLK_HZ),
            str(RATE),
            str(out),
        ],
        check=True,
        capture_output=True,
    )
    pcm = struct.unpack(f">{n * 2}h", out.read_bytes())
    out.unlink()
    return pcm


def render(
    tool: Path, log: Path, frames: int, out: Path
) -> tuple[list[int], list[int]]:
    """ymfm's render less that of the preamble alone: the game's register
    state gives ymfm a constant output (504, as INV-003's baseline)."""
    n = math.ceil(frames / MD_FPS * RATE)
    pcm = render_raw(tool, log, n, out)
    base_log = out.with_suffix(".base.log")
    base_log.write_text(
        "".join(x for x in log.read_text().splitlines(True) if x.startswith("0 "))
    )
    base = render_raw(tool, base_log, n, out)
    base_log.unlink()
    d = [a - b for a, b in zip(pcm, base, strict=True)]
    return d[0::2], d[1::2]


def best_lag(ref: Sequence[float], cand: Sequence[float], lo: int, hi: int) -> int:
    """Window offset of ref inside cand with the highest loudness correlation."""
    lo, hi = max(lo, 0), min(hi, len(cand) - len(ref))
    return max(range(lo, hi + 1), key=lambda k: ca.pearson(ref, cand[k : k + len(ref)]))


def span_stats(
    left: Sequence[int], right: Sequence[int], start: int, n: int
) -> dict[str, int]:
    lt, rt = left[start : start + n], right[start : start + n]
    peak = max(max(map(abs, lt), default=0), max(map(abs, rt), default=0))
    last = next(
        (
            i + 1
            for i in range(len(lt) - 1, -1, -1)
            if abs(lt[i]) > SILENT or abs(rt[i]) > SILENT
        ),
        0,
    )
    energy = sum(x * x for x in lt[:last]) + sum(x * x for x in rt[:last])
    return {"peak": peak, "last": last, "energy": energy}


def db(x: float) -> float | None:
    return round(20 * math.log10(x / 32768), 1) if x > 0 else None


def score_effect(
    ref: Sequence[Sequence[int]],
    cand: Sequence[Sequence[int]],
    r0: int,
    c0: int,
    n: int,
) -> dict[str, Any]:
    """ref/cand: (left, right); r0/c0 sample starts; n samples in the span."""
    a, b = span_stats(ref[0], ref[1], r0, n), span_stats(cand[0], cand[1], c0, n)
    row: dict[str, Any] = {
        "peak_ref_db": db(a["peak"]),
        "peak_cand_db": db(b["peak"]),
        "dur_ref_s": round(a["last"] / RATE, 3),
        "dur_cand_s": round(b["last"] / RATE, 3),
    }
    if a["energy"] and b["energy"]:
        # Mean power over the reference's sounding time on both sides.
        k = a["last"]
        eb = span_stats(cand[0], cand[1], c0, k)["energy"]
        row["level_db"] = round(10 * math.log10(max(eb, 1) / a["energy"]), 1)
    k = max(a["last"], b["last"]) + int(0.03 * RATE)
    if k:
        ml = [
            x + y
            for x, y in zip(ref[0][r0 : r0 + k], ref[1][r0 : r0 + k], strict=False)
        ]
        mc = [
            x + y
            for x, y in zip(cand[0][c0 : c0 + k], cand[1][c0 : c0 + k], strict=False)
        ]
        la, za = ca.windows(ml, RATE)
        lb, zb = ca.windows(mc, RATE)
        row["loud_r"] = round(ca.pearson(la, lb), 3)
        row["bright_r"] = round(ca.pearson(za, zb), 3)
        # Mean zero-crossing rate in Hz: for low rumbles a 10 ms window holds
        # only a few crossings and bright_r is mostly quantization noise.
        row["zcr_ref_hz"] = round(statistics.mean(za) * RATE / 2) if za else None
        row["zcr_cand_hz"] = round(statistics.mean(zb) * RATE / 2) if zb else None
    return row


def score(a: argparse.Namespace) -> int:
    manifest = json.loads((a.dir / "manifest.json").read_text())
    if len(a.wavs) != len(manifest):
        print(
            f"error: {len(manifest)} windows, {len(a.wavs)} recordings", file=sys.stderr
        )
        return 1
    rows = []
    for win, wav in zip(manifest, a.wavs, strict=True):
        ref = render(
            a.render_stream,
            a.dir / f"w{win['window']}.log",
            win["frames"],
            a.dir / "render.raw",
        )
        cand = read_wav(wav)
        rl, _ = ca.windows([x + y for x, y in zip(*ref, strict=True)], RATE)
        cl, _ = ca.windows([x + y for x, y in zip(*cand, strict=True)], RATE)
        # The Saturn runs the guest frames at its own refresh: stretch the
        # reference's effect starts by MD_FPS / SAT_FPS.
        stretch = MD_FPS / SAT_FPS
        lag = best_lag(rl, cl, 0, len(cl))
        print(
            f"w{win['window']}: {wav.name} starts at {lag * ca.WINDOW_S:.2f} s",
            file=sys.stderr,
        )
        search = int(SEARCH_S / ca.WINDOW_S)
        for e in win["effects"]:
            r0 = round(e["start"] / MD_FPS * RATE)
            # Less 50 ms: the Saturn applies a frame's writes at its start, so
            # the next effect begins up to a frame early in the recording.
            n = round((e["length"] / MD_FPS - 0.05) * RATE)
            w0, wn = r0 // int(RATE * ca.WINDOW_S), n // int(RATE * ca.WINDOW_S)
            guess = lag + round(w0 * stretch)
            k = best_lag(rl[w0 : w0 + wn], cl, guess - search, guess + search)
            c0 = k * int(RATE * ca.WINDOW_S) + (r0 - w0 * int(RATE * ca.WINDOW_S))
            row = {
                "request": e["request"],
                "offset_ms": round((k - guess) * ca.WINDOW_S * 1000),
            }
            row.update(score_effect(ref, cand, r0, c0, n))
            rows.append(row)
            print(json.dumps(row), file=sys.stderr)
    out = {"rows": rows, "totals": totals(rows)}
    print(json.dumps(out, indent=1))
    return 0


def totals(rows: list[dict[str, Any]]) -> dict[str, dict[str, Any]]:
    out = {}
    for key in ("loud_r", "bright_r", "level_db"):
        vals = [
            r[key] for r in rows if r.get(key) is not None and not math.isnan(r[key])
        ]
        if vals:
            out[key] = {
                "median": statistics.median(vals),
                "min": min(vals),
                "max": max(vals),
                "n": len(vals),
            }
    return out


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build")
    b.add_argument("logdir", type=Path)
    b.add_argument("baseline", type=Path)
    b.add_argument("inject", type=int)
    b.add_argument("out", type=Path)
    b.add_argument("requests", nargs="+", help="hex, e.g. 0420")
    b.add_argument(
        "--seconds", type=Path, help="census JSON with each effect's sounding time"
    )
    s = sub.add_parser("score")
    s.add_argument("dir", type=Path)
    s.add_argument("render_stream", type=Path)
    s.add_argument("wavs", nargs="+", type=Path)
    a = ap.parse_args(argv)
    return build(a) if a.cmd == "build" else score(a)


if __name__ == "__main__":
    raise SystemExit(main())
