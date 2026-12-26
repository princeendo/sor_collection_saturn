"""Length and control flow of 68000 instructions (M2.2a).

A complete decoder for the 68000 instruction set as far as static routine
enumeration needs it (strict as a disassembler is: a byte immediate's
extension word must be ``$00xx`` or ``$FFxx`` and a static bit number in
range, as an assembler writes them, which rejects most data): each
instruction's length, whether it is legal (opcode and addressing mode),
whether execution falls through, and its static branch, jump or call target.
It does not say what an instruction computes.
``tools.host_ref.m68k.aot_recomp.decode_insn`` decodes for translation and
declines what the translator leaves to the interpreter (SR writes, ``MOVEP``,
idle polls, ...); this one declines only illegal encodings (68000, not 68010+).
"""

from __future__ import annotations

from dataclasses import dataclass

# Addressing-mode classes (68000 Programmer's Reference Manual, table 2-4).
ALL = "all"
DATA = "data"
MEM = "mem"
CTRL = "ctrl"
ALT = "alt"
DATA_ALT = "data_alt"
MEM_ALT = "mem_alt"
CTRL_ALT = "ctrl_alt"

KIND_PLAIN = "plain"
KIND_BRANCH = "branch"  # Bcc, DBcc: target and fall through
KIND_JUMP = "jump"  # BRA, JMP: target only (None when computed)
KIND_CALL = "call"  # BSR, JSR: target (None when computed) and fall through
KIND_RETURN = "return"  # RTS, RTE, RTR
KIND_STOP = "stop"  # ILLEGAL and line A/F: no successor


@dataclass(frozen=True)
class Insn:
    pc: int
    length: int
    op: int
    kind: str
    target: int | None = None
    # JMP/JSR d8(PC,Xn): the table base (pc + 2 + d8).
    pc_index_base: int | None = None
    # A MOVE.W/L d8(PC,Xn),<ea> source: (entry bytes, table base).
    pc_index_read: tuple[int, int] | None = None
    # Address operands: (kind, address), kind "abs" or "pcrel" or "imm32".
    addresses: tuple[tuple[str, int], ...] = ()
    # Where each address is written: (kind, byte offset, bytes, address). Kinds as
    # above, "pcidx" (the d8 of d8(PC,Xn)) and "branch" (Bcc, DBcc, BRA, BSR); and
    # "index", no address: the byte that names the index register of d8(An/PC,Xn).
    operands: tuple[tuple[str, int, int, int], ...] = ()

    @property
    def falls_through(self) -> bool:
        return self.kind in (KIND_PLAIN, KIND_BRANCH, KIND_CALL)


def _u16(rom: bytes, a: int) -> int | None:
    return (
        int.from_bytes(rom[a : a + 2], "big") if a >= 0 and a + 2 <= len(rom) else None
    )


def _u32(rom: bytes, a: int) -> int | None:
    return (
        int.from_bytes(rom[a : a + 4], "big") if a >= 0 and a + 4 <= len(rom) else None
    )


def _s16(v: int) -> int:
    return v - 0x10000 if v & 0x8000 else v


def _s8(v: int) -> int:
    return v - 0x100 if v & 0x80 else v


def ea_ok(mode: int, reg: int, cls: str) -> bool:
    if mode == 7 and reg > 4:
        return False
    data = mode != 1
    mem = mode not in (0, 1)
    ctrl = mode in (2, 5, 6) or (mode == 7 and reg <= 3)
    alt = mode <= 6 or (mode == 7 and reg <= 1)
    return {
        ALL: True,
        DATA: data,
        MEM: mem,
        CTRL: ctrl,
        ALT: alt,
        DATA_ALT: data and alt,
        MEM_ALT: mem and alt,
        CTRL_ALT: ctrl and alt,
    }[cls]


def ea_len(mode: int, reg: int, size: int) -> int:
    """Extension bytes of an effective address; size in bytes (1, 2, 4)."""
    if mode in (5, 6):
        return 2
    if mode == 7:
        return {0: 2, 1: 4, 2: 2, 3: 2, 4: 4 if size == 4 else 2}[reg]
    return 0


