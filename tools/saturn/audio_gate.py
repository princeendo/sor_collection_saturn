"""Check a Mednafen sound capture of `.ADP` playback against the host decode.

The seamless criterion (master plan §8): the captured WAV, aligned to the
host render of the same stream, shows no dropped or repeated samples across
a wrap and no step at the seam larger than the largest step in the 100 ms on
either side. Every seam is checked: each loop end (body -> loop head) and
each rejoin (loop head -> body).

Two checks go further than §8's wording (M0.3 review): within NEAR output
samples of a seam, which the timing fits leave out, no sample may differ
from the aligned host decode by more than twice the largest difference in
the 100 ms around it (or NEAR_FLOOR); and each play is scanned in 100 ms
blocks against the host decode, from its start to where it stops (the
near-silence a mode change leaves, or the capture's end; `scan_complete`), so
every sound that is not the stream (an SFX, a click, a gap) shows up as an
event with the channels it is in.

Model: slots 0/1 play the decoded stream (`adp.playback`) at
SLOT_STEP = 1,486 / 2,048 stream samples per 44.1 kHz output sample with
linear interpolation, so capture[n] ~ gain * stream((n - tau) * SLOT_STEP).
For each play, tau and the gain are fitted per channel on a window after the
stream starts. At each seam, tau is fitted again just before and just after
it: a dropped or repeated stream sample moves it by 1 / SLOT_STEP output
samples. Pure Python; it reads only windows around the seams.

A song that does not loop (M4.1g-songs, *SoR3*) has no seams: ``--wraps 0``
compares it from its start to its end, where the last sound in each channel
must be the host decode's, with silence for TAIL seconds after it. The time is
held in every 100 ms, in each channel (``slot_slips``). Add ``--keyed 0`` to
refuse any other difference too; without it a click, or a gap of 30 ms in the
middle, may only be listed as an event.

    python -m tools.saturn.audio_gate CAPTURE.wav STREAM.ADP --wraps 3 1 [--effects]
    python -m tools.saturn.audio_gate soak STATE.mca CAPTURE.wav [--seconds 400]

``--near SECONDS`` (M2.3-audio) finds the first play mid-game, where
effects leave no silence before it (``locate_play``), within 5 s of SECONDS.
``--effects`` (M2.3-audio): the game plays its effects and voices over the
stream, so each play must also show at least one event (a sound that is
not the stream), besides being seamless.

``soak`` (M2.3-audio, Synthesized mode): from an ``SOR2.BIN`` slice's save
state (``tools.saturn.sor2_slice_probe``), at least SECONDS of frames, no
register queue drops or waits (the stream status's ``starves`` and ``late``
in that mode, D-057), no stream sectors read (the run was Synthesized), and
sound in every 5 s block from the game's first sound (after the BIOS
start-up sound and the quiet after it) to the end of the capture.
"""

from __future__ import annotations

import argparse
import json
import math
import sys
import wave
from array import array
from collections.abc import Sequence
from pathlib import Path
from typing import Any

from tools.pack import adp

RATE = 44100
SLOT_UNITS = 1486  # 1/2,048 stream samples per output sample
SLOT_STEP = SLOT_UNITS / 2048
ENV_BLOCK = 441  # 10 ms
WIN = RATE // 10  # 100 ms
FIT = 3000  # output samples fitted per window
SEAM_GUARD = 3  # output samples either side of a seam that count as "at" it
MAX_DTAU = 0.25  # output samples
SHIFT_SEEN = 2  # RMS that a shift of 2 * MAX_DTAU must make for a block to be judged
SILENCE = 0.4  # seconds of zero output before a play
NEAR = 50  # output samples either side of a seam that the timing fits leave out
NEAR_FLOOR = 64  # a difference this small always passes near a seam
EVENT_RMS = (
    50  # a 100 ms block whose difference from the host decode is louder is an event
)
SIDE_RATIO = (
    10  # an event is on one side when that channel's difference is 10x the other's
)
# A play has stopped once a channel stays within this for SILENCE s. Measured:
# after a stop, at most 3 (M2.1b review, S2_13 and S2_18 captures). The quietest
# 0.4 s of a looping stream peaks at 892 in the file, 752 at the output (S2_08; all
# 43 streams decoded, M3.1c), but for S1_91's first 0.65 s, before any seam, and S2_0B.
# shortcut: S2_0B's repeats are silent (its last sound is at 8.6 s), so its seam rows
# compare nothing and a recording cannot show whether it loops.
STOP_LEVEL = 16
LATE = 2 * adp.RATE  # stream samples: a channel starting later than this is on its own


