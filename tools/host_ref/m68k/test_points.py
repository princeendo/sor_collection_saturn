"""Static test points for transfer timing (EXP-0035).

In transfer timing a run's cycle budget is tested only at test points, so a
run can end late by the length of the straight-line code up to the next one.
This tool lists 68000 addresses inside long straight-line runs at which the
budget is also tested, before the instruction there runs, so that no run of
code between two test points is longer than the limit.

Every straight-line run is walked from every entry the translator knows: the
seeds it is given (profile entries), the vectors and kernel exits, and
everything static discovery reaches from them, decoded with the translator's
own decoder. A walk keeps `since`, the worst-case cycles since the last test
point, starting at 0 at its entry and after each instruction for which
is_test_point is true. Before each instruction, if `since > 0` and
`since + worst > limit`, the instruction is marked and `since` becomes 0;
then its worst case is added. The table is the union of all walks' marks.

The interpreter (m68k_set_test_points) and the translator use the same list.
"""

from __future__ import annotations

import argparse
from collections import deque
from collections.abc import Sequence
from pathlib import Path

from tools.host_ref.m68k.aot_kernels import Kernels
from tools.host_ref.m68k.aot_recomp import (
    DecodedInsn,
    RomReader,
    _is_idle_wram_poll,
    decode_insn,
    ea_time,
    insn_targets,
    is_test_point,
    translator_seeds,
)

# The generation limit: the largest that keeps the measured lateness_max at
# most 100 cycles on both routes (EXP-0035).
DEFAULT_LIMIT = 100

# Worst cases of the variable-time instructions, as the interpreter charges
# them (tools/host_ref/mdrt/m68k.c) or above: DIVU at most 136 there, the manual's 140
# used; DIVS 156 there, 158 used; MULU/MULS 38 + 2 * 16; a shift by a
# register 6 (byte, word) or 8 (long) + 2 * 63.
DIVU_WORST = 140
DIVS_WORST = 158
MUL_WORST = 70
SHIFT_REG_WORST = 2 * 63


def worst_cycles(insn: DecodedInsn) -> int:
    """The most cycles an instruction can take, without wait states."""
    if insn.fixed_cycles is not None:
        return insn.fixed_cycles
    op = insn.op
    mode, reg = (op >> 3) & 7, op & 7
    if (op & 0xF000) == 0x6000:  # Bcc: taken 10, not taken 8 (.S) or 12 (.W)
        return 12 if insn.length == 4 else 10
    if (op & 0xF0F8) == 0x50C8:  # DBcc: 10 taken, 12 condition true, 14 expired
        return 14
    if (op & 0xF0F8) == 0x50C0:  # Scc Dn: 6 true, 4 false
        return 6
    if (op & 0xF138) == 0x0100:  # BCHG/BCLR/BSET Dn,Dn: +2 for bits 16..31
        return 10 if ((op >> 6) & 3) == 2 else 8
    if (op & 0xF0C0) == 0x80C0:  # DIVU / DIVS
        worst = DIVS_WORST if (op & 0x0100) != 0 else DIVU_WORST
        return worst + ea_time(mode, reg, 2)
    if (op & 0xF0C0) == 0xC0C0:  # MULU / MULS
        return MUL_WORST + ea_time(mode, reg, 2)
    if (op & 0xF020) == 0xE020 and (op & 0x00C0) != 0x00C0:  # shift by register
        return (8 if (op & 0x00C0) == 0x0080 else 6) + SHIFT_REG_WORST
    raise ValueError(f"no worst case for opcode {op:#06x} at {insn.pc:#x}")


