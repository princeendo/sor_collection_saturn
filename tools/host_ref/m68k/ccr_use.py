"""Do the callers of native routines read the condition codes? (EXP-0043)

A native routine (tools/host_ref/sor2_lifted_seed) does not set the 68000
condition codes the original routine leaves. That is safe at a call site when,
on every path from the instruction after the call, each flag (X, N, Z, V, C) is
written before any instruction reads it. This module checks it statically on
the cartridge.

From the instruction after the call, every path is followed: fallthrough,
static branch targets (both ways for a conditional branch, which reads its
flags first), and calls into routines that are not native (their RTS returns
to the call's continuation). A call to a native routine leaves every flag
unknown again. A path ends when all five flags are written. The call site
is

- "reads" when some path reads a flag before writing it (the first such
  instruction is reported),
- "not proven" when no path reads one but some path reaches an RTS of the
  calling routine, RTE, RTR, an indirect jump or call, TRAP, STOP, an
  instruction this module does not classify, or the search limit, with
  flags still unwritten,
- "proven" otherwise.

Usage: python -m tools.host_ref.m68k.ccr_use ROM --counts FILE [--returns-of ROUTINE]...
ENTRY... (hex; only call sites executed in the counts file are checked)
"""

from __future__ import annotations

import argparse
import struct
from collections.abc import Iterable, Sequence
from dataclasses import dataclass, field
from pathlib import Path

from tools.host_ref.m68k.aot_recomp import RomReader, decode_insn

X, N, Z, V, C = "X", "N", "Z", "V", "C"
ALL = frozenset({X, N, Z, V, C})
NZVC = frozenset({N, Z, V, C})
NONE: frozenset[str] = frozenset()

# Flags each condition code reads (0 T and 1 F read none).
_CC_READS: tuple[frozenset[str], ...] = (
    NONE, NONE, frozenset({C, Z}), frozenset({C, Z}), frozenset({C}), frozenset({C}),
    frozenset({Z}), frozenset({Z}), frozenset({V}), frozenset({V}), frozenset({N}),
    frozenset({N}), frozenset({N, V}), frozenset({N, V}), frozenset({N, V, Z}),
    frozenset({N, V, Z}),
)  # fmt: skip


def condition_reads(cc: int) -> frozenset[str]:
    """Flags a condition code (0-15) reads."""
    return _CC_READS[cc & 15]


_CCR_BITS = ((C, 1), (V, 2), (Z, 4), (N, 8), (X, 16))


