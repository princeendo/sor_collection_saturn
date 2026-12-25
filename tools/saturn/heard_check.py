"""Is every sound that SoR1's driver asks the Saturn for in the recording, at its time?

EVENTS.log comes from tests/parity/sor1_sat_sound_run.c (SOUND_LOG): the tick of
every song, stop, fade step, sample ("voice") and FM key on that sor1_sat_sound.c
passes to the SCSP over a whole route. LATE.csv is the same route's slice check: a
late tick takes more than one frame. The recording is the same route's, 44.1 kHz.

Streamed: each song's stream is found where its request says and taken away with its
fades, as audio_gate does. What is left is the effects. Every key on must leave at
least EFFECT_LEVEL in the 100 ms from its own frame on; where no effect is near, less
than that is left, or the level would show nothing. Every sample's own waveform must be
there, at the level SFX.PAK gives it: a level alone would take another effect for it.

    python -m tools.saturn.heard_check CAPTURE.wav EVENTS.log LATE.csv AUDIO_DIR

A song that goes round must be the same play after each seam (the loop's end, the
rejoin): within SEAM_LOOK of it the stream, taken away as it was found at the song's
start, leaves nothing in a block without effects. A sample dropped or repeated, or a
gap, leaves the song's level in all of them.

AUDIO_DIR holds AUDIO/ and SOR1/SFX.PAK.

``--synth SECONDS``: the music is no stream, so a key cannot be told from it. Then only
the level of the whole output is compared; the samples, drums too, are found as above.
SECONDS is where the first drum is heard, to a tenth or so: the first drums' waveforms
then give tick 0. The music may cover one drum, so of each drum the middle level counts:
half of one drum's strokes could be missing unseen.
"""

import argparse
import csv
import itertools
import json
import math
import statistics
import sys
import wave
from collections.abc import Sequence
from pathlib import Path

from tools.pack import adp, sfx_pak
from tools.saturn.audio_gate import (
    FIT,
    RATE,
    SLOT_STEP,
    WIN,
    best_tau,
    block_rms,
    both,
    find_play,
    fit,
    model,
)

FRAME = 44100 * 263 * 1708 / (1746818182 / 65)  # output samples in an NTSC frame, by
# Mednafen's clock: 26,874,100 Hz is 126 samples out after 160,000 ticks
EFFECT_LEVEL = 20  # RMS; no effect leaves 7, the last keys of one that dies away 29
SEAM_LOOK = 15  # seconds
TL_DB = 0.375
START_FRAMES = 90  # a stream starts within these after its request
QUIET_TICKS = 150  # an effect's sound is over so long after its last key on
CLIP = 27647  # Mednafen's output stops at 27,648 (research/m2.3-audio.md)
SAMPLE_GAIN = 42.0  # of a sample's 8 bits at send level 5, measured
DRUMS = 4  # samples 0 to 3 are the music's, $81-$84
SAMPLE_MOST = 6615  # output samples of it compared: 150 ms
Channels = tuple[Sequence[int], Sequence[int]]
Event = tuple[int, str, int]


def read_events(text: str) -> list[Event]:
    rows = [line.split() for line in text.splitlines()]
    return [(int(t), what, int(v, 16)) for t, what, v in rows]


def tick_frames(late: Sequence[tuple[int, int]], last: int) -> list[int]:
    """The frame each tick starts at; `late` has (tick, frames it took)."""
    extra = dict(late)
    at, out = 0, []
    for t in range(last + 2):
        out.append(at)
        at += extra.get(t, 1)
    return out


def open_wav(path: Path) -> Channels:
    with wave.open(str(path)) as w:
        if (w.getnchannels(), w.getsampwidth(), w.getframerate()) != (2, 2, RATE):
            raise ValueError(f"{path}: want 16-bit stereo at {RATE} Hz")
        pcm = memoryview(w.readframes(w.getnframes())).cast("h")
    return pcm[0::2], pcm[1::2]


def find_stream(
    cap: Channels, ref: Channels, near: int, n: int, last: int
) -> list[float]:
    """The play's start, gain and residual (dB) in both channels, from `n` samples of
    it 1 s in; later, up to `last`, where effects cover it there."""
    best: list[float] = []
    for at in range(RATE, 24 * RATE, RATE):
        if best and near + round(START_FRAMES * FRAME) + at + n > last:
            break
        ch, rf = cap[0], ref[0]
        lags = range(near, near + round(START_FRAMES * FRAME), 20)
        coarse = sorted(lags, key=lambda t: fit(rf, ch, t, t + at, 800)[1])[:20]
        start = min(coarse, key=lambda t: fit(rf, ch, t, t + at, n)[1])
        out: list[float] = []
        for c, r in zip(cap, ref, strict=True):
            tau, _, _ = best_tau(r, c, start, start + at, FIT, 40, 1.0)
            tau, g, res = best_tau(r, c, tau, start + at, FIT, 1.0, 0.05)
            out += [tau, g, 10 * math.log10(res) if res > 0 else -999.0]
        if not best or max(out[2], out[5]) < max(best[2], best[5]):
            best = out
        if max(best[2], best[5]) <= -40:
            break
    return best


