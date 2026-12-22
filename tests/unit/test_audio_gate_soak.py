"""audio_gate soak (M2.3-audio): the Synthesized soak's pass rules."""

import math
import struct
import types
import wave
from pathlib import Path

import pytest

from tools.saturn import audio_gate, sor2_slice_probe


# A start-up chime (0-1 s), quiet to 10.5 s, then the game's sound.
def _wav(path: Path, seconds: float, gap: tuple[float, float] | None = None) -> None:
    rate = audio_gate.RATE
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(rate)
        frames = bytearray()
        for i in range(int(seconds * rate)):
            t = i / rate
            v = (
                0
                if 1.0 <= t < 10.5 or (gap and gap[0] <= t < gap[1])
                else int(3000 * math.sin(2 * math.pi * 440 * t))
            )
            frames += struct.pack("<hh", v, v)
        w.writeframes(bytes(frames))


def _state(monkeypatch: pytest.MonkeyPatch, **fields: int) -> None:
    f = {
        "frames": int(26 * 59.94),
        "audio_starves": 0,
        "audio_late": 0,
        "audio_sectors": 0,
        **fields,
    }
    monkeypatch.setattr(sor2_slice_probe, "read_state", lambda p: {})
    monkeypatch.setattr(
        sor2_slice_probe, "find_probe", lambda s: types.SimpleNamespace(fields=f)
    )


def test_soak_passes_and_fails(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    good = tmp_path / "good.wav"
    _wav(good, 26.0)
    _state(monkeypatch)
    assert audio_gate.soak(Path("s"), good, 25)["pass"]
    assert not audio_gate.soak(Path("s"), good, 30)["pass"]  # too short
    _state(monkeypatch, audio_late=1)  # a queue wait
    assert not audio_gate.soak(Path("s"), good, 25)["pass"]
    _state(monkeypatch, audio_sectors=12)  # a stream played: not Synthesized
    assert not audio_gate.soak(Path("s"), good, 25)["pass"]
    gap = tmp_path / "gap.wav"
    _wav(gap, 26.0, (15.0, 20.5))  # 5.5 s of silence after the sound starts
    _state(monkeypatch)
    r = audio_gate.soak(Path("s"), gap, 25)
    assert not r["pass"] and r["quiet_blocks"] == [15.0]


def test_locate_play_finds_a_play_with_no_silence_before_it() -> None:
    # Low-passed noise, band-limited like music (a 40-sample search step
    # lands on it), never repeating.
    import itertools
    import random

    rnd = random.Random(7)
    noise = [rnd.uniform(-1, 1) for _ in range(10 * 32000 + 64)]
    acc = [0.0, *itertools.accumulate(noise)]
    ref = [0] * 50 + [
        int(40000 * (acc[i + 64] - acc[i]) / 64) for i in range(10 * 32000)
    ]
    tau = 3 * audio_gate.RATE + 1234
    n = tau + int(len(ref) / audio_gate.SLOT_STEP) - 10
    hum = [
        int(300 * math.sin(i / 40)) for i in range(n)
    ]  # an effect under the whole capture
    cap = [
        hum[i] + (round(audio_gate.model(ref, i, tau)) if i >= tau else 0)
        for i in range(n)
    ]
    found = audio_gate.locate_play(cap, ref, tau + 2 * audio_gate.RATE)
    assert abs(found - tau) <= 40


def test_a_play_that_never_locks_fails() -> None:
    from tools.pack import adp

    left = [int(3000 * math.sin(i / 50)) for i in range(100_000)]
    blob, _hdr = adp.build(
        left[:50_000],
        left[:50_000],
        adp.RATE,
        (2_000, 50_000),
        (left[50_000 : 50_000 + adp.loop_head_bytes(2_000)],) * 2,
    )
    n = 3000 + int(2 * 50_000 / audio_gate.SLOT_STEP) + audio_gate.WIN + 200
    hiss = [
        int(2000 * math.sin(i * 1.7) * math.sin(i / 997)) for i in range(n)
    ]  # not the stream
    res = audio_gate.check_play(hiss, hiss, blob, 3000, 1)
    assert not res["locked"] and not res["seamless"]


def test_a_seam_passes_on_brighter_notes_and_fails_on_a_lost_sample() -> None:
    assert audio_gate.residual_holds(-54.6, -48.4)  # S1_90 rejoin 1
    assert not audio_gate.residual_holds(
        -54.6, -16.2
    )  # shifted by one recording sample
    assert not audio_gate.residual_holds(-50.0, -39.0)
