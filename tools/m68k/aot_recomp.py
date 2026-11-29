"""Clean-room static ahead-of-time 68000-to-C translator for Mega Drive ROMs."""

from __future__ import annotations

import argparse
import re
import struct
import zlib
from collections import deque
from collections.abc import Callable
from dataclasses import dataclass, field, replace
from pathlib import Path

from tools.m68k.aot_kernels import Kernels
from tools.m68k.aot_loops import (
    CHECKSUM_COSTS,
    Timing,
    checksum_loop,
    emit_checksum_loop,
    emit_ym_poll_loop,
    timing_table,
    ym_poll_loop,
)

EA_ALLOW_DN = 1 << 0
EA_ALLOW_AN = 1 << 1
EA_ALLOW_MEM = 1 << 2
EA_ALLOW_PCREL = 1 << 3
EA_ALLOW_IMM = 1 << 4
EA_ALLOW_PREDEC = 1 << 5
EA_ALLOW_POSTINC = 1 << 6

EA_DATA_ALT = EA_ALLOW_DN | EA_ALLOW_MEM | EA_ALLOW_PREDEC | EA_ALLOW_POSTINC
EA_MEM_ALT = EA_ALLOW_MEM | EA_ALLOW_PREDEC | EA_ALLOW_POSTINC
EA_ALT = EA_ALLOW_DN | EA_ALLOW_AN | EA_ALLOW_MEM | EA_ALLOW_PREDEC | EA_ALLOW_POSTINC
EA_DATA = (
    EA_ALLOW_DN
    | EA_ALLOW_MEM
    | EA_ALLOW_PREDEC
    | EA_ALLOW_POSTINC
    | EA_ALLOW_PCREL
    | EA_ALLOW_IMM
)
EA_ALL = EA_DATA | EA_ALLOW_AN
EA_CTRL = EA_ALLOW_MEM | EA_ALLOW_PCREL
EA_CTRL_ALT = EA_ALLOW_MEM

SZ_SUFFIX = {1: "b", 2: "w", 4: "l"}
SZ_CTYPE = {1: "uint8_t", 2: "uint16_t", 4: "uint32_t"}
SZ_MASK = {1: "0xFFu", 2: "0xFFFFu", 4: "0xFFFFFFFFu"}
SZ_MSB = {1: "0x80u", 2: "0x8000u", 4: "0x80000000u"}

# m68k_timing_t mode names, by value (EXP-0035).
TIMINGS = tuple(t.name.lower() for t in Timing)

FLAG_C = 1 << 0
FLAG_V = 1 << 1
FLAG_Z = 1 << 2
FLAG_N = 1 << 3
FLAG_X = 1 << 4
FLAG_NZVC = FLAG_C | FLAG_V | FLAG_Z | FLAG_N
FLAG_ALL = FLAG_NZVC | FLAG_X

_CC_READS = (
    0,
    0,
    FLAG_C | FLAG_Z,
    FLAG_C | FLAG_Z,
    FLAG_C,
    FLAG_C,
    FLAG_Z,
    FLAG_Z,
    FLAG_V,
    FLAG_V,
    FLAG_N,
    FLAG_N,
    FLAG_N | FLAG_V,
    FLAG_N | FLAG_V,
    FLAG_N | FLAG_V | FLAG_Z,
    FLAG_N | FLAG_V | FLAG_Z,
)


def _s8(val: int) -> int:
    val &= 0xFF
    return val - 0x100 if (val & 0x80) else val


def _s16(val: int) -> int:
    val &= 0xFFFF
    return val - 0x10000 if (val & 0x8000) else val


def _popcount16(val: int) -> int:
    return bin(val & 0xFFFF).count("1")


# Instruction timing mirrors src/mdrt/m68k.c (M68000 User's Manual, Section 8).
# Index: 0 Dn, 1 An, 2 (An), 3 (An)+, 4 -(An), 5 d16(An), 6 d8(An,Xn),
# 7 abs.W, 8 abs.L, 9 d16(PC), 10 d8(PC,Xn), 11 #imm.
_EA_TIME_BW = (0, 0, 4, 4, 6, 8, 10, 8, 12, 8, 10, 4)
_CTRL_TIME = {
    "lea": (0, 0, 4, 0, 0, 8, 12, 8, 12, 8, 12, 0),
    "pea": (0, 0, 12, 0, 0, 16, 20, 16, 20, 16, 20, 0),
    "jmp": (0, 0, 8, 0, 0, 10, 14, 10, 12, 10, 14, 0),
    "jsr": (0, 0, 16, 0, 0, 18, 22, 18, 20, 18, 22, 0),
    "movem_r": (0, 0, 12, 12, 0, 16, 18, 16, 20, 16, 18, 0),
    "movem_m": (0, 0, 8, 0, 8, 12, 14, 12, 16, 0, 0, 0),
}


def _ea_index(mode: int, reg: int) -> int:
    return mode if mode < 7 else 7 + reg


def ea_time(mode: int, reg: int, sz: int) -> int:
    """Effective address calculation time (M68000 UM Table 8-1)."""
    idx = _ea_index(mode, reg)
    if idx >= 12:
        return 0
    return _EA_TIME_BW[idx] + (4 if sz == 4 and idx >= 2 else 0)


def move_dst_time(mode: int, reg: int, sz: int) -> int:
    """MOVE destination time: -(An) costs the same as (An)."""
    return ea_time(2 if mode == 4 else mode, reg, sz)


def ctrl_time(mode: int, reg: int, kind: str) -> int:
    idx = _ea_index(mode, reg)
    return _CTRL_TIME[kind][idx] if idx < 12 else 0


def alu_long_to_reg_base(mode: int, reg: int) -> int:
    idx = _ea_index(mode, reg)
    return 8 if idx <= 1 or idx == 11 else 6


def logic_time(mode: int, reg: int, sz: int, to_ea: bool) -> int:
    """ADD/SUB/AND/OR <ea>,Dn and Dn,<ea> (Table 8-4)."""
    if to_ea:
        return (12 if sz == 4 else 8) + ea_time(mode, reg, sz)
    base = alu_long_to_reg_base(mode, reg) if sz == 4 else 4
    return base + ea_time(mode, reg, sz)


class RomReader:
    """Bounds-checked big-endian 68000 ROM reader."""

    def __init__(self, data: bytes) -> None:
        self.data = data
        self.size = len(data)

    def u16(self, addr: int) -> int | None:
        if addr < 0 or addr + 2 > self.size:
            return None
        return int(struct.unpack(">H", self.data[addr : addr + 2])[0])

    def s16(self, addr: int) -> int | None:
        val = self.u16(addr)
        return None if val is None else _s16(val)

    def u32(self, addr: int) -> int | None:
        if addr < 0 or addr + 4 > self.size:
            return None
        return int(struct.unpack(">I", self.data[addr : addr + 4])[0])


@dataclass(frozen=True)
class EaLoc:
    """Resolved 68000 effective address."""

    kind: str  # "dn", "an", "mem", "imm"
    mode: int
    reg: int
    ext_len: int
    setup_lines: tuple[str, ...]
    addr_expr: str
    imm_val: int
    may_touch_mmio: bool


def _resolve_ea(
    rom: RomReader,
    ea: int,
    sz: int,
    allow: int,
    ext_pc: int,
    var_prefix: str,
) -> EaLoc | None:
    mode = (ea >> 3) & 7
    reg = ea & 7
    if mode == 0:
        if not (allow & EA_ALLOW_DN):
            return None
        return EaLoc("dn", mode, reg, 0, (), "", 0, False)
    if mode == 1:
        if not (allow & EA_ALLOW_AN) or sz == 1:
            return None
        return EaLoc("an", mode, reg, 0, (), "", 0, False)
    if mode == 2:
        if not (allow & EA_ALLOW_MEM):
            return None
        return EaLoc("mem", mode, reg, 0, (), f"cpu->a[{reg}]", 0, reg != 7)
    if mode == 3:
        if not (allow & EA_ALLOW_POSTINC):
            return None
        step = 2 if (sz == 1 and reg == 7) else sz
        avar = f"{var_prefix}_addr"
        setup = (
            f"uint32_t {avar} = cpu->a[{reg}];",
            f"cpu->a[{reg}] += {step}u;",
        )
        return EaLoc("mem", mode, reg, 0, setup, avar, 0, reg != 7)
    if mode == 4:
        if not (allow & EA_ALLOW_PREDEC):
            return None
        step = 2 if (sz == 1 and reg == 7) else sz
        avar = f"{var_prefix}_addr"
        setup = (
            f"cpu->a[{reg}] -= {step}u;",
            f"uint32_t {avar} = cpu->a[{reg}];",
        )
        return EaLoc("mem", mode, reg, 0, setup, avar, 0, reg != 7)
    if mode == 5:
        if not (allow & EA_ALLOW_MEM):
            return None
        d16 = rom.s16(ext_pc)
        if d16 is None:
            return None
        disp_u32 = d16 & 0xFFFFFFFF
        return EaLoc(
            "mem",
            mode,
            reg,
            2,
            (),
            f"(cpu->a[{reg}] + 0x{disp_u32:08X}u)",
            0,
            reg != 7,
        )
    if mode == 6:
        if not (allow & EA_ALLOW_MEM):
            return None
        ext = rom.u16(ext_pc)
        if ext is None:
            return None
        return EaLoc(
            "mem",
            mode,
            reg,
            2,
            (),
            f"(cpu->a[{reg}] + {_idx_expr(ext)})",
            0,
            reg != 7,
        )
    if mode == 7:
        if reg == 0:
            if not (allow & EA_ALLOW_MEM):
                return None
            w = rom.s16(ext_pc)
            if w is None:
                return None
            addr = w & 0xFFFFFFFF
            addr24 = addr & 0x00FFFFFF
            mmio = not (addr24 < rom.size or addr24 >= 0xE00000)
            return EaLoc("mem", mode, reg, 2, (), f"0x{addr:08X}u", 0, mmio)
        if reg == 1:
            if not (allow & EA_ALLOW_MEM):
                return None
            addr_l = rom.u32(ext_pc)
            if addr_l is None:
                return None
            addr = addr_l & 0xFFFFFFFF
            addr24 = addr & 0x00FFFFFF
            mmio = not (addr24 < rom.size or addr24 >= 0xE00000)
            return EaLoc("mem", mode, reg, 4, (), f"0x{addr:08X}u", 0, mmio)
        if reg == 2:
            if not (allow & EA_ALLOW_PCREL):
                return None
            d16 = rom.s16(ext_pc)
            if d16 is None:
                return None
            addr = (ext_pc + d16) & 0xFFFFFFFF
            addr24 = addr & 0x00FFFFFF
            mmio = not (addr24 < rom.size or addr24 >= 0xE00000)
            return EaLoc("mem", mode, reg, 2, (), f"0x{addr:08X}u", 0, mmio)
        if reg == 3:
            if not (allow & EA_ALLOW_PCREL):
                return None
            ext = rom.u16(ext_pc)
            if ext is None:
                return None
            return EaLoc(
                "mem",
                mode,
                reg,
                2,
                (),
                f"(0x{ext_pc:08X}u + {_idx_expr(ext)})",
                0,
                True,
            )
        if reg == 4:
            if not (allow & EA_ALLOW_IMM):
                return None
            if sz in (1, 2):
                w_imm = rom.u16(ext_pc)
                if w_imm is None:
                    return None
                val = w_imm & 0xFF if sz == 1 else w_imm
                return EaLoc("imm", mode, reg, 2, (), "", val, False)
            l_imm = rom.u32(ext_pc)
            if l_imm is None:
                return None
            return EaLoc("imm", mode, reg, 4, (), "", l_imm, False)
    return None


def _ea_read_expr(loc: EaLoc, sz: int) -> str:
    if loc.kind == "dn":
        if sz == 4:
            return f"cpu->d[{loc.reg}]"
        return f"(cpu->d[{loc.reg}] & {SZ_MASK[sz]})"
    if loc.kind == "an":
        if sz == 4:
            return f"cpu->a[{loc.reg}]"
        return f"(cpu->a[{loc.reg}] & {SZ_MASK[sz]})"
    if loc.kind == "mem":
        direct = _direct_mem(loc, sz)
        if direct is not None:
            base, off = direct
            if sz == 1:
                return f"(uint32_t){base}[0x{off:05X}u]"
            if sz == 2:
                return f"(uint32_t)aot_be_r16({base} + 0x{off:05X}u)"
            return f"aot_be_r32({base} + 0x{off:05X}u)"
        # A marker that _expand_mem turns into the inline work RAM path.
        kind = "AOT_MRX" if loc.may_touch_mmio else "AOT_MR"
        return f"{kind}{sz * 8}({loc.addr_expr})"
    return f"0x{loc.imm_val:08X}u"


def _ea_write_stmt(loc: EaLoc, sz: int, val_expr: str) -> str:
    if loc.kind == "dn":
        if sz == 1:
            return f"AOT_DB({loc.reg}) = (uint8_t)({val_expr});"
        if sz == 2:
            return f"AOT_DW({loc.reg}) = (uint16_t)({val_expr});"
        return f"cpu->d[{loc.reg}] = ({val_expr});"
    if loc.kind == "an":
        if sz == 2:
            return (
                f"cpu->a[{loc.reg}] = "
                f"(uint32_t)(int32_t)(int16_t)(({val_expr}) & 0xFFFFu);"
            )
        return f"cpu->a[{loc.reg}] = ({val_expr});"
    direct = _direct_mem(loc, sz)
    if direct is not None and direct[0] == "aot_wram":
        base, off = direct
        if sz == 1:
            return f"{base}[0x{off:04X}u] = (uint8_t)({val_expr});"
        if sz == 2:
            return f"aot_be_w16({base} + 0x{off:04X}u, (uint16_t)({val_expr}));"
        return f"aot_be_w32({base} + 0x{off:04X}u, (uint32_t)({val_expr}));"
    return f"AOT_MW{sz * 8}({loc.addr_expr}, {val_expr});"


_ROM_SIZE: list[int] = [0]


def _direct_mem(loc: EaLoc, sz: int) -> tuple[str, int] | None:
    """Base pointer and offset for an absolute work RAM or ROM address.

    The runtime always supplies fast_wram and fast_rom with the AOT (EXP-0023),
    so constant addresses there need no helper call.
    """
    if loc.kind != "mem" or loc.mode != 7 or loc.reg not in (0, 1):
        return None
    addr = int(loc.addr_expr[:-1], 16) & 0x00FFFFFF
    if sz > 1 and (addr & 1) != 0:
        return None  # odd word/long access: keep the helper's behavior
    if addr >= 0xE00000:
        off = addr & 0xFFFF
        if off + sz > 0x10000:
            return None
        return "aot_wram", off
    if addr + sz <= _ROM_SIZE[0]:
        return "aot_rom", addr
    return None


# Condition codes as C expressions on cpu->sr (C=1, V=2, Z=4, N=8).
_NV_DIFF = "((((unsigned)cpu->sr >> 3) ^ ((unsigned)cpu->sr >> 1)) & 1u)"
_COND_EXPR = (
    "true",
    "false",
    "((cpu->sr & 0x5u) == 0u)",
    "((cpu->sr & 0x5u) != 0u)",
    "((cpu->sr & 0x1u) == 0u)",
    "((cpu->sr & 0x1u) != 0u)",
    "((cpu->sr & 0x4u) == 0u)",
    "((cpu->sr & 0x4u) != 0u)",
    "((cpu->sr & 0x2u) == 0u)",
    "((cpu->sr & 0x2u) != 0u)",
    "((cpu->sr & 0x8u) == 0u)",
    "((cpu->sr & 0x8u) != 0u)",
    f"({_NV_DIFF} == 0u)",
    f"({_NV_DIFF} != 0u)",
    f"(((cpu->sr & 0x4u) == 0u) && ({_NV_DIFF} == 0u))",
    f"(((cpu->sr & 0x4u) != 0u) || ({_NV_DIFF} != 0u))",
)


def _idx_expr(ext: int) -> str:
    """Brief-extension index (Xn.W/L + d8) as an inline C expression."""
    xreg = (ext >> 12) & 7
    xval = f"cpu->a[{xreg}]" if ext & 0x8000 else f"cpu->d[{xreg}]"
    if (ext & 0x0800) == 0:
        xval = f"(uint32_t)(int32_t)(int16_t){xval}"
    disp = ext & 0xFF
    disp_s = disp - 256 if disp >= 128 else disp
    return f"({xval} + 0x{disp_s & 0xFFFFFFFF:08X}u)"


def _shift_call(stype: int, left: bool, sz: int, val: str, count: str) -> str:
    """Shift helper call: closed form for LSx/ASx, generic for rotates."""
    if stype in (0, 1):
        if count[:-1].isdigit() and count.endswith("u"):
            # An immediate count: the inline form folds to a fixed shift.
            return (
                f"aot_shift_fast(cpu, {'true' if stype == 0 else 'false'}, "
                f"{'true' if left else 'false'}, {sz * 8}u, {val}, {count})"
            )
        kind = ("as" if stype == 0 else "ls") + ("l" if left else "r")
        return f"aot_{kind}_{SZ_SUFFIX[sz]}(cpu, {val}, {count})"
    side = "true" if left else "false"
    return f"aot_shift(cpu, {stype}u, {side}, {sz}u, {val}, {count})"


def _cond(cc: int) -> str:
    """Inline C expression for a 68000 condition code (replaces aot_cond)."""
    return _COND_EXPR[cc & 0x0F]


def _decode_sz2(bits: int) -> int | None:
    b = bits & 3
    if b == 0:
        return 1
    if b == 1:
        return 2
    if b == 2:
        return 4
    return None


