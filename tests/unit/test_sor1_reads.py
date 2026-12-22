"""SoR1's pack read check (tools/pack/sor1_reads.py)."""

import pytest

from tools.pack import spak
from tools.pack.sor1_reads import DMA, LZ, READ, flags, held, outside, with_read_ahead

ROM = bytes(range(32))


def test_reads_outside_the_packs_are_found() -> None:
    core = spak.build(spak.KIND_CORE, 0, [spak.Entry(0, 16, ROM[:16])])
    data = held(ROM, [core], True)
    used = bytearray(64)  # two contexts
    used[4], used[20], used[32 + 24], used[28] = READ, READ, DMA, LZ
    assert outside(flags(bytes(used), 32), READ | DMA, data) == [20, 24]


def test_a_pack_that_differs_from_the_cartridge_is_refused() -> None:
    core = spak.build(spak.KIND_CORE, 0, [spak.Entry(0, 16, bytes(16))])
    with pytest.raises(ValueError, match="not the cartridge"):
        held(ROM, [core], True)


def test_an_unpacker_may_read_two_bytes_ahead_only() -> None:
    assert list(with_read_ahead(bytearray([1, 0, 0, 0]))) == [1, 1, 1, 0]