def _fallback(rom: RomReader, pc: int) -> tuple[int, int] | None:
    """Length and worst-case cycles of the instructions the translator leaves
    to the interpreter that a walk must go through: the TST of an idle poll
    (the interpreter's idle skip), an SR write with an immediate, ABCD/SBCD
    and MOVE USP. None for anything else, which ends the walk."""
    op = rom.u16(pc)
    if op is None:
        return None
    if _is_idle_wram_poll(rom, pc):
        sz = {0: 1, 1: 2, 2: 4}[(op >> 6) & 3]
        reg = op & 7
        return (4 if reg == 0 else 6), 4 + ea_time(7, reg, sz)
    if op in (0x46FC, 0x007C, 0x027C, 0x0A7C):  # MOVE/ORI/ANDI/EORI #imm,SR
        return 4, 20
    if (op & 0xB1F0) == 0x8100:  # ABCD / SBCD: 6 (Dn) or 18 (-(An))
        return 2, 18
    if (op & 0xFFF0) == 0x4E60:  # MOVE An,USP / MOVE USP,An
        return 2, 4
    return None


def test_points(
    rom_data: bytes, seeds: Sequence[int], limit: int = DEFAULT_LIMIT
) -> list[int]:
    """Sorted addresses of the instructions before which transfer timing
    also tests the budget. seeds are the translator's extra and profile
    entries; vectors and kernel exits are added as the translator adds them."""
    rom = RomReader(rom_data)
    kernels = Kernels(rom_data)
    entries = translator_seeds(rom, kernels, [], list(seeds))
    queue: deque[int] = deque(entries)
    walked: set[int] = set()
    marks: set[int] = set()
    while queue:
        start = queue.popleft()
        if start in walked or not (0 <= start < rom.size) or (start & 1) != 0:
            continue
        walked.add(start)
        since = 0
        pc = start
        pending: list[tuple[int, int]] = []
        while True:
            insn = decode_insn(rom, pc)
            if insn is None:
                known = _fallback(rom, pc)
                if known is None:
                    break  # not an instruction the walk knows: it ends here
                length, worst = known
                test_point, fallthrough = is_test_point(rom.u16(pc) or 0), True
            else:
                length, worst = insn.length, worst_cycles(insn)
                test_point, fallthrough = is_test_point(insn.op), insn.fallthrough
                queue.extend(insn_targets(rom, insn, pending))
                queue.extend(kernels.targets_for_entry(pc))
            if since > 0 and since + worst > limit:
                marks.add(pc)
                since = 0
            since += worst
            next_pc = (pc + length) & 0x00FFFFFF
            if test_point:
                if fallthrough:
                    queue.append(next_pc)
                break
            if not fallthrough:
                break
            pc = next_pc
    return sorted(marks)


def to_c(points: Sequence[int]) -> str:
    """The table as a C file defining mdrt_test_points and its count."""
    lines = [
        "/* Generated by tools.host_ref.m68k.test_points. Do not edit by hand. */",
        "#include <stdint.h>",
        "",
        "const uint32_t mdrt_test_points[] = {",
    ]
    if not points:
        lines[-1] += " 0u };"
    else:
        for i in range(0, len(points), 6):
            chunk = points[i : i + 6]
            lines.append("    " + " ".join(f"0x{p:08X}u," for p in chunk))
        lines.append("};")
    lines.append(f"const uint32_t mdrt_test_point_count = {len(points)}u;")
    return "\n".join(lines) + "\n"


def read_profile(path: Path) -> list[int]:
    """Entry addresses of a profile file: lines of 'PC COUNT', hottest first."""
    return [
        int(line.split()[0], 16)
        for line in path.read_text(encoding="utf-8").splitlines()
        if line.strip() and not line.startswith("#")
    ]


def main(argv: list[str] | None = None) -> int:
    """CLI: write the C table for a ROM to stdout."""
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("rom", type=Path, help="Mega Drive ROM binary")
    parser.add_argument(
        "--profile", type=Path, help="Entry-point profile: lines of 'PC COUNT'"
    )
    parser.add_argument(
        "--limit",
        type=int,
        default=DEFAULT_LIMIT,
        help=f"Most worst-case cycles between test points (default: {DEFAULT_LIMIT})",
    )
    args = parser.parse_args(argv)
    profile = read_profile(args.profile) if args.profile is not None else []
    print(to_c(test_points(args.rom.read_bytes(), profile, args.limit)), end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