def level(
    cap: Channels, n0: int, ref: Channels | None, fits: Sequence[float], tl: int
) -> float:
    """RMS of the louder channel in the 100 ms from n0, without the stream."""
    if ref is None:
        ref, fits = ((), ()), (0.0,) * 6
    down = 10 ** (-tl * TL_DB / 20)
    return max(
        block_rms(ref[c], cap[c], fits[3 * c], fits[3 * c + 1] * down, n0)
        for c in (0, 1)
    )


def read_bank(blob: bytes) -> list[tuple[Sequence[int], float]]:
    """Each sample's PCM and its step an output sample."""
    head, entries = sfx_pak.parse(blob)
    out: list[tuple[Sequence[int], float]] = []
    for e in entries:
        at = head["data_offset"] + e["offset"]
        pcm = memoryview(blob)[at : at + e["samples"]].cast("b")
        octave = ((e["pitch"] >> 11) ^ 8) - 8
        out.append((pcm, 2.0**octave * (1 + (e["pitch"] & 1023) / 1024)))
    return out


def sample_gain(
    left: Sequence[int],
    n0: int,
    pcm: Sequence[int],
    step: float,
    most: int,
    lags: Sequence[int],
    music: tuple[Sequence[int], float, float] | None,
) -> tuple[float, int]:
    """The sample's gain in the left channel from n0 on, and how late it is."""
    ns = range(0, min(int(len(pcm) / step) - 1, most), 7)
    ms = [pcm[int(n * step)] for n in ns]
    power = sum(m * m for m in ms) or 1
    n1, size = n0 + lags[0], lags[-1] - lags[0] + ns[-1] + 1
    ys = [float(v) for v in left[n1 : n1 + size]]
    if music is not None:
        ref, tau, g = music
        ys = [y - g * model(ref, n1 + i, tau) for i, y in enumerate(ys)]
    return max(
        (
            sum(ys[lag - lags[0] + n] * m for n, m in zip(ns, ms, strict=True)) / power,
            lag,
        )
        for lag in lags
    )


def check(
    cap: Channels,
    events: Sequence[Event],
    frames: Sequence[int],
    first: int,
    audio: Path | None,
    bank: Sequence[tuple[Sequence[int], float]],
) -> dict[str, object]:
    """`first`: the output sample of tick 0's frame."""

    def sample(tick: int) -> int:
        return first + round(frames[tick] * FRAME)

    songs: list[tuple[int, str, float, bool]] = []
    low, quiet, waits = [], [], []
    gains: list[tuple[float, int]] = []
    seams: list[
        tuple[int, str, float, float]
    ] = []  # left just after it, least after it
    count, worst = 0, 1e9
    # Synthesized's moves with the sequencer's queue: 6 ms, measured.
    lags = range(-45, 46, 3) if audio else range(-300, 301, 3)
    ref: Channels | None = None
    drums: list[list[float]] = [[] for _ in range(DRUMS)]
    fits: list[float] = []
    tl, busy = 0, -QUIET_TICKS
    end = len(cap[0]) - 2 * WIN
    full: dict[str, int] = {}  # samples at the converter's limit, by song
    for i, (tick, what, value) in enumerate(events):
        if sample(tick) >= end:
            raise ValueError(f"the recording ends before tick {tick}")
        if what in ("song", "stop"):
            ref, tl = None, 0
        if what == "level":
            tl = value
        elif what == "song":
            after = [e for e in events[i + 1 :] if e[1] in ("song", "stop")]
            last = min(sample(after[0][0]) if after else end, end)
            n = sum(abs(v) >= CLIP for c in cap for v in c[sample(tick) : last])
            if n:
                full[f"{value:02X}"] = full.get(f"{value:02X}", 0) + n
            if audio is None:
                heard = max(
                    level(cap, n, None, (), 0)
                    for n in range(
                        sample(tick), min(last, sample(tick) + 3 * RATE), WIN
                    )
                )
                songs.append((tick, f"{value:02X}", round(heard), heard >= 100))
                continue
            blob = (audio / f"S1_{value:02X}.ADP").read_bytes()
            hdr, _, _ = adp.parse(blob)
            loop = max(1, hdr.loop_end - hdr.loop_start)
            wraps = int((last - sample(tick)) * SLOT_STEP / loop) + 1
            ref = adp.playback(blob, wraps)
            fits = find_stream(cap, ref, sample(tick), 8000, last)
            heard_db = max(fits[2], fits[5])
            songs.append((tick, f"{value:02X}", round(heard_db, 1), heard_db <= -10))
            waits.append(round((fits[0] - sample(tick)) / FRAME, 1))
            body = [] if wraps < 1 or not hdr.looping else range(wraps)
            for at in (
                round(fits[0] + (hdr.loop_end + n * loop + rejoin) / SLOT_STEP)
                for n in body
                for rejoin in (0, hdr.loop_head_bytes)
            ):
                left = [
                    round(level(cap, n, ref, fits, 0), 1)
                    for n in range(at + 10, min(at + SEAM_LOOK * RATE, last - WIN), WIN)
                ]
                if left:
                    seams.append((tick, f"{value:02X}", left[0], min(left)))
        elif what in ("voice", "sample"):
            after = [e for e in events[i + 1 :] if e[1] == what][:1]
            if after and after[0][0] == tick:
                continue  # the last one of a frame plays
            n0 = sample(tick)
            most = min(sample(after[0][0]) - n0 if after else SAMPLE_MOST, SAMPLE_MOST)
            music = None
            if ref is not None:
                music = (ref[0], fits[0], fits[1] * 10 ** (-tl * TL_DB / 20))
            gain, lag = sample_gain(cap[0], n0, *bank[value], most, lags, music)
            gains.append((round(gain, 1), lag))
            if value < DRUMS:
                drums[value].append(gain)
            elif not 0.5 < gain / SAMPLE_GAIN < 1.5:
                low.append((tick, what, value, round(gain, 1)))
            busy = tick
        elif what == "key":
            now = level(cap, sample(tick), ref, fits, tl)
            count += 1
            worst = min(worst, now)
            if now < EFFECT_LEVEL:
                low.append((tick, what, value, round(now)))
            busy = tick
        ahead = next((e[0] for e in events[i + 1 :]), tick)
        if ref is not None and tl == 0 and ahead - max(busy, tick) > QUIET_TICKS + 10:
            quiet.append(round(level(cap, sample(ahead - 8), ref, fits, 0), 1))
    middles = [round(statistics.median(d), 1) if d else None for d in drums]
    for kind, mid in enumerate(middles):
        if mid is not None and not 0.5 < mid / SAMPLE_GAIN < 1.5:
            low.append((0, "drum", kind, mid))
    return {
        "drums": middles,
        "songs": songs,
        "frames_to_start": waits,
        "seams": seams,
        "seams_hold": all(m[3] < EFFECT_LEVEL for m in seams),
        "clipped_samples": full,
        "songs_heard": all(s[3] for s in songs),
        "samples": len(gains),
        "sample_gain": (min(gains)[0], max(gains)[0]) if gains else None,
        "sample_lag": (min(g[1] for g in gains), max(g[1] for g in gains))
        if gains
        else None,
        "keys": count,
        "effects_low": low,
        "key_level_least": round(worst),
        "quiet_blocks": len(quiet),
        "quiet_max": max(quiet, default=0.0),
    }


