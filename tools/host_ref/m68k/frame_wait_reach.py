"""Can 68000 code from an entry reach a frame wait? (EXP-0092)

A native routine may run 68000 code inside its call (nat_jsr, m68k_call)
only if that code never waits for a frame: the wait loops poll a flag the
vertical interrupt sets, and no interrupt is taken inside a native call
(EXP-0059, EXP-0060). This follows every static path from an entry: branch
and call targets and fall-through, decoded with the translator's decoder.
Calls into native routines are followed into their 68000 code, which they
can hand back to, so the answer covers either.

What it cannot follow is reported, not assumed safe:
  - an indirect JMP or JSR (through a register or a computed address);
  - a PC-relative jump table, whose entries are scanned as the translator
    scans them (aot_recomp._scan_pc_jump_table): the scan stops at the
    first entry that does not look like code, so the targets it found are
    followed and the table is listed for checking by hand;
  - an instruction the decoder does not know.
A jump table resolved by hand can be given (--table, self-relative word
tables, EXP-0092); its jump then goes to exactly those targets. MOVE to or from SR with a
    register or (An), (An)+, -(An) operand and ORI/ANDI/EORI #imm,SR, which
    the translator leaves to the interpreter (interrupt masking around the
    sound driver's request entry), are stepped over: they change no flow.

Usage: python -m tools.host_ref.m68k.frame_wait_reach ROM ENTRY... [--wait PC ...]
ENTRY and PC are hex. Exit status 0 when every entry is clean (no wait, no
indirect flow and no unknown instruction), 1 otherwise.
"""

from __future__ import annotations

import argparse
from collections.abc import Iterable, Sequence
from dataclasses import dataclass, field
from pathlib import Path

from tools.host_ref.m68k.aot_recomp import RomReader, _scan_pc_jump_table, decode_insn

# The second game's frame waits (EXP-0059): $001A18 waits for the next
# vertical interrupt; $001A5E waits a count of them.
FRAME_WAITS = (0x001A18, 0x001A5E)
JSR, JMP = 0x4E80, 0x4EC0
SR_MOVES = (0x40C0, 0x46C0)  # MOVE SR,<ea>; MOVE <ea>,SR
SR_IMMEDIATES = (0x007C, 0x027C, 0x0A7C)  # ORI, ANDI, EORI #imm,SR


def _sr_move_length(rom: RomReader, pc: int) -> int | None:
    """Length of a MOVE to or from SR with a two-byte operand, or of an
    ORI/ANDI/EORI #imm,SR; else None."""
    op = rom.u16(pc)
    if op in SR_IMMEDIATES:
        return 4
    if op is None or (op & 0xFFC0) not in SR_MOVES or (op >> 3) & 7 > 4:
        return None
    return 2


@dataclass
class Reach:
    """What 68000 code from one entry can reach."""

    entry: int
    visited: int = 0
    waits: list[list[int]] = field(default_factory=list)  # a path to each wait reached
    indirect: list[int] = field(default_factory=list)  # PCs of indirect JMP/JSR
    tables: list[int] = field(default_factory=list)  # PCs of scanned jump tables
    unknown: list[int] = field(default_factory=list)  # PCs not decoded

    @property
    def clean(self) -> bool:
        return not (self.waits or self.indirect or self.tables or self.unknown)


def _path(parent: dict[int, int], pc: int) -> list[int]:
    path = [pc]
    while path[-1] in parent:
        path.append(parent[path[-1]])
    return path[::-1]


def self_relative_table(rom: RomReader, base: int, count: int) -> list[int]:
    """Targets of `count` words at `base`, each an offset from its own address
    (MOVE.W (A1),D0; ADDA.W D0,A1; JMP (A1) after LEA d(PC,D4.W),A1)."""
    out = []
    for k in range(count):
        word = rom.u16(base + 2 * k)
        if word is None:
            raise ValueError(f"table entry ${base + 2 * k:06X} outside the ROM")
        out.append(
            (base + 2 * k + (word - 0x10000 if word & 0x8000 else word)) & 0x00FFFFFF
        )
    return out


