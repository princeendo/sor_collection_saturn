"""Section 5 of the record: differences planted in copies of the USA cartridge, and
the alignment with one way of pairing switched off. Nothing is written to disk."""

from __future__ import annotations

import random
from collections import Counter
from collections.abc import Callable

from common import ROMS, aligned, program
from tools.decomp.editions import DATA_CLASSES, Alignment, Program

A = program("usa")
ROM, CODE = A.rom, A.graph.code
FREE = 0x2F8500  # 2 KiB of fill


def compare(what: str, edit: Callable[[bytearray], object]) -> None:
    b = bytearray(ROM)
    where = edit(b)
    al = Alignment(A, Program("planted", bytes(b), "sor3"))
    found = [(r["class"], f"{r.get('a', r.get('b', 0)):06X}") for r in al.rows()]
    data = Counter(DATA_CLASSES[k - 1] for k in al.data_classes()[0] if k > 1)
    print(f"{what}: {where}\n   ->", [f for f in found if f[0] != "same"], dict(data))


def at(pc: int) -> str:
    return f"{pc:06X} in {A.owner[pc]:06X}"


def pick(n: int, test: Callable[[int], bool]) -> list[int]:
    return random.Random(4).sample([pc for pc in A.owner if test(pc)], n)


def constants(b: bytearray) -> list[str]:
    found = pick(3, lambda pc: ROM[pc] == 0x0C and ROM[pc + 1] in (0x40, 0x41, 0x68))
    for pc in found:  # CMPI.W
        b[pc + 3] ^= 1
    return [at(pc) for pc in found]


def conditions(b: bytearray) -> list[str]:
    found = pick(3, lambda pc: ROM[pc] in (0x66, 0x67))
    for pc in found:
        b[pc] ^= 1
    return [at(pc) for pc in found]


def targets(b: bytearray) -> list[str]:
    def far(pc: int) -> bool:
        t = pc + 2 + ROM[pc + 1]
        return (
            ROM[pc] in (0x66, 0x67)
            and 8 < ROM[pc + 1] < 100
            and A.owner.get(t + CODE.get(t, 0)) == A.owner[pc] == A.owner.get(t)
        )

    found = pick(3, far)
    for pc in found:
        b[pc + 1] += CODE[pc + 2 + ROM[pc + 1]]
    return [at(pc) for pc in found]


def another_call(b: bytearray) -> str:
    p, q = pick(2, lambda pc: ROM[pc : pc + 2] == b"\x4e\xb9")
    assert ROM[p + 2 : p + 6] != ROM[q + 2 : q + 6]
    b[p + 2 : p + 6] = ROM[q + 2 : q + 6]
    return at(p)


def moved_table(b: bytearray) -> str:
    assert len(set(ROM[FREE : FREE + 0x200])) == 1
    lea, table = 0x0021FE, 0x23A3B0  # LEA (table).L,A0
    assert ROM[lea + 2 : lea + 6] == table.to_bytes(4, "big")
    b[FREE : FREE + 0x200] = ROM[table : table + 0x200]
    b[table : table + 0x200] = bytes(0x200)
    b[lea + 2 : lea + 6] = FREE.to_bytes(4, "big")
    return at(lea)


def another_table(b: bytearray) -> str:
    p, q = pick(2, lambda pc: ROM[pc : pc + 2] == b"\x41\xf9" and ROM[pc + 3] > 4)
    b[p + 2 : p + 6] = ROM[q + 2 : q + 6]
    return at(p)


def data(b: bytearray) -> str:
    b[0xC4567] ^= 0x10
    b[0x1D3000] ^= 1
    return "0C4567, 1D3000"


def swapped(b: bytearray) -> str:
    b[0x24A:0x24C], b[0x24C:0x24E] = ROM[0x24C:0x24E], ROM[0x24A:0x24C]
    return at(0x24A)


def main() -> None:
    assert ROMS["usa"][1].read_bytes() == ROM
    compare("nothing", lambda _: "")
    compare("3 constants", constants)
    compare("3 conditions", conditions)
    compare("3 branch targets", targets)
    compare("another call", another_call)
    compare("a moved table", moved_table)
    compare("an LEA at another table", another_table)
    compare("2 data bytes", data)
    compare("2 instructions swapped", swapped)
    whole = aligned("usa", "jp")
    for way in ("_by_votes", "_by_neighbours", "_by_likeness"):
        kept = getattr(Alignment, way)
        setattr(Alignment, way, lambda *_: None)
        al = Alignment(whole.a, whole.b)
        setattr(Alignment, way, kept)
        new = [sum(r.get(k, 0) for r in al.rows()) for k in ("a_new", "b_new")]
        pairs = set(al.pairs.items()) ^ set(whole.pairs.items())
        print(f"without {way}: {len(pairs)} old or new pairs, no partner {new}")


main()