def read_wav(path: Path) -> tuple[array[int], array[int]]:
    with wave.open(str(path)) as w:
        if (w.getnchannels(), w.getsampwidth(), w.getframerate()) != (2, 2, RATE):
            raise ValueError(f"{path}: want 16-bit stereo at {RATE} Hz")
        raw = w.readframes(w.getnframes())
    pcm = array("h", raw)  # not a list: 27 minutes of ints take 5 GB
    if sys.byteorder == "big":
        pcm.byteswap()
    return pcm[0::2], pcm[1::2]


def model(ch: Sequence[int], n: float, tau: float) -> float:
    p = (n - tau) * SLOT_STEP
    k = math.floor(p)
    if k < 0 or k + 1 >= len(ch):
        return 0.0
    return ch[k] + (ch[k + 1] - ch[k]) * (p - k)


def slot_residual(
    ch: Sequence[int], cap: Sequence[int], p0: int, n0: int, n1: int
) -> float:
    """Residual / signal energy of cap[n0:n1] against a slot that is at p0 / 2,048
    stream samples at output sample 0 and interpolates in 1/64 steps, rounded down.
    Measured on S3_21 in Mednafen: -58 dB so, -43 exactly, -41 in 1/128 steps."""
    xy = xx = yy = 0.0
    for i in range(n0, n1):
        k, frac = divmod(p0 + i * SLOT_UNITS, 2048)
        x = 0.0
        if 0 <= k < len(ch) - 1:
            x = ch[k] + (ch[k + 1] - ch[k]) * (frac >> 5) / 64
        y = cap[i]
        xy += x * y
        xx += x * x
        yy += y * y
    if not xx or not yy:
        return 1.0
    return max(1 - xy * xy / (xx * yy), 1e-12)


def slot_slips(
    ch: Sequence[int], cap: Sequence[int], p0: int, g: float, n0: int, n1: int
) -> tuple[list[int], list[int]]:
    """The 100 ms blocks of cap[n0:n1] that lie MAX_DTAU or more off the slot's time,
    and all that could be judged. A block fits best within MAX_DTAU of p0 when it
    fits better there than 2 * MAX_DTAU earlier and later (the error grows as the
    square of the shift). One too quiet or low to show that shift is not judged."""
    shift = round(2 * MAX_DTAU * SLOT_UNITS)
    slips: list[int] = []
    judged: list[int] = []
    for b in range(n0, min(n1, len(cap)) - WIN + 1, WIN):
        errs = [0.0, 0.0, 0.0]
        seen = 0.0
        for i in range(b, b + WIN):
            x = []
            for p in (p0, p0 - shift, p0 + shift):
                k, frac = divmod(p + i * SLOT_UNITS, 2048)
                inside = 0 <= k < len(ch) - 1
                x.append(
                    g * (ch[k] + (ch[k + 1] - ch[k]) * (frac >> 5) / 64)
                    if inside
                    else 0.0
                )
            y = cap[i]
            errs[0] += (y - x[0]) ** 2
            errs[1] += (y - x[1]) ** 2
            errs[2] += (y - x[2]) ** 2
            seen += (x[1] - x[0]) ** 2
        if seen < SHIFT_SEEN**2 * WIN:
            continue
        judged.append(b)
        if errs[0] >= min(errs[1:]):
            slips.append(b)
    return slips, judged


def fit(
    ref: Sequence[int], cap: Sequence[int], tau: float, n0: int, n: int
) -> tuple[float, float]:
    """Gain and residual / signal energy over cap[n0:n0+n]."""
    ms = [model(ref, i, tau) for i in range(n0, n0 + n)]
    ys = cap[n0 : n0 + n]
    den = sum(m * m for m in ms)
    g = sum(m * y for m, y in zip(ms, ys, strict=False)) / den if den else 0.0
    sig = sum(y * y for y in ys)
    err = sum((y - g * m) ** 2 for m, y in zip(ms, ys, strict=False))
    return g, (err / sig if sig else 1.0)


