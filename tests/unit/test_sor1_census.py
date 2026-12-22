"""Synthetic tests for the SoR1 census: no cartridge needed."""

from __future__ import annotations

from tools.pack import sor1_census as c
from tools.pack.sor2_census import ByteSet, Event, Run


def _run(*events: Event) -> Run:
    return Run("r", [], b"", list(events))


def test_effect_lengths_count_active_frames_in_the_first_half() -> None:
    start = c.EFFECT_START + c.EFFECT_EVERY  # effect $A1
    rows = [(start, "80", "00"), (start + 1, "00", "82"), (start + 2, "01", "00")]
    rows += [(start + c.EFFECT_EVERY // 2, "80", "00"), (0, "80", "00")]
    lengths = c.effect_lengths(f"{f} 00 1 2 3 {a} {b}" for f, a, b in rows)
    assert lengths[1] == 2
    assert sum(lengths) == 2


def test_handlers_pair_a_skip_with_the_handler_before_it() -> None:
    result = c.handlers(
        [
            _run(
                Event("vint", 10, 2, (126_000, 0)),
                Event("vint", 20, 2, (130_000, 0)),
                Event("vint", 20, 2, (5_000, 1)),
                Event("vint", 30, 0, (200_000, 0)),  # menus do not count
            )
        ]
    )
    assert result["longest_without_loss"] == 126_000
    assert [(x["frame"], x["cycles"]) for x in result["lost_ticks"]] == [(20, 130_000)]


def test_residency_reports_unknown_streams_and_split_transfers() -> None:
    packs = [ByteSet.from_ranges(64, [(0, 32)]), ByteSet.from_ranges(64, [(32, 32)])]
    run = _run(
        Event("nem", 1, 1, (4, 0, 0)),
        Event("nem", 2, 1, (8, 0, 0)),
        Event("dma", 3, 1, (0, 32, 0x21, 0xB000)),
        Event("dma", 4, 1, (16, 32, 0x21, 0xB000)),  # half in each pack
        Event("dma", 5, 1, (0xFF0000, 32, 0x21, 0xE000)),  # work RAM
    )
    result = c.residency([run], {("nem", 4)}, packs)
    assert result["accesses"] == 4
    assert [m[1] for m in result["first_unmapped"]] == [2, 4]


def test_classify_covers_every_request_range() -> None:
    rom = bytearray(0x80000)
    entry = c.EFFECT_TABLE
    rom[entry : entry + 4] = (0x74000).to_bytes(4, "big")
    rom[0x74000:0x74008] = bytes([0, 0, 5, 4, 0, 6, c.PAUSE_COMMAND, 0])
    image = bytes(rom)
    assert c.classify(image, 0xA0) == "effect, FM 4, toggles pause"
    assert c.classify(image, 0x81) == "music"
    assert c.classify(image, 0xD0) == "DAC sample $86"
    assert c.classify(image, 0xE1) == "stop all"
    assert c.classify(image, 0xE2) == "stop effects"
    assert c.classify(image, 0xE3) == c.classify(image, 0xF0) == "stop all"
    assert c.classify(image, 0x92) == c.classify(image, 0xDC) == "invalid"
    assert c.classify(image, 0x80) == "ignored"


def test_spans_join_near_ranges_only() -> None:
    assert c.spans([(0, 4), (100, 4), (1000, 2)]) == [(0, 104), (1000, 2)]
