"""Synthetic tests for the Streets of Rage Z80 DAC driver model."""

from __future__ import annotations

import struct

from tools.z80.sor1_dac import (
    TABLE_BASE,
    DacState,
    DacWrite,
    decode,
    decode_writes,
    period_t,
    write_times_t,
)


def _zram(index: int, sample: bytes, delay: int = 1) -> bytes:
    ram = bytearray(0x2000)
    ptr = 0x0400
    struct.pack_into("<HHB", ram, TABLE_BASE + 5 * index, ptr, len(sample), delay)
    ram[ptr : ptr + len(sample)] = sample
    return bytes(ram)


def _table(repeat: int) -> bytes:
    # table[0] is the zero-nibble repeat count; table[n] the delta for nibble n.
    deltas = [1, 2, 3, 4, 5, 6, 7, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF, 0x10]
    return bytes([repeat, *deltas])


def test_nonzero_nibbles_add_deltas_high_first() -> None:
    ram = _zram(1, _table(2) + bytes([0x12, 0x8F]))
    assert decode(ram, 1, DacState(0)) == [0x81, 0x83, 0x7C, 0x8C]


def test_zero_nibble_repeats_last_delta() -> None:
    ram = _zram(0, _table(3) + bytes([0x20, 0x01]))
    writes = decode_writes(ram, 0, DacState(0))
    assert [w.value for w in writes] == [0x82, 0x84, 0x86, 0x88, 0x8A, 0x8C, 0x8E, 0x8F]
    paths = ["H", "L0f", "L0r", "L0r", "H0f", "H0r", "H0r", "L"]
    assert [w.path for w in writes] == paths


def test_zero_repeat_count_wraps_to_256_and_state_persists() -> None:
    ram = _zram(2, _table(0) + bytes([0x00]))
    state = DacState(1)
    values = decode(ram, 2, state)
    assert len(values) == 512
    assert values[-1] == (0x80 + 512) & 0xFF
    assert state.last_delta == 1


def test_empty_entry_plays_nothing() -> None:
    assert decode(_zram(4, b""), 4, DacState(0)) == []


def test_periods_follow_measured_paths() -> None:
    assert period_t("H", "L", 1) == 207
    assert period_t("L", "H", 4) == 290
    assert period_t("L0f", "L0r", 4) == 271
    assert period_t("H0f", "L", 1) == period_t("H0r", "L", 1) == 231
    writes = [DacWrite(0, "H"), DacWrite(0, "L"), DacWrite(0, "H")]
    assert write_times_t(writes, 1) == [0, 207, 458]
