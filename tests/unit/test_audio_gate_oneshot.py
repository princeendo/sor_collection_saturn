"""audio_gate on a song that does not loop: heard to its end, then silence."""

from __future__ import annotations

import math
import wave
from array import array
from collections.abc import Callable, Sequence
from pathlib import Path

import pytest

from tools.pack import adp
from tools.saturn import audio_gate
from tools.saturn.audio_gate import RATE, SLOT_STEP

N = 3 * adp.RATE
# A chirp, whose timing the fit can find, that fades out over its last 0.5 s.
SONG = [
    round(6000 * min(1, 2 * (N - i) / adp.RATE) * math.sin(0.02 * i + 3e-7 * i * i))
    for i in range(N)
]
BLOB, _ = adp.build(SONG, SONG, adp.RATE, None)
HEARD = adp.playback(BLOB, 0)[0]
START = RATE
END = START + round(N / SLOT_STEP)
TAIL = round((audio_gate.TAIL + 0.5) * RATE)


# 60 Hz: a slip of one sample is under the limits on residual and on blocks.
LOW = [
    round(5000 * min(1, 2 * (N - i) / adp.RATE) * math.sin(i / 85)) for i in range(N)
]


def _capture(heard: Sequence[int] = HEARD) -> array[int]:
    """What a slot plays that interpolates in 1/64 steps."""
    out = array("h", bytes(2 * (END + TAIL)))
    for i in range(START, END):
        k, frac = divmod((i - START) * audio_gate.SLOT_UNITS, 2048)
        if k + 1 < len(heard):
            step = (heard[k + 1] - heard[k]) * (frac >> 5) / 64
            out[i] = math.floor(0.84 * (heard[k] + step))
    return out


def _click(at: int) -> Callable[[array[int]], None]:
    def plant(cap: array[int]) -> None:
        for i in range(at, at + 20):
            cap[i] = 3000

    return plant


def _cut(cap: array[int]) -> None:
    for i in range(END - RATE // 20, END):
        cap[i] = 0


def _drop(cap: array[int], at: int = START + 5 * RATE // 2) -> None:
    del cap[at]
    cap.append(0)


def _again(cap: array[int]) -> None:
    cap[END : END + RATE] = cap[START : START + RATE]


def test_a_channel_that_comes_in_late(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    late = [0] * (2 * adp.RATE + 8000) + SONG[2 * adp.RATE + 8000 :]
    blob, _ = adp.build(late, SONG, adp.RATE, None)
    (tmp_path / "s.adp").write_bytes(blob)
    right = _capture()
    heard = adp.playback(blob, 0)[0]
    left = array("h", bytes(2 * len(right)))
    for i in range(START, END):
        left[i] = round(0.84 * audio_gate.model(heard, i, START))
    for i in range(START + 100, START + 8000):  # the launching press's effect
        left[i] = 5000
    monkeypatch.setattr(audio_gate, "read_wav", lambda _: (left, right))
    res = audio_gate.check(tmp_path / "c.wav", tmp_path / "s.adp", [0], 0.0)
    assert audio_gate.plays_match(res["plays"], 1), res


@pytest.mark.parametrize(
    ("plant", "ok"),
    [
        (lambda cap: None, True),
        (_click(START + 100_000), False),
        (_click(END + 6 * RATE), False),
        (_cut, False),
        (_drop, False),
        (_again, False),  # it loops
        (lambda cap: cap.__delitem__(slice(END + RATE, None)), False),  # too short
    ],
)
def test_a_song_that_does_not_loop(
    plant: Callable[[array[int]], None], ok: bool
) -> None:
    cap = _capture()
    plant(cap)
    play = audio_gate.check_play(cap, cap, BLOB, START, 0)
    assert audio_gate.plays_match([play], 0) is ok, play


@pytest.mark.parametrize("seconds", [1.0, 2.2, 2.7])
@pytest.mark.parametrize("channels", ["left", "right", "both", ""])
def test_a_lost_sample_in_a_low_song(channels: str, seconds: float) -> None:
    blob, _ = adp.build(LOW, LOW, adp.RATE, None)
    caps = {c: _capture(adp.playback(blob, 0)[0]) for c in ("left", "right")}
    for name, cap in caps.items():
        if channels in (name, "both"):
            _drop(cap, START + round(seconds * RATE))
    play = audio_gate.check_play(caps["left"], caps["right"], blob, START, 0)
    assert audio_gate.plays_match([play], 0) is (not channels), play


@pytest.mark.parametrize("fault", ["", "cut", "short"])
def test_the_command_judges_the_end(fault: str, tmp_path: Path) -> None:
    cap = _capture()
    if fault == "cut":
        _cut(cap)
    elif fault == "short":
        del cap[END + RATE :]
    stream, wav = tmp_path / "s.adp", tmp_path / "c.wav"
    stream.write_bytes(BLOB)
    with wave.open(str(wav), "wb") as w:
        w.setparams((2, 2, RATE, 0, "NONE", ""))
        w.writeframes(array("h", (v for v in cap for _ in "LR")).tobytes())
    args = [str(wav), str(stream), "--wraps", "0", "--search-from", "0"]
    assert audio_gate.main(args) == (1 if fault else 0)
