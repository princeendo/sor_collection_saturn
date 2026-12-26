r"""Is every sound that SoR1's driver asks the Saturn for in the recording, at its time?

EVENTS.log comes from tests/parity/sor1_sat_sound_run.c (SOUND_LOG): the tick of
every song, stop, fade step, sample ("voice") and FM key on that sor1_sat_sound.c
passes to the SCSP over a whole route. LATE is the recording's own save
state (mcs/*.mca, of a build with SOR1_LATE_TABLE), or the late.csv of a slice check
of the same run: a late tick takes more than one frame. The recording is the same
route's, 44.1 kHz.

    python -m tools.saturn.heard_check CAPTURE.wav EVENTS.log LATE AUDIO_DIR \
        --effects EFFECTS.wav

EFFECTS.wav is a second recording of the same disc, but with streams that are silent
(``--silence AUDIO_DIR OUT_DIR`` writes them: every size and loop point stays, so the
program does the same work). The emulator plays both runs alike, so the difference of
the two is the music alone, whatever effect sounds over it. All of it is judged: from
each song's request to its end, wraps and rejoins included, every 100 ms block must be
the .ADP's own decoded audio, with its fades, to EFFECT_LEVEL RMS in both channels. A
hole, a noise, a slip or a song that ends early fails.

The effects are judged in EFFECTS.wav. Each sample's own waveform must be there, in both
channels, at the level SFX.PAK gives it. A key on must leave EFFECT_LEVEL in the 100 ms
from its frame on; that shows its sound only where nothing sounded just before it
(``keys_from_silence``). For the others it shows no more than that something sounds.

AUDIO_DIR holds AUDIO/ and SOR1/SFX.PAK.

``--synth SECONDS``: the music is no stream, so a key cannot be told from it. Then only
the level of the whole output is compared; the samples, drums too, are found as above.
SECONDS is where the first drum is heard, to a tenth or so: the first drums' waveforms
then give tick 0. The music may cover one drum, so of each drum the middle level counts:
half of one drum's strokes could be missing unseen.

shortcut: a pause is not in the events, so its silence fails; for a route with one.
"""

import argparse
import csv
import itertools
import json
import math
import statistics
import sys
import wave
import zlib
from array import array
from collections.abc import Sequence
from dataclasses import replace
from operator import itemgetter, mul, sub
from pathlib import Path

from tools.pack import adp, sfx_pak
from tools.saturn import sor1_late
from tools.saturn.audio_gate import (
    FIT,
    RATE,
    SLOT_STEP,
    WIN,
    best_tau,
    both,
    find_play,
    model,
)

FRAME = 44100 * 263 * 1708 / (1746818182 / 65)  # output samples in an NTSC frame, by
# Mednafen's clock: 26,874,100 Hz is 126 samples out after 160,000 ticks
EFFECT_LEVEL = 20  # RMS
TL_DB = 0.375
STEP_SHARE = 0.2  # of the music's level, which two of a fade's steps may leave
MUSIC_GAIN = 0.844  # of a stream in the recording, measured: 29 songs, both channels
GAIN_SHARE = 0.05  # it may be off by
START_FRAMES = 90  # a stream starts within these after its request
QUIET_TICKS = 150  # an effect's sound is over so long after its last key on
CLIP_MOST = 100  # clipped samples in a song; the whole game has one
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


def silent(blob: bytes) -> bytes:
    """The stream with every size and loop point it has, and no sound."""
    hdr, head, body = adp.parse(blob)
    quiet = replace(
        hdr,
        loop_state=((0, 0, 0, 0), (0, 0, 0, 0)),
        head_crc=zlib.crc32(bytes(len(head))),
        body_crc=zlib.crc32(bytes(len(body))),
    ).pack()
    return quiet + bytes(len(blob) - len(quiet))


