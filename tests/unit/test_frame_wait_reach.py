"""Frame wait reachability (EXP-0092), on synthetic 68000 code."""

from __future__ import annotations

from tools.host_ref.m68k.aot_recomp import RomReader
from tools.host_ref.m68k.frame_wait_reach import FRAME_WAITS, describe, reach

NOP, RTS = "4E71", "4E75"


def _rom(code_at: dict[int, str], size: int = 0x2000) -> RomReader:
    """A ROM of NOPs with the given hex code placed at each address."""
    data = bytearray(bytes.fromhex(NOP) * (size // 2))
    for addr, code in code_at.items():
        raw = bytes.fromhex(code)
        data[addr : addr + len(raw)] = raw
    return RomReader(bytes(data))


def test_straight_code_with_a_return_is_clean() -> None:
    r = reach(_rom({0x400: NOP + RTS}), 0x400)
    assert r.clean and r.visited == 2


def test_a_call_that_reaches_a_wait_is_found_with_its_path() -> None:
    # $400 BSR.W $410; RTS.  $410 JSR $001A18 (abs.L); RTS.
    rom = _rom({0x400: "61000000"[:4] + "000E" + RTS, 0x410: "4EB900001A18" + RTS})
    r = reach(rom, 0x400)
    assert not r.clean
    assert [path[-1] for path in r.waits] == [FRAME_WAITS[0]]
    assert 0x410 in r.waits[0]
    assert "reaches the frame wait $001A18" in describe(r)


def test_an_indirect_call_is_reported_not_assumed_safe() -> None:
    r = reach(_rom({0x400: "4E90" + RTS}), 0x400)  # JSR (A0)
    assert r.indirect == [0x400] and not r.clean


def test_status_register_moves_are_stepped_over() -> None:
    # MOVE SR,-(A7); ORI #$0700,SR; NOP; MOVE (A7)+,SR; RTS
    r = reach(_rom({0x400: "40E7" + "007C0700" + NOP + "46DF" + RTS}), 0x400)
    assert r.clean and r.visited == 5


def test_an_unknown_instruction_is_reported() -> None:
    r = reach(_rom({0x400: "4AFC" + RTS}), 0x400)  # ILLEGAL
    assert r.unknown == [0x400] and not r.clean


def test_a_pruned_wait_call_is_not_followed() -> None:
    # $400 BEQ.S $408 over JSR $001A18 at $402; $408 RTS.
    rom = _rom({0x400: "6706" + "4EB900001A18" + RTS})
    assert not reach(rom, 0x400).clean
    pruned = reach(rom, 0x400, prune=[0x402])
    assert pruned.clean and pruned.waits == []


def test_a_resolved_table_is_followed_and_not_reported() -> None:
    # $400 JMP (A1); table at $402: two self-relative words to $410 (RTS) and
    # $420 (JSR $001A18).
    rom = _rom(
        {0x400: "4ED1" + "000E" + "001C", 0x410: RTS, 0x420: "4EB900001A18" + RTS}
    )
    assert reach(rom, 0x400).indirect == [0x400]
    from tools.host_ref.m68k.frame_wait_reach import self_relative_table

    targets = self_relative_table(rom, 0x402, 2)
    assert targets == [0x410, 0x420]
    r = reach(rom, 0x400, tables={0x400: targets})
    assert not r.indirect and [p[-1] for p in r.waits] == [0x001A18]
