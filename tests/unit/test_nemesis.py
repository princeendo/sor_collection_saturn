"""Synthetic unit tests for Nemesis decompression and unbanked SoR1 DAC (M3.1a)."""

from __future__ import annotations

import struct

import pytest

from tools.pack import nemesis, sor2_dac


class _BitWriter:
    def __init__(self) -> None:
        self._buf = bytearray()
        self._cur = 0
        self._bits = 0

    def write(self, value: int, length: int) -> None:
        for shift in range(length - 1, -1, -1):
            self._cur = (self._cur << 1) | ((value >> shift) & 1)
            self._bits += 1
            if self._bits == 8:
                self._buf.append(self._cur)
                self._cur = 0
                self._bits = 0

    def finish(self) -> bytes:
        if self._bits:
            self._buf.append(self._cur << (8 - self._bits))
            self._cur = 0
            self._bits = 0
        return bytes(self._buf)


def _build_stream(
    tile_count: int,
    table_ops: bytes,
    runs: list[tuple[int, int]],
    *,
    xor_mode: bool = False,
    codes: dict[tuple[int, int], tuple[int, int]] | None = None,
) -> bytes:
    """Build a synthetic Nemesis stream from (run_len, pixel) pairs."""
    header = (0x8000 if xor_mode else 0) | tile_count
    bw = _BitWriter()
    code_map = codes or {}
    for run_len, pixel in runs:
        if (run_len, pixel) in code_map:
            code, length = code_map[(run_len, pixel)]
            bw.write(code, length)
        else:
            bw.write(nemesis.INLINE_ESCAPE, 6)
            bw.write(run_len - 1, 3)
            bw.write(pixel, 4)
    return struct.pack(">H", header) + table_ops + b"\xff" + bw.finish()


def test_nemesis_normal_mode_multi_tile_and_varying_lengths() -> None:
    # palette 0: run 8 -> code 0 (1 bit); palette 5: run 4 -> code 10 (2 bits);
    # palette 0xA: run 2 -> code 11011010 (8 bits)
    table = bytes(
        [
            0x80,
            0x71,
            0x00,
            0x85,
            0x32,
            0x02,
            0x8A,
            0x18,
            0xDA,
        ]
    )
    codes = {(8, 0): (0b0, 1), (4, 5): (0b10, 2), (2, 0xA): (0xDA, 8)}
    tile0_rows = [
        0x00000000,
        0x55555555,
        0xAAAAAAAA,
        0x00000000,
        0x5555AAAA,
        0x00000000,
        0x00000000,
        0x55555555,
    ]
    tile1_rows = [
        0xAAAAAAAA,
        0x00000000,
        0x00000000,
        0x55555555,
        0x00000000,
        0x00000000,
        0x55555555,
        0x00000000,
    ]
    runs = [
        (8, 0),
        (4, 5),
        (4, 5),
        (2, 0xA),
        (2, 0xA),
        (2, 0xA),
        (2, 0xA),
        (8, 0),
        (4, 5),
        (2, 0xA),
        (2, 0xA),
        (8, 0),
        (8, 0),
        (4, 5),
        (4, 5),
        # tile 1
        (2, 0xA),
        (2, 0xA),
        (2, 0xA),
        (2, 0xA),
        (8, 0),
        (8, 0),
        (4, 5),
        (4, 5),
        (8, 0),
        (8, 0),
        (4, 5),
        (4, 5),
        (8, 0),
    ]
    stream = _build_stream(2, table, runs, codes=codes)
    prefix = b"\xee" * 7
    suffix = b"\xdd" * 5
    out, consumed = nemesis.unpack(prefix + stream + suffix, 7)
    expected = b"".join(struct.pack(">I", r) for r in tile0_rows + tile1_rows)
    assert out == expected
    assert consumed == len(stream)


def test_nemesis_xor_mode_across_rows_and_tiles() -> None:
    # Two identical delta rows in XOR mode produce 0x11111111, then 0x00000000.
    table = bytes([0x81, 0x71, 0x00, 0x80, 0x72, 0x02])
    codes = {(8, 1): (0b0, 1), (8, 0): (0b10, 2)}
    deltas = [(8, 1)] + [(8, 0)] * 7 + [(8, 1)] + [(8, 0)] * 7
    stream = _build_stream(2, table, deltas, xor_mode=True, codes=codes)
    out, consumed = nemesis.unpack(stream, 0)
    expected_rows = [0x11111111] * 8 + [0x00000000] * 8
    assert out == b"".join(struct.pack(">I", r) for r in expected_rows)
    assert consumed == len(stream)


