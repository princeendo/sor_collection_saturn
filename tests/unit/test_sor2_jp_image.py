"""tools/pack/sor2_jp_image.py on a synthetic pair of cartridges."""

from __future__ import annotations

import random

import pytest

from tools.pack import sor2_jp_image

LAYOUT: dict[str, list[dict[str, object]]] = {"stages": []}


def _carts() -> tuple[bytearray, bytearray]:
    rnd = random.Random(7)
    us = bytearray(rnd.getrandbits(8) for _ in range(0x28000))
    us[0x2000:0x2004] = (0x26000).to_bytes(4, "big")  # a code-area pointer to data
    us[0x26100:0x26104] = (0x27000).to_bytes(4, "big")  # a data pointer to data
    jp = (
        us[:0x1000] + bytearray(b"\x4e\x71" * 4) + us[0x1000:]
    )  # 8 bytes of code inserted
    for at, value in ((0x2008, 0x26008), (0x26108, 0x27008)):
        jp[at : at + 4] = value.to_bytes(4, "big")
    return us, jp


def test_moved_code_and_pointers_give_back_the_usa_cartridge() -> None:
    us, jp = _carts()
    img, info = sor2_jp_image.build_image(bytes(us), bytes(jp), LAYOUT)
    assert img == bytes(us)
    assert info["pointers_restored"] >= 2 and info["bytes_differing_from_usa"] == 0


def test_a_real_data_change_stays_at_its_usa_address() -> None:
    us, jp = _carts()
    jp[0x26208:0x2620C] = b"SAMY"  # USA 0x26200, moved by 8
    img, info = sor2_jp_image.build_image(bytes(us), bytes(jp), LAYOUT)
    assert img[0x26200:0x26204] == b"SAMY"
    assert info["bytes_differing_from_usa"] == 4


def test_dma_register_words_give_back_the_usa_source() -> None:
    us, jp = _carts()
    src = 0x26600 >> 1
    us[0x27200:0x27206] = bytes(
        [0x95, src & 0xFF, 0x96, src >> 8 & 0xFF, 0x97, src >> 16]
    )
    moved = (0x26600 + 8) >> 1
    jp[0x27208:0x2720E] = bytes(
        [0x95, moved & 0xFF, 0x96, moved >> 8 & 0xFF, 0x97, moved >> 16]
    )
    img, _ = sor2_jp_image.build_image(bytes(us), bytes(jp), LAYOUT)
    assert img[0x27200:0x27206] == us[0x27200:0x27206]


def test_redrawn_art_moves_past_the_end() -> None:
    us, jp = _carts()
    table = 0x27400
    for k, src in enumerate(
        (0x26A00, 0x26A80, 0x26B00, 0x26B80)
    ):  # a table of four blocks
        w = src >> 1
        us[table + 6 * k : table + 6 * k + 6] = bytes(
            [0x95, w & 0xFF, 0x96, w >> 8 & 0xFF, 0x97, w >> 16]
        )
        w = (src + 8) >> 1
        jp[table + 8 + 6 * k : table + 8 + 6 * k + 6] = bytes(
            [0x95, w & 0xFF, 0x96, w >> 8 & 0xFF, 0x97, w >> 16]
        )
    w = 0x27800 >> 1  # block 1 redrawn elsewhere, with no USA place
    jp[table + 8 + 6 + 1 : table + 8 + 12 : 2] = bytes(
        [w & 0xFF, w >> 8 & 0xFF, w >> 16]
    )
    jp[0x27800:0x27880] = b"\x5a" * 0x80
    img, info = sor2_jp_image.build_image(bytes(us), bytes(jp), LAYOUT)
    ((new, b, n, word),) = info["moved"]
    assert (b, n, word) == (0x27800, 0x100, table + 6) and new == len(
        us
    )  # n: the table's longest block
    assert (
        img[new : new + n] == jp[b : b + n]
        and sor2_jp_image.dma_source(img, word) == new
    )


def test_a_changed_record_moves_past_the_end() -> None:
    us, jp = _carts()
    us[0x27500:0x27504] = (0x26C00).to_bytes(4, "big")  # an unmoved neighbour
    jp[0x27508:0x2750C] = (0x26C08).to_bytes(4, "big")
    us[0x27504:0x27508] = (0x26C40).to_bytes(4, "big")  # its record shrank in JP/EU
    jp[0x2750C:0x27510] = (0x26C30).to_bytes(4, "big")
    jp[0x26C30:0x26C40] = b"\xa5" * 16
    img, info = sor2_jp_image.build_image(bytes(us), bytes(jp), LAYOUT)
    ((new, b, n, word),) = info["moved_data"]
    assert (b, word) == (0x26C30, 0x27504) and img[new : new + n] == jp[b : b + n]
    assert int.from_bytes(img[0x27504:0x27508], "big") == new


def test_a_same_address_object_keeps_shift_0() -> None:
    us, jp = _carts()
    table = sor2_jp_image.shift_table(bytes(us), bytes(jp), same=[(0x26000, 0x100)])
    shift = dict(table)
    assert shift[0x26000] == 0 and shift[0x26100] == 8
    assert not any(0x26000 < a < 0x26100 for a, _ in table)


def test_the_recipe_rebuilds_the_image_from_the_jpeu_cartridge_alone() -> None:
    us, jp = _carts()
    jp[0x26208:0x2620C] = b"SAMY"
    img, info = sor2_jp_image.build_image(bytes(us), bytes(jp), LAYOUT)
    recipe = sor2_jp_image.write_recipe(bytes(jp), img, info, [])
    assert sor2_jp_image.from_recipe(bytes(jp), recipe) == img
    # its literals are the restored addresses only, no other cartridge bytes
    assert all(
        a in info["restored"]
        for a, h in recipe["literals"]
        for a in range(a, a + len(h) // 2)
    )
    with pytest.raises(ValueError):
        sor2_jp_image.from_recipe(bytes(us), recipe)


def test_the_recipe_refuses_bytes_that_are_not_addresses() -> None:
    us, jp = _carts()
    img, info = sor2_jp_image.build_image(bytes(us), bytes(jp), LAYOUT)
    bad = bytearray(img)
    bad[0x26300] ^= 0xFF
    with pytest.raises(ValueError, match="neither"):
        sor2_jp_image.write_recipe(bytes(jp), bytes(bad), info, [])