@dataclass
class DecodedInsn:
    """One statically decoded 68000 instruction."""

    pc: int
    length: int
    op: int
    lines: list[str]
    fixed_cycles: int | None
    cycles_expr: str
    static_targets: list[int]
    fallthrough: bool
    may_touch_mmio: bool
    branch_target: int | None = None
    indirect_pc_disp: tuple[int, int] | None = None  # (insn_pc, disp_base_pc)
    loop_lines: tuple[str, ...] | None = None
    dead_nzvc_lines: tuple[str, ...] | None = None
    dead_all_lines: tuple[str, ...] | None = None
    # Transfer timing tests the budget after it (is_test_point, EXP-0035).
    test_point: bool = False


def is_test_point(op: int) -> bool:
    """True when transfer timing tests the budget after this opcode
    (m68k_is_test_point): Bcc, BRA, BSR, DBcc, JSR, JMP, RTS, RTE, RTR,
    TRAP, STOP and the instructions that write SR."""
    return (
        (op & 0xF000) == 0x6000
        or (op & 0xF0F8) == 0x50C8
        or (op & 0xFF80) == 0x4E80
        or (op & 0xFFF0) == 0x4E40
        or (op & 0xFFC0) == 0x46C0
        or op in (0x4E72, 0x4E73, 0x4E75, 0x4E77, 0x007C, 0x027C, 0x0A7C)
    )


def _ccr_rw(op: int) -> tuple[int, int]:
    """Return (reads_mask, writes_mask) over CCR bits {C,V,Z,N,X} for op."""
    if op in (0x007C, 0x027C, 0x0A7C, 0x4E73) or (op & 0xFFC0) == 0x46C0:
        return (FLAG_ALL, FLAG_ALL)  # SR writes and RTE (EXP-0071): every flag
    hi = op >> 12
    if hi in (1, 2, 3):
        return (0, 0) if ((op >> 6) & 7) == 1 else (0, FLAG_NZVC)
    if hi == 7:
        return (0, FLAG_NZVC)
    if hi == 6:
        cc = (op >> 8) & 0x0F
        return (0, 0) if cc <= 1 else (_CC_READS[cc], 0)
    if hi == 5:
        if (op & 0x00C0) == 0x00C0:
            return (_CC_READS[(op >> 8) & 0x0F], 0)
        return (0, 0) if ((op >> 3) & 7) == 1 else (0, FLAG_ALL)
    if hi == 4:
        if (op & 0xF1C0) == 0x41C0:
            return (0, 0)  # LEA
        if (op & 0xFFC0) == 0x40C0:
            return (FLAG_ALL, 0)  # MOVE from SR
        if (op & 0xFFC0) == 0x44C0:
            return (0, FLAG_ALL)  # MOVE to CCR
        if (op & 0xF900) == 0x4000 and (op & 0x00C0) != 0x00C0:
            subop = (op >> 9) & 3
            if subop == 0:
                return (FLAG_X | FLAG_Z, FLAG_ALL)  # NEGX
            if subop == 2:
                return (0, FLAG_ALL)  # NEG
            return (0, FLAG_NZVC)  # CLR / NOT
        if (op & 0xFFF8) in (0x4840, 0x4880, 0x48C0):
            return (0, FLAG_NZVC)  # SWAP / EXT
        if (op & 0xFF00) == 0x4A00:
            return (0, FLAG_NZVC)  # TST
        return (0, 0)  # PEA, MOVEM, LINK, UNLK, NOP, RTS, JSR, JMP
    if hi == 0:
        if op in (0x003C, 0x023C, 0x0A3C):
            return (FLAG_ALL, FLAG_ALL)  # ORI / ANDI / EORI to CCR keep the other bits
        if (op & 0x0100) != 0 or (op & 0xFF00) == 0x0800:
            return (0, FLAG_Z)
        kind = (op >> 9) & 7
        if kind in (0, 1, 5, 6):
            return (0, FLAG_NZVC)
        if kind in (2, 3):
            return (0, FLAG_ALL)
        return (FLAG_ALL, 0)
    if hi == 8:
        if (op & 0x01F0) == 0x0100:
            return (FLAG_X | FLAG_Z, FLAG_ALL)  # SBCD: X in, Z only cleared
        if (op & 0x00C0) == 0x00C0:
            return (FLAG_N | FLAG_Z, FLAG_NZVC)
        return (0, FLAG_NZVC)
    if hi in (9, 0xD):
        if ((op >> 6) & 7) in (3, 7):
            return (0, 0)  # ADDA / SUBA
        if (op & 0x0130) == 0x0100:
            return (FLAG_X | FLAG_Z, FLAG_ALL)  # ADDX / SUBX
        return (0, FLAG_ALL)
    if hi == 0xB:
        return (0, FLAG_NZVC)
    if hi == 0xC:
        if (op & 0x01F0) == 0x0100:
            return (FLAG_X | FLAG_Z, FLAG_ALL)  # ABCD: X in, Z only cleared
        if (op & 0x01F8) in (0x0140, 0x0148, 0x0188):
            return (0, 0)  # EXG
        return (0, FLAG_NZVC)
    if hi == 0xE:
        if (op & 0x00C0) == 0x00C0:
            stype = (op >> 9) & 3
            if stype == 2:
                return (FLAG_X, FLAG_ALL)
            if stype == 3:
                return (0, FLAG_NZVC)
            return (0, FLAG_ALL)
        stype = (op >> 3) & 3
        is_reg = (op & 0x0020) != 0
        writes = FLAG_NZVC if is_reg else FLAG_ALL
        if stype == 2:
            return (FLAG_X, writes)
        if stype == 3:
            return (0, FLAG_NZVC)
        return (0, writes)
    return (FLAG_ALL, 0)


def _is_idle_wram_poll(rom: RomReader, pc: int) -> bool:
    """Return True if pc starts `TST (wram); B{NE,EQ}.S -disp` handled by spin-skip."""
    op1 = rom.u16(pc)
    if op1 not in (0x4A38, 0x4A78, 0x4AB8, 0x4A39, 0x4A79, 0x4AB9):
        return False
    len1 = 4 if (op1 & 7) == 0 else 6
    if len1 == 4:
        w = rom.s16(pc + 2)
        if w is None:
            return False
        target = w & 0x00FFFFFF
    else:
        t32 = rom.u32(pc + 2)
        if t32 is None:
            return False
        target = t32 & 0x00FFFFFF
    if target < 0xE00000:
        return False
    op2 = rom.u16(pc + len1)
    if op2 is None or (op2 & 0xFE00) != 0x6600:
        return False
    return _s8(op2 & 0xFF) == -(len1 + 2)


def decode_insn(rom: RomReader, pc: int) -> DecodedInsn | None:
    """Decode one 68000 instruction at pc, or return None to fall back."""
    insn = _decode_insn(rom, pc)
    if insn is not None:
        insn.test_point = is_test_point(insn.op)
    return insn


def _decode_insn(rom: RomReader, pc: int) -> DecodedInsn | None:
    if (pc & 1) != 0 or _is_idle_wram_poll(rom, pc):
        return None
    op = rom.u16(pc)
    if op is None:
        return None

    hi = op >> 12
    pfx = f"i_{pc:06x}"

    if hi == 0x0:
        return _decode_group0(rom, pc, op, pfx)
    if hi in (0x1, 0x2, 0x3):
        sz = {0x1: 1, 0x3: 2, 0x2: 4}[hi]
        return _decode_move(rom, pc, op, sz, pfx)
    if hi == 0x4:
        return _decode_group4(rom, pc, op, pfx)
    if hi == 0x5:
        return _decode_group5(rom, pc, op, pfx)
    if hi == 0x6:
        return _decode_group6(rom, pc, op)
    if hi == 0x7:
        if (op & 0x0100) != 0:
            return None
        dn = (op >> 9) & 7
        imm_s32 = _s8(op & 0xFF) & 0xFFFFFFFF
        lines = [
            f"cpu->d[{dn}] = 0x{imm_s32:08X}u;",
            f"aot_nz_l(cpu, 0x{imm_s32:08X}u);",
        ]
        return DecodedInsn(
            pc, 2, op, lines, 4, "4u", [], True, False,
            dead_nzvc_lines=(lines[0],),
        )
    if hi == 0x8:
        return _decode_group8(rom, pc, op, pfx)
    if hi in (0x9, 0xD):
        return _decode_add_sub(rom, pc, op, hi == 0xD, pfx)
    if hi == 0xB:
        return _decode_group_b(rom, pc, op, pfx)
    if hi == 0xC:
        return _decode_group_c(rom, pc, op, pfx)
    if hi == 0xE:
        return _decode_group_e(rom, pc, op, pfx)
    return None


def _decode_group0(rom: RomReader, pc: int, op: int, pfx: str) -> DecodedInsn | None:
    if (op & 0xF138) == 0x0108:
        return None  # MOVEP -> fallback

    # ORI / ANDI / EORI #imm,CCR (EXP-0069). The SR forms still fall back:
    # they can unmask interrupts and are test points.
    if op in (0x003C, 0x023C, 0x0A3C):
        imm = rom.u16(pc + 2)
        if imm is None:
            return None
        imm &= 0x1F
        if op == 0x003C:
            lines = [f"cpu->sr = (uint16_t)(cpu->sr | 0x{imm:02X}u);"]
        elif op == 0x023C:
            lines = [f"cpu->sr = (uint16_t)(cpu->sr & (uint16_t)~(AOT_SR_CCR_MASK & ~0x{imm:02X}u));"]
        else:
            lines = [f"cpu->sr = (uint16_t)(cpu->sr ^ 0x{imm:02X}u);"]
        return DecodedInsn(pc, 4, op, lines, 20, "20u", [], True, False)

    if (op & 0x0100) != 0:
        bit_op = (op >> 6) & 3
        dn = (op >> 9) & 7
        ea = op & 0x3F
        mode = (ea >> 3) & 7
        sz = 4 if mode == 0 else 1
        allow = EA_DATA if bit_op == 0 else EA_DATA_ALT
        loc = _resolve_ea(rom, ea, sz, allow, pc + 2, f"{pfx}_b")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(f"uint32_t {pfx}_v = {_ea_read_expr(loc, sz)};")
        bmask_shift = "31u" if loc.kind == "dn" else "7u"
        lines.append(f"uint32_t {pfx}_m = aot_pow2[cpu->d[{dn}] & {bmask_shift}];")
        lines.append(
            f"if (({pfx}_v & {pfx}_m) == 0u) cpu->sr |= AOT_SR_Z; "
            "else cpu->sr &= (uint16_t)~AOT_SR_Z;"
        )
        if bit_op == 1:
            lines.append(_ea_write_stmt(loc, sz, f"{pfx}_v ^ {pfx}_m"))
        elif bit_op == 2:
            lines.append(_ea_write_stmt(loc, sz, f"{pfx}_v & ~{pfx}_m"))
        elif bit_op == 3:
            lines.append(_ea_write_stmt(loc, sz, f"{pfx}_v | {pfx}_m"))
        if loc.kind == "dn" and bit_op != 0:
            # BCHG/BSET take 6 and BCLR 8, plus 2 when the bit number is 16..31.
            base = 8 if bit_op == 2 else 6
            lines.append(f"cyc += {base}u + (({pfx}_m >= 0x10000u) ? 2u : 0u);")
            return DecodedInsn(
                pc, 2 + loc.ext_len, op, lines, None, "", [], True, loc.may_touch_mmio
            )
        if loc.kind == "dn":
            cyc = 6
        else:
            cyc = (4 if bit_op == 0 else 8) + ea_time(loc.mode, loc.reg, 1)
        if bit_op == 0:
            dead_z = () if loc.kind == "dn" else (*loc.setup_lines, f"(void){_ea_read_expr(loc, sz)};")
        else:
            dead_z = (*lines[:-2], lines[-1])
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
            dead_nzvc_lines=dead_z,
        )

    if (op & 0xFF00) == 0x0800:
        bit_op = (op >> 6) & 3
        bit_imm_w = rom.u16(pc + 2)
        if bit_imm_w is None:
            return None
        bitnum = bit_imm_w & 0xFF
        ea = op & 0x3F
        mode = (ea >> 3) & 7
        sz = 4 if mode == 0 else 1
        allow = (EA_DATA & ~EA_ALLOW_IMM) if bit_op == 0 else EA_DATA_ALT
        loc = _resolve_ea(rom, ea, sz, allow, pc + 4, f"{pfx}_b")
        if loc is None:
            return None
        bmask = 1 << (bitnum & (31 if loc.kind == "dn" else 7))
        lines = list(loc.setup_lines)
        lines.append(f"uint32_t {pfx}_v = {_ea_read_expr(loc, sz)};")
        lines.append(
            f"if (({pfx}_v & 0x{bmask:08X}u) == 0u) cpu->sr |= AOT_SR_Z; "
            "else cpu->sr &= (uint16_t)~AOT_SR_Z;"
        )
        if bit_op == 1:
            lines.append(_ea_write_stmt(loc, sz, f"{pfx}_v ^ 0x{bmask:08X}u"))
        elif bit_op == 2:
            lines.append(_ea_write_stmt(loc, sz, f"{pfx}_v & ~0x{bmask:08X}u"))
        elif bit_op == 3:
            lines.append(_ea_write_stmt(loc, sz, f"{pfx}_v | 0x{bmask:08X}u"))
        if loc.kind == "dn":
            if bit_op == 0:
                cyc = 10
            else:
                cyc = (12 if bit_op == 2 else 10) + (2 if (bitnum & 31) >= 16 else 0)
        else:
            cyc = (8 if bit_op == 0 else 12) + ea_time(loc.mode, loc.reg, 1)
        if bit_op == 0:
            dead_z = () if loc.kind == "dn" else (*loc.setup_lines, f"(void){_ea_read_expr(loc, sz)};")
        else:
            dead_z = (*lines[:-2], lines[-1])
        return DecodedInsn(
            pc, 4 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
            dead_nzvc_lines=dead_z,
        )

    if op in (0x003C, 0x023C, 0x0A3C, 0x007C, 0x027C, 0x0A7C):
        return None  # CCR/SR immediate variants -> fallback

    sz_opt = _decode_sz2(op >> 6)
    kind = (op >> 9) & 7
    if sz_opt is None or kind in (4, 7):
        return None
    sz = sz_opt

    imm_len = 4 if sz == 4 else 2
    if sz in (1, 2):
        imm_w = rom.u16(pc + 2)
        if imm_w is None:
            return None
        imm = imm_w & 0xFF if sz == 1 else imm_w
    else:
        imm_l = rom.u32(pc + 2)
        if imm_l is None:
            return None
        imm = imm_l

    allow = (EA_DATA & ~EA_ALLOW_IMM) if kind == 6 else EA_DATA_ALT
    loc = _resolve_ea(rom, op & 0x3F, sz, allow, pc + 2 + imm_len, f"{pfx}_d")
    if loc is None:
        return None

    lines = list(loc.setup_lines)
    lines.append(f"uint32_t {pfx}_dst = {_ea_read_expr(loc, sz)};")
    sfx = SZ_SUFFIX[sz]
    dead_nzvc: tuple[str, ...] | None = None
    dead_all: tuple[str, ...] | None = None
    if kind == 0:  # ORI
        lines.append(f"uint32_t {pfx}_res = {pfx}_dst | 0x{imm:08X}u;")
        lines.append(_ea_write_stmt(loc, sz, f"{pfx}_res"))
        dead_nzvc = tuple(lines)
        lines.append(f"aot_nz_{sfx}(cpu, {pfx}_res);")
    elif kind == 1:  # ANDI
        lines.append(f"uint32_t {pfx}_res = {pfx}_dst & 0x{imm:08X}u;")
        lines.append(_ea_write_stmt(loc, sz, f"{pfx}_res"))
        dead_nzvc = tuple(lines)
        lines.append(f"aot_nz_{sfx}(cpu, {pfx}_res);")
    elif kind == 2:  # SUBI
        lines.append(
            f"uint32_t {pfx}_res = aot_sub_{sfx}(cpu, {pfx}_dst, 0x{imm:08X}u);"
        )
        lines.append(_ea_write_stmt(loc, sz, f"{pfx}_res"))
        dead_all = (
            *loc.setup_lines,
            f"uint32_t {pfx}_res = ({_ea_read_expr(loc, sz)} - 0x{imm:08X}u) & {SZ_MASK[sz]};",
            _ea_write_stmt(loc, sz, f"{pfx}_res"),
        )
    elif kind == 3:  # ADDI
        lines.append(
            f"uint32_t {pfx}_res = aot_add_{sfx}(cpu, {pfx}_dst, 0x{imm:08X}u);"
        )
        lines.append(_ea_write_stmt(loc, sz, f"{pfx}_res"))
        dead_all = (
            *loc.setup_lines,
            f"uint32_t {pfx}_res = ({_ea_read_expr(loc, sz)} + 0x{imm:08X}u) & {SZ_MASK[sz]};",
            _ea_write_stmt(loc, sz, f"{pfx}_res"),
        )
    elif kind == 5:  # EORI
        lines.append(f"uint32_t {pfx}_res = {pfx}_dst ^ 0x{imm:08X}u;")
        lines.append(_ea_write_stmt(loc, sz, f"{pfx}_res"))
        dead_nzvc = tuple(lines)
        lines.append(f"aot_nz_{sfx}(cpu, {pfx}_res);")
    else:  # CMPI
        lines.append(f"aot_cmp_{sfx}(cpu, {pfx}_dst, 0x{imm:08X}u);")
        dead_nzvc = () if loc.kind == "dn" else (*loc.setup_lines, f"(void){_ea_read_expr(loc, sz)};")

    if loc.kind == "dn":
        cyc = (14 if kind == 6 else 16) if sz == 4 else 8
    elif kind == 6:
        cyc = (12 if sz == 4 else 8) + ea_time(loc.mode, loc.reg, sz)
    else:
        cyc = (20 if sz == 4 else 12) + ea_time(loc.mode, loc.reg, sz)
    return DecodedInsn(
        pc,
        2 + imm_len + loc.ext_len,
        op,
        lines,
        cyc,
        f"{cyc}u",
        [],
        True,
        loc.may_touch_mmio,
        dead_nzvc_lines=dead_nzvc,
        dead_all_lines=dead_all,
    )


