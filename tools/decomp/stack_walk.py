"""How a routine leaves: every path of the code, with what lies on the stack (M4.2c).

From a routine's entry the walk follows both ways of each branch, jumps, code that runs
on into other code and the targets of computed jumps, and keeps the words pushed since
the entry. An RTS on an empty stack is a plain return. One with a pushed address on top
jumps there. One after the routine's own return address was dropped goes back to the
caller's caller: such a routine leaves with ``over`` 4, and one that dropped two with 8.
What a called routine does to its caller is followed too, to a fixed point.

shortcut: a branch counts as open both ways, and what a register holds is not followed,
so a way out that is found may never be taken. The caller compares with the runs. An
address that a loop pushes counts twice at most: code that pops more of them later can
leave in ways that are not found. A loop that pops without end stops the walk.
"""

from __future__ import annotations

from collections import defaultdict
from collections.abc import Callable, Collection, Iterable, Mapping
from dataclasses import dataclass, field

from tools.decomp.m68k_decode import Insn

RTS = 0x4E75
# The words pushed since the entry, each with the address that it is half of, or None;
# and how many bytes at and above the routine's own return address are gone.
Stack = tuple[tuple[int | None, ...], int]
EMPTY: Stack = ((), 0)
MAX_WORDS = 64  # and bytes gone above the entry


def effect(insn: Insn, data: bytes) -> tuple[int, list[int | None]]:
    """What an instruction that is no call and no return does to the stack: bytes
    taken off, then the words pushed."""
    op, pc = insn.op, insn.pc
    ea, line = op & 0x3F, op >> 12
    size = {0: 1, 1: 2, 2: 4}.get(op >> 6 & 3, 2)
    if op in (0x48A7, 0x48E7, 0x4C9F, 0x4CDF):  # MOVEM
        words = data[pc + 2 : pc + 4]
        n = int.from_bytes(words, "big").bit_count() * (2 if op & 0x40 else 1)
        return (2 * n, []) if op & 0x0400 else (0, [None] * n)
    if op & 0xFFC0 == 0x4840 and ea >= 0x10:  # PEA
        to = insn.addresses[0][1] if insn.addresses else None
        return 0, [to, to]
    if line == 5 and ea == 0x0F and size != 1 and op >> 6 & 3 != 3:  # ADDQ, SUBQ
        n = (op >> 9 & 7) or 8
        return (0, [None] * (n // 2)) if op & 0x0100 else (n, [])
    off, on = 0, 0
    if line in (1, 2, 3):
        size = {1: 1, 2: 4, 3: 2}[line]
        to = op >> 9 & 7 | (op >> 6 & 7) << 3
        if to in (0x0F, 0x1F):
            raise ValueError(f"${pc:06X}: the stack pointer is set")
        on = to == 0x27
    elif line in (6, 7, 14):
        return 0, []
    elif (op & 0xF1C0 == 0x41C0 and op >> 9 & 7 == 7) or op & 0xBEC0 == 0x9EC0:
        raise ValueError(f"${pc:06X}: the stack pointer is set")
    elif op & 0xFFF0 == 0x4E50:
        raise ValueError(f"${pc:06X}: an instruction the walk does not know")
    words_of = max(size, 2) // 2
    if ea == 0x1F:
        off = 2 * words_of
    elif ea == 0x27 or (ea == 0x0F and line not in (0, 1, 2, 3, 4)):
        raise ValueError(f"${pc:06X}: an instruction the walk does not know")
    if not on:
        return off, []
    value = insn.addresses[0][1] if ea == 0x3C and size == 4 else None
    return off, [value] * words_of


def drop(stack: Stack, n: int) -> Stack:
    words, over = stack
    k = min(n // 2, len(words))
    return words[: len(words) - k], over + n - 2 * k


@dataclass
class Walk:
    """``targets``: computed jump or call -> the addresses it can go to. ``stop``: no
    path is followed into these."""

    data: bytes
    decode: Callable[[int], Insn | None]
    targets: Mapping[int, Collection[int]]
    stop: Collection[int] = ()
    leaves: dict[int, set[int]] = field(default_factory=lambda: defaultdict(set))
    # (address, RTS) of each jump by a pushed address
    pushed: set[tuple[int, int]] = field(default_factory=set)
    # entry -> (instruction before, words on the stack) where code is entered by a jump
    # or by running on into it
    entered: dict[int, set[tuple[int, Stack]]] = field(
        default_factory=lambda: defaultdict(set)
    )
    # entry -> the routines that its paths call
    calls: dict[int, set[int]] = field(default_factory=lambda: defaultdict(set))
    unknown: set[int] = field(default_factory=set)  # an RTS to an address not known

    def run(self, entries: Iterable[int]) -> None:
        todo = sorted(entries)
        while True:
            before = {e: set(found) for e, found in self.leaves.items()}
            for e in todo:
                self.leaves[e] |= self.one(e)
            if before == self.leaves:
                return

    def reach(self, called: int) -> set[int]:
        """The entries walked that can lead to a call of ``called``."""
        found, more = set[int](), {called}
        while more:
            found |= more
            more = {e for e, tos in self.calls.items() if tos & found} - found
        return found - {called}

    def one(self, entry: int) -> set[int]:
        out: set[int] = set()
        seen: set[tuple[int, Stack]] = set()
        todo: list[tuple[int, Stack]] = [(entry, EMPTY)]

        def back(pc: int, stack: Stack) -> None:
            """An RTS, here or at the end of a routine called at ``pc``."""
            words, over = stack
            if not words:
                out.add(over)
            elif (to := words[-1]) is None:
                self.unknown.add(pc)
            else:
                self.pushed.add((to, pc))
                go(pc, to, drop(stack, 4))

        def go(pc: int, to: int, stack: Stack) -> None:
            self.entered[to].add((pc, stack))
            if to not in self.stop:
                todo.append((to, stack))

        while todo:
            at = pc, stack = todo.pop()
            if at in seen:
                continue
            seen.add(at)
            insn = self.decode(pc)
            if insn is None or max(len(stack[0]), stack[1]) > MAX_WORDS:
                raise ValueError(f"${entry:06X}: the walk is lost at ${pc:06X}")
            if insn.kind == "return":
                if insn.op == RTS:
                    back(pc, stack)
                continue
            to = self.targets.get(pc, ()) if insn.target is None else (insn.target,)
            if insn.kind == "call":
                overs = set().union(*(self.leaves[t] for t in to)) if to else {0}
                self.calls[entry] |= {*to}
                for over in overs - {0}:
                    back(pc, drop(stack, over - 4))
                if 0 not in overs:
                    continue
            else:
                if insn.kind in ("jump", "branch"):
                    for t in to:
                        go(pc, t, stack)
                else:
                    off, words = effect(insn, self.data)
                    under, over = drop(stack, off)
                    if words and over:
                        raise ValueError(f"${pc:06X}: pushes over a return address")
                    stack = (*under, *words), over
                    if words and words[0] and under[-4:] == (*words, *words):
                        stack = under, over  # a loop that pushes: twice is enough
            if insn.falls_through:
                go(pc, pc + insn.length, stack)
        return out
