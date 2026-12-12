"""The sampling profiler's histogram read from a save state (EXP-0067)."""

import struct

from tools.saturn.sample_profile import (
    BUCKETS,
    HIST_OFFSET,
    LOW_BASE,
    LOW_BUCKETS,
    LOW_HIST_OFFSET,
    LOW_SHIFT,
    by_function,
    histogram,
    report,
    spike_histogram,
)


def test_histogram_reads_little_endian_words_with_other_and_wait() -> None:
    low = bytearray(0x100000)
    words = [0] * (BUCKETS + 2)
    words[0], words[5], words[BUCKETS], words[BUCKETS + 1] = 7, 3, 11, 13
    struct.pack_into(f"<{BUCKETS + 2}H", low, HIST_OFFSET, *words)
    buckets, other, wait = histogram(bytes(low))
    assert (buckets[0], buckets[5], other, wait) == (7, 3, 11, 13)


def test_buckets_go_to_the_symbol_they_start_in() -> None:
    symbols = [(0x06004000, "_main"), (0x06004080, "_rgn_3"), (0x26004100, "_exec_one")]
    buckets = [1, 2, 4, 8, 16] + [0] * (BUCKETS - 5)
    assert by_function(buckets, symbols) == {"_main": 3, "_rgn_3": 12, "_exec_one": 16}
    text = report(buckets, 5, 10, symbols, 2)
    assert "46 samples: 36 busy, 10 waiting" in text
    assert "region" in text and "interpreter" in text


def test_spike_histogram_reads_cold_buckets_and_big_endian_totals() -> None:
    low = bytearray(0x100000)
    words = [0] * (LOW_BUCKETS + 6)
    words[0], words[LOW_BUCKETS - 1] = 5, 9
    words[LOW_BUCKETS:] = [0, 12, 0x0001, 0x0002, 0, 3]
    struct.pack_into(f"<{LOW_BUCKETS + 6}H", low, LOW_HIST_OFFSET, *words)
    cold, frames, kept, full = spike_histogram(bytes(low))
    assert (cold[0], cold[-1], frames, kept, full) == (5, 9, 12, 0x10002, 3)
    assert LOW_HIST_OFFSET + 2 * (LOW_BUCKETS + 6) <= 0x29000  # below the cold code
    symbols = [(0x00229000, "_rgn_10"), (0x00229800, "_rgn_11")]
    assert by_function([1, 2, 4], symbols, LOW_BASE, LOW_SHIFT) == {
        "_rgn_10": 3,
        "_rgn_11": 4,
    }