def _decode_move(
    rom: RomReader, pc: int, op: int, sz: int, pfx: str
) -> DecodedInsn | None:
    src_ea = op & 0x3F
    dst_reg = (op >> 9) & 7
    dst_mode = (op >> 6) & 7
    dst_ea = (dst_mode << 3) | dst_reg

    src = _resolve_ea(rom, src_ea, sz, EA_ALL, pc + 2, f"{pfx}_s")
    if src is None:
        return None
    lines = list(src.setup_lines)
    lines.append(f"uint32_t {pfx}_v = {_ea_read_expr(src, sz)};")

    cyc = 4 + ea_time(src.mode, src.reg, sz)
    if dst_mode == 1:
        if sz == 1:
            return None
        if sz == 2:
            lines.append(
                f"cpu->a[{dst_reg}] = (uint32_t)(int32_t)(int16_t)({pfx}_v & 0xFFFFu);"
            )
        else:
            lines.append(f"cpu->a[{dst_reg}] = {pfx}_v;")
        return DecodedInsn(
            pc, 2 + src.ext_len, op, lines, cyc, f"{cyc}u", [], True, src.may_touch_mmio
        )

    dst = _resolve_ea(rom, dst_ea, sz, EA_DATA_ALT, pc + 2 + src.ext_len, f"{pfx}_d")
    if dst is None:
        return None
    lines.extend(dst.setup_lines)
    lines.append(_ea_write_stmt(dst, sz, f"{pfx}_v"))
    dead_nzvc = tuple(lines)
    lines.append(f"aot_nz_{SZ_SUFFIX[sz]}(cpu, {pfx}_v);")
    cyc += move_dst_time(dst.mode, dst.reg, sz)
    return DecodedInsn(
        pc,
        2 + src.ext_len + dst.ext_len,
        op,
        lines,
        cyc,
        f"{cyc}u",
        [],
        True,
        src.may_touch_mmio or dst.may_touch_mmio,
        dead_nzvc_lines=dead_nzvc,
    )


def _decode_group4(rom: RomReader, pc: int, op: int, pfx: str) -> DecodedInsn | None:
    if op == 0x4AFC or (op & 0xF1C0) == 0x4180:
        return None  # ILLEGAL, CHK -> fallback

    # LEA <ea>, An
    if (op & 0xF1C0) == 0x41C0:
        loc = _resolve_ea(rom, op & 0x3F, 4, EA_CTRL, pc + 2, f"{pfx}_l")
        if loc is None:
            return None
        an = (op >> 9) & 7
        lines = list(loc.setup_lines)
        lines.append(f"cpu->a[{an}] = {loc.addr_expr};")
        cyc = ctrl_time(loc.mode, loc.reg, "lea")
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, False
        )

    # MOVE from SR
    if (op & 0xFFC0) == 0x40C0:
        loc = _resolve_ea(rom, op & 0x3F, 2, EA_DATA_ALT, pc + 2, f"{pfx}_sr")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(_ea_write_stmt(loc, 2, "cpu->sr"))
        cyc = 6 if loc.kind == "dn" else 8 + ea_time(loc.mode, loc.reg, 2)
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio
        )

    # MOVE <ea>,CCR (MOVE to SR still falls back: it can unmask interrupts)
    if (op & 0xFFC0) == 0x44C0:
        loc = _resolve_ea(rom, op & 0x3F, 2, EA_DATA, pc + 2, f"{pfx}_ccr")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(
            f"cpu->sr = (uint16_t)((cpu->sr & (uint16_t)~AOT_SR_CCR_MASK) | "
            f"({_ea_read_expr(loc, 2)} & AOT_SR_CCR_MASK));"
        )
        cyc = 12 + ea_time(loc.mode, loc.reg, 2)
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio
        )

    if (op & 0xFFC0) == 0x46C0:
        return None  # MOVE to SR -> fallback

    # NEGX / CLR / NEG / NOT
    if (op & 0xF900) == 0x4000 and (op & 0x00C0) != 0x00C0:
        sz = _decode_sz2(op >> 6)
        if sz is None:
            return None
        loc = _resolve_ea(rom, op & 0x3F, sz, EA_DATA_ALT, pc + 2, f"{pfx}_n")
        if loc is None:
            return None
        subop = (op >> 9) & 3
        sfx = SZ_SUFFIX[sz]
        lines = list(loc.setup_lines)
        dead_nzvc: tuple[str, ...] | None = None
        dead_all: tuple[str, ...] | None = None
        if subop == 1:  # CLR
            lines.append(_ea_write_stmt(loc, sz, "0u"))
            dead_nzvc = tuple(lines)
            lines.append(f"aot_nz_{sfx}(cpu, 0u);")
        else:
            lines.append(f"uint32_t {pfx}_v = {_ea_read_expr(loc, sz)};")
            if subop == 0:  # NEGX
                lines.append(
                    f"uint32_t {pfx}_res = "
                    f"aot_sub(cpu, 0u, {pfx}_v, {sz}u, true, true, true);"
                )
            elif subop == 2:  # NEG
                lines.append(f"uint32_t {pfx}_res = aot_sub_{sfx}(cpu, 0u, {pfx}_v);")
                dead_all = (
                    *loc.setup_lines,
                    f"uint32_t {pfx}_res = (0u - {_ea_read_expr(loc, sz)}) & {SZ_MASK[sz]};",
                    _ea_write_stmt(loc, sz, f"{pfx}_res"),
                )
            else:  # NOT
                lines.append(f"uint32_t {pfx}_res = (~{pfx}_v) & {SZ_MASK[sz]};")
                lines.append(f"aot_nz_{sfx}(cpu, {pfx}_res);")
            lines.append(_ea_write_stmt(loc, sz, f"{pfx}_res"))
            if subop == 3:
                dead_nzvc = (lines[0], *lines[1:-2], lines[-1])
        if loc.kind == "dn":
            cyc = 6 if sz == 4 else 4
        else:
            cyc = (12 if sz == 4 else 8) + ea_time(loc.mode, loc.reg, sz)
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
            dead_nzvc_lines=dead_nzvc,
            dead_all_lines=dead_all,
        )

    if (op & 0xFFC0) == 0x4800:
        return None  # NBCD -> fallback

    # SWAP
    if (op & 0xFFF8) == 0x4840:
        reg = op & 7
        lines = [
            f"uint32_t {pfx}_v = cpu->d[{reg}];",
            f"uint32_t {pfx}_r = ({pfx}_v >> 16) | ({pfx}_v << 16);",
            f"cpu->d[{reg}] = {pfx}_r;",
            f"aot_nz_l(cpu, {pfx}_r);",
        ]
        return DecodedInsn(pc, 2, op, lines, 4, "4u", [], True, False, dead_nzvc_lines=tuple(lines[:-1]))

    # PEA
    if (op & 0xFFC0) == 0x4840:
        loc = _resolve_ea(rom, op & 0x3F, 4, EA_CTRL, pc + 2, f"{pfx}_p")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append("cpu->a[7] -= 4u;")
        lines.append(f"AOT_MW32(cpu->a[7], {loc.addr_expr});")
        cyc = ctrl_time(loc.mode, loc.reg, "pea")
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, False
        )

    # EXT.W / EXT.L
    if (op & 0xFFF8) == 0x4880:
        reg = op & 7
        lines = [
            f"uint16_t {pfx}_r = (uint16_t)(int16_t)(int8_t)(cpu->d[{reg}] & 0xFFu);",
            f"AOT_DW({reg}) = {pfx}_r;",
            f"aot_nz_w(cpu, {pfx}_r);",
        ]
        return DecodedInsn(pc, 2, op, lines, 4, "4u", [], True, False, dead_nzvc_lines=tuple(lines[:-1]))

    if (op & 0xFFF8) == 0x48C0:
        reg = op & 7
        lines = [
            f"uint32_t {pfx}_r = "
            f"(uint32_t)(int32_t)(int16_t)(cpu->d[{reg}] & 0xFFFFu);",
            f"cpu->d[{reg}] = {pfx}_r;",
            f"aot_nz_l(cpu, {pfx}_r);",
        ]
        return DecodedInsn(pc, 2, op, lines, 4, "4u", [], True, False, dead_nzvc_lines=tuple(lines[:-1]))

    # MOVEM
    if (op & 0xFB80) == 0x4880 and (op & 0x0038) != 0:
        mask = rom.u16(pc + 2)
        if mask is None:
            return None
        to_reg = (op & 0x0400) != 0
        is_long = (op & 0x0040) != 0
        sz = 4 if is_long else 2
        ea = op & 0x3F
        mode = (ea >> 3) & 7
        reg = ea & 7
        if not to_reg:
            if mode == 4:
                ext_len = 0
                setup: tuple[str, ...] = ()
                addr_expr = f"cpu->a[{reg}]"
            else:
                loc = _resolve_ea(rom, ea, sz, EA_CTRL_ALT, pc + 4, f"{pfx}_m")
                if loc is None:
                    return None
                ext_len = loc.ext_len
                setup = loc.setup_lines
                addr_expr = loc.addr_expr
            cyc = ctrl_time(mode, reg, "movem_m") + _popcount16(mask) * (
                8 if is_long else 4
            )
            lines = list(setup)
            if is_long:
                lines.append(f"AOT_REFRESH_SKIP({_popcount16(mask) * 8}u);")
            lines.append(
                f"cyc = aot_movem_store(cpu, 0x{mask:04X}u, {mode}u, {reg}u, "
                f"{addr_expr}, {'true' if is_long else 'false'}, cyc);"
            )
            return DecodedInsn(
                pc, 4 + ext_len, op, lines, cyc, f"{cyc}u", [], True, reg != 7
            )
        else:
            if mode == 3:
                ext_len = 0
                setup = ()
                addr_expr = f"cpu->a[{reg}]"
            else:
                loc = _resolve_ea(rom, ea, sz, EA_CTRL, pc + 4, f"{pfx}_m")
                if loc is None:
                    return None
                ext_len = loc.ext_len
                setup = loc.setup_lines
                addr_expr = loc.addr_expr
            cyc = ctrl_time(mode, reg, "movem_r") + _popcount16(mask) * (
                8 if is_long else 4
            )
            lines = list(setup)
            if is_long:
                lines.append(f"AOT_REFRESH_SKIP({_popcount16(mask) * 8}u);")
            lines.append(
                f"aot_movem_load(cpu, 0x{mask:04X}u, {mode}u, {reg}u, "
                f"{addr_expr}, {'true' if is_long else 'false'}, cyc);"
            )
            return DecodedInsn(
                pc, 4 + ext_len, op, lines, cyc, f"{cyc}u", [], True, reg != 7
            )

    # TST / TAS
    if (op & 0xFF00) == 0x4A00:
        if (op & 0x00C0) == 0x00C0:
            return None  # TAS -> fallback
        sz = _decode_sz2(op >> 6)
        if sz is None:
            return None
        loc = _resolve_ea(rom, op & 0x3F, sz, EA_DATA_ALT, pc + 2, f"{pfx}_t")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(f"aot_nz_{SZ_SUFFIX[sz]}(cpu, {_ea_read_expr(loc, sz)});")
        cyc = 4 + ea_time(loc.mode, loc.reg, sz)
        dead_nzvc = () if loc.kind == "dn" else (*loc.setup_lines, f"(void){_ea_read_expr(loc, sz)};")
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
            dead_nzvc_lines=dead_nzvc,
        )

    # LINK / UNLK / NOP / RTS
    if (op & 0xFFF8) == 0x4E50:
        disp = rom.s16(pc + 2)
        if disp is None:
            return None
        reg = op & 7
        disp_u32 = disp & 0xFFFFFFFF
        lines = [
            "cpu->a[7] -= 4u;",
            f"AOT_MW32(cpu->a[7], cpu->a[{reg}]);",
            f"cpu->a[{reg}] = cpu->a[7];",
            f"cpu->a[7] += 0x{disp_u32:08X}u;",
        ]
        return DecodedInsn(pc, 4, op, lines, 16, "16u", [], True, False)

    if (op & 0xFFF8) == 0x4E58:
        reg = op & 7
        lines = [
            f"cpu->a[7] = cpu->a[{reg}];",
            f"cpu->a[{reg}] = AOT_MR32(cpu->a[7]);",
            "cpu->a[7] += 4u;",
        ]
        return DecodedInsn(pc, 2, op, lines, 12, "12u", [], True, False)

    if op == 0x4E71:
        return DecodedInsn(pc, 2, op, [], 4, "4u", [], True, False)

    if op == 0x4E75:
        lines = [
            "exit_pc = AOT_MR32(cpu->a[7]);",
            "cpu->a[7] += 4u;",
        ]
        return DecodedInsn(pc, 2, op, lines, 16, "16u", [], False, False)

    # JSR <ea>
    if (op & 0xFFC0) == 0x4E80:
        loc = _resolve_ea(rom, op & 0x3F, 4, EA_CTRL, pc + 2, f"{pfx}_j")
        if loc is None:
            return None
        length = 2 + loc.ext_len
        next_pc = (pc + length) & 0x00FFFFFF
        lines = list(loc.setup_lines)
        lines.append("cpu->a[7] -= 4u;")
        lines.append(f"AOT_MW32(cpu->a[7], 0x{next_pc:08X}u);")
        lines.append(f"exit_pc = {loc.addr_expr};")
        targets: list[int] = []
        jtab: tuple[int, int] | None = None
        if loc.mode == 7 and loc.reg in (0, 1, 2):
            tgt = int(loc.addr_expr[:-1], 16) & 0x00FFFFFF
            if tgt < rom.size and (tgt & 1) == 0:
                targets.append(tgt)
        elif loc.mode == 7 and loc.reg == 3:
            ext_w = rom.u16(pc + 2)
            if ext_w is not None:
                jtab = (pc, (pc + 2 + _s8(ext_w & 0xFF)) & 0x00FFFFFF)
        targets.append(next_pc)
        cyc = ctrl_time(loc.mode, loc.reg, "jsr")
        return DecodedInsn(
            pc,
            length,
            op,
            lines,
            cyc,
            f"{cyc}u",
            targets,
            False,
            False,
            indirect_pc_disp=jtab,
        )

    # JMP <ea>
    if (op & 0xFFC0) == 0x4EC0:
        loc = _resolve_ea(rom, op & 0x3F, 4, EA_CTRL, pc + 2, f"{pfx}_j")
        if loc is None:
            return None
        length = 2 + loc.ext_len
        lines = list(loc.setup_lines)
        lines.append(f"exit_pc = {loc.addr_expr};")
        targets = []
        jtab = None
        if loc.mode == 7 and loc.reg in (0, 1, 2):
            tgt = int(loc.addr_expr[:-1], 16) & 0x00FFFFFF
            if tgt < rom.size and (tgt & 1) == 0:
                targets.append(tgt)
        elif loc.mode == 7 and loc.reg == 3:
            ext_w = rom.u16(pc + 2)
            if ext_w is not None:
                jtab = (pc, (pc + 2 + _s8(ext_w & 0xFF)) & 0x00FFFFFF)
        cyc = ctrl_time(loc.mode, loc.reg, "jmp")
        return DecodedInsn(
            pc,
            length,
            op,
            lines,
            cyc,
            f"{cyc}u",
            targets,
            False,
            False,  # JMP computes an address; it reads no memory
            indirect_pc_disp=jtab,
        )

    return None


