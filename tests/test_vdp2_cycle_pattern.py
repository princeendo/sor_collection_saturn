"""The VDP2 cycle patterns of the game renderer and the loading screen.

They follow the VDP2 manual, section 3.3.
Mednafen does not check these rules; on a console a layer that breaks table
3.4 is drawn 8 dots to the right (D-157).
"""

import re
from pathlib import Path

import pytest

SRC = Path(__file__).parents[1] / "src"

# Table 3.4, normal mode: name read slot -> slots a character read may use.
CHARACTER_SLOTS = {
    0: {0, 1, 2, 4, 5, 6, 7},
    1: {0, 1, 2, 3, 5, 6, 7},
    2: {0, 1, 2, 3, 6, 7},
    3: {0, 1, 2, 3, 7},
    4: {0, 1, 2, 3},
    5: {1, 2, 3},
    6: {2, 3},
    7: {3},
}


def banks(path: str, start: str = "") -> list[list[str]]:
    source = (SRC / path).read_text()
    source = source[source.index(start) :]
    body = source[source.index("vdp2_vram_cycp_t cycp = {") :]
    slots = re.findall(r"\.t(\d) = (\w+)", body[: body.index("};")])
    assert [int(n) for n, _ in slots] == list(range(8)) * 4
    short = {"NA": "NO_ACCESS", "RW": "CPU_RW", "COVER": "CHPNDR_NBG0"}
    names = [short.get(name, name.removeprefix("VDP2_VRAM_CYCP_")) for _, name in slots]
    return [names[i : i + 8] for i in range(0, 32, 8)]


GAME = banks("sor2/render/sor2_rnd.c")
LOADING = banks("launcher/ui_shelf.c", "\nui_loading_show(")


def slots_of(pattern: list[list[str]], command: str) -> list[int]:
    return [t for bank in pattern for t, name in enumerate(bank) if name == command]


@pytest.mark.parametrize(
    ("pattern", "reads"),
    [(GAME, {0: 1, 1: 1, 2: 1, 3: 1}), (LOADING, {0: 4, 1: 1, 3: 1})],
    ids=["game", "loading"],
)
def test_each_layer_reads_in_allowed_slots(
    pattern: list[list[str]], reads: dict[int, int]
) -> None:
    for layer in range(4):
        characters = slots_of(pattern, f"CHPNDR_NBG{layer}")
        assert len(characters) == reads.get(layer, 0), f"NBG{layer}"
        if characters:
            (name,) = slots_of(pattern, f"PNDR_NBG{layer}")
            assert set(characters) <= CHARACTER_SLOTS[name], f"NBG{layer}"


def test_the_game_reads_its_column_scroll_first() -> None:
    (column_scroll,) = slots_of(GAME, "VCSTDR_NBG0")
    assert column_scroll in (0, 1)


@pytest.mark.parametrize("pattern", [GAME, LOADING], ids=["game", "loading"])
def test_cpu_slots_are_shared_and_follow_a_free_slot(pattern: list[list[str]]) -> None:
    a0, a1, b0, b1 = pattern
    for pair in ((a0, a1), (b0, b1)):
        cpu = [t for t in range(8) if pair[0][t] == "CPU_RW"]
        assert cpu == [t for t in range(8) if pair[1][t] == "CPU_RW"]
        for t in cpu:
            if (t - 1) % 8 not in cpu:
                assert [bank[t - 1] for bank in pair] == ["NO_ACCESS"] * 2