class _Builder:
    def __init__(self, rom: bytes, pc: int, op: int) -> None:
        self.rom, self.pc, self.op = rom, pc, op
        self.length = 2
        self.addresses: list[tuple[str, int]] = []
        self.operands: list[tuple[str, int, int, int]] = []
        self.ok = True

    def address(self, kind: str, at: int, size: int, value: int) -> None:
        self.operands.append((kind, at - self.pc, size, value & 0xFFFFFF))
        if kind != "pcidx":
            self.addresses.append((kind, value & 0xFFFFFF))

    def ea(self, field: int, size: int, cls: str) -> tuple[int, int]:
        mode, reg = (field >> 3) & 7, field & 7
        if not ea_ok(mode, reg, cls) or (size == 1 and mode == 1):
            self.ok = False
            return mode, reg
        ext = self.pc + self.length
        if mode == 7 and reg == 0:
            w = _u16(self.rom, ext)
            if w is not None:
                self.address("abs", ext, 2, _s16(w))
        elif mode == 7 and reg == 1:
            v = _u32(self.rom, ext)
            if v is not None:
                self.address("abs", ext, 4, v)
        elif mode == 7 and reg == 2:
            w = _u16(self.rom, ext)
            if w is not None:
                self.address("pcrel", ext, 2, ext + _s16(w))
        elif mode == 7 and reg == 4 and size == 4:
            v = _u32(self.rom, ext)
            if v is not None:
                self.address("imm32", ext, 4, v)
        elif mode == 7 and reg == 4 and size == 1:
            w = _u16(self.rom, ext)
            if w is not None and (w >> 8) not in (0x00, 0xFF):
                self.ok = False
        if mode == 7 and reg == 3:
            ext_w = _u16(self.rom, ext)
            if ext_w is not None and (ext_w & 0x0700) != 0:
                self.ok = False  # 68020 full or scaled extension
            elif ext_w is not None:
                self.operands.append(("index", ext - self.pc, 1, ext_w >> 8))
                self.address("pcidx", ext + 1, 1, ext + _s8(ext_w & 0xFF))
        if mode == 6:
            ext_w = _u16(self.rom, ext)
            if ext_w is not None and (ext_w & 0x0700) != 0:
                self.ok = False
            elif ext_w is not None:
                self.operands.append(("index", ext - self.pc, 1, ext_w >> 8))
        self.length += ea_len(mode, reg, size)
        return mode, reg

    def imm(self, size: int) -> int | None:
        a = self.pc + self.length
        self.length += 4 if size == 4 else 2
        if size == 1:
            w = _u16(self.rom, a)
            if w is not None and (w >> 8) not in (0x00, 0xFF):
                self.ok = (
                    False  # an assembler writes a byte immediate as $00xx or $FFxx
                )
        return _u32(self.rom, a) if size == 4 else _u16(self.rom, a)


SIZES = {0: 1, 1: 2, 2: 4}


