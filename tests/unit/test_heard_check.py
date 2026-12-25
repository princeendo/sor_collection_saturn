"""heard_check: a song and effects at their ticks are found, a missing one is not."""

import random
import wave
from array import array
from pathlib import Path

from tools.pack import adp
from tools.saturn.audio_gate import RATE, model
from tools.saturn.heard_check import FRAME, main

FIRST = 7 * RATE  # tick 0 in the recording
EVENTS = """3 stop 00
60 song 83
150 voice 0C
360 stop 00
460 key 02
500 song 81
700 voice 0C
705 key 02
890 level 08
920 stop 00
"""


def test_every_sound_asked_for_is_heard(tmp_path: Path) -> None:
    rnd = random.Random(5)
    refs = {}
    for song in ("83", "81"):
        at, wavy = 0.0, []
        for _ in range(7 * adp.RATE):
            at = 0.9 * at + rnd.gauss(0, 1500)
            wavy.append(adp.clamp16(round(at)))
        blob, _ = adp.build(wavy, wavy[::-1], adp.RATE, None)
        (tmp_path / f"S1_{song}.ADP").write_bytes(blob)
        refs[song] = adp.playback(blob, 0)
    (tmp_path / "events").write_text(EVENTS)
    (tmp_path / "late").write_text("tick,frames\n60,4\n700,2\n")

    def run(songs: tuple[str, ...], effects: tuple[int, ...]) -> int:
        def place(tick: int) -> int:
            return FIRST + round((tick + 3 * (tick > 60) + (tick > 700)) * FRAME)

        pcm = array("h", bytes(4 * place(1000)))
        ranges = {"83": (60, 360), "81": (500, 920)}
        for song in songs:
            a, b = place(ranges[song][0]) + round(20 * FRAME), place(ranges[song][1])
            for n in range(a, b):
                g = 0.84 * (10 ** (-3 / 20) if n >= place(890) else 1)
                for c in (0, 1):
                    pcm[2 * n + c] = round(g * model(refs[song][c], n, a))
        for tick in effects:
            for n in range(place(tick), place(tick) + 3000):
                for c in (0, 1):
                    pcm[2 * n + c] = adp.clamp16(
                        pcm[2 * n + c] + rnd.randint(-300, 300)
                    )
        with wave.open(str(tmp_path / "cap.wav"), "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(RATE)
            w.writeframes(pcm.tobytes())
        return main([str(tmp_path / n) for n in ("cap.wav", "events", "late", ".")])

    assert run(("83", "81"), (150, 460, 700, 705)) == 0
    assert run(("83", "81"), (150, 460)) == 1  # two effects are missing
    assert run(("83",), (150, 460, 700, 705)) == 1  # a song is
