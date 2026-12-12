"""Minimal Zilog Z80 disassembler for sound-driver analysis.

Decodes the documented instruction set (main, CB, ED, DD/FD and DDCB/FDCB
tables) with the standard x/y/z/p/q opcode decomposition from the Z80 CPU
User Manual. Undocumented forms decode as ``db``.
"""

from __future__ import annotations

import argparse
import sys
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path

R = ("b", "c", "d", "e", "h", "l", "(hl)", "a")
RP = ("bc", "de", "hl", "sp")
RP2 = ("bc", "de", "hl", "af")
CC = ("nz", "z", "nc", "c", "po", "pe", "p", "m")
ALU = ("add a,", "adc a,", "sub ", "sbc a,", "and ", "xor ", "or ", "cp ")
ROT = ("rlc", "rrc", "rl", "rr", "sla", "sra", "sll", "srl")
IM = ("0", "0", "1", "2", "0", "0", "1", "2")
BLI = {
    (4, 0): "ldi",
    (4, 1): "cpi",
    (4, 2): "ini",
    (4, 3): "outi",
    (5, 0): "ldd",
    (5, 1): "cpd",
    (5, 2): "ind",
    (5, 3): "outd",
    (6, 0): "ldir",
    (6, 1): "cpir",
    (6, 2): "inir",
    (6, 3): "otir",
    (7, 0): "lddr",
    (7, 1): "cpdr",
    (7, 2): "indr",
    (7, 3): "otdr",
}


@dataclass(frozen=True)
class Insn:
    addr: int
    data: bytes
    text: str


class _Reader:
    def __init__(self, mem: bytes, addr: int) -> None:
        self.mem = mem
        self.start = addr
        self.pc = addr

    def u8(self) -> int:
        v = self.mem[self.pc % len(self.mem)]
        self.pc += 1
        return v

    def s8(self) -> int:
        v = self.u8()
        return v - 256 if v >= 128 else v

    def u16(self) -> int:
        lo = self.u8()
        return lo | (self.u8() << 8)


def _hex16(v: int) -> str:
    return f"${v & 0xFFFF:04X}"


def _hex8(v: int) -> str:
    return f"${v & 0xFF:02X}"


def _main(rd: _Reader, op: int, ix: str | None, disp: int | None) -> str:
    x, y, z = op >> 6, (op >> 3) & 7, op & 7
    p, q = y >> 1, y & 1
    hl = ix or "hl"

    def reg(i: int) -> str:
        if i == 6:
            if ix is None:
                return "(hl)"
            d = disp if disp is not None else rd.s8()
            return f"({ix}{d:+d})"
        if ix is not None and i in (4, 5):
            return ix + ("h" if i == 4 else "l")
        return R[i]

    def rp(i: int) -> str:
        return hl if i == 2 else RP[i]

    if x == 0:
        if z == 0:
            if y == 0:
                return "nop"
            if y == 1:
                return "ex af,af'"
            if y == 2:
                return f"djnz {_hex16(rd.pc + 1 + rd.s8())}"
            if y == 3:
                return f"jr {_hex16(rd.pc + 1 + rd.s8())}"
            return f"jr {CC[y - 4]},{_hex16(rd.pc + 1 + rd.s8())}"
        if z == 1:
            return f"ld {rp(p)},{_hex16(rd.u16())}" if q == 0 else f"add {hl},{rp(p)}"
        if z == 2:
            forms = (
                "ld (bc),a",
                "ld a,(bc)",
                "ld (de),a",
                "ld a,(de)",
            )
            if p < 2:
                return forms[p * 2 + q]
            nn = _hex16(rd.u16())
            if p == 2:
                return f"ld ({nn}),{hl}" if q == 0 else f"ld {hl},({nn})"
            return f"ld ({nn}),a" if q == 0 else f"ld a,({nn})"
        if z == 3:
            return f"{'inc' if q == 0 else 'dec'} {rp(p)}"
        if z == 4:
            return f"inc {reg(y)}"
        if z == 5:
            return f"dec {reg(y)}"
        if z == 6:
            target = reg(y)
            return f"ld {target},{_hex8(rd.u8())}"
        return ("rlca", "rrca", "rla", "rra", "daa", "cpl", "scf", "ccf")[y]
    if x == 1:
        if z == 6 and y == 6:
            return "halt"
        # With an index prefix, (ix+d) replaces (hl) and h/l stay plain.
        if ix is not None and (y == 6 or z == 6):
            src = reg(z) if z == 6 else R[z]
            dst = reg(y) if y == 6 else R[y]
            return f"ld {dst},{src}"
        return f"ld {reg(y)},{reg(z)}"
    if x == 2:
        return f"{ALU[y]}{reg(z)}"
    if z == 0:
        return f"ret {CC[y]}"
    if z == 1:
        if q == 0:
            return f"pop {hl if p == 2 else RP2[p]}"
        return ("ret", "exx", f"jp ({hl})", f"ld sp,{hl}")[p]
    if z == 2:
        return f"jp {CC[y]},{_hex16(rd.u16())}"
    if z == 3:
        if y == 0:
            return f"jp {_hex16(rd.u16())}"
        if y == 2:
            return f"out ({_hex8(rd.u8())}),a"
        if y == 3:
            return f"in a,({_hex8(rd.u8())})"
        return {4: f"ex (sp),{hl}", 5: "ex de,hl", 6: "di", 7: "ei"}[y]
    if z == 4:
        return f"call {CC[y]},{_hex16(rd.u16())}"
    if z == 5:
        if q == 0:
            return f"push {hl if p == 2 else RP2[p]}"
        if p == 0:
            return f"call {_hex16(rd.u16())}"
        return "db"
    if z == 6:
        return f"{ALU[y]}{_hex8(rd.u8())}"
    return f"rst {_hex8(y * 8)}"