def reach(
    rom: RomReader,
    entry: int,
    waits: Iterable[int] = FRAME_WAITS,
    prune: Iterable[int] = (),
    tables: dict[int, list[int]] | None = None,
) -> Reach:
    """Follow every static path from `entry`; see the module docstring.

    `prune`: instructions not followed (a call to a wait that the native
    routine checks for itself before running the code, EXP-0092).
    `tables`: indirect jumps resolved by hand, {jump PC: targets}.
    """
    wait_set = set(waits)
    prune_set = set(prune)
    resolved = tables or {}
    out = Reach(entry)
    parent: dict[int, int] = {}
    seen = {entry}
    work = [entry]
    while work:
        pc = work.pop()
        out.visited += 1
        if pc in wait_set:
            out.waits.append(_path(parent, pc))
            continue
        if pc in prune_set:
            continue
        insn = decode_insn(rom, pc)
        if insn is None:
            length = _sr_move_length(rom, pc)
            if length is None:
                out.unknown.append(pc)
            elif pc + length not in seen:
                seen.add(pc + length)
                parent[pc + length] = pc
                work.append(pc + length)
            continue
        succ = list(insn.static_targets)
        if pc in resolved:
            succ += resolved[pc]
        elif insn.indirect_pc_disp is not None:
            out.tables.append(pc)
            succ += _scan_pc_jump_table(rom, insn.indirect_pc_disp[1])
        elif (insn.op & 0xFFC0) in (JSR, JMP) and (insn.op >> 3) & 7 in (2, 5, 6):
            # (An), d16(An), d8(An,Xn): the decoder lists only a JSR's
            # return point among its targets.
            out.indirect.append(pc)
        if insn.fallthrough:
            succ.append(pc + insn.length)
        for nxt in succ:
            nxt &= 0x00FFFFFF
            if nxt not in seen:
                seen.add(nxt)
                parent[nxt] = pc
                work.append(nxt)
    out.unknown.sort()
    out.indirect.sort()
    out.tables.sort()
    return out


def describe(r: Reach) -> str:
    def hexes(pcs: Sequence[int]) -> str:
        return " ".join(f"${pc:06X}" for pc in pcs)

    lines = [
        f"${r.entry:06X}: {'clean' if r.clean else 'NOT clean'} ({r.visited} instructions)"
    ]
    for path in r.waits:
        lines.append(
            f"  reaches the frame wait ${path[-1]:06X} via {hexes(path[:-1][-6:])}"
        )
    if r.indirect:
        lines.append(f"  indirect JMP/JSR at {hexes(r.indirect)}")
    if r.tables:
        lines.append(f"  jump tables (scanned) at {hexes(r.tables)}")
    if r.unknown:
        lines.append(f"  not decoded at {hexes(r.unknown)}")
    return "\n".join(lines)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("rom", type=Path)
    ap.add_argument("entries", nargs="+", type=lambda s: int(s, 16))
    ap.add_argument("--wait", action="append", type=lambda s: int(s, 16))
    ap.add_argument(
        "--prune",
        action="append",
        default=[],
        type=lambda s: int(s, 16),
        help="an instruction not to follow (hex), repeatable",
    )
    ap.add_argument(
        "--table",
        action="append",
        default=[],
        help="JUMP:BASE:COUNT (hex, hex, decimal): the jump at JUMP goes through "
        "COUNT self-relative words at BASE; repeatable",
    )
    args = ap.parse_args(argv)
    rom = RomReader(args.rom.read_bytes())
    tables = {}
    for spec in args.table:
        jump, base, count = spec.split(":")
        tables[int(jump, 16)] = self_relative_table(rom, int(base, 16), int(count))
    results = [
        reach(rom, e, args.wait or FRAME_WAITS, args.prune, tables)
        for e in args.entries
    ]
    for r in results:
        print(describe(r))
    return 0 if all(r.clean for r in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