def flag_use(
    op: int, imm: int | None = None
) -> tuple[frozenset[str], frozenset[str]] | None:
    """(reads, writes) of a non-control instruction's condition codes, or
    None when it is not classified (the caller treats it as not proven).
    `imm` is the word after the opcode (needed for ORI/ANDI/EORI to SR).

    Control instructions (Bcc, BRA, BSR, DBcc, JMP, JSR, RTS, RTE, RTR,
    TRAP, STOP, ...) are not handled here.
    """
    line = op >> 12
    mode = (op >> 3) & 7
    size = (op >> 6) & 3
    if line == 0x0:
        if op in (0x003C, 0x007C, 0x023C, 0x027C, 0x0A3C, 0x0A7C):
            # ORI/ANDI/EORI to CCR or SR: ORI sets and ANDI clears the flags
            # its immediate selects and keeps the others; EORI toggles them.
            if imm is None:
                return None
            ones = frozenset(f for f, bit in _CCR_BITS if imm & bit)
            if op in (0x003C, 0x007C):
                return NONE, ones
            if op in (0x023C, 0x027C):
                return NONE, ALL - ones
            return ones, ones
        if (op & 0x0138) == 0x0108:
            return NONE, NONE  # MOVEP
        if (op & 0x0100) or (op & 0x0F00) == 0x0800:
            return NONE, frozenset({Z})  # BTST, BCHG, BCLR, BSET
        kind = (op >> 9) & 7
        if size == 3:
            return None
        if kind in (2, 3):
            return NONE, ALL  # SUBI, ADDI
        if kind in (0, 1, 5, 6):
            return NONE, NZVC  # ORI, ANDI, EORI, CMPI
        return None
    if line in (0x1, 0x2, 0x3):
        return (NONE, NONE) if ((op >> 6) & 7) == 1 else (NONE, NZVC)  # MOVEA / MOVE
    if line == 0x4:
        if (op & 0xF1C0) == 0x41C0:
            return NONE, NONE  # LEA
        if (op & 0xF1C0) == 0x4180:
            return None  # CHK
        if (op & 0xFFC0) == 0x40C0:
            return ALL, NONE  # MOVE from SR
        if (op & 0xFFC0) in (0x44C0, 0x46C0):
            return NONE, ALL  # MOVE to CCR, MOVE to SR
        if (op & 0xFF00) == 0x4000:
            return frozenset({X, Z}), ALL  # NEGX
        if (op & 0xFF00) in (0x4200, 0x4600) or ((op & 0xFF00) == 0x4A00 and size != 3):
            return NONE, NZVC  # CLR, NOT, TST
        if (op & 0xFF00) == 0x4400:
            return NONE, ALL  # NEG
        if op == 0x4AFC:
            return None  # ILLEGAL
        if (op & 0xFFC0) == 0x4AC0:
            return NONE, NZVC  # TAS
        if (op & 0xFFC0) == 0x4800:
            return frozenset({X, Z}), ALL  # NBCD
        if (op & 0xFFF8) == 0x4840:
            return NONE, NZVC  # SWAP
        if (op & 0xFFC0) == 0x4840:
            return NONE, NONE  # PEA
        if (op & 0xFEB8) == 0x4880:
            return NONE, NZVC  # EXT.W, EXT.L
        if (op & 0xFB80) == 0x4880:
            return NONE, NONE  # MOVEM
        if (op & 0xFFF0) in (0x4E50, 0x4E60) or op in (0x4E70, 0x4E71):
            return NONE, NONE  # LINK, UNLK, MOVE USP, RESET, NOP
        return None
    if line == 0x5:
        if size == 3:
            return None  # Scc, DBcc: control or classified by the caller
        return (NONE, NONE) if mode == 1 else (NONE, ALL)  # ADDQ/SUBQ to An / else
    if line == 0x7:
        return NONE, NZVC  # MOVEQ
    if line in (0x8, 0xC):
        if (op & 0x01F0) == 0x0100:
            return frozenset({X, Z}), ALL  # SBCD, ABCD
        if line == 0xC and (op & 0x0100) and ((op >> 3) & 0x1F) in (8, 9, 0x11):
            return NONE, NONE  # EXG
        return NONE, NZVC  # OR, AND, DIVU/S, MULU/S
    if line in (0x9, 0xD):
        if size == 3:
            return NONE, NONE  # SUBA, ADDA
        if (op & 0x0130) == 0x0100:
            return frozenset({X, Z}), ALL  # SUBX, ADDX
        return NONE, ALL  # SUB, ADD
    if line == 0xB:
        return NONE, NZVC  # CMP, CMPA, CMPM, EOR
    if line == 0xE:
        if size == 3:
            kind = (op >> 9) & 3  # memory shift by one
            count_known = True
        else:
            kind = (op >> 3) & 3
            count_known = (op & 0x0020) == 0  # immediate count, 1-8
        if kind == 2:
            return frozenset({X}), ALL  # ROXL, ROXR
        if kind == 3:
            return NONE, NZVC  # ROL, ROR leave X
        # ASx, LSx: a register count of 0 leaves X.
        return NONE, (ALL if count_known else NZVC)
    return None  # line A, line F


@dataclass
class Verdict:
    """The result for one call site."""

    status: str  # "proven", "reads" or "not proven"
    detail: str = ""
    paths: int = 0


# A search state: PC, flags not yet written, return stack, return level.
_State = tuple[int, frozenset[str], tuple[int, ...], int]


@dataclass
class _Search:
    data: bytes
    natives: frozenset[int]
    max_states: int
    rom: RomReader = field(init=False)
    seen: set[_State] = field(default_factory=set)
    reads: str = ""
    unproven: str = ""

    def __post_init__(self) -> None:
        self.rom = RomReader(self.data)


def _u16(data: bytes, addr: int) -> int:
    return int(struct.unpack(">H", data[addr : addr + 2])[0])


def _s16(data: bytes, addr: int) -> int:
    return int(struct.unpack(">h", data[addr : addr + 2])[0])


def _static_target(data: bytes, pc: int, op: int) -> int | None:
    """Target of JMP/JSR with abs.W, abs.L or d16(PC); None if indirect."""
    ea = op & 0x3F
    if ea == 0x38:
        return _s16(data, pc + 2) & 0xFFFFFF
    if ea == 0x39:
        return int(struct.unpack(">I", data[pc + 2 : pc + 6])[0]) & 0xFFFFFF
    if ea == 0x3A:
        return (pc + 2 + _s16(data, pc + 2)) & 0xFFFFFF
    return None