def _decode_group5(rom: RomReader, pc: int, op: int, pfx: str) -> DecodedInsn | None:
    if (op & 0x00C0) == 0x00C0:
        cc = (op >> 8) & 0x0F
        if (op & 0x0038) == 0x0008:  # DBcc
            disp = rom.s16(pc + 2)
            if disp is None:
                return None
            reg = op & 7
            target = (pc + 2 + disp) & 0x00FFFFFF
            next_pc = (pc + 4) & 0x00FFFFFF
            targets = [t for t in (target, next_pc) if t < rom.size and (t & 1) == 0]
            if cc == 1:  # DBRA / DBF (condition F never holds)
                lines = [
                    f"uint16_t {pfx}_cnt = (uint16_t)((cpu->d[{reg}] & 0xFFFFu) - 1u);",
                    f"AOT_DW({reg}) = {pfx}_cnt;",
                    f"if ({pfx}_cnt != 0xFFFFu) {{",
                    "    cyc += 10u;",
                    f"    exit_pc = 0x{target:08X}u;",
                    "} else {",
                    "    cyc += 14u;",
                    f"    exit_pc = 0x{next_pc:08X}u;",
                    "}",
                ]
            else:
                cond_expr = f"!{_cond(cc)}"
                lines = [
                    f"if ({cond_expr}) {{",
                    f"    uint16_t {pfx}_cnt = "
                    f"(uint16_t)((cpu->d[{reg}] & 0xFFFFu) - 1u);",
                    f"    AOT_DW({reg}) = {pfx}_cnt;",
                    f"    if ({pfx}_cnt != 0xFFFFu) {{",
                    "        cyc += 10u;",
                    f"        exit_pc = 0x{target:08X}u;",
                    "    } else {",
                    "        cyc += 14u;",
                    f"        exit_pc = 0x{next_pc:08X}u;",
                    "    }",
                    "} else {",
                    "    cyc += 12u;",
                    f"    exit_pc = 0x{next_pc:08X}u;",
                    "}",
                ]
            return DecodedInsn(
                pc,
                4,
                op,
                lines,
                None,
                "",
                targets,
                False,
                False,
                branch_target=target,
            )
        # Scc
        loc = _resolve_ea(rom, op & 0x3F, 1, EA_DATA_ALT, pc + 2, f"{pfx}_s")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        if loc.kind == "dn":
            lines.append(f"bool {pfx}_c = {_cond(cc)};")
            lines.append(_ea_write_stmt(loc, 1, f"{pfx}_c ? 0xFFu : 0x00u"))
            lines.append(f"cyc += {pfx}_c ? 6u : 4u;")
            return DecodedInsn(pc, 2, op, lines, None, "", [], True, False)
        lines.append(
            _ea_write_stmt(loc, 1, f"{_cond(cc)} ? 0xFFu : 0x00u")
        )
        cyc = 8 + ea_time(loc.mode, loc.reg, 1)
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio
        )

    # ADDQ / SUBQ
    sz = _decode_sz2(op >> 6)
    if sz is None:
        return None
    imm = (op >> 9) & 7
    if imm == 0:
        imm = 8
    is_sub = (op & 0x0100) != 0
    loc = _resolve_ea(rom, op & 0x3F, sz, EA_ALT, pc + 2, f"{pfx}_q")
    if loc is None:
        return None
    lines = list(loc.setup_lines)
    if loc.kind == "an":
        op_ch = "-=" if is_sub else "+="
        lines.append(f"cpu->a[{loc.reg}] {op_ch} {imm}u;")
        return DecodedInsn(pc, 2 + loc.ext_len, op, lines, 8, "8u", [], True, False)
    lines.append(f"uint32_t {pfx}_dst = {_ea_read_expr(loc, sz)};")
    fn = "aot_sub" if is_sub else "aot_add"
    op_ch = "-" if is_sub else "+"
    sfx = SZ_SUFFIX[sz]
    lines.append(f"uint32_t {pfx}_res = {fn}_{sfx}(cpu, {pfx}_dst, {imm}u);")
    lines.append(_ea_write_stmt(loc, sz, f"{pfx}_res"))
    dead_all = (
        *loc.setup_lines,
        f"uint32_t {pfx}_res = ({_ea_read_expr(loc, sz)} {op_ch} {imm}u) & {SZ_MASK[sz]};",
        _ea_write_stmt(loc, sz, f"{pfx}_res"),
    )
    if loc.kind == "dn":
        cyc = 8 if sz == 4 else 4
    else:
        cyc = (12 if sz == 4 else 8) + ea_time(loc.mode, loc.reg, sz)
    loop_lines = None
    if sz == 2 and not is_sub and loc.mode == 3:
        loop_lines = (
            *loc.setup_lines,
            f"cyc = aot_addq_w_mem(cpu, {loc.addr_expr}, {imm}u, cyc);",
        )
    return DecodedInsn(
        pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
        loop_lines=loop_lines,
        dead_all_lines=dead_all,
    )


def _decode_group6(rom: RomReader, pc: int, op: int) -> DecodedInsn | None:
    cc = (op >> 8) & 0x0F
    disp = _s8(op & 0xFF)
    length = 2
    if disp == 0:
        disp16 = rom.s16(pc + 2)
        if disp16 is None:
            return None
        disp = disp16
        length = 4
    target = (pc + 2 + disp) & 0x00FFFFFF
    next_pc = (pc + length) & 0x00FFFFFF

    if cc == 1:  # BSR
        lines = [
            "cpu->a[7] -= 4u;",
            f"AOT_MW32(cpu->a[7], 0x{next_pc:08X}u);",
            f"exit_pc = 0x{target:08X}u;",
        ]
        targets = [t for t in (target, next_pc) if t < rom.size and (t & 1) == 0]
        return DecodedInsn(pc, length, op, lines, 18, "18u", targets, False, False)

    if cc == 0:  # BRA
        lines = [f"exit_pc = 0x{target:08X}u;"]
        targets = [target] if target < rom.size and (target & 1) == 0 else []
        return DecodedInsn(pc, length, op, lines, 10, "10u", targets, False, False)

    # Conditional Bcc
    lines = [
        f"if ({_cond(cc)}) {{",
        "    cyc += 10u;",
        f"    exit_pc = 0x{target:08X}u;",
        "} else {",
        f"    cyc += {12 if length == 4 else 8}u;",
        f"    exit_pc = 0x{next_pc:08X}u;",
        "}",
    ]
    targets = [t for t in (target, next_pc) if t < rom.size and (t & 1) == 0]
    return DecodedInsn(
        pc,
        length,
        op,
        lines,
        None,
        "",
        targets,
        False,
        False,
        branch_target=target,
    )


def _decode_bcd(pc: int, op: int, pfx: str, verb: str) -> DecodedInsn:
    """ABCD / SBCD (EXP-0069), as the interpreter's exec_group8 and exec_group_c."""
    rx = (op >> 9) & 7
    ry = op & 7
    if (op & 0x0008) != 0:
        loc_s = EaLoc("mem", 4, ry, 0, (), f"cpu->a[{ry}]", 0, True)
        loc_d = EaLoc("mem", 4, rx, 0, (), f"cpu->a[{rx}]", 0, True)
        lines = [
            f"cpu->a[{ry}] -= {2 if ry == 7 else 1}u;",
            f"uint8_t {pfx}_s = (uint8_t)({_ea_read_expr(loc_s, 1)});",
            f"cpu->a[{rx}] -= {2 if rx == 7 else 1}u;",
            f"uint8_t {pfx}_d = (uint8_t)({_ea_read_expr(loc_d, 1)});",
            f"uint8_t {pfx}_r = aot_bcd_{verb}(cpu, {pfx}_d, {pfx}_s);",
            _ea_write_stmt(loc_d, 1, f"{pfx}_r"),
        ]
        return DecodedInsn(pc, 2, op, lines, 18, "18u", [], True, True)
    lines = [
        f"cpu->d[{rx}] = (cpu->d[{rx}] & 0xFFFFFF00u) | aot_bcd_{verb}(cpu, "
        f"(uint8_t)(cpu->d[{rx}] & 0xFFu), (uint8_t)(cpu->d[{ry}] & 0xFFu));",
    ]
    return DecodedInsn(pc, 2, op, lines, 6, "6u", [], True, False)


def _decode_group8(rom: RomReader, pc: int, op: int, pfx: str) -> DecodedInsn | None:
    if (op & 0x01F0) == 0x0100:
        return _decode_bcd(pc, op, pfx, "sub")
    if (op & 0x00C0) == 0x00C0:
        is_signed = (op & 0x0100) != 0
        dn = (op >> 9) & 7
        loc = _resolve_ea(rom, op & 0x3F, 2, EA_DATA, pc + 2, f"{pfx}_div")
        if loc is None or loc.mode in (3, 4):
            return None
        ea_cyc = ea_time(loc.mode, loc.reg, 2)
        lines = [
            f"uint16_t {pfx}_dv = (uint16_t)({_ea_read_expr(loc, 2)});",
            f"if (AOT_UNLIKELY({pfx}_dv == 0u)) {{ exit_pc = 0x{pc:08X}u; goto out; }}",
            f"uint32_t {pfx}_dc = 0u;",
        ]
        if is_signed:
            lines.append(f"aot_divs(cpu, {dn}u, (int16_t){pfx}_dv, &{pfx}_dc);")
            lines.append(f"AOT_REFRESH_SKIP({pfx}_dc);")
        else:
            lines.append(
                f"if (aot_divu(cpu, {dn}u, {pfx}_dv, &{pfx}_dc)) AOT_REFRESH_SKIP({pfx}_dc);"
            )
        lines.append(f"cyc += {pfx}_dc + {ea_cyc}u;")
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, None, "", [], True, loc.may_touch_mmio
        )
    sz = _decode_sz2(op >> 6)
    if sz is None:
        return None
    dn = (op >> 9) & 7
    to_ea = (op & 0x0100) != 0
    allow = EA_MEM_ALT if to_ea else EA_DATA
    loc = _resolve_ea(rom, op & 0x3F, sz, allow, pc + 2, f"{pfx}_o")
    if loc is None:
        return None
    sfx = SZ_SUFFIX[sz]
    dn_expr = f"cpu->d[{dn}]" if sz == 4 else f"(cpu->d[{dn}] & {SZ_MASK[sz]})"
    lines = list(loc.setup_lines)
    lines.append(f"uint32_t {pfx}_r = {_ea_read_expr(loc, sz)} | {dn_expr};")
    if to_ea:
        lines.append(_ea_write_stmt(loc, sz, f"{pfx}_r"))
    else:
        lines.append(
            _ea_write_stmt(EaLoc("dn", 0, dn, 0, (), "", 0, False), sz, f"{pfx}_r")
        )
    dead_nzvc = tuple(lines)
    lines.append(f"aot_nz_{sfx}(cpu, {pfx}_r);")
    cyc = logic_time(loc.mode, loc.reg, sz, to_ea)
    return DecodedInsn(
        pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
        dead_nzvc_lines=dead_nzvc,
    )


def _decode_add_sub(
    rom: RomReader, pc: int, op: int, is_add: bool, pfx: str
) -> DecodedInsn | None:
    reg = (op >> 9) & 7
    opmode = (op >> 6) & 7
    op_verb = "add" if is_add else "sub"

    # ADDA / SUBA
    if opmode in (3, 7):
        sz = 2 if opmode == 3 else 4
        loc = _resolve_ea(rom, op & 0x3F, sz, EA_ALL, pc + 2, f"{pfx}_a")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(f"uint32_t {pfx}_s = {_ea_read_expr(loc, sz)};")
        if sz == 2:
            lines.append(f"{pfx}_s = (uint32_t)(int32_t)(int16_t)({pfx}_s & 0xFFFFu);")
        lines.append(f"cpu->a[{reg}] {'+=' if is_add else '-='} {pfx}_s;")
        base = 8 if sz == 2 else alu_long_to_reg_base(loc.mode, loc.reg)
        cyc = base + ea_time(loc.mode, loc.reg, sz)
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio
        )

    # ADDX / SUBX
    if (op & 0x0130) == 0x0100:
        sz_opt = _decode_sz2(op >> 6)
        if sz_opt is None:
            return None
        sz = sz_opt
        ry = op & 7
        if (op & 0x0008) != 0:
            step_y = 2 if (sz == 1 and ry == 7) else sz
            step_x = 2 if (sz == 1 and reg == 7) else sz
            loc_s = EaLoc("mem", 4, ry, 0, (), f"cpu->a[{ry}]", 0, True)
            loc_d = EaLoc("mem", 4, reg, 0, (), f"cpu->a[{reg}]", 0, True)
            lines = [
                f"cpu->a[{ry}] -= {step_y}u;",
                f"uint32_t {pfx}_s = {_ea_read_expr(loc_s, sz)};",
                f"cpu->a[{reg}] -= {step_x}u;",
                f"uint32_t {pfx}_d = {_ea_read_expr(loc_d, sz)};",
                f"uint32_t {pfx}_r = "
                f"aot_{op_verb}(cpu, {pfx}_d, {pfx}_s, {sz}u, true, true, true);",
                _ea_write_stmt(loc_d, sz, f"{pfx}_r"),
            ]
            cyc = 30 if sz == 4 else 18
            return DecodedInsn(pc, 2, op, lines, cyc, f"{cyc}u", [], True, True)
        loc_dn = EaLoc("dn", 0, reg, 0, (), "", 0, False)
        lines = [
            f"uint32_t {pfx}_r = aot_{op_verb}("
            f"cpu, cpu->d[{reg}], cpu->d[{ry}], {sz}u, true, true, true);",
            _ea_write_stmt(loc_dn, sz, f"{pfx}_r"),
        ]
        cyc = 8 if sz == 4 else 4
        return DecodedInsn(pc, 2, op, lines, cyc, f"{cyc}u", [], True, False)

    # ADD / SUB
    sz_opt = _decode_sz2(op >> 6)
    if sz_opt is None:
        return None
    sz = sz_opt
    to_ea = (op & 0x0100) != 0
    allow = EA_MEM_ALT if to_ea else EA_ALL
    loc = _resolve_ea(rom, op & 0x3F, sz, allow, pc + 2, f"{pfx}_as")
    if loc is None:
        return None
    sfx = SZ_SUFFIX[sz]
    op_ch = "+" if is_add else "-"
    lines = list(loc.setup_lines)
    lines.append(f"uint32_t {pfx}_e = {_ea_read_expr(loc, sz)};")
    lines.append(f"uint32_t {pfx}_dn = cpu->d[{reg}];")
    if to_ea:
        lines.append(f"uint32_t {pfx}_r = aot_{op_verb}_{sfx}(cpu, {pfx}_e, {pfx}_dn);")
        lines.append(_ea_write_stmt(loc, sz, f"{pfx}_r"))
        dead_all = (
            *loc.setup_lines,
            f"uint32_t {pfx}_r = ({_ea_read_expr(loc, sz)} {op_ch} cpu->d[{reg}]) & {SZ_MASK[sz]};",
            _ea_write_stmt(loc, sz, f"{pfx}_r"),
        )
    else:
        lines.append(f"uint32_t {pfx}_r = aot_{op_verb}_{sfx}(cpu, {pfx}_dn, {pfx}_e);")
        dloc = EaLoc("dn", 0, reg, 0, (), "", 0, False)
        lines.append(_ea_write_stmt(dloc, sz, f"{pfx}_r"))
        dead_all = (
            *loc.setup_lines,
            f"uint32_t {pfx}_r = (cpu->d[{reg}] {op_ch} {_ea_read_expr(loc, sz)}) & {SZ_MASK[sz]};",
            _ea_write_stmt(dloc, sz, f"{pfx}_r"),
        )
    cyc = logic_time(loc.mode, loc.reg, sz, to_ea)
    return DecodedInsn(
        pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
        dead_all_lines=dead_all,
    )


def _decode_group_b(rom: RomReader, pc: int, op: int, pfx: str) -> DecodedInsn | None:
    reg = (op >> 9) & 7
    opmode = (op >> 6) & 7

    # CMPA
    if opmode in (3, 7):
        sz = 2 if opmode == 3 else 4
        loc = _resolve_ea(rom, op & 0x3F, sz, EA_ALL, pc + 2, f"{pfx}_c")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(f"uint32_t {pfx}_s = {_ea_read_expr(loc, sz)};")
        if sz == 2:
            lines.append(f"{pfx}_s = (uint32_t)(int32_t)(int16_t)({pfx}_s & 0xFFFFu);")
        lines.append(f"aot_cmp_l(cpu, cpu->a[{reg}], {pfx}_s);")
        cyc = 6 + ea_time(loc.mode, loc.reg, sz)
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio
        )

    sz_opt = _decode_sz2(op >> 6)
    if sz_opt is None:
        return None
    sz = sz_opt
    sfx = SZ_SUFFIX[sz]

    if (op & 0x0100) == 0:  # CMP
        loc = _resolve_ea(rom, op & 0x3F, sz, EA_ALL, pc + 2, f"{pfx}_c")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(f"aot_cmp_{sfx}(cpu, cpu->d[{reg}], {_ea_read_expr(loc, sz)});")
        cyc = (6 if sz == 4 else 4) + ea_time(loc.mode, loc.reg, sz)
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio
        )

    if (op & 0x0038) == 0x0008:  # CMPM
        ry = op & 7
        step_y = 2 if (sz == 1 and ry == 7) else sz
        step_x = 2 if (sz == 1 and reg == 7) else sz
        loc_y = EaLoc("mem", 3, ry, 0, (), f"{pfx}_ay", 0, True)
        loc_x = EaLoc("mem", 3, reg, 0, (), f"{pfx}_ax", 0, True)
        lines = [
            f"uint32_t {pfx}_ay = cpu->a[{ry}];",
            f"cpu->a[{ry}] += {step_y}u;",
            f"uint32_t {pfx}_s = {_ea_read_expr(loc_y, sz)};",
            f"uint32_t {pfx}_ax = cpu->a[{reg}];",
            f"cpu->a[{reg}] += {step_x}u;",
            f"uint32_t {pfx}_d = {_ea_read_expr(loc_x, sz)};",
            f"aot_cmp_{sfx}(cpu, {pfx}_d, {pfx}_s);",
        ]
        cyc = 20 if sz == 4 else 12
        return DecodedInsn(pc, 2, op, lines, cyc, f"{cyc}u", [], True, True)

    # EOR
    loc = _resolve_ea(rom, op & 0x3F, sz, EA_DATA_ALT, pc + 2, f"{pfx}_e")
    if loc is None:
        return None
    dn_expr = f"cpu->d[{reg}]" if sz == 4 else f"(cpu->d[{reg}] & {SZ_MASK[sz]})"
    lines = list(loc.setup_lines)
    lines.append(f"uint32_t {pfx}_r = {_ea_read_expr(loc, sz)} ^ {dn_expr};")
    lines.append(_ea_write_stmt(loc, sz, f"{pfx}_r"))
    dead_nzvc = tuple(lines)
    lines.append(f"aot_nz_{sfx}(cpu, {pfx}_r);")
    if loc.kind == "dn":
        cyc = 8 if sz == 4 else 4
    else:
        cyc = (12 if sz == 4 else 8) + ea_time(loc.mode, loc.reg, sz)
    return DecodedInsn(
        pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
        dead_nzvc_lines=dead_nzvc,
    )


