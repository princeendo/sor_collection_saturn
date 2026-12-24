"""What sor1_picture_check.py accepts as a held tick's recording."""

from tools.saturn.picture_compare import Image
from tools.saturn.sor1_picture_check import judge


def _host(*lit: int) -> Image:
    rgb = bytearray(4 * 2 * 3)
    for i in lit:
        rgb[3 * i] = 255
    return 4, 2, bytes(rgb)


def _saturn(*lit: int) -> Image:
    """The host's 4 x 2 dots, 8 lines down."""
    _, _, rgb = _host(*lit)
    return 4, 10, bytes(4 * 8 * 3) + rgb


SMOOTH, ORIGINAL = _host(1, 2), _host(1)


def test_both_modes_seen() -> None:
    frames = [_saturn(1, 2)] * 30 + [_saturn(1)] * 30
    text, ok = judge(SMOOTH, ORIGINAL, frames)
    assert ok, text
    assert "different" in text


def test_one_mode_missing() -> None:
    assert not judge(SMOOTH, ORIGINAL, [_saturn(1, 2)] * 60)[1]


def test_a_frame_that_is_neither() -> None:
    frames = [_saturn(1, 2)] * 30 + [_saturn(1)] * 30 + [_saturn(3)]
    text, ok = judge(SMOOTH, ORIGINAL, frames)
    assert not ok
    assert "1 frames are neither" in text


def test_too_few_frames() -> None:
    assert not judge(SMOOTH, ORIGINAL, [_saturn(1, 2), _saturn(1)])[1]
    assert not judge(SMOOTH, ORIGINAL, [])[1]
