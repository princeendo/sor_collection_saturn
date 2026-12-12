"""Picture comparison of a host Genesis frame and a Saturn capture (EXP-0097)."""

from __future__ import annotations

from tools.saturn.picture_compare import (
    HOST_LUT,
    K_3TO5,
    compare,
    find_offset,
    host_level,
    saturn_level,
)

W, H = 320, 224


def _host_image() -> tuple[int, int, bytes]:
    """A 320x224 host frame whose pixels use all eight Genesis levels."""
    rgb = bytearray()
    for y in range(H):
        for x in range(W):
            rgb += bytes((HOST_LUT[x % 8], HOST_LUT[y % 8], HOST_LUT[(x + y) % 8]))
    return W, H, bytes(rgb)


def _as_saturn(
    host: tuple[int, int, bytes], sw: int, sh: int, ox: int, oy: int
) -> bytearray:
    """The host frame as Mednafen would show it: 5-bit levels expanded to 8
    bits, placed at (ox, oy) in a larger black frame."""
    hw, hh, hrgb = host
    out = bytearray(3 * sw * sh)
    for y in range(hh):
        for x in range(hw):
            for c in range(3):
                five = K_3TO5[HOST_LUT.index(hrgb[3 * (y * hw + x) + c])]
                out[3 * ((y + oy) * sw + x + ox) + c] = (five << 3) | (five >> 2)
    return out


def test_levels_match_for_each_genesis_level() -> None:
    for i in range(8):
        five = K_3TO5[i]
        assert host_level(HOST_LUT[i]) == saturn_level((five << 3) | (five >> 2))


def test_compare_counts_one_changed_pixel() -> None:
    host = _host_image()
    sat = _as_saturn(host, 352, 240, 16, 8)
    at = 3 * ((8 + 100) * 352 + 16 + 200)
    sat[at] ^= 0x80
    assert compare(host, (352, 240, bytes(sat)), (16, 8)) == 1


def test_find_offset_recovers_16_8() -> None:
    host = _host_image()
    sat = _as_saturn(host, 352, 240, 16, 8)
    assert find_offset(host, (352, 240, bytes(sat))) == (16, 8)