def decode(rom: bytes, pc: int) -> Insn | None:
    """The instruction at pc, or None when it is not a legal 68000 one."""
    if pc & 1:
        return None
    op = _u16(rom, pc)
    if op is None:
        return None
    b = _Builder(rom, pc, op)
    kind = KIND_PLAIN
    target = None
    pc_index_base = None
    pc_index_read = None
    hi = op >> 12
    ea6 = op & 0x3F
    mode, reg = (op >> 3) & 7, op & 7
    ss = (op >> 6) & 3

    if hi == 0x0:
        if op in (0x003C, 0x023C, 0x0A3C, 0x007C, 0x027C, 0x0A7C):  # to CCR / SR
            b.length = 4
        elif op & 0x0100:
            if mode == 1:  # MOVEP
                b.length = 4
            else:  # BTST/BCHG/BCLR/BSET Dn,<ea>
                b.ea(ea6, 1 if mode != 0 else 4, DATA if ss == 0 else DATA_ALT)
        elif (op & 0x0F00) == 0x0800:  # bit ops #imm,<ea>
            bit = b.imm(1)
            if bit is not None and bit > (31 if mode == 0 else 7):
                b.ok = False
            b.ea(ea6, 1 if mode != 0 else 4, DATA if ss == 0 else DATA_ALT)
            if ss == 0 and mode == 7 and reg == 4:
                b.ok = False
        else:
            sub = (op >> 9) & 7
            if sub in (0, 1, 2, 3, 5, 6) and ss != 3:
                size = SIZES[ss]
                value = b.imm(size)
                if size == 4 and value is not None:
                    b.address("imm32", pc + 2, 4, value)
                b.ea(ea6, size, DATA_ALT)
            else:
                b.ok = False
    elif hi in (0x1, 0x2, 0x3):
        size = {1: 1, 3: 2, 2: 4}[hi]
        src_mode = mode
        b.ea(ea6, size, ALL)
        if src_mode == 7 and reg == 3 and size in (2, 4):
            ext = _u16(rom, pc + 2)
            if ext is not None:
                pc_index_read = (size, (pc + 2 + _s8(ext & 0xFF)) & 0xFFFFFF)
        dst = ((op >> 9) & 7) | (((op >> 6) & 7) << 3)
        dmode = (dst >> 3) & 7
        if dmode == 1:
            if size == 1:
                b.ok = False
            else:
                b.ea(dst, size, ALT)  # MOVEA
        else:
            b.ea(dst, size, DATA_ALT)
    elif hi == 0x4:
        if op == 0x4AFC:
            kind = KIND_STOP
        elif op in (0x4E70, 0x4E71, 0x4E76):  # RESET, NOP, TRAPV
            pass
        elif op == 0x4E72:  # STOP #imm
            b.length = 4
        elif op in (0x4E73, 0x4E75, 0x4E77):
            kind = KIND_RETURN
        elif (op & 0xFFF0) == 0x4E40:  # TRAP
            pass
        elif (op & 0xFFF8) == 0x4E50:  # LINK
            b.length = 4
        elif (op & 0xFFF8) in (0x4E58, 0x4E60, 0x4E68):  # UNLK, MOVE USP
            pass
        elif (op & 0xFF80) == 0x4E80:  # JSR / JMP
            is_jsr = (op & 0x40) == 0
            b.ea(ea6, 4, CTRL)
            kind = KIND_CALL if is_jsr else KIND_JUMP
            if mode == 7 and reg in (0, 1, 2) and b.addresses:
                target = b.addresses[-1][1]
                b.addresses.pop()
            elif mode == 7 and reg == 3:
                ext = _u16(rom, pc + 2)
                if ext is not None:
                    pc_index_base = (pc + 2 + _s8(ext & 0xFF)) & 0xFFFFFF
        elif (op & 0xF1C0) == 0x41C0:  # LEA
            b.ea(ea6, 4, CTRL)
        elif (op & 0xF1C0) == 0x4180:  # CHK.W
            b.ea(ea6, 2, DATA)
        elif (op & 0xFFC0) == 0x40C0:  # MOVE from SR
            b.ea(ea6, 2, DATA_ALT)
        elif (op & 0xFFC0) == 0x44C0 or (op & 0xFFC0) == 0x46C0:  # MOVE to CCR
            b.ea(ea6, 2, DATA)
        elif (op & 0xFF00) in (
            0x4000,
            0x4200,
            0x4400,
            0x4600,
        ) and ss != 3:  # NEGX CLR NEG NOT
            b.ea(ea6, SIZES[ss], DATA_ALT)
        elif (op & 0xFFC0) == 0x4800:  # NBCD
            b.ea(ea6, 1, DATA_ALT)
        elif (op & 0xFFF8) == 0x4840:  # SWAP
            pass
        elif (op & 0xFFC0) == 0x4840:  # PEA
            b.ea(ea6, 4, CTRL)
        elif (op & 0xFFB8) == 0x4880:  # EXT
            pass
        elif (op & 0xFB80) == 0x4880:  # MOVEM
            b.length += 2
            to_regs = (op & 0x0400) != 0
            size = 4 if op & 0x40 else 2
            if to_regs:
                if not (mode == 3 or ea_ok(mode, reg, CTRL)):
                    b.ok = False
                else:
                    b.length += ea_len(mode, reg, size)
                    if mode == 7 and reg == 2:
                        w = _u16(rom, pc + 4)
                        if w is not None:
                            b.address("pcrel", pc + 4, 2, pc + 4 + _s16(w))
            elif not (mode == 4 or ea_ok(mode, reg, CTRL_ALT)):
                b.ok = False
            else:
                b.length += ea_len(mode, reg, size)
        elif (op & 0xFFC0) == 0x4AC0:  # TAS
            b.ea(ea6, 1, DATA_ALT)
        elif (op & 0xFF00) == 0x4A00 and ss != 3:  # TST
            b.ea(ea6, SIZES[ss], DATA_ALT)
        else:
            b.ok = False
    elif hi == 0x5:
        if ss == 3:
            if mode == 1:  # DBcc
                d = _u16(rom, pc + 2)
                b.length = 4
                kind = KIND_BRANCH
                target = (pc + 2 + _s16(d)) & 0xFFFFFF if d is not None else None
                b.operands.append(("branch", 2, 2, target or 0))
            else:  # Scc
                b.ea(ea6, 1, DATA_ALT)
        else:  # ADDQ / SUBQ
            b.ea(ea6, SIZES[ss], ALT)
    elif hi == 0x6:
        d8 = op & 0xFF
        if d8 == 0:
            d = _u16(rom, pc + 2)
            b.length = 4
            disp = _s16(d) if d is not None else 0
        elif d8 == 0xFF:
            b.ok = False
            disp = 0
        else:
            disp = _s8(d8)
        target = (pc + 2 + disp) & 0xFFFFFF
        b.operands.append(("branch", *((2, 2) if d8 == 0 else (1, 1)), target))
        cc = (op >> 8) & 0xF
        kind = KIND_JUMP if cc == 0 else KIND_CALL if cc == 1 else KIND_BRANCH
    elif hi == 0x7:
        if op & 0x0100:
            b.ok = False
    elif hi in (0x8, 0xC):
        opm = (op >> 6) & 7
        if opm in (3, 7):  # DIVU/DIVS, MULU/MULS
            b.ea(ea6, 2, DATA)
        elif opm in (4, 5, 6) and mode in (0, 1):
            if (
                (hi == 0x8 and opm == 4)
                or (hi == 0xC and opm == 4)
                or (hi == 0xC and ((op >> 3) & 0x3F) in (0x28, 0x29, 0x31))
            ):  # SBCD
                pass
            else:
                b.ok = False
        elif opm <= 2:
            b.ea(ea6, SIZES[opm], DATA)
        else:
            b.ea(ea6, SIZES[opm - 4], MEM_ALT)
    elif hi in (0x9, 0xD):
        opm = (op >> 6) & 7
        if opm in (3, 7):  # SUBA/ADDA
            b.ea(ea6, 2 if opm == 3 else 4, ALL)
        elif opm in (4, 5, 6) and mode in (0, 1):  # SUBX/ADDX
            pass
        elif opm <= 2:
            if opm == 0 and mode == 1:
                b.ok = False
            else:
                b.ea(ea6, SIZES[opm], ALL)
        else:
            b.ea(ea6, SIZES[opm - 4], MEM_ALT)
    elif hi == 0xB:
        opm = (op >> 6) & 7
        if opm in (3, 7):  # CMPA
            b.ea(ea6, 2 if opm == 3 else 4, ALL)
        elif opm <= 2:  # CMP
            if opm == 0 and mode == 1:
                b.ok = False
            else:
                b.ea(ea6, SIZES[opm], ALL)
        elif mode == 1:  # CMPM
            pass
        else:  # EOR
            b.ea(ea6, SIZES[opm - 4], DATA_ALT)
    elif hi == 0xE:
        if ss == 3:
            if op & 0x0800:
                b.ok = False  # 68020 bit fields
            else:
                b.ea(ea6, 2, MEM_ALT)
        # register shifts are all legal
    else:  # line A, line F: illegal on the 68000
        return None

    if not b.ok:
        return None
    if b.pc + b.length > len(rom):
        return None
    return Insn(
        pc,
        b.length,
        op,
        kind,
        target,
        pc_index_base,
        pc_index_read,
        tuple(b.addresses),
        tuple(b.operands),
    )