def test_nemesis_inline_escape_mixed_with_huffman_and_short_eof() -> None:
    table = bytes([0x83, 0x71, 0x00])  # run 8 of pixel 3 -> single 0 bit
    codes = {(8, 3): (0b0, 1)}
    # End on a 1-bit Huffman code so fewer than 6 bits remain in the final byte.
    runs = [(4, 0xC), (4, 0x9), (8, 3), (8, 3), (8, 3), (8, 3), (8, 3), (8, 3), (8, 3)]
    stream = _build_stream(1, table, runs, codes=codes)
    out, consumed = nemesis.unpack(stream, 0)
    expected_rows = [0xCCCC9999] + [0x33333333] * 7
    assert out == b"".join(struct.pack(">I", r) for r in expected_rows)
    assert consumed == len(stream)


def test_nemesis_run_spanning_row_boundary() -> None:
    runs = [(5, 0x1), (6, 0x2), (5, 0x3)] + [(8, 0x0)] * 6
    stream = _build_stream(1, b"", runs)
    out, consumed = nemesis.unpack(stream, 0)
    expected_rows = [0x11111222, 0x22233333] + [0x00000000] * 6
    assert out == b"".join(struct.pack(">I", r) for r in expected_rows)
    assert consumed == len(stream)


def test_nemesis_zero_tiles() -> None:
    rom = b"\xaa" * 3 + struct.pack(">H", 0) + b"\x80\x71\x00\xff" + b"\xbb"
    out, consumed = nemesis.unpack(rom, 3)
    assert out == b""
    assert consumed == 6


@pytest.mark.parametrize(
    ("rom", "offset"),
    [
        (b"\x00\x01", -1),  # negative offset
        (b"\x00", 0),  # header truncated
        (struct.pack(">H", 1) + b"\x80\x71\x00", 0),  # missing 0xFF terminator
        (struct.pack(">H", 1) + b"\x00\x00\xff\x00", 0),  # code_len == 0
        (struct.pack(">H", 1) + b"\x09\x00\xff\x00", 0),  # code_len > 8
        (struct.pack(">H", 1) + b"\x02\x04\xff\x00", 0),  # code doesn't fit in code_len
        (struct.pack(">H", 1) + b"\x71\xff", 0),  # truncated code entry
        (struct.pack(">H", 1) + b"\x80\x72\x02\xff\x00", 0),  # unmapped code 00
        (struct.pack(">H", 2) + b"\x80\x71\x00\xff\x00", 0),  # truncated bitstream
        (struct.pack(">H", 1) + b"\x80\x71\x00\xff\xfc", 0),  # truncated inline escape
        # Inline run overflowing the last row of a 1-tile (64-nibble) declaration:
        # 7 runs of 8 nibbles (0 bits) + 1 run of 4 (inline) + 1 run of 5 (inline).
        (
            _build_stream(
                1,
                b"\x80\x71\x00",
                [(8, 0)] * 7 + [(4, 1), (5, 2)],
                codes={(8, 0): (0b0, 1)},
            ),
            0,
        ),
    ],
)
def test_nemesis_error_paths(rom: bytes, offset: int) -> None:
    with pytest.raises(nemesis.NemesisError):
        nemesis.unpack(rom, offset)


def test_sor1_unbanked_019b_dac_lookup() -> None:
    """SoR1's Z80 driver has no LD IY pattern, so lookup defaults to $019B (D-022)."""
    zram = bytearray(0x2000)
    # Populate 9 unbanked sample entries ($81..$89) at $019B..$01C7.
    for i in range(9):
        ptr = 0x0500 + i * 32
        length = 20
        delay = 1 + i
        struct.pack_into("<HHB", zram, 0x019B + i * 5, ptr, length, delay)
        zram[ptr : ptr + length] = bytes([0x01] * 16 + [0x12, 0x34, 0x56, 0x78])

    # Requests $81..$89 resolve cleanly from Z80 RAM without ROM banking.
    for i in range(9):
        play = sor2_dac.lookup(bytes(zram), b"", 0x81 + i)
        assert play is not None
        assert play.request == 0x81 + i
        assert play.rom is None
        assert play.zaddr == 0x0500 + i * 32
        assert play.length == 20
        assert play.delay == 1 + i

    # Stop request (< $81) returns None.
    assert sor2_dac.lookup(bytes(zram), b"", 0x80) is None
