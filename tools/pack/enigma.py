"""Clean-room Enigma decompressor (M3.1b-census).

*Streets of Rage 1* unpacks VDP plane maps with it at $0082D6. The caller
passes a pattern name that is added to every word (D0 in the game).
*Streets of Rage 3* has maps with an index of 0 bits. For these its routine takes the
mask from the word before its mask table (``mask0``) and lays it over bits it has
already used (M4.1a, ``research/m4.1a-probes/enigma_index0.py``).

    out, packed_bytes = enigma.unpack(rom, offset, base, mask0)
"""

from __future__ import annotations

import struct

FLAG_BITS = (0x8000, 0x4000, 0x2000, 0x1000, 0x0800)


class EnigmaError(ValueError):
    """Malformed or truncated Enigma stream."""


def unpack(rom: bytes, offset: int, base: int = 0, mask0: int = 0) -> tuple[bytes, int]:
    """Decompress the stream at ``offset``; returns (output, packed size)."""
    if offset < 0 or offset + 6 > len(rom):
        raise EnigmaError(f"offset {offset} out of range")
    index_bits, flags, step, fixed = struct.unpack_from(">BBHH", rom, offset)
    step += base
    fixed += base
    end = len(rom) * 8
    pos = (offset + 6) * 8

    def take(count: int) -> int:
        nonlocal pos
        if pos + count > end:
            raise EnigmaError("truncated Enigma stream")
        value = 0
        for _ in range(count):
            value = value << 1 | (rom[pos >> 3] >> (7 - (pos & 7)) & 1)
            pos += 1
        return value

    def inline() -> int:
        word = base
        window = pos >> 3  # the routine's 16 bits begin at a whole byte
        for i, flag in enumerate(FLAG_BITS):
            if flags >> (4 - i) & 1 and take(1):
                word += flag
        if index_bits == 0:
            used = int.from_bytes(rom[window : window + 2], "big")
            return word + (used >> (16 - (pos - 8 * window)) & mask0)
        return word + take(index_bits)

    out: list[int] = []
    while True:
        if take(1) == 0:
            fill = take(1)
            count = take(4) + 1
            if fill:
                out += [fixed] * count
            else:
                out += [step + i for i in range(count)]
                step += count
            continue
        mode = take(2)
        count = take(4) + 1
        if mode == 3:
            if count == 16:
                break
            out += [inline() for _ in range(count)]
        else:
            word = inline()
            delta = (0, 1, -1)[mode]
            out += [word + i * delta for i in range(count)]
    # The game stops at the byte after the last one used, then rounds up to
    # a word address.
    used = (pos + 7) // 8
    used += used & 1
    return struct.pack(f">{len(out)}H", *(w & 0xFFFF for w in out)), used - offset
