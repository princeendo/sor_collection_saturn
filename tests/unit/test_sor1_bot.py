"""SoR1 route bot: which objects count as enemies, and how states are ranked."""

from tools.host_ref.mdrt.sor1_bot import rank, state


def wram(objects: dict[int, dict[int, int]], stage: int = 0) -> bytes:
    m = bytearray(0x10000)
    m[0xFF01], m[0xFF03] = 0x16, stage
    m[0xB800] = 1
    for slot, words in objects.items():
        m[slot] = 0x22
        for offset, value in words.items():
            m[slot + offset : slot + offset + 2] = value.to_bytes(2, "big")
    return bytes(m)


def test_enemies_at_life_zero_count_only_with_a_player_link() -> None:
    st = state(
        wram(
            {
                0xB900: {0x32: 4, 0x10: 0x20},
                0xB980: {0x32: 0, 0x42: 0xB800, 0x10: 0x40},  # still fights
                0xBA00: {0x32: 0},  # an effect
                0xBA80: {0x32: 0xFFFC, 0x42: 0xB800},  # dead
            }
        )
    )
    assert (st["mode"], st["foes"], st["foe_life"], st["near"]) == (0x16, 2, 6, 0x20)


def test_rank_puts_stage_first_then_scroll_in_either_direction() -> None:
    def at(stage: int, camera: int) -> tuple[int, int, int, int]:
        return rank(dict(state(wram({}, stage)), camera=camera), 0x12C0)

    assert at(7, 0x1000) > at(7, 0x1200)  # Stage 8 scrolls left
    assert at(1, 0x12C0) > at(0, 0x80)