def _ea_extension(mode: int, reg: int, size: int) -> int | None:
    """Extension bytes of an effective address (size in bytes for #imm)."""
    if mode in (0, 1, 2, 3, 4):
        return 0
    if mode in (5, 6):
        return 2
    if reg in (0, 2, 3):
        return 2  # abs.W, d16(PC), d8(PC,Xn)
    if reg == 1:
        return 4  # abs.L
    if reg == 4:
        return 4 if size == 4 else 2  # #imm
    return None


def instruction_length(rom: RomReader, pc: int) -> int | None:
    """Length in bytes of the instruction at pc: the translator's decoder,
    and for the few forms it leaves out here (ORI/ANDI/EORI to CCR or SR, and
    TST of an address, which it keeps for its idle-loop detection) by rule."""
    insn = decode_insn(rom, pc)
    if insn is not None:
        return insn.length
    op = rom.u16(pc)
    if op is None:
        return None
    if op in (0x003C, 0x007C, 0x023C, 0x027C, 0x0A3C, 0x0A7C):
        return 4
    if (op & 0xFF00) == 0x4A00 and (op >> 6) & 3 != 3:
        ext = _ea_extension((op >> 3) & 7, op & 7, 1 << ((op >> 6) & 3))
        return None if ext is None else 2 + ext
    return None


def ccr_after_call(
    data: bytes,
    after: int,
    natives: Iterable[int],
    returns: Sequence[Sequence[int]] = (),
    max_states: int = 200_000,
) -> Verdict:
    """Check the paths from `after` (the instruction after a native call).

    `returns[k]` lists where execution continues when the routine k levels
    above the call site returns (the instructions after its callers'
    calls); an RTS past the last level ends the path unproven.
    """
    search = _Search(data, frozenset(natives), max_states)
    work: list[_State] = [(after, ALL, (), 0)]
    paths = 0
    while work and not search.reads:
        pc, pending, stack, level = work.pop()
        if (pc, pending, stack, level) in search.seen:
            continue
        if len(search.seen) >= max_states:
            search.unproven = search.unproven or f"search limit at {pc:06X}"
            break
        search.seen.add((pc, pending, stack, level))
        if not pending:
            paths += 1
            continue
        if pc + 2 > len(data) or pc & 1:
            search.unproven = search.unproven or f"{pc:06X} outside the cartridge"
            continue
        op = _u16(data, pc)
        line = op >> 12

        def unproven(why: str, at: int = pc, flags: frozenset[str] = pending) -> None:
            if not search.unproven:
                search.unproven = (
                    f"{why} at {at:06X} with {''.join(sorted(flags))} unwritten"
                )

        def read(
            flags: frozenset[str], at: int = pc, held: frozenset[str] = pending
        ) -> bool:
            hit = flags & held
            if hit:
                search.reads = f"{at:06X} reads {''.join(sorted(hit))}"
            return bool(hit)

        if line == 0x6:  # BRA, BSR, Bcc
            disp = op & 0xFF
            length = 4 if disp == 0 else 2
            offset = (
                _s16(data, pc + 2)
                if disp == 0
                else (disp - 256 if disp > 127 else disp)
            )
            target = (pc + 2 + offset) & 0xFFFFFF
            cc = (op >> 8) & 15
            if cc == 0:
                work.append((target, pending, stack, level))
            elif cc == 1:
                _call(search, work, target, pc + length, pending, stack, level)
            else:
                if read(condition_reads(cc)):
                    break
                work.append((target, pending, stack, level))
                work.append((pc + length, pending, stack, level))
            continue
        if (op & 0xF0F8) == 0x50C8:  # DBcc
            cc = (op >> 8) & 15
            if read(condition_reads(cc)):
                break
            work.append(
                ((pc + 2 + _s16(data, pc + 2)) & 0xFFFFFF, pending, stack, level)
            )
            work.append((pc + 4, pending, stack, level))
            continue
        if (op & 0xF0C0) == 0x50C0:  # Scc
            if read(condition_reads((op >> 8) & 15)):
                break
            insn = decode_insn(search.rom, pc)
            if insn is None:
                unproven("undecoded Scc")
                continue
            work.append((pc + insn.length, pending, stack, level))
            continue
        if op == 0x4E75:  # RTS
            if stack:
                work.append((stack[-1], pending, stack[:-1], level))
            elif level < len(returns):
                work.extend((ret, pending, (), level + 1) for ret in returns[level])
            else:
                unproven(f"RTS {level} level(s) above the call")
            continue
        if op == 0x4E76:  # TRAPV
            if read(frozenset({V})):
                break
            work.append((pc + 2, pending, stack, level))
            continue
        if (op & 0xFF80) == 0x4E80:  # JSR, JMP
            jump = _static_target(data, pc, op)
            if jump is None:
                unproven("indirect JSR/JMP")
                continue
            jsr_length = 6 if (op & 0x3F) == 0x39 else 4
            if op & 0x0040:
                work.append((jump, pending, stack, level))
            else:
                _call(search, work, jump, pc + jsr_length, pending, stack, level)
            continue
        if op in (0x4E73, 0x4E77, 0x4E72) or (op & 0xFFF0) == 0x4E40:
            unproven("RTE/RTR/STOP/TRAP")
            continue
        use = flag_use(op, _u16(data, pc + 2) if pc + 4 <= len(data) else None)
        size = instruction_length(search.rom, pc)
        if use is None or size is None:
            unproven(f"unclassified instruction {op:04X}")
            continue
        reads, writes = use
        if read(reads):
            break
        work.append((pc + size, pending - writes, stack, level))
    if search.reads:
        return Verdict("reads", search.reads, paths)
    if search.unproven:
        return Verdict("not proven", search.unproven, paths)
    return Verdict("proven", f"{paths} path ends", paths)


