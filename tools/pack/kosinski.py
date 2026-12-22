"""Clean-room Kosinski decompressor (M3.1b-census).

*Streets of Rage 1* unpacks block data with it at $0085A2. Descriptor words
are little-endian and read low bit first; the next one is fetched as soon as
the last bit of the current one is used.

    out, packed_bytes = kosinski.unpack(rom, offset)
"""

from __future__ import annotations


class KosinskiError(ValueError):
    """Malformed or truncated Kosinski stream."""


def unpack(rom: bytes, offset: int) -> tuple[bytes, int]:
    """Decompress the stream at ``offset``; returns (output, packed size)."""
    pos = offset
    bits = left = 0
    out = bytearray()

    def byte() -> int:
        nonlocal pos
        if not 0 <= pos < len(rom):
            raise KosinskiError("truncated Kosinski stream")
        pos += 1
        return rom[pos - 1]

    def refill() -> None:
        nonlocal bits, left
        bits = byte() | byte() << 8
        left = 16

    def bit() -> int:
        nonlocal bits, left
        value = bits & 1
        bits >>= 1
        left -= 1
        if left == 0:
            refill()
        return value

    refill()
    while True:
        if bit():
            out.append(byte())
            continue
        if bit():
            low, high = byte(), byte()
            distance = 0x2000 - (low | (high & 0xF8) << 5)
            count = high & 7
            if count == 0:
                count = byte()
                if count == 0:
                    return bytes(out), pos - offset
                if count == 1:  # a pause marker: no output
                    continue
                count += 1
            else:
                count += 2
        else:
            count = (bit() << 1 | bit()) + 2
            distance = 0x100 - byte()
        if distance > len(out):
            raise KosinskiError(f"copy from before the output at 0x{pos:X}")
        for _ in range(count):
            out.append(out[-distance])