def find_first(cap: Channels, events: Sequence[Event], frames: Sequence[int]) -> int:
    """Tick 0's output sample: an effect after the title's song has stopped is the
    first sound after a silence, in the quieter channel too."""
    loud = both(*(c[: 120 * RATE] for c in cap))
    rows = list(itertools.pairwise(events))
    stop, effect = next(
        (p[0], e[0])
        for p, e in rows
        if p[1] == "stop" and e[1] in ("voice", "key") and e[0] - p[0] > 60
    )
    song = next(t for t, what, _ in events if what == "song")
    at = find_play(loud, [0, 1000, 1000], 5 * RATE)
    at += round((frames[stop] - frames[song] - START_FRAMES) * FRAME)
    return find_play(loud, [0, 1000, 1000], at) - round(frames[effect] * FRAME)


def find_first_drums(
    cap: Channels,
    events: Sequence[Event],
    frames: Sequence[int],
    bank: Sequence[tuple[Sequence[int], float]],
    near: float,
) -> int:
    """Tick 0's output sample without a stream, from the first drums' own waveforms."""
    drums = [e for e in events if e[1] == "sample"][:25]
    at = round(near * RATE) - round(frames[drums[0][0]] * FRAME)
    lags = []
    for e, after in itertools.pairwise(drums):
        n0 = at + round(frames[e[0]] * FRAME)
        most = min(round((after[0] - e[0]) * FRAME), 3000)
        lags.append(
            sample_gain(cap[0], n0, *bank[e[2]], most, range(-4410, 4410, 3), None)[1]
        )
    return at + sorted(lags)[len(lags) // 2]


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    ap.add_argument("capture", type=Path)
    ap.add_argument("events", type=Path)
    ap.add_argument("late", type=Path)
    ap.add_argument("audio", type=Path)
    ap.add_argument("--synth", type=float, metavar="SECONDS")
    a = ap.parse_args(argv)
    events = read_events(a.events.read_text())
    with a.late.open() as f:
        late = [(int(r["tick"]), int(r["frames"])) for r in csv.DictReader(f)]
    cap, frames = open_wav(a.capture), tick_frames(late, events[-1][0])
    audio = None if a.synth is not None else a.audio / "AUDIO"
    bank = read_bank((a.audio / "SOR1" / "SFX.PAK").read_bytes())
    first = (
        find_first(cap, events, frames)
        if a.synth is None
        else find_first_drums(cap, events, frames, bank, a.synth)
    )
    out = check(cap, events, frames, first, audio, bank)
    print(json.dumps(out, indent=1))
    return (
        0 if out["songs_heard"] and out["seams_hold"] and not out["effects_low"] else 1
    )


if __name__ == "__main__":
    sys.exit(main())