def _decode_group_c(rom: RomReader, pc: int, op: int, pfx: str) -> DecodedInsn | None:
    if (op & 0x01F0) == 0x0100:
        return _decode_bcd(pc, op, pfx, "add")

    # MULU / MULS
    if (op & 0x00C0) == 0x00C0:
        is_signed = (op & 0x0100) != 0
        dn = (op >> 9) & 7
        loc = _resolve_ea(rom, op & 0x3F, 2, EA_DATA, pc + 2, f"{pfx}_m")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(f"uint16_t {pfx}_s = (uint16_t){_ea_read_expr(loc, 2)};")
        if is_signed:
            lines.append(
                f"uint32_t {pfx}_r = (uint32_t)"
                f"((int32_t)(int16_t)(cpu->d[{dn}] & 0xFFFFu) * "
                f"(int32_t)(int16_t){pfx}_s);"
            )
        else:
            lines.append(
                f"uint32_t {pfx}_r = (cpu->d[{dn}] & 0xFFFFu) * (uint32_t){pfx}_s;"
            )
        lines.append(f"cpu->d[{dn}] = {pfx}_r;")
        lines.append(f"aot_nz_l(cpu, {pfx}_r);")
        ea_cyc = ea_time(loc.mode, loc.reg, 2)
        signed_c = "true" if is_signed else "false"
        lines.append(f"cyc += aot_mul_time({pfx}_s, {signed_c}) + {ea_cyc}u;")
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, None, "", [], True, loc.may_touch_mmio
        )

    # EXG
    rx = (op >> 9) & 7
    ry = op & 7
    if (op & 0x01F8) == 0x0140:
        lines = [
            f"uint32_t {pfx}_t = cpu->d[{rx}];",
            f"cpu->d[{rx}] = cpu->d[{ry}];",
            f"cpu->d[{ry}] = {pfx}_t;",
        ]
        return DecodedInsn(pc, 2, op, lines, 6, "6u", [], True, False)
    if (op & 0x01F8) == 0x0148:
        lines = [
            f"uint32_t {pfx}_t = cpu->a[{rx}];",
            f"cpu->a[{rx}] = cpu->a[{ry}];",
            f"cpu->a[{ry}] = {pfx}_t;",
        ]
        return DecodedInsn(pc, 2, op, lines, 6, "6u", [], True, False)
    if (op & 0x01F8) == 0x0188:
        lines = [
            f"uint32_t {pfx}_t = cpu->d[{rx}];",
            f"cpu->d[{rx}] = cpu->a[{ry}];",
            f"cpu->a[{ry}] = {pfx}_t;",
        ]
        return DecodedInsn(pc, 2, op, lines, 6, "6u", [], True, False)

    # AND
    sz = _decode_sz2(op >> 6)
    if sz is None:
        return None
    to_ea = (op & 0x0100) != 0
    allow = EA_MEM_ALT if to_ea else EA_DATA
    loc = _resolve_ea(rom, op & 0x3F, sz, allow, pc + 2, f"{pfx}_a")
    if loc is None:
        return None
    sfx = SZ_SUFFIX[sz]
    dn_expr = f"cpu->d[{rx}]" if sz == 4 else f"(cpu->d[{rx}] & {SZ_MASK[sz]})"
    lines = list(loc.setup_lines)
    lines.append(f"uint32_t {pfx}_r = {_ea_read_expr(loc, sz)} & {dn_expr};")
    if to_ea:
        lines.append(_ea_write_stmt(loc, sz, f"{pfx}_r"))
    else:
        lines.append(
            _ea_write_stmt(EaLoc("dn", 0, rx, 0, (), "", 0, False), sz, f"{pfx}_r")
        )
    dead_nzvc = tuple(lines)
    lines.append(f"aot_nz_{sfx}(cpu, {pfx}_r);")
    cyc = logic_time(loc.mode, loc.reg, sz, to_ea)
    return DecodedInsn(
        pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio,
        dead_nzvc_lines=dead_nzvc,
    )


def _decode_group_e(rom: RomReader, pc: int, op: int, pfx: str) -> DecodedInsn | None:
    if (op & 0x00C0) == 0x00C0:
        if (op & 0x0800) != 0:
            return None
        stype = (op >> 9) & 3
        left = (op & 0x0100) != 0
        loc = _resolve_ea(rom, op & 0x3F, 2, EA_MEM_ALT, pc + 2, f"{pfx}_sh")
        if loc is None:
            return None
        lines = list(loc.setup_lines)
        lines.append(f"uint32_t {pfx}_v = {_ea_read_expr(loc, 2)};")
        lines.append(
            f"uint32_t {pfx}_r = " + _shift_call(stype, left, 2, f"{pfx}_v", "1u") + ";"
        )
        lines.append(_ea_write_stmt(loc, 2, f"{pfx}_r"))
        cyc = 8 + ea_time(loc.mode, loc.reg, 2)
        return DecodedInsn(
            pc, 2 + loc.ext_len, op, lines, cyc, f"{cyc}u", [], True, loc.may_touch_mmio
        )

    sz = _decode_sz2(op >> 6)
    if sz is None:
        return None
    stype = (op >> 3) & 3
    left = (op & 0x0100) != 0
    reg = op & 7
    dloc = EaLoc("dn", 0, reg, 0, (), "", 0, False)
    base_cyc = 8 if sz == 4 else 6
    if (op & 0x0020) != 0:
        creg = (op >> 9) & 7
        lines = [
            f"uint32_t {pfx}_cnt = cpu->d[{creg}] & 63u;",
            f"uint32_t {pfx}_r = "
            + _shift_call(stype, left, sz, _ea_read_expr(dloc, sz), f"{pfx}_cnt")
            + ";",
            _ea_write_stmt(dloc, sz, f"{pfx}_r"),
            f"if ({pfx}_cnt != 0u) AOT_REFRESH_SKIP(2u * {pfx}_cnt);",
            f"cyc += {base_cyc}u + 2u * {pfx}_cnt;",
        ]
        return DecodedInsn(
            pc, 2, op, lines, None, f"{base_cyc}u + 2u * {pfx}_cnt", [], True, False
        )

    imm_cnt = (op >> 9) & 7
    if imm_cnt == 0:
        imm_cnt = 8
    cyc = base_cyc + 2 * imm_cnt
    val_expr = _ea_read_expr(dloc, sz)
    lines = [
        f"uint32_t {pfx}_r = "
        + _shift_call(stype, left, sz, val_expr, f"{imm_cnt}u")
        + ";",
        _ea_write_stmt(dloc, sz, f"{pfx}_r"),
    ]
    dead_all: tuple[str, ...] | None = None
    if stype in (0, 1):
        if left:
            dead_all = (
                f"uint32_t {pfx}_r = ({val_expr} << {imm_cnt}u) & {SZ_MASK[sz]};",
                _ea_write_stmt(dloc, sz, f"{pfx}_r"),
            )
        elif stype == 1:
            dead_all = (
                f"uint32_t {pfx}_r = {val_expr} >> {imm_cnt}u;",
                _ea_write_stmt(dloc, sz, f"{pfx}_r"),
            )
        else:
            mask = SZ_MASK[sz]
            msb = SZ_MSB[sz]
            dead_all = (
                f"uint32_t {pfx}_v = {val_expr};",
                f"uint32_t {pfx}_r = ({pfx}_v >> {imm_cnt}u) | "
                f"(({pfx}_v & {msb}) ? ({mask} & ~({mask} >> {imm_cnt}u)) : 0u);",
                _ea_write_stmt(dloc, sz, f"{pfx}_r"),
            )
    return DecodedInsn(pc, 2, op, lines, cyc, f"{cyc}u", [], True, False, dead_all_lines=dead_all)


def _scan_pc_jump_table(rom: RomReader, base_addr: int) -> list[int]:
    """Scan a signed 16-bit PC-relative displacement table for JMP/JSR."""
    targets: list[int] = []
    if base_addr < 0x200 or (base_addr & 1) != 0 or base_addr >= rom.size:
        return targets
    for i in range(128):
        off = base_addr + i * 2
        d16 = rom.s16(off)
        if d16 is None:
            break
        # Mega Drive switch tables immediately follow the JMP/JSR and hold small forward
        # signed offsets (occasionally backwards inside the same routine).
        if d16 == 0 or abs(d16) > 0x4000 or (d16 & 1) != 0:
            break
        tgt = (base_addr + d16) & 0x00FFFFFF
        if tgt < 0x200 or tgt >= rom.size or (tgt & 1) != 0:
            break
        if rom.u16(tgt) is None:
            break
        targets.append(tgt)
    return targets


def _scan_ptr_jump_table(rom: RomReader, base_addr: int, entry_bytes: int) -> list[int]:
    """Scan a 16-bit or 32-bit ROM jump table referenced via MOVE.{W,L} d8(PC,Xn)."""
    targets: list[int] = []
    if base_addr < 0x200 or (base_addr & 1) != 0 or base_addr >= rom.size:
        return targets
    for i in range(64):
        off = base_addr + i * entry_bytes
        if entry_bytes == 4:
            tgt_opt = rom.u32(off)
            if tgt_opt is None:
                break
            tgt = tgt_opt
        else:
            w_opt = rom.u16(off)
            if w_opt is None:
                break
            if 0x0200 <= w_opt < min(0x10000, rom.size):
                tgt = w_opt
            else:
                tgt = (base_addr + _s16(w_opt)) & 0x00FFFFFF
        if tgt < 0x200 or tgt >= rom.size or (tgt & 1) != 0:
            break
        if rom.u16(tgt) is None:
            break
        targets.append(tgt)
    return targets


@dataclass
class BasicBlock:
    """Linear basic block compiled into one AOT C function."""

    entry_pc: int
    insns: list[DecodedInsn]
    targets: list[int]
    is_self_loop: bool
    has_mmio: bool


@dataclass
class AotStats:
    """Summary metrics emitted by AOT block discovery and C generation."""

    blocks_compiled: int
    insns_compiled: int
    self_loops: int
    active_pages: int
    total_pages: int
    # Addresses of the translated instructions.
    insn_pcs: frozenset[int] = frozenset()
    # Instructions in cold regions (generate_aot_c hot_insns, EXP-0066).
    cold_insns: int = 0


def _discover_seeds(rom: RomReader, extra_seeds: list[int]) -> list[int]:
    seeds: set[int] = set()
    for vec_idx in range(1, 64):
        addr = rom.u32(vec_idx * 4)
        if addr is not None and 0 < addr < rom.size and (addr & 1) == 0:
            seeds.add(addr)
    for seed in extra_seeds:
        if 0 <= seed < rom.size and (seed & 1) == 0:
            seeds.add(seed)
    return sorted(seeds)


def insn_targets(
    rom: RomReader, decoded: DecodedInsn, pending_tables: list[tuple[int, int]]
) -> list[int]:
    """Entries static discovery finds at an instruction: its static targets
    and the jump tables it reaches. pending_tables holds the tables read by
    earlier MOVE d8(PC,Xn) instructions of the same straight-line run, for a
    later JSR or JMP (An)."""
    targets: list[int] = []
    if (decoded.op >> 12) in (2, 3) and (decoded.op & 0x3F) == 0x3B:
        ext_w = rom.u16(decoded.pc + 2)
        if ext_w is not None:
            tbase = (decoded.pc + 2 + _s8(ext_w & 0xFF)) & 0x00FFFFFF
            pending_tables.append((4 if (decoded.op >> 12) == 2 else 2, tbase))
    targets.extend(decoded.static_targets)
    if decoded.indirect_pc_disp is not None:
        _, table_base = decoded.indirect_pc_disp
        targets.extend(_scan_pc_jump_table(rom, table_base))
    if (decoded.op & 0xFFF8) in (0x4E90, 0x4ED0) and pending_tables:
        for esz, tbase in pending_tables:
            targets.extend(_scan_ptr_jump_table(rom, tbase, esz))
        pending_tables.clear()
    return targets


def translator_seeds(
    rom: RomReader, kernels: Kernels, seeds: list[int], profile: list[int]
) -> list[int]:
    """Discovery seeds, in the translator's order: kernel exits, then
    profiled entries (hottest first), then vectors and extra seeds."""
    static_seeds = _discover_seeds(rom, seeds)
    kernel_seeds = [
        p for p in kernels.static_target_seeds() if 0 <= p < rom.size and (p & 1) == 0
    ]
    ordered = [p for p in profile if 0 <= p < rom.size and (p & 1) == 0]
    seen = set(kernel_seeds) | set(ordered)
    return list(dict.fromkeys([*kernel_seeds, *ordered])) + [
        p for p in static_seeds if p not in seen
    ]


_C_IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")


def read_natives(text: str) -> dict[int, str]:
    """Native routines from a list (EXP-0047): lines 'ADDR SYMBOL', the
    68000 entry address in hex and the C function that replaces it
    (tools.m68k.native_list writes one from a runtime table). Blank lines
    and lines starting with '#' are ignored."""
    natives: dict[int, str] = {}
    for raw in text.splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        fields = line.split()
        if len(fields) != 2 or _C_IDENT.fullmatch(fields[1]) is None:
            raise ValueError(f"bad native routine line: {raw!r}")
        addr = int(fields[0], 16) & 0x00FFFFFF
        if (addr & 1) != 0 or addr in natives:
            raise ValueError(f"bad or repeated native entry: {raw!r}")
        natives[addr] = fields[1]
    return natives


def static_call_target(insn: DecodedInsn) -> int | None:
    """The target of a BSR, or of a JSR to an absolute or PC-relative
    address, when it is a static target in the cartridge; else None."""
    op = insn.op
    is_bsr = (op & 0xFF00) == 0x6100
    is_static_jsr = (op & 0xFFC0) == 0x4E80 and (op & 0x3F) in (0x38, 0x39, 0x3A)
    if (is_bsr or is_static_jsr) and len(insn.static_targets) == 2:
        return insn.static_targets[0]
    return None


def native_call_insn(insn: DecodedInsn, symbol: str) -> DecodedInsn:
    """A BSR or JSR to a native routine (EXP-0047): call the C function
    directly and continue after the call, as the interpreter's hook does
    (native_call in src/mdrt/m68k.c): no push, no jump, the call's cycles,
    the routine's and an RTS charged (AOT_NATIVE_CALL, m68k_aot.h). The
    instruction still ends its block, so the code after it is a block of its
    own and the routine's entry is never a translated block."""
    assert insn.fixed_cycles is not None
    target = static_call_target(insn)
    assert target is not None
    next_pc = (insn.pc + insn.length) & 0x00FFFFFF
    lines = [
        f"AOT_NATIVE_CALL({symbol}, {insn.fixed_cycles}u, AOT_RUN_INDEX, "
        f"0x{next_pc:08X}u, 0x{target:08X}u);",
        f"exit_pc = 0x{next_pc:08X}u;",
    ]
    return DecodedInsn(
        insn.pc,
        insn.length,
        insn.op,
        lines,
        None,
        "",
        [next_pc],
        False,
        False,
        test_point=insn.test_point,
    )


def sr_write_insn(rom: RomReader, pc: int) -> DecodedInsn | None:
    """Transfer timing only (EXP-0071): ORI, ANDI or EORI #imm,SR, MOVE
    <ea>,SR or RTE, which decode_insn leaves to the interpreter. Each is a
    test point that can unmask interrupts, so it ends its block: the write
    goes through aot_sr_write (the interpreter's set_sr and sr_written),
    the budget is cleared so that the test after it leaves the region, and
    the code after it (or RTE's return address) is the next block. Outside
    supervisor mode the instruction is left to the interpreter, which raises
    the privilege exception. None for any other opcode."""
    op = rom.u16(pc)
    if op is None:
        return None
    pfx = f"i_{pc:06x}"
    guard = (
        f"if (AOT_UNLIKELY((cpu->sr & AOT_SR_S) == 0u)) "
        f"{{ exit_pc = 0x{pc:08X}u; goto out; }}"
    )  # its own segment (_segment_own); transfer timing leaves through out_open
    if op in (0x007C, 0x027C, 0x0A7C):
        imm = rom.u16(pc + 2)
        if imm is None:
            return None
        expr = {0x007C: "|", 0x027C: "&", 0x0A7C: "^"}[op]
        next_pc = (pc + 4) & 0x00FFFFFF
        lines = [
            guard,
            f"aot_sr_write(cpu, (uint16_t)(cpu->sr {expr} 0x{imm:04X}u), cyc);",
            "budget = 0u;",
            f"exit_pc = 0x{next_pc:08X}u;",
        ]
        return DecodedInsn(pc, 4, op, lines, 20, "20u", [next_pc], False, False,
                           test_point=True)
    if (op & 0xFFC0) == 0x46C0:
        loc = _resolve_ea(rom, op & 0x3F, 2, EA_DATA, pc + 2, f"{pfx}_sr")
        if loc is None:
            return None
        length = 2 + loc.ext_len
        next_pc = (pc + length) & 0x00FFFFFF
        cyc = 12 + ea_time(loc.mode, loc.reg, 2)
        lines = [
            guard,
            *loc.setup_lines,
            f"uint32_t {pfx}_v = {_ea_read_expr(loc, 2)};",
            f"aot_sr_write(cpu, (uint16_t){pfx}_v, cyc);",
            "budget = 0u;",
            f"exit_pc = 0x{next_pc:08X}u;",
        ]
        return DecodedInsn(pc, length, op, lines, cyc, f"{cyc}u", [next_pc], False,
                           loc.may_touch_mmio, test_point=True)
    if op == 0x4E73:
        lines = [
            guard,
            f"uint32_t {pfx}_sp = cpu->a[7];",
            f"uint32_t {pfx}_sr = AOT_MR16({pfx}_sp);",
            f"uint32_t {pfx}_pc = AOT_MR32(({pfx}_sp + 2u));",
            "cpu->a[7] += 6u;",
            f"aot_sr_write(cpu, (uint16_t){pfx}_sr, cyc);",
            "budget = 0u;",
            f"exit_pc = {pfx}_pc;",
        ]
        return DecodedInsn(pc, 2, op, lines, 20, "20u", [], False, False, test_point=True)
    return None


