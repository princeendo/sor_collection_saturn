"""Tests for reading the video digest from a save state's High WRAM."""

import struct

from tools.saturn.bench_vseq import bus_order, find_vseq


def test_bus_order_swaps_each_16_bit_word() -> None:
    assert bus_order(bytes([0x53, 0x09, 0xF6, 0x0C])) == bytes([0x09, 0x53, 0x0C, 0xF6])


def test_find_vseq_reads_the_word_after_frames_and_digest() -> None:
    memory = (
        b"\0" * 6
        + struct.pack(">III", 21180, 0x09530CF6, 0)
        + b"\1" * 3
        + struct.pack(">III", 21180, 0x09530CF6, 0xD3B6AC3D)
        + b"\0" * 4
    )
    assert find_vseq(memory, 21180, 0x09530CF6) == [0, 0xD3B6AC3D]


def test_find_vseq_ignores_a_pair_at_the_end() -> None:
    memory = b"\0" * 4 + struct.pack(">II", 5, 7) + b"\0\0"
    assert find_vseq(memory, 5, 7) == []


def test_find_vseq_from_little_endian_state_words() -> None:
    bus = struct.pack(">III", 100, 0xAABBCCDD, 0x11223344)
    state_words = bus_order(bus)  # the swap is its own inverse
    assert find_vseq(bus_order(state_words), 100, 0xAABBCCDD) == [0x11223344]