def _cb(rd: _Reader, ix: str | None) -> str:
    disp = rd.s8() if ix is not None else None
    op = rd.u8()
    x, y, z = op >> 6, (op >> 3) & 7, op & 7
    target = f"({ix}{disp:+d})" if ix is not None else R[z]
    if x == 0:
        return f"{ROT[y]} {target}"
    return f"{('bit', 'res', 'set')[x - 1]} {y},{target}"


def _ed(rd: _Reader) -> str:
    op = rd.u8()
    x, y, z = op >> 6, (op >> 3) & 7, op & 7
    p, q = y >> 1, y & 1
    if x == 1:
        if z == 0:
            return "in (c)" if y == 6 else f"in {R[y]},(c)"
        if z == 1:
            return "out (c),0" if y == 6 else f"out (c),{R[y]}"
        if z == 2:
            return f"{'sbc' if q == 0 else 'adc'} hl,{RP[p]}"
        if z == 3:
            nn = _hex16(rd.u16())
            return f"ld ({nn}),{RP[p]}" if q == 0 else f"ld {RP[p]},({nn})"
        if z == 4:
            return "neg"
        if z == 5:
            return "reti" if y == 1 else "retn"
        if z == 6:
            return f"im {IM[y]}"
        return ("ld i,a", "ld r,a", "ld a,i", "ld a,r", "rrd", "rld", "nop", "nop")[y]
    if x == 2 and (y, z) in BLI:
        return BLI[(y, z)]
    return "db"


def decode(mem: bytes, addr: int) -> Insn:
    rd = _Reader(mem, addr)
    op = rd.u8()
    if op == 0xCB:
        text = _cb(rd, None)
    elif op == 0xED:
        text = _ed(rd)
    elif op in (0xDD, 0xFD):
        ix = "ix" if op == 0xDD else "iy"
        op2 = rd.u8()
        text = _cb(rd, ix) if op2 == 0xCB else _main(rd, op2, ix, None)
    else:
        text = _main(rd, op, None, None)
    size = rd.pc - addr
    data = bytes(mem[(addr + i) % len(mem)] for i in range(size))
    return Insn(addr, data, text)


def disassemble(mem: bytes, start: int, end: int) -> Iterator[Insn]:
    addr = start
    while addr < end:
        insn = decode(mem, addr)
        yield insn
        addr += len(insn.data)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--start", type=lambda s: int(s, 0), default=0)
    parser.add_argument("--end", type=lambda s: int(s, 0), default=None)
    args = parser.parse_args(argv)
    mem = args.binary.read_bytes()
    end = args.end if args.end is not None else len(mem)
    for insn in disassemble(mem, args.start, end):
        print(f"{insn.addr:04X}  {insn.data.hex():<10}  {insn.text}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
