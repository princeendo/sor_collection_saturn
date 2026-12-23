"""audio_gate finds a play's start behind an effect in one channel."""

from tools.saturn.audio_gate import RATE, SLOT_STEP, both, find_play


def test_an_effect_in_one_channel_is_not_the_start() -> None:
    quiet = int(0.65 * RATE * SLOT_STEP)
    ref = [0] * quiet + [1000] * 100
    start = RATE
    sound = start + round(quiet / SLOT_STEP)
    left = [0] * sound + [844] * 100
    right = list(left)
    for i in range(start + 400, start + 8000):
        left[i] = 5000
    assert abs(find_play(both(left, right), both(ref, ref), 0) - start) <= 1
    assert abs(find_play(left, ref, 0) - start) > 1000