def _call(
    search: _Search,
    work: list[_State],
    target: int,
    ret: int,
    pending: frozenset[str],
    stack: tuple[int, ...],
    level: int,
) -> None:
    if target in search.natives:
        # A native callee leaves the flags as they were: unknown again.
        work.append((ret, ALL, stack, level))
    elif len(stack) >= 8:
        if not search.unproven:
            search.unproven = f"call depth limit at {ret:06X}"
    else:
        work.append((target, pending, (*stack, ret), level))


def call_sites(data: bytes, entries: Iterable[int]) -> list[tuple[int, int, int]]:
    """(call pc, instruction length, target) of every BSR.B/.W and JSR
    abs.W/abs.L/d16(PC) in the image whose target is one of `entries`."""
    wanted = set(entries)
    sites: list[tuple[int, int, int]] = []
    for pc in range(0, len(data) - 6, 2):
        op = _u16(data, pc)
        target = None
        length = 0
        if (op & 0xFF00) == 0x6100:
            disp = op & 0xFF
            if disp == 0:
                target, length = pc + 2 + _s16(data, pc + 2), 4
            elif disp != 0xFF:
                target, length = pc + 2 + (disp - 256 if disp > 127 else disp), 2
        elif op in (0x4EB8, 0x4EB9, 0x4EBA):
            target = _static_target(data, pc, op)
            length = 6 if op == 0x4EB9 else 4
        if target is not None and (target & 0xFFFFFF) in wanted:
            sites.append((pc, length, target & 0xFFFFFF))
    return sites


def returns_of(
    data: bytes, routines: Sequence[int], counts: dict[int, int]
) -> list[list[int]]:
    """For each routine, the instructions after its executed call sites."""
    levels: list[list[int]] = []
    for routine in routines:
        sites = call_sites(data, [routine])
        levels.append([pc + length for pc, length, _ in sites if counts.get(pc, 0) > 0])
    return levels


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("rom", type=Path)
    parser.add_argument("entries", nargs="+", type=lambda s: int(s, 16))
    parser.add_argument("--counts", type=Path, required=True, help="PC COUNT file")
    parser.add_argument(
        "--returns-of",
        action="append",
        default=[],
        type=lambda s: int(s, 16),
        metavar="ROUTINE",
        help="hex entry of the routine holding the call sites (then of its "
        "caller, and so on, repeatable): its RTS continues after its executed "
        "call sites",
    )
    args = parser.parse_args(argv)
    from tools.host_ref.m68k.listing import read_counts

    data = args.rom.read_bytes()
    counts = read_counts(args.counts)
    natives = frozenset(args.entries)
    returns = returns_of(data, args.returns_of, counts)
    worst = 0
    order = {"proven": 0, "not proven": 1, "reads": 2}
    for pc, length, target in call_sites(data, natives):
        if counts.get(pc, 0) == 0:
            continue
        verdict = ccr_after_call(data, pc + length, natives, returns)
        worst = max(worst, order[verdict.status])
        print(
            f"{target:06X} call at {pc:06X} ({counts[pc]} calls): "
            f"{verdict.status}: {verdict.detail}"
        )
    return 1 if worst == 2 else 0


if __name__ == "__main__":
    raise SystemExit(main())