def best_tau(
    ref: Sequence[int],
    cap: Sequence[int],
    tau0: float,
    n0: int,
    n: int,
    span: float,
    res: float,
) -> tuple[float, float, float]:
    best = None
    k = int(span / res)
    for i in range(-k, k + 1):
        tau = tau0 + i * res
        g, r = fit(ref, cap, tau, n0, n)
        if best is None or r < best[2]:
            best = (tau, g, r)
    assert best is not None
    return best


def find_play(cap: Sequence[int], ref: Sequence[int], start: int) -> int:
    """Output sample where a play starts: the first sound after at least
    SILENCE s within STOP_LEVEL (play_end's rule: the idle output of a mode
    change need not reach exact zeros before the next play)."""
    zeros = 0
    onset = None
    for i in range(start, len(cap)):
        if abs(cap[i]) <= STOP_LEVEL:
            zeros += 1
        else:
            if zeros >= SILENCE * RATE:
                onset = i
                break
            zeros = 0
    if onset is None:
        raise ValueError("no play found after silence")
    ref_first = next(i for i, v in enumerate(ref) if abs(v) > STOP_LEVEL)
    return int(onset - ref_first / SLOT_STEP)


def both(left: Sequence[int], right: Sequence[int]) -> array[int]:
    """The quieter channel's level, sample by sample. The flow's effects are in one
    channel, so find_play sees only the stream: the press that launches the game
    also plays an effect, while a song may still be silent (S1_91, 0.65 s)."""
    return array("H", (min(abs(a), abs(b)) for a, b in zip(left, right, strict=False)))


def locate_play(
    cap: Sequence[int], ref: Sequence[int], near: int, span: float = 5.0
) -> int:
    """Where a play starts when no silence precedes it (mid-game, effects
    playing): the start within +-span s of `near`, in steps of 40 output
    samples, whose model best fits the capture 3 s into the play (best_tau
    then searches +-400 samples). An envelope correlation was tried first
    and missed by 1.5 s under loud effects (M2.3-audio step 8)."""
    lags = range(max(0, near - int(span * RATE)), near + int(span * RATE), 40)
    # 800 samples rank 6,600 lags cheaply but one may fit by chance; 8,000
    # settle the best 20.
    coarse = sorted(lags, key=lambda t: fit(ref, cap, t, t + 3 * RATE, 800)[1])[:20]
    return min(coarse, key=lambda t: fit(ref, cap, t, t + 3 * RATE, 8000)[1])


def play_end(cl: Sequence[int], cr: Sequence[int], frm: int) -> int:
    """Where a play stops: the first point from `frm` on where either channel
    stays within STOP_LEVEL for at least SILENCE s, or the end of the capture.
    A mode change stops the stream; in Mednafen the left channel stops 580
    output samples before the right, and both then give about 3.2 s within
    +-3 before exact zeros (M2.1b review)."""
    run = int(SILENCE * RATE)
    n = min(len(cl), len(cr))
    ends = []
    for ch in (cl, cr):
        quiet = 0
        for i in range(frm, n):
            if abs(ch[i]) <= STOP_LEVEL:
                quiet += 1
                if quiet >= run:
                    ends.append(i - run + 1)
                    break
            else:
                quiet = 0
    return min(ends, default=n)


def last_sound(ch: Sequence[int], tau: float, gain: float, n0: int, n1: int) -> int:
    """The last output sample in [n0, n1) where the model is over STOP_LEVEL."""
    for i in range(n1 - 1, n0, -1):
        if abs(gain * model(ch, i, tau)) > STOP_LEVEL:
            return i
    return n0


def first_sound(ch: Sequence[int]) -> int:
    return next((i for i, v in enumerate(ch) if abs(v) > STOP_LEVEL), 0)


def residual_holds(before: float, after: float) -> bool:
    """The fit is no worse after a seam: within 6 dB, or below the fit window's
    own -40 dB. S1_90's notes after its rejoin rise 5.7 dB where there is no
    seam either; a shift of one 44.1 kHz recording sample leaves about
    -16 dB, of one 32 kHz stream sample about -11 dB (M3.1c)."""
    return after <= max(before + 6, -40)


