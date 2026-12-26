"""heard_check finds songs, seams, samples and effects at their ticks, or misses it."""

import json
import random
import wave
from array import array
from pathlib import Path

import pytest

from tools.pack import adp, sfx_pak
from tools.saturn.audio_gate import RATE, SLOT_STEP, model
from tools.saturn.heard_check import CLIP, FRAME, SAMPLE_GAIN, main

FIRST = 7 * RATE  # tick 0 in the recording
LOOP = (16000, 4 * adp.RATE)
PCM_RATE = 7350
A_STEP = 10 ** (-2 * 0.375 / 20)  # of the fade
EVENTS = """3 stop 00
60 song 83
150 voice 00
360 stop 00
460 key 02
500 song 81
700 voice 00
725 key 02
890 level 02
920 stop 00
"""


def write_wav(path: Path, pcm: array[int]) -> None:
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(pcm.tobytes())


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

    def place(tick: int) -> int:
        return FIRST + round((tick + 3 * (tick > 60) + (tick > 700)) * FRAME)

    start = {
        song: place(t) + round(20 * FRAME) for song, t in (("83", 60), ("81", 500))
    }
    stop = {"83": place(360) - 735, "81": place(920) - 735}
    wrap = start["81"] + round(LOOP[1] / SLOT_STEP)
    assert place(725) < wrap < place(890)  # the key sounds while it goes round
    clean = {}
    for song, ref in refs.items():
        clean[song] = [
            [
                round(
                    0.84 * (A_STEP if n >= place(890) else 1) * model(r, n, start[song])
                )
                for n in range(start[song], stop[song] + 1)
            ]
            for r in ref
        ]

    def run(
        songs: tuple[str, ...] = ("83", "81"),
        samples: tuple[int, ...] = (150, 700),
        keys: tuple[int, ...] = (460, 725),
        noise: int | None = None,
        slip: int = 0,
        clip: int = 0,
        hole: tuple[int, int, int] | None = None,
        burst: tuple[int, int] | None = None,
        gains: tuple[float, float] = (1.0, 1.0),
        music: tuple[float, float] = (1.0, 1.0),
        loud: int = 1500,
        late: int = 0,
    ) -> int:
        """`noise`: this sample's place has another effect; `slip`: 81 loses so many
        samples where it goes round; `hole`: from, to and the channel in which the music
        is silent; `burst`: noise in the music; `gains`: a sample's by channel;
        `music`: the songs'."""
        effects = array("h", bytes(4 * place(1000)))
        for tick in samples:
            for n in range(1500 * RATE // PCM_RATE):
                for c in (0, 1):
                    effects[2 * (place(tick) + n) + c] = round(
                        gains[c] * SAMPLE_GAIN * cry[n * PCM_RATE // RATE]
                    )
        for tick in (*keys, *([] if noise is None else [noise])):
            most, long = (loud, 60000) if tick == 725 else (1500, 6000)
            for n in range(2 * place(tick), 2 * (place(tick) + long)):
                effects[n] = adp.clamp16(effects[n] + rnd.randint(-most, most))
        pcm = array("h", effects)
        for song in songs:
            for c in (0, 1):
                for i, v in enumerate(clean[song][c]):
                    n = start[song] + i
                    if slip and song == "81" and n >= wrap:
                        v = clean[song][c][min(i + slip, len(clean[song][c]) - 1)]
                    if hole and hole[0] <= n < hole[1] and c == hole[2]:
                        v = 0
                    if burst and burst[0] <= n < burst[1]:
                        v += rnd.randint(-3000, 3000)
                    v = round(music[c] * v)
                    pcm[2 * n + c] = adp.clamp16(pcm[2 * n + c] + v)
        if clip:
            for n in range(clip):
                pcm[2 * (place(300) + n)] = CLIP
        write_wav(tmp_path / "cap.wav", pcm)
        write_wav(tmp_path / "effects.wav", array("h", bytes(4 * late)) + effects)
        paths = [str(tmp_path / n) for n in ("cap.wav", "events", "late", ".")]
        return main([*paths, "--effects", str(tmp_path / "effects.wav")])

    assert run() == 0
    out = json.loads(capsys.readouterr().out)
    assert [
        (s["song"], s["seams"], s["seams_under_effects"]) for s in out["songs"]
    ] == [
        ("83", 0, 0),
        ("81", 2, 1),
    ]
    assert (out["samples"], out["keys"], out["keys_from_silence"]) == (2, 2, 1)
    assert run(late=30) == 0  # the second recording began later
    assert run(loud=60) == 0  # an effect may be quiet
    assert run(loud=12) == 1  # but not this quiet
    capsys.readouterr()

    assert run(keys=(460,)) == 1  # an effect is missing
    assert json.loads(capsys.readouterr().out)["effects_low"][0][:2] == [725, "key"]
    assert run(samples=(150,)) == 1  # a sample is missing
    assert run(samples=(150,), noise=700) == 1  # another sound in a sample's place
    assert run(gains=(1, 0)) == 1  # it is in one channel only
    assert run(gains=(0, 1)) == 1
    assert run(gains=(0.4, 0.4)) == 1  # at the wrong level
    assert run(gains=(1.7, 1.7)) == 1
    assert run(songs=("83",)) == 1  # a song is missing
    capsys.readouterr()

    # The music, under the key that sounds: at the seam and away from it.
    for fault in (
        {"slip": 1},
        {"hole": (wrap, wrap + RATE // 100, 0)},
        {"hole": (wrap, wrap + RATE // 100, 1)},
        {"hole": (wrap - 6000, wrap + 600, 0)},
        {"burst": (wrap, wrap + RATE // 10)},
        {"hole": (place(200), stop["83"] + 1, 0)},  # silent from there on
        {"hole": (place(250), place(250) + RATE // 50, 1)},
        {"hole": (place(890) - 300, place(890) + 600, 0)},  # as the fade steps
        {"music": (1, 0.9)},  # the whole song, by channel
        {"music": (0.9, 1)},
        {"music": (0, 1)},
        {"music": (1, 0)},
        {"music": (1.1, 1.1)},
        {"clip": 200},
    ):
        assert run(**fault) == 1, fault
        assert not json.loads(capsys.readouterr().out)["effects_low"]
    assert run(clip=1) == 0  # reported, not a failure
    assert [s["clipped"] for s in json.loads(capsys.readouterr().out)["songs"]] == [
        1,
        0,
    ]


def test_a_silent_stream_keeps_its_sizes(tmp_path: Path) -> None:
    rnd = random.Random(7)
    wavy = [rnd.randint(-9000, 9000) for _ in range(LOOP[1])]
    n = adp.loop_head_bytes(LOOP[0])
    blob, hdr = adp.build(wavy, wavy, adp.RATE, LOOP, (wavy[:n], wavy[:n]))
    (tmp_path / "a" / "AUDIO").mkdir(parents=True)
    (tmp_path / "a" / "AUDIO" / "S1_81.ADP").write_bytes(blob)
    assert main([str(tmp_path / "a"), str(tmp_path / "b"), "--silence"]) == 0
    quiet = (tmp_path / "b" / "AUDIO" / "S1_81.ADP").read_bytes()
    own, _, _ = adp.parse(quiet)
    assert len(quiet) == len(blob)
    assert (own.loop_start, own.loop_end, own.rejoin_sector) == (
        *LOOP,
        hdr.rejoin_sector,
    )
    assert not any(map(any, adp.playback(quiet, 2)))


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

    def run(played: list[tuple[int, int]], right: bool = True) -> int:
        pcm = array("h", bytes(4 * (FIRST + round(500 * FRAME))))
        for tick, kind in played:
            for n in range(500 * RATE // PCM_RATE):
                i = 2 * (FIRST + round(tick * FRAME) + n)
                v = round(SAMPLE_GAIN * kinds[kind][n * PCM_RATE // RATE])
                pcm[i] += v
                pcm[i + 1] += v if right else 0
        write_wav(tmp_path / "cap.wav", pcm)
        near = str(round((FIRST + 100 * FRAME) / RATE + 0.04, 2))
        paths = [str(tmp_path / n) for n in ("cap.wav", "events", "late", ".")]
        return main([*paths, "--synth", near])

    assert run(asked) == 0
    assert json.loads(capsys.readouterr().out)["samples"] == 31
    assert run(asked, right=False) == 1  # nothing on the right
    assert run(drums) == 1  # the effect is missing
    assert run([a for a in asked if a[1] != 1]) == 1  # one kind of drum is missing
