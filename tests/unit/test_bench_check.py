"""The route benchmark's work RAM checks (EXP-0034)."""

import struct

from tools.saturn.bench_check import WRAM_SIZE, c_include, checks, checksum


def test_checksum_rotates_and_xors_big_endian_words() -> None:
    assert checksum(bytes(WRAM_SIZE)) == 0
    one = bytearray(WRAM_SIZE)
    one[0:4] = struct.pack(">I", 0x80000001)
    # The first word is rotated left once for each of the 16,383 words after it.
    expect = 0x80000001
    for _ in range(WRAM_SIZE // 4 - 1):
        expect = ((expect << 1) | (expect >> 31)) & 0xFFFFFFFF
    assert checksum(bytes(one)) == expect


def test_checks_take_every_nth_frame_and_format() -> None:
    trace = b"".join(bytes([f]) * WRAM_SIZE for f in range(1, 21))
    values = checks(trace, every=10)
    assert values == [checksum(bytes([f]) * WRAM_SIZE) for f in (10, 20)]
    text = c_include(values, every=10)
    assert "BENCH_CHECK_EVERY = 10, BENCH_CHECK_COUNT = 2" in text


def test_streamed_checks_match_and_drop_a_partial_last_frame() -> None:
    import io

    from tools.saturn.bench_check import stream_checks

    trace = b"".join(bytes([f]) * WRAM_SIZE for f in range(1, 13)) + b"\1" * 100
    assert list(stream_checks(io.BytesIO(trace), every=4)) == checks(
        trace[: 12 * WRAM_SIZE], every=4
    )
