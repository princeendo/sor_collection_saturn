"""The game renderer's VDP2 cycle pattern follows the VDP2 manual, section 3.3.

Mednafen does not check these rules; on a console a layer that breaks table
3.4 is drawn 8 dots to the right (D-157).
"""

import re
from pathlib import Path

RENDERER = Path(__file__).parents[1] / "src/sor2/render/sor2_rnd.c"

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


def banks() -> list[list[str]]:
    source = RENDERER.read_text()
    body = source[source.index("vdp2_vram_cycp_t cycp = {") :]
    slots = re.findall(r"\.t(\d) = VDP2_VRAM_CYCP_(\w+)", body[: body.index("};")])
    assert [int(n) for n, _ in slots] == list(range(8)) * 4
    names = [name for _, name in slots]
    return [names[i : i + 8] for i in range(0, 32, 8)]


def slots_of(command: str) -> list[int]:
    return [t for bank in banks() for t, name in enumerate(bank) if name == command]


def test_each_layer_reads_once_in_allowed_slots() -> None:
    for layer in range(4):
        (name,) = slots_of(f"PNDR_NBG{layer}")
        (character,) = slots_of(f"CHPNDR_NBG{layer}")
        assert character in CHARACTER_SLOTS[name], f"NBG{layer}"
    (column_scroll,) = slots_of("VCSTDR_NBG0")
    assert column_scroll in (0, 1)


def test_cpu_slots_are_shared_and_follow_a_free_slot() -> None:
    a0, a1, b0, b1 = banks()
    for pair in ((a0, a1), (b0, b1)):
        cpu = [t for t in range(8) if pair[0][t] == "CPU_RW"]
        assert cpu == [t for t in range(8) if pair[1][t] == "CPU_RW"]
        for t in cpu:
            if (t - 1) % 8 not in cpu:
                assert [bank[t - 1] for bank in pair] == ["NO_ACCESS"] * 2
