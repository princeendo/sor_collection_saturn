"""Encoders for the 68000 instructions the sound CPU programs use.

The build image has no 68000 toolchain, so the sound CPU programs are
assembled here. Each helper returns an item for `scsp_seq68k.assemble`:
("w", word, ...) for fixed words, ("b"/"bw", opcode byte, label) for
branches and ("dbra", register, label). Operands are effective addresses
built by the `ea_*` helpers. Only the forms the programs use are covered;
tests/c/test_scsp_drv68k.c runs the result on the host 68000 core.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Any

AsmItem = tuple[Any, ...]

SIZE_MOVE = {"b": 1, "w": 3, "l": 2}
SIZE_STD = {"b": 0, "w": 1, "l": 2}


@dataclass(frozen=True)
class Ea:
    mode: int
    reg: int
    ext: tuple[int, ...] = ()

    @property
    def field(self) -> int:
        return (self.mode << 3) | self.reg


def d(n: int) -> Ea:
    return Ea(0, n)


def a(n: int) -> Ea:
    return Ea(1, n)


def ind(n: int) -> Ea:
    return Ea(2, n)


def postinc(n: int) -> Ea:
    return Ea(3, n)


def predec(n: int) -> Ea:
    return Ea(4, n)


def disp(n: int, offset: int) -> Ea:
    if not -32768 <= offset <= 32767:
        raise ValueError(f"d16 {offset} out of range")
    return Ea(5, n, (offset & 0xFFFF,))


def idx(n: int, xd: int, offset: int = 0, long: bool = False, xa: bool = False) -> Ea:
    """d8(An,Xn.w/.l); Xn is a data register unless `xa`."""
    if not -128 <= offset <= 127:
        raise ValueError(f"d8 {offset} out of range")
    brief = (
        (0x8000 if xa else 0) | (xd << 12) | (0x800 if long else 0) | (offset & 0xFF)
    )
    return Ea(6, n, (brief,))


def absw(addr: int) -> Ea:
    if not (0 <= addr <= 0x7FFF or 0xFFFF8000 <= addr <= 0xFFFFFFFF):
        raise ValueError(f"abs.w {addr:#x} out of range")
    return Ea(7, 0, (addr & 0xFFFF,))


def absl(addr: int) -> Ea:
    return Ea(7, 1, ((addr >> 16) & 0xFFFF, addr & 0xFFFF))


def imm(size: str, value: int) -> Ea:
    if size == "l":
        return Ea(7, 4, ((value >> 16) & 0xFFFF, value & 0xFFFF))
    return Ea(7, 4, ((value & 0xFF) if size == "b" else value & 0xFFFF,))


def _w(*words: int) -> AsmItem:
    return ("w", *words)


def move(size: str, src: Ea, dst: Ea) -> AsmItem:
    if dst.mode == 1 and size == "b":
        raise ValueError("movea.b does not exist")
    word = (SIZE_MOVE[size] << 12) | (dst.reg << 9) | (dst.mode << 6) | src.field
    return _w(word, *src.ext, *dst.ext)


def moveq(value: int, dn: int) -> AsmItem:
    if not -128 <= value <= 127:
        raise ValueError("moveq range")
    return _w(0x7000 | (dn << 9) | (value & 0xFF))


def _std(base: int, size: str, src: Ea, dn: int) -> AsmItem:
    """<op> <ea>,Dn for add/sub/and/or/cmp."""
    return _w(base | (dn << 9) | (SIZE_STD[size] << 6) | src.field, *src.ext)


def _std_to_ea(base: int, size: str, dn: int, dst: Ea) -> AsmItem:
    """<op> Dn,<ea> (memory destination) for add/sub/and/or."""
    return _w(base | (dn << 9) | ((4 + SIZE_STD[size]) << 6) | dst.field, *dst.ext)


def add(size: str, src: Ea, dn: int) -> AsmItem:
    return _std(0xD000, size, src, dn)


def add_to(size: str, dn: int, dst: Ea) -> AsmItem:
    return _std_to_ea(0xD000, size, dn, dst)


def sub(size: str, src: Ea, dn: int) -> AsmItem:
    return _std(0x9000, size, src, dn)


def sub_to(size: str, dn: int, dst: Ea) -> AsmItem:
    return _std_to_ea(0x9000, size, dn, dst)


def and_(size: str, src: Ea, dn: int) -> AsmItem:
    return _std(0xC000, size, src, dn)


def or_(size: str, src: Ea, dn: int) -> AsmItem:
    return _std(0x8000, size, src, dn)


def cmp(size: str, src: Ea, dn: int) -> AsmItem:
    return _std(0xB000, size, src, dn)


def adda(size: str, src: Ea, an: int) -> AsmItem:
    return _w(
        0xD000 | (an << 9) | ((3 if size == "w" else 7) << 6) | src.field, *src.ext
    )


def suba(size: str, src: Ea, an: int) -> AsmItem:
    return _w(
        0x9000 | (an << 9) | ((3 if size == "w" else 7) << 6) | src.field, *src.ext
    )


def cmpa(size: str, src: Ea, an: int) -> AsmItem:
    return _w(
        0xB000 | (an << 9) | ((3 if size == "w" else 7) << 6) | src.field, *src.ext
    )


def lea(src: Ea, an: int) -> AsmItem:
    return _w(0x41C0 | (an << 9) | src.field, *src.ext)


def _immop(base: int, size: str, value: int, dst: Ea) -> AsmItem:
    return _w(base | (SIZE_STD[size] << 6) | dst.field, *imm(size, value).ext, *dst.ext)


def ori(size: str, value: int, dst: Ea) -> AsmItem:
    return _immop(0x0000, size, value, dst)


def andi(size: str, value: int, dst: Ea) -> AsmItem:
    return _immop(0x0200, size, value, dst)


def subi(size: str, value: int, dst: Ea) -> AsmItem:
    return _immop(0x0400, size, value, dst)


def addi(size: str, value: int, dst: Ea) -> AsmItem:
    return _immop(0x0600, size, value, dst)


def cmpi(size: str, value: int, dst: Ea) -> AsmItem:
    return _immop(0x0C00, size, value, dst)


def _quick(base: int, size: str, value: int, dst: Ea) -> AsmItem:
    if not 1 <= value <= 8:
        raise ValueError("quick range 1..8")
    return _w(base | ((value & 7) << 9) | (SIZE_STD[size] << 6) | dst.field, *dst.ext)


def addq(size: str, value: int, dst: Ea) -> AsmItem:
    return _quick(0x5000, size, value, dst)


def subq(size: str, value: int, dst: Ea) -> AsmItem:
    return _quick(0x5100, size, value, dst)


def tst(size: str, dst: Ea) -> AsmItem:
    return _w(0x4A00 | (SIZE_STD[size] << 6) | dst.field, *dst.ext)


def clr(size: str, dst: Ea) -> AsmItem:
    return _w(0x4200 | (SIZE_STD[size] << 6) | dst.field, *dst.ext)


def neg(size: str, dst: Ea) -> AsmItem:
    return _w(0x4400 | (SIZE_STD[size] << 6) | dst.field, *dst.ext)


def swap(dn: int) -> AsmItem:
    return _w(0x4840 | dn)


def ext_l(dn: int) -> AsmItem:
    return _w(0x48C0 | dn)


def _shift(kind: int, left: bool, size: str, count: int, dn: int) -> AsmItem:
    if not 1 <= count <= 8:
        raise ValueError("shift count 1..8")
    return _w(
        0xE000
        | ((count & 7) << 9)
        | (0x100 if left else 0)
        | (SIZE_STD[size] << 6)
        | (kind << 3)
        | dn
    )


def lsl(size: str, count: int, dn: int) -> AsmItem:
    return _shift(1, True, size, count, dn)


def lsr(size: str, count: int, dn: int) -> AsmItem:
    return _shift(1, False, size, count, dn)


def asr(size: str, count: int, dn: int) -> AsmItem:
    return _shift(0, False, size, count, dn)


def btst_imm(bit: int, dst: Ea) -> AsmItem:
    return _w(0x0800 | dst.field, bit & 0xFF, *dst.ext)


def movem_push(mask_d: int, mask_a: int) -> AsmItem:
    """movem.l regs,-(sp): bit 15 = d0 .. bit 0 = a7 in predecrement order."""
    mask = 0
    for r in range(8):
        if mask_d >> r & 1:
            mask |= 1 << (15 - r)
        if mask_a >> r & 1:
            mask |= 1 << (7 - r)
    return _w(0x48E7, mask)


def movem_pop(mask_d: int, mask_a: int) -> AsmItem:
    """movem.l (sp)+,regs: bit 0 = d0 .. bit 15 = a7."""
    return _w(0x4CDF, (mask_a << 8) | mask_d)


def rts() -> AsmItem:
    return _w(0x4E75)


def nop() -> AsmItem:
    return _w(0x4E71)


CC = {
    "ra": 0x60,
    "sr": 0x61,
    "hi": 0x62,
    "ls": 0x63,
    "cc": 0x64,
    "cs": 0x65,
    "ne": 0x66,
    "eq": 0x67,
    "vc": 0x68,
    "vs": 0x69,
    "pl": 0x6A,
    "mi": 0x6B,
    "ge": 0x6C,
    "lt": 0x6D,
    "gt": 0x6E,
    "le": 0x6F,
}


def b(cc: str, label: str) -> AsmItem:
    """Short branch (8-bit displacement)."""
    return ("b", CC[cc], label)


def bw(cc: str, label: str) -> AsmItem:
    """Word branch (16-bit displacement)."""
    return ("bw", CC[cc], label)


def dbra(dn: int, label: str) -> AsmItem:
    return ("dbra", dn, label)


def label(name: str) -> AsmItem:
    return ("label", name)
