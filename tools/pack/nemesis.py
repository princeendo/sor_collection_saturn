"""Clean-room Mega Drive Nemesis tile decompressor (M3.1a).

Nemesis is the compressed tile format used throughout *Streets of Rage 1*.
A stream starts with a big-endian 16-bit header whose top bit selects XOR
row encoding and whose lower 15 bits hold the tile count (each tile is 8 rows
of 8 4-bit pixels, 32 bytes unpacked). Next comes a byte-oriented Huffman
code table terminated by ``0xFF``, followed by an MSB-first bitstream where
``0b111111`` introduces an inline 3-bit run length (1..8) and 4-bit pixel.

    out, packed_bytes = nemesis.unpack(rom, offset)
"""

from __future__ import annotations

import struct

ROW_NIBBLES = 8
TILE_ROWS = 8
INLINE_ESCAPE = 0x3F
TABLE_END = 0xFF
PALETTE_FLAG = 0x80
MAX_CODE_LEN = 8
PREFIX_SIZE = 1 << MAX_CODE_LEN

CodeEntry = tuple[int, int, int]  # (code_len, run_len, pixel)


class NemesisError(ValueError):
    """Malformed or truncated Nemesis stream."""


def _read_table(rom: bytes, pos: int) -> tuple[list[CodeEntry | None], int]:
    """Parse the Nemesis prefix code table starting at ``pos``."""
    table: list[CodeEntry | None] = [None] * PREFIX_SIZE
    palette = 0
    while True:
        if pos >= len(rom):
            raise NemesisError("unterminated Nemesis code table")
        b = rom[pos]
        pos += 1
        if b == TABLE_END:
            return table, pos
        if b & PALETTE_FLAG:
            palette = b & 0x0F
            continue
        run_len = ((b >> 4) & 0x07) + 1
        code_len = b & 0x0F
        if code_len == 0 or code_len > MAX_CODE_LEN:
            raise NemesisError(f"invalid Nemesis code length {code_len}")
        if pos >= len(rom):
            raise NemesisError("truncated Nemesis code table entry")
        code = rom[pos]
        pos += 1
        if code >= (1 << code_len):
            raise NemesisError(
                f"Nemesis code 0x{code:02X} does not fit in {code_len} bits"
            )
        shift = MAX_CODE_LEN - code_len
        base = code << shift
        span = 1 << shift
        entry: CodeEntry = (code_len, run_len, palette)
        for i in range(base, base + span):
            table[i] = entry


def code_table(rom: bytes, offset: int) -> bytes:
    """The packed code table of the stream at ``offset``, with its ``0xFF``."""
    return rom[offset + 2 : _read_table(rom, offset + 2)[1]]


def unpack(rom: bytes, offset: int) -> tuple[bytes, int]:
    """Decompress a Nemesis stream at ``offset`` in ``rom``.

    Returns ``(decompressed_bytes, consumed_input_bytes)``.
    """
    if offset < 0 or offset + 2 > len(rom):
        raise NemesisError(f"offset {offset} out of range for {len(rom)}-byte buffer")

    (header,) = struct.unpack_from(">H", rom, offset)
    xor_mode = bool(header & 0x8000)
    tile_count = header & 0x7FFF

    table, pos = _read_table(rom, offset + 2)
    if tile_count == 0:
        return b"", pos - offset

    total_rows = tile_count * TILE_ROWS
    out = bytearray()
    out_capacity = total_rows * 4
    bit_buf = 0
    bit_cnt = 0
    row = 0
    prev_row = 0
    nibbles = 0
    rows_done = 0

    def refill(needed: int) -> None:
        nonlocal bit_buf, bit_cnt, pos
        while bit_cnt < needed and pos < len(rom):
            bit_buf = (bit_buf << 8) | rom[pos]
            pos += 1
            bit_cnt += 8

    while rows_done < total_rows:
        refill(6)
        if bit_cnt == 0:
            raise NemesisError("truncated Nemesis bitstream")
        is_escape = (
            bit_cnt >= 6 and ((bit_buf >> (bit_cnt - 6)) & 0x3F) == INLINE_ESCAPE
        )
        if is_escape:
            bit_cnt -= 6
            bit_buf &= (1 << bit_cnt) - 1
            refill(7)
            if bit_cnt < 7:
                raise NemesisError("truncated Nemesis inline escape")
            inline = (bit_buf >> (bit_cnt - 7)) & 0x7F
            bit_cnt -= 7
            bit_buf &= (1 << bit_cnt) - 1
            run_len = ((inline >> 4) & 0x07) + 1
            pixel = inline & 0x0F
        else:
            refill(MAX_CODE_LEN)
            if bit_cnt >= MAX_CODE_LEN:
                idx = (bit_buf >> (bit_cnt - MAX_CODE_LEN)) & 0xFF
            else:
                idx = (bit_buf << (MAX_CODE_LEN - bit_cnt)) & 0xFF
            entry = table[idx]
            if entry is None or entry[0] > bit_cnt:
                raise NemesisError(
                    f"unmapped Nemesis code or truncated bitstream at 0x{pos:X}"
                )
            code_len, run_len, pixel = entry
            bit_cnt -= code_len
            bit_buf &= (1 << bit_cnt) - 1

        for _ in range(run_len):
            if rows_done >= total_rows:
                raise NemesisError("Nemesis run overflows declared tile count")
            row = (row << 4) | pixel
            nibbles += 1
            if nibbles == ROW_NIBBLES:
                if xor_mode:
                    row ^= prev_row
                    prev_row = row
                out.extend(struct.pack(">I", row))
                rows_done += 1
                row = 0
                nibbles = 0

    if len(out) != out_capacity:
        raise NemesisError("unexpected Nemesis output length")
    packed_bytes = (pos - (bit_cnt // 8)) - offset
    return bytes(out), packed_bytes