def find_stream(music: Channels, near: int, ref: Channels) -> list[float]:
    """The play's start, gain and residual (dB) in both channels, from 1 s of it on."""
    ch, rf = music[0], ref[0]
    lags = range(near, near + round(START_FRAMES * FRAME), 4)
    # Samples spread over 1.5 s: a few milliseconds of a held bass fit at many lags.
    at = [i for i in range(lags[-1], lags[-1] + 3 * RATE // 2, 211) if i < len(ch)]
    ys = [ch[i] for i in at]

    def apart(t: int) -> float:
        ms = [model(rf, i, t) for i in at]
        both_ways: float = sum(map(mul, ms, ys))
        power: float = sum(map(mul, ms, ms)) or 1.0
        return -both_ways * abs(both_ways) / power

    coarse = sorted(lags, key=apart)[:20]
    # Two samples off, the right lag can fit worse than a wrong one: move each a little.
    near_by = [best_tau(rf, ch, t, t + RATE, 1000, 2, 0.5) for t in coarse]
    start = round(min(near_by, key=itemgetter(2))[0])
    out: list[float] = []
    for c, r in zip(music, ref, strict=True):
        tau, _, _ = best_tau(r, c, start, start + RATE, FIT, 20, 1.0)
        tau, _, _ = best_tau(r, c, tau, start + RATE, FIT, 1.0, 0.05)
        tau, g, res = best_tau(r, c, tau, start + RATE, FIT, 0.05, 0.005)
        out += [tau, g, 10 * math.log10(res) if res > 0 else -999.0]
    return out


def rms(ch: Sequence[int], n0: int, n: int = WIN) -> float:
    return math.sqrt(sum(v * v for v in ch[n0 : n0 + n]) / n)


def level(cap: Channels, n0: int) -> float:
    """RMS of the louder channel in the 100 ms from n0."""
    return max(rms(c, n0) for c in cap)


def off(
    cap: Sequence[int],
    music: Sequence[int],
    ref: Sequence[int],
    tau: float,
    g: float,
    n0: int,
    n: int,
    step: int,
) -> tuple[float, float]:
    """RMS of the music's difference from the stream, and of the stream, without the
    samples that the recording clips."""
    err = power = 0.0
    for i in range(n0, n0 + n, step):
        if abs(cap[i]) < CLIP:
            m = g * model(ref, i, tau)
            err += (music[i] - m) ** 2
            power += m * m
    return math.sqrt(err * step / n), math.sqrt(power * step / n)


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
    cap: Channels,
    n0: int,
    pcm: Sequence[int],
    step: float,
    most: int,
    lags: Sequence[int],
) -> tuple[float, float, int]:
    """Its gain in both channels from n0 on, and how late it is (by the left)."""
    ns = range(0, min(int(len(pcm) / step) - 1, most), 7)
    ms = [pcm[int(n * step)] for n in ns]
    power = sum(m * m for m in ms) or 1

    def gain(ch: Sequence[int], lag: int) -> float:
        at = n0 + lag
        return sum(ch[at + n] * m for n, m in zip(ns, ms, strict=True)) / power

    left, lag = max((gain(cap[0], lag), lag) for lag in lags)
    return left, gain(cap[1], lag), lag


def same_run(cap: Channels, effects: Channels, at: int) -> int:
    """How much later `effects` has the sound that is in both at `at`."""

    def differ(lag: int, n: int) -> int:
        return sum(abs(cap[0][i] - effects[0][i + lag]) for i in range(at, at + n))

    near = sorted(range(-4410, 4411), key=lambda lag: differ(lag, 100))[:50]
    lag = min(near, key=lambda lag: differ(lag, 2000))
    if differ(lag, 2000) > 2000:
        raise ValueError("the two recordings are not of the same run")
    return lag


def judge_song(
    cap: Channels,
    effects: Channels,
    late: int,
    blob: bytes,
    n0: int,
    n1: int,
    steps: Sequence[tuple[int, int]],
) -> dict[str, object]:
    """The music between two output samples against its stream; `steps` has the fade's
    levels and where they begin, `late` is same_run's."""
    music = (
        array("i", map(sub, cap[0][n0:n1], effects[0][n0 + late : n1 + late])),
        array("i", map(sub, cap[1][n0:n1], effects[1][n0 + late : n1 + late])),
    )
    own = (cap[0][n0:n1], cap[1][n0:n1])
    hdr, _, _ = adp.parse(blob)
    loop = max(1, hdr.loop_end - hdr.loop_start)
    wraps = int((n1 - n0) * SLOT_STEP / loop) + 1 if hdr.looping else 0
    ref = adp.playback(blob, wraps)
    fits = find_stream(music, 0, ref)

    def bad(at: int, n: int, step: int) -> tuple[float, bool]:
        before = [v for t, v in steps if t <= n0 + at]
        g = 10 ** (-(before[-1] if before else 0) * TL_DB / 20)
        fades = any(n0 + at - FRAME <= t < n0 + at + n + FRAME for t, _ in steps)
        worst, wrong = 0.0, False
        for c in (0, 1):
            err, power = off(
                own[c], music[c], ref[c], fits[3 * c], fits[3 * c + 1] * g, at, n, step
            )
            worst = max(worst, err)
            wrong |= err >= EFFECT_LEVEL + (STEP_SHARE * power if fades else 0)
        return round(worst, 1), wrong

    blocks = [(*bad(at, WIN, 3), n0 + at) for at in range(0, n1 - n0 - WIN, WIN)]
    seams = []
    for n in range(wraps):
        for rejoin in (0, hdr.loop_head_bytes):
            at = round(fits[0] + (hdr.loop_end + n * loop + rejoin) / SLOT_STEP)
            if at + WIN < n1 - n0:
                over = level(effects, n0 + at + late) >= EFFECT_LEVEL
                seams.append((bad(at - WIN // 2, WIN, 1)[0], over))
    return {
        "frames_to_start": round(fits[0] / FRAME, 1),
        "db": round(max(fits[2], fits[5]), 1),
        "worst": max((b[0] for b in blocks), default=0.0),
        "wrong_at": [round(at / RATE, 1) for _, b, at in blocks if b][:8],
        "seams": len(seams),
        "seams_under_effects": sum(over for _, over in seams),
        "seam_worst": max((w for w, _ in seams), default=None),
        "gain": [round(fits[1], 3), round(fits[4], 3)],
        "ok": all(abs(g / MUSIC_GAIN - 1) < GAIN_SHARE for g in (fits[1], fits[4]))
        and not any(b for _, b, _ in blocks),
    }


def check(
    cap: Channels,
    effects: Channels | None,
    events: Sequence[Event],
    frames: Sequence[int],
    first: int,
    audio: Path,
    bank: Sequence[tuple[Sequence[int], float]],
) -> dict[str, object]:
    """`first`: the output sample of tick 0's frame; no `effects`: Synthesized."""

    def sample(tick: int) -> int:
        return first + round(frames[tick] * FRAME)

    end = min(len(c) for c in (*cap, *(effects or ()))) - 2 * WIN
    if sample(events[-1][0]) >= end:
        raise ValueError(f"the recording ends before tick {events[-1][0]}")
    songs: list[dict[str, object]] = []
    low: list[tuple[int, str, int, list[float]]] = []
    gains: list[tuple[float, int]] = []
    # Synthesized's moves with the sequencer's queue: 6 ms, measured.
    lags = range(-45, 46, 3) if effects else range(-300, 301, 3)
    drums: list[list[tuple[float, float]]] = [[] for _ in range(DRUMS)]
    keys = alone = 0
    busy = -QUIET_TICKS
    own, late = cap, 0  # where the effects are judged
    if effects is not None:
        own, late = effects, same_run(cap, effects, sample(first_alone(events)[1]))

    def right(gain: float) -> bool:
        return 0.5 < gain / SAMPLE_GAIN < 1.5

    for i, (tick, what, value) in enumerate(events):
        later = events[i + 1 :]
        n0 = sample(tick) + late
        if what == "song":
            stop = next((e[0] for e in later if e[1] in ("song", "stop")), None)
            # A stop in the tick after a late one is heard before that one's extra
            # frames: the song is judged up to the frame its last tick starts at.
            a, b = sample(tick), sample(stop - 1) if stop is not None else end
            row: dict[str, object] = {"tick": tick, "song": f"{value:02X}"}
            clipped = sum(abs(v) >= CLIP for c in cap for v in c[a:b])
            row["clipped"] = clipped
            if effects is None:
                heard = max(level(cap, n) for n in range(a, min(b, a + 3 * RATE), WIN))
                row |= {"level": round(heard), "ok": heard >= 100}
            else:
                blob = (audio / f"S1_{value:02X}.ADP").read_bytes()
                steps = [
                    (sample(t), v)
                    for t, w, v in later
                    if w == "level" and sample(t) < b
                ]
                row |= judge_song(cap, effects, late, blob, a + 740, b - 740, steps)
                row["ok"] = row["ok"] and clipped <= CLIP_MOST
            songs.append(row)
        elif what in ("voice", "sample"):
            after = next((e[0] for e in later if e[1] == what), None)
            if after == tick:
                continue  # the last one of a frame plays
            most = (
                SAMPLE_MOST
                if after is None
                else min(sample(after) + late - n0, SAMPLE_MOST)
            )
            *both_gains, lag = sample_gain(own, n0, *bank[value], most, lags)
            gains += [(round(g, 1), lag) for g in both_gains]
            if value < DRUMS:
                drums[value].append((both_gains[0], both_gains[1]))
            elif not all(map(right, both_gains)):
                low.append((tick, what, value, [round(g, 1) for g in both_gains]))
            busy = tick
        elif what == "key":
            now = level(own, n0)
            keys += 1
            alone += tick - busy > QUIET_TICKS
            if now < EFFECT_LEVEL:
                low.append((tick, what, value, [round(now)]))
            busy = tick
    middles = [
        [statistics.median(g[c] for g in d) for c in (0, 1)] if d else None
        for d in drums
    ]
    for kind, mid in enumerate(middles):
        if mid is not None and not all(map(right, mid)):
            low.append((0, "drum", kind, mid))
    return {
        "drums": middles,
        "songs": songs,
        "songs_ok": all(r["ok"] for r in songs),
        "samples": len(gains) // 2,
        "sample_gain": (min(gains)[0], max(gains)[0]) if gains else None,
        "sample_lag": (min(g[1] for g in gains), max(g[1] for g in gains))
        if gains
        else None,
        "keys": keys,
        "keys_from_silence": alone,
        "effects_low": low,
    }


def first_alone(events: Sequence[Event]) -> tuple[int, int]:
    """The first effect without music: the stop before it, and its own tick."""
    return next(
        (p[0], e[0])
        for p, e in itertools.pairwise(events)
        if p[1] == "stop" and e[1] in ("voice", "key") and e[0] - p[0] > 60
    )


def find_first(cap: Channels, events: Sequence[Event], frames: Sequence[int]) -> int:
    """Tick 0's output sample: an effect after the title's song has stopped is the
    first sound after a silence, in the quieter channel too."""
    loud = both(*(c[: 120 * RATE] for c in cap))
    stop, effect = first_alone(events)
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
        lags.append(sample_gain(cap, n0, *bank[e[2]], most, range(-4410, 4410, 3))[2])
    return at + sorted(lags)[len(lags) // 2]


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    ap.add_argument("paths", type=Path, nargs="+", metavar="PATH")
    how = ap.add_mutually_exclusive_group(required=True)
    how.add_argument("--effects", type=Path, metavar="WAV")
    how.add_argument("--synth", type=float, metavar="SECONDS")
    how.add_argument("--silence", action="store_true")
    a = ap.parse_args(argv)
    if len(a.paths) != (2 if a.silence else 4):
        ap.error("AUDIO_DIR OUT_DIR with --silence, else CAPTURE EVENTS LATE AUDIO_DIR")
    if a.silence:
        (a.paths[1] / "AUDIO").mkdir(parents=True)
        for path in sorted((a.paths[0] / "AUDIO").glob("S1_*.ADP")):
            (a.paths[1] / "AUDIO" / path.name).write_bytes(silent(path.read_bytes()))
        return 0
    capture, log, late_path, audio = a.paths
    events = read_events(log.read_text())
    if late_path.suffix == ".mca":
        late = sor1_late.of_state(late_path)
    else:
        with late_path.open() as f:
            late = [(int(r["tick"]), int(r["frames"])) for r in csv.DictReader(f)]
    cap, frames = open_wav(capture), tick_frames(late, events[-1][0])
    bank = read_bank((audio / "SOR1" / "SFX.PAK").read_bytes())
    effects = open_wav(a.effects) if a.effects else None
    first = (
        find_first(cap, events, frames)
        if effects is not None
        else find_first_drums(cap, events, frames, bank, a.synth)
    )
    out = check(cap, effects, events, frames, first, audio / "AUDIO", bank)
    print(json.dumps(out, indent=1))
    return 0 if out["songs_ok"] and not out["effects_low"] else 1


if __name__ == "__main__":
    sys.exit(main())
