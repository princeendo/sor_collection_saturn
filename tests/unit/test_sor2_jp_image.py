"""tools/pack/sor2_jp_image.py on a synthetic pair of cartridges."""

from __future__ import annotations

import random

from tools.pack import sor2_jp_image

LAYOUT = {"stages": []}


def _carts() -> tuple[bytearray, bytearray]:
    rnd = random.Random(7)
    us = bytearray(rnd.getrandbits(8) for _ in range(0x28000))
    us[0x2000:0x2004] = (0x26000).to_bytes(4, "big")  # a code-area pointer to data
    us[0x26100:0x26104] = (0x27000).to_bytes(4, "big")  # a data pointer to data
    jp = us[:0x1000] + bytearray(b"\x4e\x71" * 4) + us[0x1000:]  # 8 bytes of code inserted
    for at, value in ((0x2008, 0x26008), (0x26108, 0x27008)):
        jp[at:at + 4] = value.to_bytes(4, "big")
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
