"""Kosinski and Enigma decoders on hand-made streams (no cartridge)."""

import pytest

from tools.pack import enigma, kosinski


def kos(bits: str, *data: int) -> bytes:
    """One descriptor word (low bit first) and the bytes it uses."""
    word = int(bits.ljust(16, "0")[::-1], 2)
    return bytes([word & 0xFF, word >> 8, *data])


def test_kosinski_literal_short_long_and_end() -> None:
    # literal A, literal B, short copy (4 bytes from -2), long copy
    # (3 bytes from -1), long copy with a count byte (6 bytes from -6), end
    stream = kos(
        "110010010101",
        *(0x41, 0x42, 0xFE, 0xFF, 0xF9, 0xFA, 0xF8, 5, 0x00, 0xF0, 0x00),
    )
    out, used = kosinski.unpack(b"\xee" + stream, 1)
    assert out == b"ABABABBBB" + b"BABBBB"
    assert used == len(stream)


def test_kosinski_refills_right_after_the_sixteenth_bit() -> None:
    stream = kos("1" * 16, *range(15))
    # The next descriptor is read before the sixteenth literal.
    stream = stream[:17] + bytes([0b10, 0]) + bytes([15, 0x00, 0xF0, 0x00])
    assert kosinski.unpack(stream, 0) == (bytes(range(16)), len(stream))


def test_kosinski_rejects_bad_streams() -> None:
    with pytest.raises(kosinski.KosinskiError):
        kosinski.unpack(kos("0000", 0xFF), 0)  # copies before the output
    with pytest.raises(kosinski.KosinskiError):
        kosinski.unpack(b"\xff\xff\x00", 0)  # truncated


def eni(header: tuple[int, int, int, int], bits: str) -> bytes:
    index_bits, flags, step, fixed = header
    bits = bits.replace(" ", "")
    bits += "0" * (-len(bits) % 8)
    body = int(bits, 2).to_bytes(len(bits) // 8, "big")
    return bytes(
        [index_bits, flags, step >> 8, step & 255, fixed >> 8, fixed & 255, *body]
    )


def test_enigma_every_mode() -> None:
    stream = eni(
        (4, 0b10000, 0x0010, 0x0020),
        "00 0001"  # two stepping words
        "01 0000"  # one fixed word
        "100 0001 1 0011"  # the same inline word twice, top flag set
        "101 0001 0 0101"  # counting up
        "110 0001 0 0101"  # counting down
        "111 0000 0 0001"  # one inline word
        "111 1111",  # end
    )
    want = [0x10, 0x11, 0x20, 0x8003, 0x8003, 5, 6, 5, 4, 1]
    out, used = enigma.unpack(stream, 0, 0x100)
    assert out == b"".join((w + 0x100).to_bytes(2, "big") for w in want)
    assert used == len(stream) + len(stream) % 2


def test_enigma_rejects_a_truncated_stream() -> None:
    with pytest.raises(enigma.EnigmaError):
        enigma.unpack(eni((4, 0, 0, 0), "00 0001"), 0)
