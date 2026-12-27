"""Each enemy kind's state table, and the states whose code never looks at a hit.

states.py [BOT_OUTPUT...]
A state looks at a hit when the code reached from its handler is a copy of the hit
routine, or tests +$58 bit 2 of its own object and branches on it. With outputs of
bot.py it also prints the states where life fell although the code never looks.
Last, the kinds whose state $0C (held) never tests the player's state for the vault.
"""

import collections
import re
import struct
import sys
from pathlib import Path

from lab import F, P

sys.path.insert(0, str(Path(P).parents[1]))
from tools.decomp.m68k_decode import decode

KINDS = {"u": 0x2211A, "e": 0x2211A, "j": 0x22E92}
LOAD = bytes.fromhex("1c280058 08060002")  # move.b $58(a0),d6; btst #2,d6
DISPATCH = bytes.fromhex("30280000d040227b00")
TESTS = tuple(  # btst or bclr #2,$58(a0), then beq or bne
    bytes.fromhex(op + "00020058" + branch)
    for op in ("0828", "08a8")
    for branch in ("66", "67")
)


VAULT = tuple(  # cmpi.w #$22,$0(An): is the player in the vault?
    bytes.fromhex(op + "00220000") for op in ("0c68", "0c6a", "0c6b")
)
blind = {}  # state $0C without that test: {(edition, handler): kinds}


def reach(rom, start):
    """The code reached from start, calls included."""

    def word(a):
        return int.from_bytes(rom[a : a + 2], "big", signed=True)

    todo, seen = [start], set()
    while todo:
        a = todo.pop()
        while a not in seen and 0x400 <= a < 0x60000:
            seen.add(a)
            op = word(a) & 0xFFFF
            if op == 0x4EFB:  # through a table of BRA.W, or of word offsets
                base = at = a + 2 + (rom[a + 3] ^ 0x80) - 0x80
                if word(base) == 0x6000:
                    while word(at) == 0x6000:
                        todo.append(at)
                        at += 4
                else:
                    end = base + word(base)
                    while at < end:
                        todo.append(base + word(at))
                        end, at = min(end, todo[-1]), at + 2
            if op in (0x4E75, 0x4E73, 0x4ED0, 0x4ED1, 0x4EFB):
                break
            if op in (0x4EB9, 0x4EF9):
                todo.append(int.from_bytes(rom[a + 2 : a + 6], "big"))
            elif op in (0x4EBA, 0x4EFA) or op & 0xF0F8 == 0x50C8:
                todo.append(a + 2 + word(a + 2))
            elif op >> 12 == 6:
                short = (op & 0xFF ^ 0x80) - 0x80
                todo.append(a + 2 + (short or word(a + 2)))
            if op in (0x4EF9, 0x4EFA) or op >> 8 == 0x60:
                break
            step = decode(rom, a)
            if step is None:
                break
            a += step.length
    return seen


def states(g):
    """{kind: {state: looks at a hit}} for the enemy kinds $0E to $4C."""
    rom = Path(P + F[g]).read_bytes()
    out = {}
    for kind in range(0x0E, 0x4E, 2):
        (code,) = struct.unpack_from(">L", rom, KINDS[g] + 2 * kind)
        at = rom.index(DISPATCH, code, code + 0x40)
        at += 8 + rom[at + 9] + 4
        out[kind], state = {}, 2
        while True:
            (handler,) = struct.unpack_from(">L", rom, at)
            if handler & 1 or not 0x4000 <= handler < 0x60000:
                break
            seen = reach(rom, handler)
            if state == 0x0C and not any(rom.startswith(VAULT, a) for a in seen):
                blind.setdefault((g, handler), []).append(f"{kind:02X}")
            out[kind][state] = any(rom.startswith((LOAD, *TESTS), a) for a in seen)
            at, state = at + 4, state + 2
    return out


tables = {g: states(g) for g in "uej"}
for g in "ej":
    for kind, table in tables["u"].items():
        for s in set(table.items()) ^ set(tables[g][kind].items()):
            print(f"{g} differs from the USA: kind {kind:02X} state {s[0]:02X}")
groups = collections.defaultdict(list)
for kind, table in tables["u"].items():
    groups[max(table), tuple(s for s, hit in table.items() if not hit)].append(kind)
for (last, deaf), kinds in groups.items():
    names = ", ".join(f"`${k:02X}`" for k in kinds)
    rest = [f"`${s:02X}`" for s in deaf if s not in (6, 8, 0x0A, 0x10, 0x12)]
    print(f"| {names} | `${last:02X}` |", ", ".join(rest), "|")
for (g, handler), kinds in blind.items():
    print(f"{g} state 0C at {handler:06X} never looks for the vault:", *kinds)
for name in sys.argv[1:]:
    for line in Path(name).read_text().splitlines():
        m = re.match(r"kind (\w+) state (\w+) (\d+) (\d+) (\d+)$", line)
        kind, state = (int(m[1], 16), int(m[2], 16)) if m else (0, 0)
        if m and int(m[5]) and not tables["u"].get(kind, {}).get(state, True):
            print(name, line)
