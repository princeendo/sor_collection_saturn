"""Synthetic unit tests for the condition-code use check (EXP-0043)."""

from __future__ import annotations

from tools.host_ref.m68k.aot_recomp import RomReader
from tools.host_ref.m68k.ccr_use import (
    ALL,
    NONE,
    NZVC,
    call_sites,
    ccr_after_call,
    condition_reads,
    flag_use,
    instruction_length,
    returns_of,
)

NATIVE = 0x100
NATIVE2 = 0x120
SUB = 0x140


def image(code: str, at: int = 0, extra: dict[int, str] | None = None) -> bytes:
    """A 0x200-byte image: `code` (hex words) at `at`, RTS at the natives."""
    data = bytearray(0x200)
    for addr, words in {
        at: code,
        NATIVE: "4e75",
        NATIVE2: "4e75",
        **(extra or {}),
    }.items():
        raw = bytes.fromhex(words.replace(" ", ""))
        data[addr : addr + len(raw)] = raw
    return bytes(data)


def bsr(frm: int, to: int) -> str:
    return f"6100 {(to - frm - 2) & 0xFFFF:04x}"


def test_flag_use_classifies_common_instructions() -> None:
    assert flag_use(0x4A40) == (NONE, NZVC)  # TST.W D0
    assert flag_use(0x7000) == (NONE, NZVC)  # MOVEQ #0,D0
    assert flag_use(0x2040) == (NONE, NONE)  # MOVEA.L D0,A0
    assert flag_use(0x5240) == (NONE, ALL)  # ADDQ.W #1,D0
    assert flag_use(0x5248) == (NONE, NONE)  # ADDQ.W #1,A0
    assert flag_use(0x0880) == (NONE, frozenset({"Z"}))  # BCLR #n,D0
    assert flag_use(0xD181) == (frozenset({"X", "Z"}), ALL)  # ADDX.L D1,D0
    assert flag_use(0xE548) == (NONE, ALL)  # LSL.W #2,D0
    assert flag_use(0xE168) == (NONE, NZVC)  # LSL.W D0,D0: a count of 0 keeps X
    assert flag_use(0xE250) == (frozenset({"X"}), ALL)  # ROXR.W #1,D0
    assert flag_use(0xC141) == (NONE, NONE)  # EXG D0,D1
    assert flag_use(0x40C0) == (ALL, NONE)  # MOVE SR,D0
    assert flag_use(0x007C, 0x0700) == (NONE, NONE)  # ORI #$700,SR keeps the flags
    assert flag_use(0x023C, 0x00FE) == (NONE, frozenset({"C"}))  # ANDI #$FE,CCR
    assert flag_use(0x4AFC) is None  # ILLEGAL


def test_condition_reads() -> None:
    assert condition_reads(0) == NONE and condition_reads(1) == NONE
    assert condition_reads(7) == frozenset({"Z"})
    assert condition_reads(2) == frozenset({"C", "Z"})
    assert condition_reads(15) == frozenset({"N", "V", "Z"})


def test_written_before_read_is_proven() -> None:
    # BSR native; ADDQ.W #1,D0 (writes all); BEQ *+2; RTS
    data = image(bsr(0, NATIVE) + "5240 6700 0002 4e75")
    assert ccr_after_call(data, 4, [NATIVE]).status == "proven"


def test_a_branch_on_the_native_flags_reads() -> None:
    data = image(bsr(0, NATIVE) + "6702 4e71 4e75")
    verdict = ccr_after_call(data, 4, [NATIVE])
    assert verdict.status == "reads"
    assert verdict.detail == "000004 reads Z"


def test_x_left_unwritten_at_rts_is_not_proven() -> None:
    data = image(bsr(0, NATIVE) + "7000 4e75")  # MOVEQ writes N Z V C only
    verdict = ccr_after_call(data, 4, [NATIVE])
    assert verdict.status == "not proven"
    assert "with X unwritten" in verdict.detail


def test_returns_continue_after_the_callers() -> None:
    # The routine at 0 returns (RTS at 4) to 0x30, where ADDQ writes all.
    data = image(bsr(0, NATIVE) + "4e75", extra={0x2C: bsr(0x2C, 0) + "5240 4e75"})
    assert ccr_after_call(data, 4, [NATIVE], returns=[[0x30]]).status == "proven"
    assert returns_of(data, [0], {0x2C: 1}) == [[0x30]]


def test_calls_into_other_code_are_followed() -> None:
    # BSR SUB (ADDQ; RTS); BEQ: SUB wrote every flag.
    data = image(bsr(0, NATIVE) + bsr(4, SUB) + "6702 4e75", extra={SUB: "5240 4e75"})
    assert ccr_after_call(data, 4, [NATIVE]).status == "proven"


def test_another_native_call_makes_the_flags_unknown_again() -> None:
    # MOVEQ writes N Z V C (X still pending), BSR NATIVE2, then BEQ reads Z.
    data = image(bsr(0, NATIVE) + "7000" + bsr(6, NATIVE2) + "6702 4e75")
    assert ccr_after_call(data, 4, [NATIVE, NATIVE2]).status == "reads"


def test_a_loop_back_to_the_call_terminates() -> None:
    # 0: BSR NATIVE; 4: DBF D0,0 (reads nothing); 8: ADDQ.W #1,D0; RTS
    data = image(bsr(0, NATIVE) + "51c8 fffa 5240 4e75")
    assert ccr_after_call(data, 4, [NATIVE]).status == "proven"


def test_an_indirect_jump_is_not_proven() -> None:
    data = image(bsr(0, NATIVE) + "4ed0")  # JMP (A0)
    assert ccr_after_call(data, 4, [NATIVE]).status == "not proven"


def test_call_sites_and_lengths() -> None:
    data = image(bsr(0, NATIVE) + "4eb9 0000 0100 4eb8 0120 6100 0000 61fe")
    sites = call_sites(data, [NATIVE, NATIVE2])
    assert sites == [(0, 4, NATIVE), (4, 6, NATIVE), (10, 4, NATIVE2)]
    rom = RomReader(image("007c 0700 4a38 fc10"))
    assert instruction_length(rom, 0) == 4
    assert instruction_length(rom, 4) == 4
