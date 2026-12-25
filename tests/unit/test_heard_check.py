"""heard_check finds songs, seams, samples and effects at their ticks, or misses it."""

import json
import random
import wave
from array import array
from pathlib import Path

import pytest

from tools.pack import adp, sfx_pak
from tools.saturn.audio_gate import RATE, model
from tools.saturn.heard_check import CLIP, FRAME, SAMPLE_GAIN, main

FIRST = 7 * RATE  # tick 0 in the recording
LOOP = (16000, 4 * adp.RATE)
PCM_RATE = 7350
EVENTS = """3 stop 00
60 song 83
150 voice 00
360 stop 00
460 key 02
500 song 81
700 voice 00
705 key 02
890 level 08
920 stop 00
"""


def test_every_sound_asked_for_is_heard(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    rnd = random.Random(5)
    (tmp_path / "AUDIO").mkdir()
    (tmp_path / "SOR1").mkdir()
    refs = {}
    for song, seconds in (("83", 7), ("81", 4)):
        at, wavy = 0.0, []
        for _ in range(seconds * adp.RATE):
            at = 0.9 * at + rnd.gauss(0, 1500)
            wavy.append(adp.clamp16(round(at)))
        right, loop, head = wavy[::-1], None, None
        if song == "81":
            n = adp.loop_head_bytes(LOOP[0])
            loop, head = LOOP, (wavy[LOOP[0] :][:n], right[LOOP[0] :][:n])
        blob, _ = adp.build(wavy, right, adp.RATE, loop, head)
        (tmp_path / "AUDIO" / f"S1_{song}.ADP").write_bytes(blob)
        refs[song] = adp.playback(blob, 1)
    cry = [rnd.randint(-100, 100) for _ in range(1500)]
    (tmp_path / "SOR1" / "SFX.PAK").write_bytes(
        sfx_pak.build([sfx_pak.Sfx(bytes(v & 0xFF for v in cry), PCM_RATE, 0, 5)])
    )
    (tmp_path / "events").write_text(EVENTS)
    (tmp_path / "late").write_text("tick,frames\n60,4\n700,2\n")

    def run(
        songs: tuple[str, ...] = ("83", "81"),
        samples: tuple[int, ...] = (150, 700),
        keys: tuple[int, ...] = (460, 705),
        noise: int | None = None,
        slip: int = 0,
        clip: bool = False,
    ) -> int:
        """`noise`: this sample's place has another effect; `slip`: 81 loses so many
        samples where it goes round."""

        def place(tick: int) -> int:
            return FIRST + round((tick + 3 * (tick > 60) + (tick > 700)) * FRAME)

        pcm = array("h", bytes(4 * place(1000)))
        ranges = {"83": (60, 360), "81": (500, 920)}
        for song in songs:
            a, b = place(ranges[song][0]) + round(20 * FRAME), place(ranges[song][1])
            for n in range(a, b):
                g = 0.84 * (10 ** (-3 / 20) if n >= place(890) else 1)
                late = slip if song == "81" and n > a + 4 * RATE else 0
                for c in (0, 1):
                    pcm[2 * n + c] = round(g * model(refs[song][c], n + late, a))
        for tick in samples:
            for n in range(1500 * RATE // PCM_RATE):
                for c in (0, 1):
                    i = 2 * (place(tick) + n) + c
                    pcm[i] = adp.clamp16(
                        pcm[i] + round(SAMPLE_GAIN * cry[n * PCM_RATE // RATE])
                    )
        for tick in (*keys, *([] if noise is None else [noise])):
            for n in range(place(tick), place(tick) + 3000):
                for c in (0, 1):
                    pcm[2 * n + c] = adp.clamp16(
                        pcm[2 * n + c] + rnd.randint(-1500, 1500)
                    )
        if clip:
            pcm[2 * place(300)] = CLIP
        with wave.open(str(tmp_path / "cap.wav"), "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(RATE)
            w.writeframes(pcm.tobytes())
        return main([str(tmp_path / n) for n in ("cap.wav", "events", "late", ".")])

    assert run() == 0
    out = json.loads(capsys.readouterr().out)
    assert [s[:2] for s in out["seams"]] == [[500, "81"]] * 2
    assert (out["samples"], out["keys"], out["clipped_samples"]) == (2, 2, {})
    assert run(keys=(460,), samples=(150,)) == 1  # two effects are missing
    assert run(samples=(150,), noise=700) == 1  # another sound in a sample's place
    assert run(songs=("83",)) == 1  # a song is missing
    assert run(slip=1) == 1  # one sample is lost at the seam
    capsys.readouterr()
    assert run(clip=True) == 0  # reported, not a failure
    assert json.loads(capsys.readouterr().out)["clipped_samples"] == {"83": 1}


def test_synthesized_drums_and_effects(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    rnd = random.Random(6)
    (tmp_path / "SOR1").mkdir()
    kinds = [[rnd.randint(-100, 100) for _ in range(500)] for _ in range(5)]
    packed = [sfx_pak.Sfx(bytes(v & 0xFF for v in k), PCM_RATE, 0, 5) for k in kinds]
    (tmp_path / "SOR1" / "SFX.PAK").write_bytes(sfx_pak.build(packed))
    drums = [(100 + 7 * n, n % 3 % 2) for n in range(30)]
    asked = [*drums, (400, 4)]
    text = "".join(f"{t} sample {k:02X}\n" for t, k in asked)
    (tmp_path / "events").write_text(text)
    (tmp_path / "late").write_text("tick,frames\n")

    def run(played: list[tuple[int, int]]) -> int:
        pcm = array("h", bytes(4 * (FIRST + round(500 * FRAME))))
        for tick, kind in played:
            for n in range(500 * RATE // PCM_RATE):
                i = 2 * (FIRST + round(tick * FRAME) + n)
                pcm[i] += round(SAMPLE_GAIN * kinds[kind][n * PCM_RATE // RATE])
        with wave.open(str(tmp_path / "cap.wav"), "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(RATE)
            w.writeframes(pcm.tobytes())
        near = str(round((FIRST + 100 * FRAME) / RATE + 0.04, 2))
        paths = [str(tmp_path / n) for n in ("cap.wav", "events", "late", ".")]
        return main([*paths, "--synth", near])

    assert run(asked) == 0
    assert json.loads(capsys.readouterr().out)["samples"] == 31
    assert run(drums) == 1  # the effect is missing
    assert run([a for a in asked if a[1] != 1]) == 1  # one kind of drum is missing
