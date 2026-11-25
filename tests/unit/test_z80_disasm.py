"""Tests for the minimal Z80 disassembler."""

from __future__ import annotations

from tools.z80.disasm import decode, disassemble


def test_driver_forms_decode() -> None:
    code = bytes.fromhex("f331f41f dd21fc1f fd5e00 edb0 cb7e 10fe 08 d9 ed42 fd09")
    texts = [i.text for i in disassemble(code, 0, len(code))]
    assert texts == [
        "di",
        "ld sp,$1FF4",
        "ld ix,$1FFC",
        "ld e,(iy+0)",
        "ldir",
        "bit 7,(hl)",
        "djnz $000F",
        "ex af,af'",
        "exx",
        "sbc hl,bc",
        "add iy,bc",
    ]


def test_relative_jumps_and_lengths() -> None:
    insn = decode(bytes.fromhex("20fc"), 0)
    assert insn.text == "jr nz,$FFFE" and len(insn.data) == 2
    assert decode(bytes.fromhex("c32f00"), 0).text == "jp $002F"
    assert decode(bytes.fromhex("ddcb0546"), 0).text == "bit 0,(ix+5)"