def is_dynamic_jsr(insn: DecodedInsn) -> bool:
    """A JSR whose target is known only at run time: (An), d16(An),
    d8(An,Xn) or d8(PC,Xn) (a jump table)."""
    op = insn.op
    if (op & 0xFFC0) != 0x4E80:
        return False
    mode, reg = (op >> 3) & 7, op & 7
    return mode in (2, 5, 6) or (mode == 7 and reg == 3)


def dynamic_native_jsr(insn: DecodedInsn) -> DecodedInsn:
    """A JSR to a run-time target when native routines are listed
    (EXP-0047): call the native routine when the target is one, as the
    interpreter's hook does for every JSR, else the plain JSR. The test is a
    lookup in a perfect hash of the listed entries (AOT_NAT_SLOT and
    aot_nat_slots, emitted by generate_aot_c): one slot load and a compare
    on the non-native path. The instruction's time moves into its lines."""
    assert insn.fixed_cycles is not None and is_dynamic_jsr(insn)
    cyc = insn.fixed_cycles
    next_pc = (insn.pc + insn.length) & 0x00FFFFFF
    setup = insn.lines[:-3]
    push = insn.lines[-3:-1]
    assert push[0] == "cpu->a[7] -= 4u;" and insn.lines[-1].startswith("exit_pc = ")
    addr = insn.lines[-1][len("exit_pc = ") : -1]
    t, e = f"i_{insn.pc:06x}_jt", f"i_{insn.pc:06x}_jn"
    lines = [
        *setup,
        f"uint32_t {t} = {addr};",
        f"const m68k_native_entry_t *{e} = "
        f"&aot_nat_slots[AOT_NAT_SLOT({t} & 0x00FFFFFFu)];",
        f"if (AOT_UNLIKELY({e}->pc == ({t} & 0x00FFFFFFu))) {{",
        f"    AOT_NATIVE_CALL({e}->fn, {cyc}u, AOT_RUN_INDEX, 0x{next_pc:08X}u, "
        f"{e}->pc);",
        f"    exit_pc = 0x{next_pc:08X}u;",
        "} else {",
        *(f"    {ln}" for ln in push),
        f"    exit_pc = {t};",
        f"    cyc += {cyc}u;",
        "}",
    ]
    return replace(insn, lines=lines, fixed_cycles=None, cycles_expr="")


def native_slot_hash(addrs: list[int]) -> tuple[int, str, Callable[[int], int]]:
    """A perfect hash of 24-bit native entry addresses for the run-time
    test of dynamic JSRs: (table size, C expression of t, the same in
    Python). The first fit, by table size from the smallest power of two
    that holds them, of one shift and a mask, then the XOR of two shifts;
    else a multiplicative hash (a multiply, then a shift)."""
    keys = sorted(set(addrs))
    size = 8
    while size < len(keys):
        size *= 2
    while size <= 4096:
        m = size - 1
        for a in range(1, 24):
            if len({(k >> a) & m for k in keys}) == len(keys):
                return size, f"(((t) >> {a}) & {m}u)", lambda k, a=a, m=m: (k >> a) & m
        for a in range(1, 12):
            for b in range(a + 1, 24):
                if len({((k >> a) ^ (k >> b)) & m for k in keys}) == len(keys):
                    return (
                        size,
                        f"((((t) >> {a}) ^ ((t) >> {b})) & {m}u)",
                        lambda k, a=a, b=b, m=m: ((k >> a) ^ (k >> b)) & m,
                    )
        size *= 2
    for mult in range(0x9E3779B1, 0x9E3779B1 + 200000, 2):
        def mul(k: int, mult: int = mult) -> int:
            return ((k * mult) & 0xFFFFFFFF) >> 20

        if len({mul(k) for k in keys}) == len(keys):
            return 4096, f"((uint32_t)((t) * 0x{mult:08X}u) >> 20)", mul
    raise ValueError("no perfect hash for the native entries")


def native_slot_table(natives: dict[int, str]) -> list[str]:
    """C for AOT_NAT_SLOT and aot_nat_slots (see dynamic_native_jsr). An
    empty slot holds an address no 24-bit target equals."""
    size, expr, slot_of = native_slot_hash(list(natives))
    slots = ["{ 0xFFFFFFFFu, NULL }"] * size
    for addr, symbol in natives.items():
        slots[slot_of(addr)] = f"{{ 0x{addr:06X}u, {symbol} }}"
    return [
        "/* Native entries by a perfect hash of a 24-bit JSR target (EXP-0047). */",
        f"#define AOT_NAT_SLOT(t) {expr}",
        f"static const m68k_native_entry_t aot_nat_slots[{size}] = {{",
        *(f"    {s}," for s in slots),
        "};",
    ]


def build_blocks(
    rom: RomReader,
    *,
    seeds: list[int],
    max_insns: int = 6000,
    kernels: Kernels | None = None,
    natives: dict[int, str] | None = None,
    sr_writes: bool = False,
) -> list[BasicBlock]:
    """Discover and decode static 68000 basic blocks up to the instruction
    budget. With sr_writes (transfer timing, EXP-0071) SR writes and RTE are
    translated too (sr_write_insn). A BSR or JSR to a static target in natives becomes a direct call
    of that native routine, a JSR to a run-time target tests it against
    natives first (dynamic_native_jsr). A block may start at a native entry
    (EXP-0069): both the interpreter and translated code call a native at
    the call instruction, so its entry is reached only after the routine
    declined or by a jump, where the 68000 code runs as written."""
    queue: deque[int] = deque(seeds)
    visited_entries: set[int] = set()
    forced_entries: set[int] = set()
    blocks: list[BasicBlock] = []
    total_insns = 0

    while queue and (total_insns < max_insns or queue[0] in forced_entries):
        entry = queue.popleft()
        if (
            entry in visited_entries
            or entry < 0
            or entry >= rom.size
            or (entry & 1) != 0
        ):
            continue
        visited_entries.add(entry)
        k_targets = [
            t
            for t in (kernels.targets_for_entry(entry) if kernels is not None else ())
            if t != entry and 0 <= t < rom.size and (t & 1) == 0
        ]

        insns: list[DecodedInsn] = []
        pc = entry
        block_targets: list[int] = []
        pending_tables: list[tuple[int, int]] = []
        call_split: int | None = None
        while len(insns) < 64 and (
            total_insns + len(insns) < max_insns or entry in forced_entries
        ):
            if insns and pc in k_targets:
                break
            if insns and kernels is not None and kernels.is_call_entry(pc):
                # A kernel call site starts its own block (EXP-0027).
                call_split = pc
                break
            decoded = decode_insn(rom, pc)
            if decoded is None and sr_writes:
                decoded = sr_write_insn(rom, pc)
            if decoded is None:
                break
            if natives:
                target = static_call_target(decoded)
                if target is not None and target in natives:
                    decoded = native_call_insn(decoded, natives[target])
                elif is_dynamic_jsr(decoded):
                    decoded = dynamic_native_jsr(decoded)
            insns.append(decoded)
            for tgt in insn_targets(rom, decoded, pending_tables):
                if tgt not in visited_entries:
                    block_targets.append(tgt)
            if not decoded.fallthrough:
                break
            pc = (pc + decoded.length) & 0x00FFFFFF
            if pc in visited_entries:
                break

        if not insns:
            continue

        total_insns += len(insns)
        last = insns[-1]
        has_mmio = any(ins.may_touch_mmio for ins in insns)
        # Allow C self-loop when terminating conditional/DBcc targets block entry.
        self_loop = last.branch_target == entry
        blocks.append(BasicBlock(entry, insns, block_targets, self_loop, has_mmio))

        for tgt in block_targets:
            if tgt not in visited_entries:
                queue.append(tgt)
        for ktgt in reversed(k_targets):
            if ktgt not in visited_entries:
                forced_entries.add(ktgt)
                queue.appendleft(ktgt)
        if call_split is not None and call_split not in visited_entries:
            forced_entries.add(call_split)
            queue.appendleft(call_split)

    return blocks


def split_at_points(
    blocks: list[BasicBlock], points: frozenset[int], kernels: Kernels | None = None
) -> list[BasicBlock]:
    """Transfer timing (EXP-0071): split each block at the static test points
    inside it, so that every place a region can stop at a test point is a
    block entry the dispatcher finds again. Before, a run that ran out of
    budget there went on in the interpreter up to the next block entry. The
    pieces keep the original's order (hot pieces stay hot) and fall through
    to each other; self-loops and kernel entries are left whole."""
    out: list[BasicBlock] = []
    for blk in blocks:
        cuts = [i for i, insn in enumerate(blk.insns) if i > 0 and insn.pc in points]
        if (not cuts or blk.is_self_loop
                or (kernels is not None and kernels._template(blk.entry_pc) is not None)):
            out.append(blk)
            continue
        bounds = [0, *cuts, len(blk.insns)]
        for a, b in zip(bounds, bounds[1:]):
            insns = blk.insns[a:b]
            last = insns[-1]
            targets = blk.targets if b == len(blk.insns) else []
            out.append(BasicBlock(
                insns[0].pc, insns, targets,
                b == len(blk.insns) and last.branch_target == insns[0].pc,
                any(i.may_touch_mmio for i in insns),
            ))
    return out


@dataclass
class _FnCtx:
    """Emission state of one region function: out-of-line stubs waiting for
    the end of the current block, label numbers, instructions already
    emitted (a second copy needs fresh local names), and the timing mode the
    code is for (EXP-0035)."""

    cold: list[str] = field(default_factory=list)
    serial: int = 0
    emitted: dict[int, int] = field(default_factory=dict)
    timing: Timing = Timing.EXACT
    # Transfer timing: instructions of the current run before the one being
    # emitted, not yet added to insns (see m68k_t.aot_insn_index).
    run_index: int = 0

    def insn_index(self) -> str:
        """Statement publishing the current instruction's index in the
        region call before a bus access that may raise a request (compiled
        only with MDRT_IRQ_LOST, m68k_aot.h); empty outside transfer
        timing."""
        if self.timing is not Timing.TRANSFER:
            return ""
        return f"AOT_INSN_INDEX(insns + {self.run_index}u); "

    def label(self) -> int:
        self.serial += 1
        return self.serial


_MEM_MARK = re.compile(r"AOT_M(RX|R|W)(8|16|32)\(")
# Helpers that reach memory without a marker; a block ends after them when
# they raised a break condition.
_OPAQUE_MEM = ("aot_movem_store", "aot_movem_load", "aot_addq_w_mem")


def _split_call(text: str, start: int) -> tuple[list[str], int]:
    """Arguments of a call whose opening parenthesis ends at `start`, and the
    index just past its closing parenthesis."""
    depth = 1
    args: list[str] = []
    arg_start = start
    i = start
    while depth:
        ch = text[i]
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                args.append(text[arg_start:i].strip())
        elif ch == "," and depth == 1:
            args.append(text[arg_start:i].strip())
            arg_start = i + 1
        i += 1
    return args, i


_REFRESH_SKIP = re.compile(r"(?:if \((?P<cond>.*)\) )?AOT_REFRESH_SKIP\([^;]*\);")


def _without_refresh(lines: list[str]) -> list[str]:
    """An instruction's lines for relaxed timing (EXP-0035): without the refresh
    a long instruction lets pass, keeping a condition that calls a helper."""
    out: list[str] = []
    for line in lines:
        m = _REFRESH_SKIP.fullmatch(line.strip())
        if m is None:
            out.append(line)
        elif m["cond"] is not None and "(" in m["cond"]:
            out.append(f"{line[: len(line) - len(line.lstrip())]}(void){m['cond']};")
    if any("AOT_REFRESH" in line for line in out):
        raise ValueError(f"refresh code without a bulk form: {out}")
    return out


