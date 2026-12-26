"""room_heard finds each sound played alone, and misses a silent or a repeated one."""

import math
import wave
from array import array
from pathlib import Path

import pytest

from tools.saturn.audio_gate import RATE
from tools.saturn.heard_check import FRAME
from tools.saturn.room_heard import main, sections

REPO = Path(__file__).resolve().parents[2]
SCRIPT = """60:-
2:A 60:- 2:X 40:-   # a song, and a sound over it
2:S 60:-            # alone
2:X 150:- 2:R 4:-
2:X 150:- 2:R 4:- 2:X 150:-
2:A 60:- 2:X 30:-
"""


def test_each_sound_alone(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    (presses,) = sections(SCRIPT)
    assert presses == [226, 384, 542]
    (tmp_path / "pad").write_text(SCRIPT)

    def run(pitches: tuple[int, ...], first: int = RATE // 2) -> int:
        pcm = array("h", bytes(4 * 20 * RATE))
        for press, hz in zip(presses, pitches, strict=True):
            n0 = 3 * RATE + round(press * FRAME) + 2000
            length = first if press == presses[0] else RATE // 2
            for n in range(length if hz else 0):
                pcm[2 * (n0 + n) + 1] = round(3000 * math.sin(n * hz * math.tau / RATE))
        with wave.open(str(tmp_path / "cap.wav"), "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(RATE)
            w.writeframes(pcm.tobytes())
        return main([str(tmp_path / "cap.wav"), str(tmp_path / "pad")])

    assert run((300, 500, 700)) == 0
    assert run((300, 0, 700)) == 1
    assert "2 heard, 2 different; not heard: [1]" in capsys.readouterr().out
    assert run((300, 500, 300)) == 1
    assert run((300, 0, 700), 4 * RATE) == 1  # the first still sounds there
    assert "not heard: [1]" in capsys.readouterr().out


def test_the_gate_plays_every_effect_alone() -> None:
    script = (REPO / "saturn/disc/gates/m13_games.pad").read_text()
    assert [len(s) for s in sections(script)] == [16 + 47, 54]