def check_play(
    cl: Sequence[int], cr: Sequence[int], blob: bytes, start: int, wraps: int
) -> dict[str, Any]:
    hdr, _, _ = adp.parse(blob)
    # One wrap more than is checked: the scan reaches the play's end, which
    # may lie past the last checked seam.
    left, right = (array("h", ch) for ch in adp.playback(blob, wraps + 1))
    loop = hdr.loop_end - hdr.loop_start
    out: dict[str, Any] = {"start": start, "seams": []}
    taus = {}
    # An effect in the channel that is still silent makes find_play take the song's
    # first sound in one channel for its first in both (S2_17: 40 ms too early).
    sounds = [first_sound(left), first_sound(right)]
    apart = abs(sounds[0] - sounds[1])
    span = 400 + (apart / SLOT_STEP if apart <= LATE else 0)
    for name, ref, cap, first in (
        ("left", left, cl, sounds[0]),
        ("right", right, cr, sounds[1]),
    ):
        n0 = start + max(int(2 * RATE), math.ceil(first / SLOT_STEP))
        tau, _, _ = best_tau(ref, cap, start, n0, FIT, span, 1.0)
        tau, g, r = best_tau(ref, cap, tau, n0, FIT, 1.0, 0.02)
        taus[name] = (tau, g)
        out[f"{name}_tau"] = tau
        out[f"{name}_gain"] = g
        out[f"{name}_resid_db"] = 10 * math.log10(r) if r > 0 else -999.0
    seams = []
    for j in range(wraps):
        wrap = hdr.loop_end + j * loop
        seams += [("wrap", j + 1, wrap), ("rejoin", j + 1, wrap + hdr.loop_head_bytes)]
    for kind, j, s in seams:
        row: dict[str, Any] = {"kind": kind, "index": j, "stream_sample": s}
        ok = True
        for name, ref, cap in (("left", left, cl), ("right", right, cr)):
            tau, g = taus[name]
            ns = tau + s / SLOT_STEP
            c = round(ns)
            if c + WIN + 10 >= len(cap):
                row[name] = "capture ends before the seam"
                ok = False
                continue
            tb, gb, rb = best_tau(ref, cap, tau, c - WIN, WIN - NEAR, 0.6, 0.02)
            ta, ga, ra = best_tau(ref, cap, tau, c + NEAR, WIN - NEAR, 0.6, 0.02)
            errs = {
                i: abs(
                    cap[i] - (gb if i < c else ga) * model(ref, i, tb if i < c else ta)
                )
                for i in range(c - WIN, c + WIN)
            }
            near_err = max(errs[i] for i in range(c - NEAR, c + NEAR + 1))
            err_around = max(e for i, e in errs.items() if abs(i - c) > NEAR)
            near = [
                abs(cap[i] - cap[i - 1])
                for i in range(c - SEAM_GUARD, c + SEAM_GUARD + 1)
            ]
            around = [
                abs(cap[i] - cap[i - 1]) for i in range(c - WIN, c - SEAM_GUARD)
            ] + [abs(cap[i] - cap[i - 1]) for i in range(c + SEAM_GUARD + 1, c + WIN)]
            rec: dict[str, Any] = {
                "tau_before": round(tb - tau, 3),
                "tau_after": round(ta - tau, 3),
                "resid_db_before": round(10 * math.log10(rb), 1) if rb > 0 else -999,
                "resid_db_after": round(10 * math.log10(ra), 1) if ra > 0 else -999,
                "step_at_seam": max(near),
                "max_step_around": max(around),
                "near_err": round(near_err, 1),
                "max_err_around": round(err_around, 1),
            }
            rec["no_drop_or_repeat"] = abs(ta - tb) < MAX_DTAU and residual_holds(
                rec["resid_db_before"], rec["resid_db_after"]
            )
            rec["no_step"] = rec["step_at_seam"] <= rec["max_step_around"]
            rec["matches_near_seam"] = near_err <= max(2 * err_around, NEAR_FLOOR)
            ok = (
                ok
                and bool(rec["no_drop_or_repeat"])
                and bool(rec["no_step"])
                and bool(rec["matches_near_seam"])
            )
            row[name] = rec
        row["seamless"] = ok
        out["seams"].append(row)
    # A fit that never locked (wrong start, wrong stream) must not pass on its
    # seams (M2.3-audio step 8), nor a channel that lags the other.
    out["locked"] = abs(taus["left"][0] - taus["right"][0]) < MAX_DTAU and all(
        0.5 <= out[f"{c}_gain"] <= 1.2 and out[f"{c}_resid_db"] <= -20
        for c in ("left", "right")
    )
    out["seamless"] = out["locked"] and all(r["seamless"] for r in out["seams"])
    # The SFX scan covers the whole play: from its start to where it stops.
    if not hdr.looping:
        tau0 = max(t for t, _ in taus.values())
        end = math.ceil(tau0 + len(left) / SLOT_STEP)
        quiet = end + round(TAIL * RATE)
        ends = {
            name: (
                last_sound(ref, *taus[name], start, end),
                next(
                    (
                        i
                        for i in range(min(quiet, len(cap)) - 1, start, -1)
                        if abs(cap[i]) > STOP_LEVEL
                    ),
                    start,
                ),
            )
            for name, ref, cap in (("left", left, cl), ("right", right, cr))
        }
        for name, ref, cap in (("left", left, cl), ("right", right, cr)):
            # Past the launching press's effect to the end. In 1/64 steps, as the slot
            # plays: S3_21's treble leaves -40 dB against exact interpolation.
            n0, last = start + int(2 * RATE), min(end, len(cap))
            at = max(n0, start + math.ceil(first_sound(ref) / SLOT_STEP))
            p0 = round(-taus[name][0] * SLOT_UNITS)
            p0 = min(
                range(p0 - 80, p0 + 81),
                key=lambda p: slot_residual(ref, cap, p, at, min(at + FIT // 5, last)),
            )
            out[f"{name}_resid_db"] = 10 * math.log10(
                slot_residual(ref, cap, p0, n0, last)
            )
            begin = start + round(EFFECT_MAX * RATE)  # the press's effect is over
            slips, judged = slot_slips(ref, cap, p0, taus[name][1], begin, last)
            # how many, of how many, and the time left after the last one
            out[f"{name}_blocks"] = [
                len(judged),
                (last - begin) // WIN,
                round((end - max(judged, default=begin) - WIN) / RATE, 2),
            ]
            out.setdefault("slips", []).extend(slips)
        out["play_end"] = end
        out["last_sound"] = ends  # of the host decode, of the capture
        out["scan_complete"] = quiet <= min(len(cl), len(cr))
        out["stops_early"] = any(b < a - END_OFF for a, b in ends.values())
        out["sounds_on"] = any(b > a + END_OFF for a, b in ends.values())
        out["seamless"] = (
            out["locked"]
            and out["scan_complete"]
            and not (out["stops_early"] or out["sounds_on"] or out["slips"])
            and max(out["left_resid_db"], out["right_resid_db"]) < MATCH_DB
        )
        # two blocks more: the last whole block in the scan holds the song's end
        out.update(scan_events(cl, cr, left, right, taus, start, end + 2 * WIN))
        return out
    last = seams[-1][2] if seams else hdr.loop_end
    tau0 = min(t for t, _ in taus.values())
    end = play_end(cl, cr, round(tau0 + last / SLOT_STEP) + WIN)
    model_end = math.floor(tau0 + (len(left) - 1) / SLOT_STEP)
    out["play_end"] = end
    out["scan_complete"] = end <= model_end
    # Soon after the last seam only a decode that is silent too may fall silent.
    after = range(end, min(end + round(SILENCE * RATE), model_end))
    out["stops_early"] = end < tau0 + last / SLOT_STEP + TAIL * RATE and any(
        abs(model(ref, i, taus[c][0])) > STOP_LEVEL
        for c, ref in (("left", left), ("right", right))
        for i in after
    )
    out.update(scan_events(cl, cr, left, right, taus, start, min(end, model_end)))
    return out


def block_rms(
    ref: Sequence[int], cap: Sequence[int], tau: float, g: float, n0: int
) -> float:
    e = 0.0
    for i in range(n0, n0 + WIN):
        p = (i - tau) * SLOT_STEP
        k = math.floor(p)
        m = (
            ref[k] + (ref[k + 1] - ref[k]) * (p - k)
            if k >= 0 and k + 1 < len(ref)
            else 0.0
        )
        e += (cap[i] - g * m) ** 2
    return math.sqrt(e / WIN)


def scan_events(
    cl: Sequence[int],
    cr: Sequence[int],
    left: Sequence[int],
    right: Sequence[int],
    taus: dict[str, tuple[float, float]],
    n0: int,
    n1: int,
) -> dict[str, Any]:
    """Every 100 ms block in [n0, n1) whose difference from the host decode
    is louder than EVENT_RMS, grouped into events, each with the side it is
    heard on; and the loudest block that is not an event."""
    events: list[dict[str, Any]] = []
    quiet_max = 0.0
    for b in range(n0, n1 - WIN, WIN):
        lr = block_rms(left, cl, *taus["left"], b)
        rr = block_rms(right, cr, *taus["right"], b)
        if max(lr, rr) <= EVENT_RMS:
            quiet_max = max(quiet_max, lr, rr)
            continue
        if events and events[-1]["end"] == b:
            ev = events[-1]
            ev["end"] = b + WIN
            ev["left_rms"] = max(ev["left_rms"], lr)
            ev["right_rms"] = max(ev["right_rms"], rr)
        else:
            events.append({"start": b, "end": b + WIN, "left_rms": lr, "right_rms": rr})
    for ev in events:
        lr, rr = ev["left_rms"], ev["right_rms"]
        ev["side"] = (
            "left"
            if lr >= SIDE_RATIO * max(rr, 1.0)
            else "right"
            if rr >= SIDE_RATIO * max(lr, 1.0)
            else "both"
        )
        ev["left_rms"], ev["right_rms"] = round(lr, 1), round(rr, 1)
    return {"scan": [n0, n1], "events": events, "quiet_max_rms": round(quiet_max, 1)}


def check(
    capture: Path,
    stream: Path,
    wraps: Sequence[int],
    search_from: float = 5.0,
    near: float | None = None,
) -> dict[str, Any]:
    cl, cr = read_wav(capture)
    blob = stream.read_bytes()
    plays: list[dict[str, Any]] = []
    at = int(search_from * RATE)  # past the BIOS start-up sound
    ref_l, ref_r = adp.playback(blob, 0)
    cap_both, ref_both = both(cl, cr), both(ref_l, ref_r)
    if first_sound(ref_l) - first_sound(ref_r) > LATE:
        # S3_21's left channel is silent for 8 s: with the launching press's effect in
        # it, both channels sound at once long before the song's own do.
        cap_both, ref_both = cr, array("h", ref_r)
    for w in wraps:
        start = (
            locate_play(cl, ref_l, int(near * RATE))
            if near is not None and not plays
            else find_play(cap_both, ref_both, at)
        )
        res = check_play(cl, cr, blob, start, w)
        plays.append(res)
        at = res["play_end"]  # the next play starts after this one's silence
    return {
        "capture": str(capture),
        "stream": str(stream),
        "plays": plays,
        "seamless": all(p["seamless"] for p in plays),
    }


EFFECT_MAX = 0.6  # seconds: no effect the song test keys is heard for longer
TAIL = 7.0  # seconds: songs_gate.sh lets a song play 8 s past its last wrap
MATCH_DB = -40  # a play whose residual is above this does not match


END_OFF = 441  # output samples (10 ms) by which a one-shot's last sound may differ


def plays_match(plays: Sequence[dict[str, Any]], keyed: int) -> bool:
    """The channels are together and match the host decode to each play's end,
    which is not early, and the only differences heard are the effects keyed:
    each in one channel, none longer than an effect."""
    events = [e for p in plays for e in p["events"]]
    return (
        all(p["locked"] and p["scan_complete"] and not p["stops_early"] for p in plays)
        and not any(p.get("sounds_on") or p.get("slips") for p in plays)
        and all(max(p["left_resid_db"], p["right_resid_db"]) < MATCH_DB for p in plays)
        and len(events) == keyed
        and all(
            e["side"] != "both" and e["end"] - e["start"] <= EFFECT_MAX * RATE
            for e in events
        )
    )


SOAK_BLOCK = 5.0  # seconds
SOAK_LEVEL = 100  # RMS: a block quieter than this has no sound
FRAME_HZ = 59.94


def soak(state: Path, capture: Path, seconds: float) -> dict[str, Any]:
    from tools.saturn.sor2_slice_probe import find_probe, read_state

    f = find_probe(read_state(state)).fields
    cl, cr = read_wav(capture)
    with wave.open(str(capture)) as w:
        rate = w.getframerate()
    n = int(SOAK_BLOCK * rate)
    level = [
        math.sqrt(
            sum(cl[i] * cl[i] + cr[i] * cr[i] for i in range(b, b + n, 8))
            / (2 * len(range(b, b + n, 8)))
        )
        for b in range(0, len(cl) - n, n)
    ]
    # The game's first sound: the first loud block after the BIOS start-up
    # sound and the quiet that follows it.
    boot_quiet = next((i for i, v in enumerate(level) if v <= SOAK_LEVEL), len(level))
    first = next(
        (i for i in range(boot_quiet, len(level)) if level[i] > SOAK_LEVEL), len(level)
    )
    quiet = [
        round(i * SOAK_BLOCK, 1)
        for i in range(first, len(level))
        if level[i] <= SOAK_LEVEL
    ]
    res: dict[str, Any] = {
        "frames": f["frames"],
        "seconds": round(f["frames"] / FRAME_HZ, 1),
        "queue_drops": f["audio_starves"],
        "queue_waits": f["audio_late"],
        "stream_sectors": f["audio_sectors"],
        "sound_from": round(first * SOAK_BLOCK, 1),
        "quiet_blocks": quiet,
    }
    res["pass"] = (
        res["seconds"] >= seconds
        and res["queue_drops"] == 0
        and res["queue_waits"] == 0
        and res["stream_sectors"] == 0
        and first < len(level)
        and not quiet
    )
    return res


def main(argv: Sequence[str] | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv[:1] == ["soak"]:
        sp = argparse.ArgumentParser(description="Synthesized soak")
        sp.add_argument("state", type=Path)
        sp.add_argument("capture", type=Path)
        sp.add_argument("--seconds", type=float, default=400.0)
        a = sp.parse_args(argv[1:])
        r = soak(a.state, a.capture, a.seconds)
        print(json.dumps(r))
        print("SOAK " + ("PASS" if r["pass"] else "FAIL"))
        return 0 if r["pass"] else 1
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("capture", type=Path)
    ap.add_argument("stream", type=Path)
    ap.add_argument(
        "--wraps",
        type=int,
        nargs="+",
        required=True,
        help="wraps to check in each play, in order",
    )
    ap.add_argument("--out", type=Path)
    ap.add_argument(
        "--search-from", type=float, default=5.0, help="seconds into the capture"
    )
    ap.add_argument(
        "--near",
        type=float,
        help="the first play starts near this many seconds in, "
        "with no silence before it (found by a coarse fit within 5 s)",
    )
    ap.add_argument(
        "--effects", action="store_true", help="each play must also show an event"
    )
    ap.add_argument(
        "--keyed",
        type=int,
        help="nothing but this many effects may differ from the host decode",
    )
    args = ap.parse_args(argv)
    res = check(args.capture, args.stream, args.wraps, args.search_from, args.near)
    if args.effects:
        res["effects_heard"] = all(p["events"] for p in res["plays"])
        res["seamless"] = res["seamless"] and res["effects_heard"]
    if args.keyed is not None:
        res["seamless"] = res["seamless"] and plays_match(res["plays"], args.keyed)
    text = json.dumps(res, indent=1)
    if args.out:
        args.out.write_text(text + "\n")
    for i, p in enumerate(res["plays"]):
        print(
            f"play {i + 1}: start {p['start']}, left resid {p['left_resid_db']:.1f} dB "
            f"gain {p['left_gain']:.4f}, right resid {p['right_resid_db']:.1f} dB"
        )
        for s in p["seams"]:
            lv = (
                s["left"]
                if isinstance(s["left"], str)
                else (
                    s["left"]["tau_before"],
                    s["left"]["tau_after"],
                    s["left"]["step_at_seam"],
                    s["left"]["max_step_around"],
                )
            )
            rv = (
                s["right"]
                if isinstance(s["right"], str)
                else (
                    s["right"]["tau_before"],
                    s["right"]["tau_after"],
                    s["right"]["step_at_seam"],
                    s["right"]["max_step_around"],
                )
            )
            status = "SEAMLESS" if s["seamless"] else "FAIL"
            print(f"  {s['kind']:6} {s['index']}: {status}  L {lv}  R {rv}")
        for e in p["events"]:
            print(
                f"  event {e['start'] / RATE:7.2f}-{e['end'] / RATE:7.2f} s:"
                f" {e['side']:5} (L {e['left_rms']}, R {e['right_rms']} RMS)"
            )
        print(f"  loudest other 100 ms block: {p['quiet_max_rms']} RMS")
    print("AUDIO " + ("PASS" if res["seamless"] else "FAIL"))
    return 0 if res["seamless"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