def _expand_mem(lines: list[str], indent: str, ctx: _FnCtx) -> list[str]:
    """Replace memory-access markers with the inline work RAM path (EXP-0025).

    AOT_MRX<n>(addr) and AOT_MR<n>(addr) are read expressions (the first may
    reach MMIO); AOT_MW<n>(addr, val); is a write statement. The address is
    tested inline; other addresses jump to a stub placed after the block, so
    the hot path stays short. Accesses inside a nested statement keep the
    slow call inline instead.

    Every access is passed cyc as it stands at its instruction's start (or
    as an earlier access of the same instruction left it), and the
    instruction adds its own cycles, at least 4, only after its lines. In
    relaxed timing aot_bulk_settle relies on this to tell a second access of
    one instruction from the next instruction's (aot_bulk_at, m68k_aot.h);
    transfer timing moves budget tests, not accesses.
    """
    out: list[str] = []
    depth = 0
    for raw in lines:
        line: str | None = raw
        stripped = raw.lstrip()
        pad = raw[: len(raw) - len(stripped)]
        inline_slow = depth > 0 or stripped.startswith(("}", "else"))
        unbraced = stripped.startswith("if") and not stripped.endswith("{")
        if unbraced and _MEM_MARK.search(raw):
            raise ValueError(f"memory access in an unbraced conditional: {raw}")
        temp = 0
        while line is not None:
            m = _MEM_MARK.search(line)
            if m is None:
                break
            kind, bits = m.group(1), m.group(2)
            args, end = _split_call(line, m.end())
            a, v = f"aot_a{temp}", f"aot_v{temp}"
            temp += 1
            if temp > 2:
                raise ValueError(f"more than two memory accesses in one line: {raw}")
            ok = f"AOT_WRAM_OK{bits}({a})"
            if kind == "W":
                addr, val = args
                if line.strip() != line[m.start() : end] + ";":
                    raise ValueError(f"memory write is not a whole statement: {raw}")
                out.append(f"{indent}{pad}{a} = {addr};")
                out.append(f"{indent}{pad}{v} = {val};")
                fast = f"aot_ww{bits}(aot_wram, {a}, {v});"
                ctype = SZ_CTYPE[int(bits) // 8]
                slow = (
                    f"{ctx.insn_index()}"
                    f"cyc = aot_w{bits}(cpu, {a}, ({ctype}){v}, cyc); AOT_SLOW_BRK();"
                )
                line = None
            else:
                (addr,) = args
                out.append(f"{indent}{pad}{a} = {addr};")
                fast = f"{v} = aot_wr{bits}(aot_wram, {a});"
                if kind == "RX":
                    slow = (
                        f"{ctx.insn_index()}"
                        f"{v} = aot_r{bits}s(cpu, {a}, cyc); AOT_SLOW_TAIL();"
                    )
                else:
                    slow = f"{v} = aot_r{bits}(cpu, {a}, cyc);"
                line = line[: m.start()] + v + line[end:]
            if inline_slow:
                out.append(
                    f"{indent}{pad}if (AOT_LIKELY({ok})) {{ {fast} }} else {{ {slow} }}"
                )
            else:
                n = ctx.label()
                out.append(f"{indent}{pad}if (AOT_UNLIKELY(!{ok})) goto slow_{n};")
                out.append(f"{indent}{pad}{fast}")
                out.append(f"{indent}{pad}back_{n}:;")
                ctx.cold.append(f"slow_{n}: {slow} goto back_{n};")
        if line is not None:
            out.append(f"{indent}{line}")
        depth += raw.count("{") - raw.count("}")
    return out


def _emit_insn_lines(
    insn: DecodedInsn,
    out: list[str],
    indent: str,
    ctx: _FnCtx,
    *,
    in_self_loop: bool = False,
    budget_exit: str | None = None,
    checked: bool = True,
    live_flags: int = FLAG_ALL,
) -> None:
    """Emit one instruction. budget_exit is the statement that leaves the
    block when the cycle budget is spent before it ("goto out" or "break").
    Unchecked instructions belong to a block checked once at its entry.
    Locals have function scope, so the out-of-line stubs may jump back in."""
    if in_self_loop and insn.loop_lines is not None:
        lines: list[str] | tuple[str, ...] = insn.loop_lines
    else:
        _, writes = _ccr_rw(insn.op)
        if writes and (live_flags & writes) == 0:
            if insn.dead_all_lines is not None:
                lines = insn.dead_all_lines
            elif insn.dead_nzvc_lines is not None:
                lines = insn.dead_nzvc_lines
            else:
                lines = insn.lines
        else:
            lines = insn.lines
    out.append(f"{indent}AOT_TRACE(0x{insn.pc:06X}u);")
    # One compare against min(budget, refresh deadline) on the hot path; the
    # rest sits after the block. Bulk timing compares against the budget
    # alone and has no rest; transfer timing tests it only after a block's
    # last instruction (_emit_region_fn, EXP-0035).
    if not checked or ctx.timing is Timing.TRANSFER:
        pass
    elif ctx.timing.relaxed:
        assert budget_exit is not None
        out.append(
            f"{indent}if (AOT_UNLIKELY(cyc >= budget)) "
            f"{{ exit_pc = 0x{insn.pc:08X}u; {budget_exit}; }}"
        )
    elif budget_exit is not None:
        n = ctx.label()
        out.append(f"{indent}if (AOT_UNLIKELY(cyc >= lim)) goto cold_{n};")
        out.append(f"{indent}warm_{n}:;")
        ctx.cold.append(
            f"cold_{n}: if (cyc >= budget) "
            f"{{ exit_pc = 0x{insn.pc:08X}u; {budget_exit}; }} "
            f"AOT_REFRESH_SLOW(); goto warm_{n};"
        )
    else:
        out.append(f"{indent}if (cyc >= lim) AOT_REFRESH_SLOW();")
    if lines:
        body = _without_refresh(list(lines)) if ctx.timing.relaxed else list(lines)
        copy = ctx.emitted.get(insn.pc, 0)
        ctx.emitted[insn.pc] = copy + 1
        if copy:
            name = f"i_{insn.pc:06x}"
            body = [ln.replace(name, f"{name}_c{copy}") for ln in body]
        # A native call needs the instructions of its run before it (insns
        # counts a run only after its last instruction).
        body = [ln.replace("AOT_RUN_INDEX", f"{ctx.run_index}u") for ln in body]
        opaque = insn.may_touch_mmio and any(fn in ln for ln in body for fn in _OPAQUE_MEM)
        if ctx.timing is Timing.TRANSFER:
            # Leaving before DIVU/DIVS by zero is not at a test point.
            body = [ln.replace("goto out;", "goto out_open;") for ln in body]
            if opaque:
                out.append(f"{indent}{ctx.insn_index().strip()}")
        out.extend(_expand_mem(body, indent, ctx))
        if opaque:
            clear = "budget = 0u;" if ctx.timing.relaxed else "budget = 0u; lim = 0u;"
            out.append(f"{indent}if (aot_io_break(cpu)) {{ {clear} }}")
    if insn.fixed_cycles is not None:
        out.append(f"{indent}cyc += {insn.fixed_cycles}u;")
    if checked:
        out.append(f"{indent}insns++;")


def _segment_ends(insn: DecodedInsn, timing: Timing = Timing.EXACT) -> bool:
    """True when an instruction must end a check segment: it reads the time
    (MMIO), takes a variable number of cycles, or lets a refresh pass inside
    itself (MOVEM's AOT_REFRESH_SKIP, which relaxed timing drops)."""
    return (
        insn.fixed_cycles is None
        or insn.may_touch_mmio
        or (
            not timing.relaxed
            and any(
                "AOT_REFRESH" in line
                for line in (insn.loop_lines or ()) + tuple(insn.lines)
            )
        )
    )


def _segment_own(insn: DecodedInsn) -> bool:
    """True when an instruction can exit to out mid-body (DIVU/DIVS /0)
    and must run in its own 1-instruction segment."""
    return any("goto out;" in line for line in insn.lines)


def _segments(
    block: BasicBlock,
    timing: Timing = Timing.EXACT,
    points: frozenset[int] = frozenset(),
) -> list[list[DecodedInsn]]:
    """Split a block into runs checked once at their start (EXP-0023): no
    instruction before a run's last one reads the time, so refresh delays
    due at any of its starts can be charged up front. A run also starts at
    each static test point in points (transfer timing, EXP-0035)."""
    segs: list[list[DecodedInsn]] = [[]]
    for insn in block.insns:
        if insn.pc in points and segs[-1]:
            segs.append([])
        if _segment_own(insn):
            if segs[-1]:
                segs.append([])
            segs[-1].append(insn)
            segs.append([])
            continue
        segs[-1].append(insn)
        if _segment_ends(insn, timing):
            segs.append([])
    return [seg for seg in segs if seg]


def _start_offsets(seg: list[DecodedInsn]) -> list[int]:
    offs = [0]
    for insn in seg[:-1]:
        assert insn.fixed_cycles is not None
        offs.append(offs[-1] + insn.fixed_cycles)
    return offs


# Blocks joined into one C function so branches between them are gotos
# (EXP-0023). Larger regions save more dispatch but compile into larger,
# slower-to-allocate functions.
MAX_REGION_INSNS = 400


def _block_successors(block: BasicBlock, kernels: Kernels | None = None) -> list[int]:
    """Possible next PCs after a block's last instruction, including the
    return address of a call (reached later through RTS)."""
    last = block.insns[-1]
    succ = list(last.static_targets)
    if last.branch_target is not None:
        succ.append(last.branch_target)
    succ.append((last.pc + last.length) & 0x00FFFFFF)
    if kernels is not None:
        succ.extend(kernels.targets_for_entry(block.entry_pc))
    return list(dict.fromkeys(succ))


def build_regions(
    blocks: list[BasicBlock],
    max_insns: int = MAX_REGION_INSNS,
    kernels: Kernels | None = None,
    hot: list[bool] | None = None,
) -> list[list[int]]:
    """Group block indices into regions by breadth-first growth along
    successor edges, in block order (hottest first). With hot (one flag per
    block, EXP-0066), a region grows only into blocks of its own kind, so
    every region is wholly hot or wholly cold."""
    by_entry = {blk.entry_pc: i for i, blk in enumerate(blocks)}
    region_of: dict[int, int] = {}
    regions: list[list[int]] = []
    for start in range(len(blocks)):
        if start in region_of:
            continue
        rid = len(regions)
        members: list[int] = []
        size = 0
        queue = deque([start])
        while queue:
            bi = queue.popleft()
            if bi in region_of:
                continue
            n = len(blocks[bi].insns)
            if members and size + n > max_insns:
                continue
            region_of[bi] = rid
            members.append(bi)
            size += n
            for tgt in _block_successors(blocks[bi], kernels):
                ti = by_entry.get(tgt)
                if ti is not None and ti not in region_of and (
                    hot is None or hot[ti] == hot[start]
                ):
                    queue.append(ti)
        regions.append(members)
    return regions


# Regions joined along profiled dynamic edges stay at most this size (EXP-0072).
MAX_MERGED_INSNS = 1600
# Edges taken fewer times than this in the edge profile are left out.
EDGE_MIN_COUNT = 1000


def read_edges(text: str, min_count: int = EDGE_MIN_COUNT) -> list[tuple[int, int, int]]:
    """(count, source block entry, target) of an edge profile, heaviest first:
    lines 'SRC DST COUNT' (hex, hex, decimal), '#' comments."""
    edges = []
    for line in text.splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        src, dst, count = line.split()
        if int(count) >= min_count:
            edges.append((int(count), int(src, 16), int(dst, 16)))
    return sorted(edges, reverse=True)


def merge_regions(
    regions: list[list[int]],
    blocks: list[BasicBlock],
    edges: list[tuple[int, int, int]],
    max_insns: int = MAX_MERGED_INSNS,
    hot: list[bool] | None = None,
) -> tuple[list[list[int]], dict[int, list[int]]]:
    """Join regions along profiled dynamic edges (EXP-0072), heaviest first.

    A return, or a jump through a register or table, whose target block is in
    another region leaves its region and enters the other through the run
    loop. Each edge (heaviest first) joins its source and target blocks'
    regions while the two stay within max_insns and are both hot or both
    cold. Returns the regions, in order of their lowest original id, and for
    each source block entry the targets now in its region (heaviest first),
    which the emitter tests before the lookup."""
    by_entry = {blk.entry_pc: i for i, blk in enumerate(blocks)}
    region_of = {bi: rid for rid, members in enumerate(regions) for bi in members}
    parent = list(range(len(regions)))
    size = [sum(len(blocks[bi].insns) for bi in members) for members in regions]

    def find(r: int) -> int:
        while parent[r] != r:
            parent[r] = parent[parent[r]]
            r = parent[r]
        return r

    joined: list[tuple[int, int]] = []
    for _count, src, dst in edges:
        si, di = by_entry.get(src), by_entry.get(dst)
        if si is None or di is None or (hot is not None and hot[si] != hot[di]):
            continue
        a, b = find(region_of[si]), find(region_of[di])
        if a != b:
            if size[a] + size[b] > max_insns:
                continue
            a, b = min(a, b), max(a, b)
            parent[b] = a
            size[a] += size[b]
        joined.append((src, dst))
    groups: dict[int, list[int]] = {}
    for rid, members in enumerate(regions):
        groups.setdefault(find(rid), []).extend(members)
    targets: dict[int, list[int]] = {}
    for src, dst in joined:
        if find(region_of[by_entry[src]]) == find(region_of[by_entry[dst]]):
            targets.setdefault(src, []).append(dst)
    return [groups[r] for r in sorted(groups)], targets


def _is_ym_poll_block(rom: RomReader, block: BasicBlock) -> int | None:
    if len(block.insns) != 2 or not block.is_self_loop:
        return None
    if ym_poll_loop([i.op for i in block.insns], rom) is None:
        return None
    if rom.u16(block.insns[0].pc + 2) != 0x0007:
        return None
    return block.insns[0].op & 7


def _emit_run(
    seg: list[DecodedInsn],
    body: list[str],
    indent: str,
    ctx: _FnCtx,
    in_self_loop: bool,
) -> None:
    """The instructions of a multi-instruction segment, after its check, with
    flags no later instruction of the run reads left uncomputed."""
    n = len(seg)
    live_after = [FLAG_ALL] * n
    live = FLAG_ALL
    for si in range(n - 1, -1, -1):
        live_after[si] = live
        r_flags, w_flags = _ccr_rw(seg[si].op)
        live = (live & ~w_flags) | r_flags
    for si, (insn, live_f) in enumerate(zip(seg, live_after, strict=True)):
        ctx.run_index = si
        _emit_insn_lines(
            insn, body, indent, ctx, in_self_loop=in_self_loop,
            checked=False, live_flags=live_f,
        )
    ctx.run_index = 0
    body.append(f"{indent}insns += {n}u;")


def _emit_region_fn(
    rid: int,
    blocks: list[BasicBlock],
    members: list[int],
    kernels: Kernels,
    rom: RomReader,
    timing: Timing = Timing.EXACT,
    points: frozenset[int] = frozenset(),
    cold: bool = False,
    dyn_targets: dict[int, list[int]] | None = None,
    edge_profile: bool = False,
) -> list[str]:
    """One region function; a cold one (EXP-0066) and its tables are marked
    AOT_COLD and AOT_COLD_DATA. dyn_targets (merge_regions) adds, per block
    entry, profiled targets of its dynamic exit tested before the lookup.
    In relaxed timing (EXP-0035) budget is in time
    that earns the bulk delay, and there is no refresh deadline to track.
    Transfer timing tests the budget only after a block's last instruction,
    when that is a test point, and before each instruction listed in points
    (static test points, tools/m68k/test_points.py), and leaves through
    out_open, which marks the CPU as between test points, everywhere else."""
    relaxed = timing.relaxed
    transfer = timing is Timing.TRANSFER
    out: list[str] = []
    in_region = {blocks[bi].entry_pc for bi in members}
    for bi in members:
        for seg in _segments(blocks[bi], timing, points):
            if len(seg) > 1 and not relaxed:
                offs = ", ".join(f"{o}u" for o in _start_offsets(seg))
                name = f"k_off_{blocks[bi].entry_pc:06x}_{seg[0].pc:06x}"
                data = " AOT_COLD_DATA" if cold else ""
                out.append(f"static const uint16_t {name}[]{data} = {{ {offs} }};")
    mark = "AOT_COLD " if cold else ""
    out.append(
        f"{mark}static uint32_t rgn_{rid}(m68k_t *cpu, uint32_t budget, uint32_t lab) {{"
    )
    out.append("    uint32_t cyc = 0u;")
    if not relaxed:
        out.append("    uint32_t rdl = aot_refresh_window(cpu);")
        out.append("    uint32_t lim = (rdl < budget) ? rdl : budget;")
    out.append("    uint32_t insns = 0u;")
    out.append("    uint32_t exit_pc = 0u;")
    # Address and value of the memory access being made (see _expand_mem).
    out.append("    uint32_t aot_a0 = 0u, aot_a1 = 0u, aot_v0 = 0u, aot_v1 = 0u;")
    out.append("    (void)aot_a0; (void)aot_a1; (void)aot_v0; (void)aot_v1;")
    body: list[str] = ["    goto dispatch;"]
    indent = "    "
    ctx = _FnCtx(timing=timing)

    def static_test(pc: int) -> None:
        # At a static test point: leave before the instruction at pc.
        body.append(
            f"{indent}if (AOT_UNLIKELY(cyc >= budget)) "
            f"{{ exit_pc = 0x{pc:08X}u; goto out; }}"
        )

    def flush_cold() -> None:
        # Stubs follow the block's last jump: close enough for short branches.
        body.extend(f"{indent}{stub}" for stub in ctx.cold)
        ctx.cold.clear()

    for bi in members:
        block = blocks[bi]
        body.append(f"blk_{block.entry_pc:06x}:")
        if block.entry_pc in points:
            static_test(block.entry_pc)
        body.extend(kernels.emit(block.entry_pc, in_region))
        checksum = checksum_loop([insn.op for insn in block.insns])
        if checksum is not None:
            body.extend(emit_checksum_loop(checksum, timing=timing))
        ym_an = _is_ym_poll_block(rom, block)
        if ym_an is not None:
            body.extend(emit_ym_poll_loop(ym_an, timing=timing))
        for seg in _segments(block, timing, points):
            n = len(seg)
            first = seg[0]
            if first.pc in points and first.pc != block.entry_pc:
                static_test(first.pc)
            if n == 1:
                _emit_insn_lines(
                    first, body, indent, ctx,
                    in_self_loop=block.is_self_loop, budget_exit="goto out",
                )
            elif relaxed:
                # Every start in the run is before the budget, or the run is
                # left to the interpreter (EXP-0035).
                if not transfer:
                    last_off = _start_offsets(seg)[-1]
                    body.append(
                        f"{indent}if (AOT_UNLIKELY(cyc + {last_off}u >= budget)) "
                        f"{{ exit_pc = 0x{first.pc:08X}u; goto out; }}"
                    )
                _emit_run(seg, body, indent, ctx, block.is_self_loop)
            else:
                # The run's last instruction starts at cyc + last_off; at most
                # one refresh per instruction adds 2 cycles each. A run that
                # may reach the budget is left to the interpreter (the
                # dispatcher returns 0 when it makes no progress); refresh
                # delays due in the run are charged here.
                last_off = _start_offsets(seg)[-1]
                cn = ctx.label()
                body.append(
                    f"{indent}if (AOT_UNLIKELY(cyc + {last_off}u >= lim)) goto cold_{cn};"
                )
                body.append(f"{indent}warm_{cn}:;")
                offs_name = f"k_off_{block.entry_pc:06x}_{first.pc:06x}"
                ctx.cold.append(
                    f"cold_{cn}: if (cyc + {last_off + 2 * n}u >= budget) "
                    f"{{ exit_pc = 0x{first.pc:08X}u; goto out; }} "
                    f"AOT_REFRESH_BLOCK({offs_name}, {n}u); goto warm_{cn};"
                )
                _emit_run(seg, body, indent, ctx, block.is_self_loop)
        last = block.insns[-1]
        # An MMIO access that must end the block clears budget and lim
        # (AOT_SLOW_BRK), so the next segment check leaves with exit_pc set
        # to its instruction: no test is needed here (EXP-0025). Every block
        # starts with such a check. In transfer timing the next test is the
        # one after the block's last instruction, with exit_pc set to its
        # successor.
        if transfer:
            if last.fallthrough == last.test_point or any(
                insn.test_point for insn in block.insns[:-1]
            ):
                raise ValueError(
                    f"block at {block.entry_pc:#x} has a test point inside"
                )
            if last.test_point:
                body.append(f"{indent}if (AOT_UNLIKELY(cyc >= budget)) goto out;")
        if last.fallthrough:
            next_pc = (last.pc + last.length) & 0x00FFFFFF
            body.append(f"{indent}exit_pc = 0x{next_pc:08X}u;")
            if next_pc in in_region:
                body.append(f"{indent}goto blk_{next_pc:06x};")
            else:
                body.append(f"{indent}goto {'out_open' if transfer else 'out'};")
            flush_cold()
            continue
        targets = [t for t in _block_successors(block) if t in in_region]
        for tgt in (dyn_targets or {}).get(block.entry_pc, ()):
            if tgt in in_region and tgt not in targets:
                targets.append(tgt)
        for tgt in targets:
            body.append(f"{indent}if (exit_pc == 0x{tgt:08X}u) goto blk_{tgt:06x};")
        if edge_profile:
            body.append(f"{indent}AOT_EDGE_SRC(0x{block.entry_pc:06X}u);")
        body.append(f"{indent}goto next;")
        flush_cold()
    if any("goto out_open;" in line for line in body):
        body.append("out_open:")
        body.append("    cpu->between_test_points = true;")
        body.append("    goto out;")
    # Dynamic exits (returns, jumps through registers or tables) stay in the
    # region when the target block is one of its members.
    if any("goto next;" in line for line in body):
        body.append("next:")
        body.append("    {")
        body.append("        uint32_t idx = aot_lookup_idx(exit_pc);")
        if edge_profile:
            body.append(f"        if (idx == 0u || k_blk_rgn[idx - 1u] != {rid}u) {{")
            body.append("            AOT_EDGE_NOTE(exit_pc);")
            body.append("            goto out;")
            body.append("        }")
        else:
            body.append(f"        if (idx == 0u || k_blk_rgn[idx - 1u] != {rid}u) goto out;")
        body.append("        lab = k_blk_lab[idx - 1u];")
        body.append("    }")
    body.append("dispatch:")
    body.append("    switch (lab) {")
    for li, bi in enumerate(members):
        body.append(f"    case {li}u: goto blk_{blocks[bi].entry_pc:06x};")
    body.append("    default: break;")
    body.append("    }")
    body.append("out:")
    if relaxed:
        body.append("    return aot_finish(cpu, exit_pc, cyc, insns);")
    else:
        body.append("    return aot_finish(cpu, exit_pc, cyc, insns, rdl);")
    body.append("}")
    out.append("    uint8_t *const aot_wram = cpu->bus.fast_wram;")
    out.append("    (void)aot_wram;")
    if transfer:
        # A region may hold no test point.
        out.append("    (void)budget;")
    if any("aot_rom" in line for line in body):
        out.append("    const uint8_t *const aot_rom = cpu->bus.fast_rom;")
    out.extend(body)
    return out


def generate_aot_c(
    rom_data: bytes,
    *,
    seeds: list[int] | None = None,
    max_insns: int = 6000,
    profile: list[int] | None = None,
    timing: str = "exact",
    test_point_limit: int | None = None,
    natives: dict[int, str] | None = None,
    hot_insns: int | None = None,
    edges: list[tuple[int, int, int]] | None = None,
    edge_profile: bool = False,
) -> tuple[str, AotStats]:
    """Translate discovered ROM blocks into standalone portable C11 source.

    hot_insns splits the code (EXP-0066): blocks starting within the first
    hot_insns translated instructions, in block order (hottest first), are
    hot; the rest are cold, grouped into regions of their own and marked
    AOT_COLD (functions) and AOT_COLD_DATA (their tables). Both expand to
    nothing unless AOT_COLD_SPLIT is defined, when they name the sections
    .aot_cold and .aot_cold_data, which a program may link and load
    elsewhere; .aot_cold_head and .aot_cold_tail then hold a tag of the
    source (a CRC-32) to check the loaded copy against aot_cold_tag. None:
    the output is as before.

    timing names the m68k_timing_t mode the code is for (EXP-0035); the code
    runs only on a CPU in that mode. Transfer code also tests the budget at
    the static test points tools.m68k.test_points lists for the same seeds
    and profile and test_point_limit (None: its default); the interpreter
    must be given the same table (m68k_set_test_points).

    natives maps 68000 entry addresses to C functions that replace them
    (EXP-0047): a BSR or JSR with a static target among them calls the
    function directly, and a JSR through a register or table calls it when
    its run-time target is one, as the interpreter does with
    m68k_set_natives, which the runtime must be given too. None or empty:
    the output is as before.

    edges (read_edges, EXP-0072) joins regions along profiled dynamic edges
    (merge_regions). edge_profile instead marks every dynamic exit that
    leaves its region with AOT_EDGE_SRC and AOT_EDGE_NOTE, which an
    MDRT_EDGE_PROFILE build counts (m68k_aot.h) to make that profile.
    """
    if timing not in TIMINGS:
        raise ValueError(f"unknown timing {timing!r}")
    mode = Timing(TIMINGS.index(timing))
    rom = RomReader(rom_data)
    _ROM_SIZE[0] = rom.size
    kernels = Kernels(rom_data, timing=mode)
    # Profiled entry points come first, hottest first, so the budget covers them.
    all_seeds = translator_seeds(rom, kernels, seeds or [], profile or [])
    transfer = mode is Timing.TRANSFER
    blocks = build_blocks(
        rom, seeds=all_seeds, max_insns=max_insns, kernels=kernels, natives=natives,
        sr_writes=transfer,
    )
    points: frozenset[int] = frozenset()
    if transfer:
        from tools.m68k.test_points import DEFAULT_LIMIT, test_points

        limit = DEFAULT_LIMIT if test_point_limit is None else test_point_limit
        points = frozenset(
            test_points(rom_data, [*(seeds or []), *(profile or [])], limit)
        )
        blocks = split_at_points(blocks, points, kernels)

    lines: list[str] = [
        f"#define AOT_TIMING {mode.value}",
        "/* Auto-generated by tools.m68k.aot_recomp. Do not edit by hand. */",
        "#if defined(__GNUC__) && !defined(__clang__)",
        "/* Keep one shared exit path per block; reordering duplicates it. */",
        '#pragma GCC optimize ("no-reorder-blocks")',
        "#endif",
        '#include "m68k_aot.h"',
        "",
        "typedef uint32_t (*aot_region_fn)(m68k_t *cpu, uint32_t budget, uint32_t lab);",
        "",
    ]
    if natives:
        lines.append("/* Native routines called directly (EXP-0047). */")
        lines.extend(f"uint32_t {natives[a]}(m68k_t *cpu);" for a in sorted(natives))
        lines.append("")
        lines_all = (ln for b in blocks for i in b.insns for ln in i.lines)
        if any("aot_nat_slots" in ln for ln in lines_all):
            lines.extend([*native_slot_table(natives), ""])

    if not mode.relaxed and any(checksum_loop([i.op for i in b.insns]) for b in blocks):
        table = timing_table("k_checksum_time", CHECKSUM_COSTS)
        lines.extend(["#ifndef MDRT_TRACE_HOOK", *table, "#endif"])
    has_ym_poll = any(_is_ym_poll_block(rom, b) is not None for b in blocks)
    if has_ym_poll and not kernels.tables:
        lines.extend(["#ifndef MDRT_TRACE_HOOK", '#include "md_bus.h"', "#endif"])

    hot: list[bool] | None = None
    if hot_insns is not None:
        hot = []
        start_insn = 0
        for blk in blocks:
            hot.append(start_insn < hot_insns)
            start_insn += len(blk.insns)
        regions = build_regions(blocks, kernels=kernels, hot=hot)
        lines[0:0] = [
            "/* Cold code split (EXP-0066): see generate_aot_c. */",
            "#if defined(AOT_COLD_SPLIT) && defined(__GNUC__)",
            '#define AOT_COLD __attribute__((section(".aot_cold"), noinline, noclone))',
            '#define AOT_COLD_DATA __attribute__((section(".aot_cold_data")))',
            "#else",
            "#define AOT_COLD",
            "#define AOT_COLD_DATA",
            "#endif",
        ]
    else:
        regions = build_regions(blocks, kernels=kernels)
    dyn_targets: dict[int, list[int]] = {}
    if edges:
        regions, dyn_targets = merge_regions(regions, blocks, edges, hot=hot)
    blk_rgn = [0] * len(blocks)
    blk_lab = [0] * len(blocks)
    for rid, members in enumerate(regions):
        for li, bi in enumerate(members):
            blk_rgn[bi] = rid
            blk_lab[bi] = li

    # Two-level 256-byte page lookup from PC to block index (1-based).
    num_pages = max(1, (rom.size + 255) // 256)
    pages_map: dict[int, list[int]] = {}
    for idx, blk in enumerate(blocks, start=1):
        p = blk.entry_pc >> 8
        if p >= num_pages:
            continue
        arr = pages_map.setdefault(p, [0] * 128)
        arr[(blk.entry_pc >> 1) & 127] = idx

    sorted_pages = sorted(pages_map.keys())
    lines.append(
        f"static const uint16_t k_pages[{max(1, len(sorted_pages))}][128] = {{"
    )
    if not sorted_pages:
        lines.append("    { 0 },")
    else:
        for p in sorted_pages:
            vals = ", ".join(str(v) for v in pages_map[p])
            lines.append(f"    {{ {vals} }}, /* page 0x{p:03X} */")
    lines.append("};")
    lines.append("")

    dir_idx_by_page = {p: i + 1 for i, p in enumerate(sorted_pages)}
    dir_entries = [str(dir_idx_by_page.get(p, 0)) for p in range(num_pages)]
    lines.append(f"#define AOT_NUM_PAGES {num_pages}u")
    lines.append("static const uint16_t k_page_dir[AOT_NUM_PAGES] = {")
    for i in range(0, len(dir_entries), 16):
        lines.append("    " + ", ".join(dir_entries[i : i + 16]) + ",")
    lines.append("};")
    lines.append("")

    for name, vals in (("k_blk_rgn", blk_rgn), ("k_blk_lab", blk_lab)):
        lines.append(f"static const uint16_t {name}[{max(1, len(blocks))}] = {{")
        for i in range(0, max(1, len(vals)), 16):
            chunk = vals[i : i + 16] or [0]
            lines.append("    " + ", ".join(str(v) for v in chunk) + ",")
        lines.append("};")
        lines.append("")

    lines.extend(
        [
            "static inline uint32_t aot_lookup_idx(uint32_t pc) {",
            "    if ((pc & 1u) != 0u) return 0u;",
            "    uint32_t p = pc >> 8;",
            "    if (p >= AOT_NUM_PAGES) return 0u;",
            "    uint16_t dir = k_page_dir[p];",
            "    if (dir == 0u) return 0u;",
            "    return k_pages[dir - 1u][(pc >> 1) & 127u];",
            "}",
            "",
        ]
    )

    declarations_at = len(lines)
    for rid, members in enumerate(regions):
        cold = hot is not None and not hot[members[0]]
        lines.extend(
            _emit_region_fn(rid, blocks, members, kernels, rom, mode, points, cold=cold,
                            dyn_targets=dyn_targets, edge_profile=edge_profile)
        )
        lines.append("")

    lines[declarations_at:declarations_at] = kernels.declarations()
    lines.append("static const aot_region_fn k_regions[] = {")
    for rid in range(len(regions)):
        lines.append(f"    rgn_{rid},")
    if not regions:
        lines.append("    NULL,")
    lines.append("};")
    lines.append("")

    if mode.relaxed:
        # max_cycles is an instruction-cycle budget (m68k_bulk_budget). Each
        # region gets what is left of it: the time run since the start, less
        # the delay settled meanwhile. That is the exact budget again, or a
        # smaller one after a halt, whose time earns no delay (EXP-0035).
        # A region leaves through out_open when it stops between test points
        # (transfer timing): the interpreter then goes on to the next one.
        at_test_point = (
            ["        cpu->between_test_points = false;"]
            if mode is Timing.TRANSFER
            else []
        )
        loop = [
            "    const uint64_t delay_start = cpu->delay_cycles_total;",
            "    uint32_t used = 0u;",
            "    while (used < max_cycles && !cpu->faulted && "
            "!cpu->stopped && !aot_io_break(cpu)) {",
            "        uint32_t idx = aot_lookup_idx(cpu->pc & 0x00FFFFFFu);",
            "        if (idx == 0u) {",
            "            break;",
            "        }",
            *at_test_point,
            "        if (k_regions[k_blk_rgn[idx - 1u]](cpu, max_cycles - used,",
            "                                          k_blk_lab[idx - 1u]) == 0u) {",
            "            break;",
            "        }",
            "        used = (uint32_t)(cpu->cycles - start - "
            "(cpu->delay_cycles_total - delay_start));",
            "    }",
        ]
    else:
        loop = [
            "    const uint64_t end = start + max_cycles;",
            "    while (cpu->cycles < end && !cpu->faulted && "
            "!cpu->stopped && !aot_io_break(cpu)) {",
            "        uint32_t idx = aot_lookup_idx(cpu->pc & 0x00FFFFFFu);",
            "        if (idx == 0u) {",
            "            break;",
            "        }",
            "        if (k_regions[k_blk_rgn[idx - 1u]](cpu, (uint32_t)(end - cpu->cycles),",
            "                                          k_blk_lab[idx - 1u]) == 0u) {",
            "            break;",
            "        }",
            "    }",
        ]
    lines.extend(
        [
            "const uint8_t m68k_aot_timing = AOT_TIMING;",
            "",
            "uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles) {",
            "    if (cpu->timing != AOT_TIMING) {",
            "        /* Generated for another timing mode: run nothing. */",
            "        cpu->faulted = true;",
            "        return 0u;",
            "    }",
            "    /* Translated code reads work RAM and ROM directly, word aligned. */",
            "    if (cpu->bus.fast_wram == NULL || cpu->bus.fast_rom == NULL ||",
            "        ((uintptr_t)cpu->bus.fast_wram & 3u) != 0u) {",
            "        return 0u;",
            "    }",
            "    const uint64_t start = cpu->cycles;",
            *loop,
            "    return (uint32_t)(cpu->cycles - start);",
            "}",
            "",
        ]
    )

    if hot is not None:
        tag = zlib.crc32("\n".join(lines).encode("utf-8"))
        lines.extend(
            [
                "#ifdef AOT_COLD_SPLIT",
                "/* The cold code's tag, at both ends of its sections (EXP-0066). */",
                f"const uint32_t aot_cold_tag = 0x{tag:08X}u;",
                "__attribute__((section(\".aot_cold_head\"), used))",
                f"const uint32_t aot_cold_head[2] = {{ 0x434F4C44u, 0x{tag:08X}u }};",
                "__attribute__((section(\".aot_cold_tail\"), used))",
                f"const uint32_t aot_cold_tail[2] = {{ 0x454E4421u, 0x{tag:08X}u }};",
                "#endif",
                "",
            ]
        )
    cold_insns = (
        sum(len(b.insns) for b, h in zip(blocks, hot) if not h) if hot is not None else 0
    )
    stats = AotStats(
        blocks_compiled=len(blocks),
        insns_compiled=sum(len(b.insns) for b in blocks),
        self_loops=sum(1 for b in blocks if b.is_self_loop),
        active_pages=len(sorted_pages),
        total_pages=num_pages,
        insn_pcs=frozenset(i.pc for b in blocks for i in b.insns),
        cold_insns=cold_insns,
    )
    return "\n".join(lines), stats


def _parse_hex_addr(value: str) -> int:
    return int(value, 0) & 0x00FFFFFF


def main(argv: list[str] | None = None) -> int:
    """CLI entry point for static AOT 68000-to-C generation."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path, help="Input Mega Drive ROM binary")
    parser.add_argument("output", type=Path, help="Output generated C source file")
    parser.add_argument(
        "--max-insns",
        type=int,
        default=6000,
        help="Maximum decoded 68000 instructions to emit (default: 6000)",
    )
    parser.add_argument(
        "--seed",
        type=_parse_hex_addr,
        action="append",
        default=[],
        help="Additional ROM entry address (hex/dec)",
    )
    parser.add_argument(
        "--profile",
        type=Path,
        help="Entry-point profile: lines of 'PC COUNT', hottest first",
    )
    parser.add_argument(
        "--timing",
        choices=TIMINGS,
        default="exact",
        help="68000 timing mode the code is for (default: exact)",
    )
    parser.add_argument(
        "--natives",
        type=Path,
        help="Native routines: lines 'ADDR SYMBOL' (tools.m68k.native_list); "
        "BSR/JSR to them call the C function directly (JSR through a "
        "register or table after a run-time test)",
    )
    parser.add_argument(
        "--hot-insns",
        type=int,
        help="Split the code (EXP-0066): blocks after the first HOT_INSNS "
        "translated instructions (hottest first) go into AOT_COLD regions",
    )
    parser.add_argument(
        "--edges",
        type=Path,
        help="Edge profile (EXP-0072): lines 'SRC DST COUNT'; regions are joined "
        "along dynamic exits taken at least --edge-min times",
    )
    parser.add_argument(
        "--edge-min",
        type=int,
        default=EDGE_MIN_COUNT,
        help=f"With --edges: the least count an edge needs (default {EDGE_MIN_COUNT})",
    )
    parser.add_argument(
        "--edge-profile",
        action="store_true",
        help="Mark dynamic exits that leave their region for an MDRT_EDGE_PROFILE build",
    )
    parser.add_argument(
        "--counts",
        type=Path,
        help="Executed-address counts (lines 'PC COUNT ...'): report the share "
        "of executed instructions that were translated",
    )
    parser.add_argument(
        "--idle",
        type=_parse_hex_addr,
        action="append",
        default=[],
        help="With --counts: an idle-loop address (hex) left out of the second share",
    )
    args = parser.parse_args(argv)

    profile: list[int] = []
    if args.profile is not None:
        for line in args.profile.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                profile.append(int(line.split()[0], 16))
    rom_bytes = args.rom.read_bytes()
    natives = (
        read_natives(args.natives.read_text(encoding="utf-8"))
        if args.natives is not None
        else None
    )
    c_src, stats = generate_aot_c(
        rom_bytes,
        seeds=args.seed,
        max_insns=args.max_insns,
        profile=profile,
        timing=args.timing,
        natives=natives,
        hot_insns=args.hot_insns,
        edges=(
            read_edges(args.edges.read_text(encoding="utf-8"), args.edge_min)
            if args.edges is not None
            else None
        ),
        edge_profile=args.edge_profile,
    )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(c_src, encoding="utf-8")
    print(
        f"AOT generated {args.output}: blocks={stats.blocks_compiled} "
        f"insns={stats.insns_compiled} self_loops={stats.self_loops} "
        f"pages={stats.active_pages}/{stats.total_pages}"
        + (f" cold_insns={stats.cold_insns}" if args.hot_insns is not None else "")
    )
    if args.counts is not None:
        _print_coverage(args.counts, stats.insn_pcs, set(args.idle))
    return 0


def _print_coverage(path: Path, pcs: frozenset[int], idle: set[int]) -> None:
    """Print the share of executed instructions at translated addresses,
    of all and of those outside the idle loop."""
    total = covered = idle_total = idle_covered = 0
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        fields = line.split()
        pc, count = int(fields[0], 16), int(fields[1])
        total += count
        hit = pc in pcs
        covered += count if hit else 0
        if pc in idle:
            idle_total += count
            idle_covered += count if hit else 0
    busy, busy_covered = total - idle_total, covered - idle_covered
    print(
        f"coverage: {covered}/{total} executed instructions "
        f"({100.0 * covered / max(total, 1):.2f}%); outside the idle loop "
        f"{busy_covered}/{busy} ({100.0 * busy_covered / max(busy, 1):.2f}%)"
    )


if __name__ == "__main__":
    raise SystemExit(main())
