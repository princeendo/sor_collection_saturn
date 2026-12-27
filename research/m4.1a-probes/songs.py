"""The sound numbers that the code asks for, from each cartridge's bytes.

songs.py [SOUNDS_OUTPUT...]. Every JSR, JMP, BSR and BRA to the queue's routine or the
driver's request is one site. Its number is a constant just before the call, or comes
from a table with a character's or an enemy's kind; music also comes from the table of
the sections and from $FFF674. A site of another sort is printed as not followed: its
number is made at run time. The sound test's tables are listed apart. With the outputs
of sounds.py, the music that those runs showed is set beside the code's.
"""

import collections
import re
import sys
from pathlib import Path

from lab import F, P

SEND = 0x1A8004
# the queue's routine, the sections' music, the sound test's music, effects, voices
AT = {
    "u": (0x326E, 0x24F6, 0x4AD70, 0x4C764, 0x4AFA4),
    "e": (0x326E, 0x24F6, 0x4AD70, 0x4C764, 0x4AFA4),
    "j": (0x4184, 0x34AC, 0x0C14, 0x17A4, 0x0E24),
}
BY_KIND = bytes.fromhex("3228000ce24910311000")  # move.w $c(a0),d1; lsr; move.b (a1,d1)
BY_KIND4 = bytes.fromhex("7000 3228000c d241 20311000")  # the same, of longs


def target(rom, i):
    """The address that the instruction at i calls or jumps to, or None."""
    op = rom[i : i + 2]
    if op in (b"\x4e\xb9", b"\x4e\xf9"):
        return int.from_bytes(rom[i + 2 : i + 6], "big")
    if op in (b"\x4e\xba", b"\x4e\xfa", b"\x61\x00", b"\x60\x00"):
        return i + 2 + int.from_bytes(rom[i + 2 : i + 4], "big", signed=True)
    if op[0] in (0x60, 0x61) and op[1] != 0xFF:
        return i + 2 + (op[1] ^ 0x80) - 0x80
    return None


def table(rom, i):
    """The address loaded into A1 by the last LEA in the 30 bytes before i."""
    for a in range(i - 4, i - 32, -2):
        if rom[a : a + 2] == b"\x43\xfa":
            return a + 2 + int.from_bytes(rom[a + 2 : a + 4], "big", signed=True)
        if rom[a : a + 2] == b"\x43\xf9":
            return int.from_bytes(rom[a + 2 : a + 6], "big")
    return None


def numbers(rom, i):
    """The numbers asked for by the call at i, or None when they are not followed."""
    if rom[i - 2] == 0x70:  # moveq
        return {rom[i - 1]}
    if rom[i - 4 : i - 2] == b"\x30\x3c" or rom[i - 6 : i - 4] == b"\x20\x3c":
        return {int.from_bytes(rom[i - 2 : i], "big")}
    skip = 2 if rom[i - 2] == 0x67 else 0  # beq: 0 asks for nothing
    if rom[i - 10 - skip : i - skip] == BY_KIND:
        base = int.from_bytes(rom[i - 12 - skip : i - 10 - skip], "big")
        a = table(rom, i - 16 - skip)
        many = 40 if a in (0x23A80, 0x247EE) else 7
        return {base | n for n in rom[a : a + many] if n or not skip}
    if rom[i - len(BY_KIND4) : i] == BY_KIND4:
        a = table(rom, i - len(BY_KIND4))
        return {
            int.from_bytes(rom[a + 4 * n + 2 : a + 4 * n + 4], "big") for n in range(7)
        }
    return None


def show(found):
    """Numbers in hexadecimal, runs of neighbours joined."""
    out = []
    for n in sorted(found):
        if out and out[-1][1] == n - 1:
            out[-1][1] = n
        else:
            out.append([n, n])
    return " ".join(f"{a:X}" if a == b else f"{a:X}-{b:X}" for a, b in out)


runs = {}
for name in sys.argv[1:]:
    m = re.search(r"^ music seen (\w): (.*)$", Path(name).read_text(), re.M)
    runs[m[1]] = {int(n, 16) for n in m[2].split()}
for g, (put, sections, *tests) in AT.items():
    rom = Path(P + F[g]).read_bytes()
    sites, open_ = collections.defaultdict(set), []
    for i in range(0x400, 0x1A8000, 2):
        if target(rom, i) in (put, SEND):
            found = numbers(rom, i)
            if found is None:
                open_.append(f"{i:06X}")
            for n in found or ():
                sites[n].add(f"{i:06X}")
        if rom[i : i + 2] == b"\x31\xfc" and rom[i + 4 : i + 6] == b"\xf6\x74":
            sites[0x100 + rom[i + 2]].add(f"{i:06X}")
    for n in rom[sections : sections + 37]:
        if n < 0x80:
            sites[0x100 + n].add("sections")
    print("==", g)
    for n in sorted(n for n in sites if n >> 8 == 1):
        seen = "" if g not in runs else " seen" if n in runs[g] else " not seen"
        print(f"  {n:X}{seen}:", *sorted(sites[n]))
    if g in runs:
        print("  seen, not in the list:", show(runs[g] - set(sites)) or "none")
    for part in (2, 3, 4):
        print(f"  ${part}xx:", show(n for n in sites if n >> 8 == part))
    print("  other:", show(n for n in sites if n >> 8 not in (1, 2, 3, 4)))
    print("  not followed:", *open_)
    music, effects, voices = tests
    print("  sound test, music:", show({0x100 + n for n in rom[music : music + 37]}))
    print("  effects:", show({0x300 + n for n in rom[effects : effects + 104]}))
    voices = [(0x200, 0x400)[k >= 39] + rom[voices + k] for k in range(42)]
    print("  voices:", show(set(voices)))
