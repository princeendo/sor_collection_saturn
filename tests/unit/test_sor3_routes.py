"""M4.1c: the SoR3 bot's reading of work RAM and pads, the recorded scripts, the split.

No cartridge: synthetic work RAM, and the pad scripts themselves.
"""

from __future__ import annotations

import sys
from pathlib import Path

from tools.saturn.pad_script import parse, total_ticks

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "research/m4.1c-probes"))

from cover import split  # type: ignore[import-not-found]  # noqa: E402
from replay import ROUTES, header  # type: ignore[import-not-found]  # noqa: E402
from whole import P1, Ram, act, mask, spans  # type: ignore[import-not-found]  # noqa: E402


def ram_with(*words: tuple[int, int]) -> Ram:
    data = bytearray(0x10000)
    for address, value in words:
        data[address : address + 2] = (value & 0xFFFF).to_bytes(2, "big")
    return Ram(bytes(data))


def test_spans_join_equal_frames_and_leave_out_an_idle_second_player() -> None:
    frames = [(mask("RB"), 0)] * 3 + [(0, mask("Z"))] + [(0, 0)] * 2
    assert list(spans(frames)) == ["3:RB", "1:-/Z", "2:-"]


def test_a_foe_is_a_used_slot_that_can_be_hit() -> None:
    ram = ram_with(
        (0xE100, 2),
        (0xE158, 0x8000),  # fights
        (0xE200, 8),
        (0xE258, 0x8000),  # out
        (0xE300, 2),  # +$58 bit 7 clear
        (0xEC00, 2),
        (0xEC0C, 0xF6),  # only in 6.3
    )
    assert ram.foes() == [0xE100]


def test_the_bot_walks_to_its_goal_and_presses_the_button_there() -> None:
    goal = (300, 166, "U")
    near = ((P1, 2), (P1 + 0x44, 180))
    assert act(ram_with(*near, (P1 + 0x40, 290)), P1, ("goal", 0, 0), 0, goal) == "RU"
    there = ram_with((P1, 2), (P1 + 0x44, 166), (P1 + 0x40, 300))
    assert act(there, P1, ("goal", 0, 0), 0, goal) == "U"


def test_every_script_is_as_long_as_its_header_says() -> None:
    scripts = sorted(ROUTES.glob("*.txt"))
    assert scripts
    for script in scripts:
        text = script.read_text()
        options, frames, _ = header(text)
        assert total_ticks(parse(text)) == frames, script.name
        assert options[:3] == ["--lag-free", "--timing", "exact"], script.name


def test_code_is_split_by_the_stages_it_ran_in() -> None:
    battle = 1 << 8
    bits = {0: 1 << 3, 2: 1 << 3 | battle, 4: 0b11, 6: 0xFF, 8: battle, 99: 1}
    rows = split(bits, {0: 2, 2: 4, 4: 6, 6: 8, 8: 10})
    assert {name: n for name, n in rows.items() if n != [0, 0]} == {
        "stage 3 only": [2, 4],
        "several stages": [6, 0],
        "all eight stages": [8, 0],
    }
