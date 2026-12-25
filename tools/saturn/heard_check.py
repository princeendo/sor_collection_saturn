"""Is every sound that SoR1's driver asks the Saturn for in the recording, at its time?

EVENTS.log comes from tests/parity/sor1_sat_sound_run.c (SOUND_LOG): the tick of
every song, stop, fade step, sample ("voice") and FM key on that sor1_sat_sound.c
passes to the SCSP over a whole route. LATE.csv is the same route's slice check: a
late tick takes more than one frame. The recording is the same route's, 44.1 kHz.

Streamed: each song's stream is found where its request says and taken away with its
fades, as audio_gate does. What is left is the effects. Every sample and key on must
leave at least EFFECT_LEVEL in the 100 ms from its own frame on; where no effect is
near, less than that is left, or the level would show nothing.

    python -m tools.saturn.heard_check CAPTURE.wav EVENTS.log LATE.csv AUDIO_DIR

``--synth``: the music is no stream, so an effect cannot be told from it. Then only the
level of the whole output is compared.
"""

import argparse
import csv
import itertools
import json
import math
import sys
import wave
from collections.abc import Sequence
from pathlib import Path

from tools.pack import adp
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
)

FRAME = 44100 * 263 * 1708 / 26874100  # output samples in a Saturn NTSC frame
EFFECT_LEVEL = 50  # RMS, audio_gate's EVENT_RMS
TL_DB = 0.375
START_FRAMES = 90  # a stream starts within these after its request
QUIET_TICKS = 150  # an effect's sound is over so long after its last key on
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


def find_stream(cap: Channels, ref: Channels, near: int, n: int) -> list[float]:
    """The play's start and gain in both channels, from `n` samples of it 1 s in."""
    ch, rf = cap[0], ref[0]
    at = RATE
    lags = range(near, near + round(START_FRAMES * FRAME), 20)
    coarse = sorted(lags, key=lambda t: fit(rf, ch, t, t + at, 800)[1])[:20]
    start = min(coarse, key=lambda t: fit(rf, ch, t, t + at, n)[1])
    out: list[float] = []
    for c, r in zip(cap, ref, strict=True):
        tau, _, _ = best_tau(r, c, start, start + at, FIT, 40, 1.0)
        tau, g, res = best_tau(r, c, tau, start + at, FIT, 1.0, 0.05)
        out += [tau, g, 10 * math.log10(res) if res > 0 else -999.0]
    return out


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


def check(
    cap: Channels,
    events: Sequence[Event],
    frames: Sequence[int],
    first: int,
    audio: Path | None,
) -> dict[str, object]:
    """`first`: the output sample of tick 0's frame."""

    def sample(tick: int) -> int:
        return first + round(frames[tick] * FRAME)

    songs: list[tuple[int, str, float, bool]] = []
    low, quiet, waits = [], [], []
    count, worst = 0, 1e9
    ref: Channels | None = None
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
            n = sum(abs(v) >= 32767 for c in cap for v in c[sample(tick) : last])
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
            fits = find_stream(cap, ref, sample(tick), 8000)
            heard_db = max(fits[2], fits[5])
            songs.append((tick, f"{value:02X}", round(heard_db, 1), heard_db <= -10))
            waits.append(round((fits[0] - sample(tick)) / FRAME, 1))
        elif what in ("voice", "key"):
            now = level(cap, sample(tick), ref, fits, tl)
            count += 1
            worst = min(worst, now)
            if now < EFFECT_LEVEL:
                low.append((tick, what, value, round(now)))
            busy = tick
        ahead = next((e[0] for e in events[i + 1 :]), tick)
        if ref is not None and tl == 0 and ahead - max(busy, tick) > QUIET_TICKS + 10:
            quiet.append(round(level(cap, sample(ahead - 8), ref, fits, 0), 1))
    return {
        "songs": songs,
        "frames_to_start": waits,
        "clipped_samples": full,
        "songs_heard": all(s[3] for s in songs),
        "effects": count,
        "effects_low": low,
        "effects_least": round(worst),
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


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    ap.add_argument("capture", type=Path)
    ap.add_argument("events", type=Path)
    ap.add_argument("late", type=Path)
    ap.add_argument("audio", type=Path)
    ap.add_argument("--synth", action="store_true")
    a = ap.parse_args(argv)
    events = read_events(a.events.read_text())
    with a.late.open() as f:
        late = [(int(r["tick"]), int(r["frames"])) for r in csv.DictReader(f)]
    cap, frames = open_wav(a.capture), tick_frames(late, events[-1][0])
    audio = None if a.synth else a.audio
    out = check(cap, events, frames, find_first(cap, events, frames), audio)
    print(json.dumps(out, indent=1))
    return 0 if out["songs_heard"] and not out["effects_low"] else 1


if __name__ == "__main__":
    sys.exit(main())
