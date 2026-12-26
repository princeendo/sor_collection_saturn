"""Sections 2, 3, 4 and 6 of the record: the figures that are not in the JSON."""

from __future__ import annotations

import csv
import struct
from collections import Counter

from common import ROOT, aligned, second_controls
from tools.decomp.callgraph import Graph
from tools.decomp.editions import RAM, Program, blank

CAP, STAGE, SCREENS = 409_600, 520_192, 6_038  # image limits; screens.py's code
PACK = ((0x200, 0x4D400), (0x114BC0, 0x131800))


def rows_alone(p: Program, start: int, alone: set[int]) -> list[list[int]]:
    """The instructions of a routine without a partner, in rows without a gap."""
    out: list[list[int]] = []
    for pc in p.own[start]:
        if pc in alone:
            if out and out[-1][-1] + p.graph.code[out[-1][-1]] == pc:
                out[-1].append(pc)
            else:
                out.append([pc])
    return out


BANKS = range(0x1D0000, 0x200000, 0x8000)


def samples(rom: bytes, bank: int) -> list[tuple[int, int]]:
    """Address and bytes of each sample of one of the six banks that the Z80's program
    reads (its $0490 and $04E5): 16 entries, two words with the low byte first."""
    entries = struct.iter_unpack("<HH", rom[bank : bank + 0x40])
    return [(bank + at - 0x8000, n) for at, n in entries if at]


def sor2_not_code() -> None:
    """*SoR2*'s C per instruction, with and without what the never-ran triage calls no
    code (class a): the instructions that no other entry reaches."""
    rom = ROOT / "local/inputs/streets-of-rage-2-usa.md"
    g = Graph(rom.read_bytes(), "sor2")
    g.build()
    with (ROOT / "research/m2.2c-never-ran-triage.tsv").open() as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    no = {int(r["entry"][1:], 16) for r in rows if r["class"] == "a"}
    code = {pc for x, r in g.routines.items() if x not in no for pc in r.insns}
    print("SoR2:", len(g.code), "instructions,", len(g.code) - len(code), end=" ")
    print(
        "only in the", len(no), "entries that are no code; C bytes for each:", end=" "
    )
    c = 332_000 - 77_914  # the executable less what is not game C
    print(f"{c / len(g.code):.2f}, without them {c / len(code):.2f}")


def main() -> None:
    sor2_not_code()
    al = aligned("usa", "jp")
    a, b, rows = al.a, al.b, al.rows()
    alone_a, alone_b = set(a.owner), set(b.owner)
    for x, y in al.pairs.items():
        for p, q in al.matches(x, y):
            alone_a.discard(p)
            alone_b.discard(q)
    for p, alone in ((a, alone_a), (b, alone_b)):
        size = sum(p.graph.code[pc] for pc in alone)
        print(f"{p.name}: no partner {len(alone)} instructions, {size} B")

    def shapes(p, alone):  # every 8 instructions in a row without a partner
        for pc in alone:
            row = [pc]
            while len(row) < 8 and (n := row[-1] + p.graph.code[row[-1]]) in alone:
                row.append(n)
            if len(row) == 8:
                yield tuple(p.tokens[r].shape for r in row), row

    sides = [(a, list(shapes(a, alone_a))), (b, list(shapes(b, alone_b)))]
    both = {k for k, _ in sides[0][1]} & {k for k, _ in sides[1][1]}
    for p, found in sides:
        twins = {pc for k, row in found if k in both for pc in row}
        print(f"{p.name}: of them like code elsewhere", end=" ")
        print(sum(p.graph.code[pc] for pc in twins), "B")

    changed = [r for r in rows if r["class"] == "changed"]
    new = [r["a_new"] + r["b_new"] for r in changed]
    print("changed:", len(changed), "only by where a branch goes", new.count(0))
    print("  others under 20 B without a partner", sum(0 < n < 20 for n in new))
    size = sorted(changed, key=lambda r: -max(r["a_bytes"], r["b_bytes"]))[:22]
    alone = sorted(changed, key=lambda r: -r["a_new"] - r["b_new"])[:25]
    read = {r["a"]: r for r in size + alone}
    print("largest by size or by code without a partner:", len(read))
    for r in sorted(read.values(), key=lambda r: -max(r["a_bytes"], r["b_bytes"])):
        print(f"  {r['a']:06X} {r['b']:06X}", end=" ")
        print(f"{r['a_bytes']}/{r['b_bytes']} {r['a_new']}/{r['b_new']}")
        for p, start, alone in ((a, r["a"], alone_a), (b, r["b"], alone_b)):
            for row in rows_alone(p, start, alone):
                end = row[-1] + p.graph.code[row[-1]]
                print(f"      {p.name} {row[0]:06X}-{end - 1:06X}", end=" ")
                print(len(row), "instructions,", end - row[0], "B")

    routines, here = second_controls(al)
    print(f"second controls: {routines} routines name the pad's kind;", end=" ")
    print(len(here), "instructions,", sum(a.graph.code[pc] for pc in here), "B")

    pixels, edge = 0, 0
    kinds, rom, other = al.data_classes()[0], a.rom, b.rom
    for x in range(0x50000, 0xB4000):
        if kinds[x] == 4:
            for p, q in zip(divmod(rom[x], 16), divmod(other[al.place[x]], 16)):  # noqa: B905
                pixels, edge = pixels + (p != q), edge + ((p == 0) != (q == 0))
    print("changed pixels in 050000-0B3FFF:", pixels, "of them at an edge:", edge)

    ours, theirs = (
        [[p.rom[x : x + n] for x, n in samples(p.rom, bank)] for bank in BANKS]
        for p in (a, b)
    )
    print("samples, a bank: how many, bytes with the table; behind them")
    for p in (a, b):
        for bank in BANKS:
            found = samples(p.rom, bank)
            end = max(start + size for start, size in found)
            tail = p.rom[end : bank + 0x8000]
            print(f"  {p.name} {bank:06X} {len(found)} {end - bank};", end=" ")
            print(len(tail), "B, all FF" if set(tail) <= {0xFF} else "B, other")
    for n, bank in enumerate(BANKS):
        print(f"  {bank:06X} equal by number", end=" ")
        print(sum(x == y for x, y in zip(ours[n], theirs[n])))  # noqa: B905
    for p, here, there in ((a, ours, theirs), (b, theirs, ours)):
        every = {x for bank_samples in there for x in bank_samples}
        lone = [x for bank_samples in here for x in bank_samples if x not in every]
        print(f"  {p.name} samples that the other lacks", len(lone), end=" of ")
        print(sum(map(len, here)), "with", sum(map(len, lone)), "B")

    ram = {x: y for x, y in al.refs.items() if x >= RAM}
    moved = [f"{x:06X}>{y:06X}" for x, y in sorted(ram.items()) if x != y]
    print("work RAM addresses", len(ram), "that differ", len(moved), *moved)
    uses: Counter[tuple[int, int]] = Counter()
    for pc, q in al.code.items():
        if a.tokens[pc].shape == b.tokens[q].shape:
            for (kind, x), (_, y) in zip(
                a.tokens[pc].refs, b.tokens[q].refs, strict=True
            ):
                uses[x, y] += kind == "data"
    once = [(x, y) for x, y in al.refs.items() if x != y and uses[x, y] == 1]
    print("  resting on one instruction", sum(x >= RAM for x, _ in once))
    lone = sum(x < RAM and al.place[x] != y for x, y in once)
    print("  table addresses resting on one instruction", lone)

    back = aligned("jp", "usa")
    print("pairs of one direction only:", end=" ")
    one = al.pairs.items() ^ {(y, x) for x, y in back.pairs.items()}
    print([f"{x:06X} {y:06X}" for x, y in sorted(one)], end="; ")
    print("class that depends on the direction:")
    for x, y in sorted(al.pairs.items() - one):
        if (there := al.classify(x, y)) != (here := back.classify(y, x)):
            print(f"  {x:06X} {y:06X} USA - Japan {there}, Japan - USA {here}")

    places, named, moves = 0, set(), set()
    for t in a.tokens.values():
        for kind, x in t.refs:
            y = al.refs.get(x, al.place[x]) if 0x200 <= x < len(rom) else -1
            if 0x200 <= x < len(rom) and (
                kind == "data" or (kind == "imm32" and y >= 0)
            ):
                places += 1
                named.add(x)
                if y >= 0 and y != x:
                    moves.add(x)
    print("cartridge data named at", places, "places,", len(named), end=" ")
    print("addresses,", len(moves), "of them elsewhere in Japan")
    for p in (a, b):
        how = Counter(r.how for r in p.graph.routines.values())
        print(p.name, "entries reached by tables or pointers", end=" ")
        print(len(p.graph.routines) - how["call"] - how["vector"])

    usa, extra = len(a.owner), len(alone_b)
    # The two parts of a core pack that are known: program tables, animation data.
    pack = [hi - lo - kinds[lo:hi].count(0) for lo, hi in PACK]
    print("\nat least in the core pack:", *pack, "=", sum(pack))
    mask = blank(rom)
    pad = [
        sum(mask[x] and kinds[x] > 0 and rom[x] == 0xFF for x in range(*p))
        for p in PACK
    ]
    print("  of them FF in runs of 32 or more:", *pad)
    print(
        "C bytes per instruction, editions, C, image, left for the core pack, missing"
    )
    for rate in (7.0, 7.45, 8.36, 8.73, 8.91, 9.04):
        for label, n in (("USA", usa), ("all", usa + extra)):
            c = round(rate * n)
            left = 999_424 - 325_488 - c - 77_914
            print(f"  {rate} {label} {c} {c + 77_914} {left} {sum(pack) - left}")
        print(
            "    Japan's own:",
            round(rate * extra),
            "the USA's:",
            round(rate * len(alone_a)),
        )

    roof = 999_424 - 325_488 - sum(pack)
    print(
        "\nan image may be", CAP, "(footprint.x) and", roof, "(__end, least core pack);"
    )
    print("rate, editions, bytes over: footprint.x, the staging area, __end;")
    print("instructions to keep out for each of the three; and with the screens' out")
    for rate in (7.0, 7.45, 8.36, 8.91, 9.04):
        for label, n in (("USA", usa), ("all", usa + extra)):
            image = round(rate * n) + 77_914
            out = [n - int((limit - 77_914) / rate) for limit in (CAP, STAGE, roof)]
            print(
                f"  {rate} {label}", *(image - x for x in (CAP, STAGE, roof)), end=" "
            )
            print(*out, *(x - SCREENS for x in out))
    for p, side in ((a, "a"), (b, "b")):
        own = [r[side] for r in rows if side in r and r["class"] in ("changed", "only")]
        print(p.name, "changed and only, whole routines:", end=" ")
        whole = sum(len(p.own[x]) for x in own)
        print(whole, "instructions of", len(p.owner), end="; the image without them, ")
        rest = len(p.owner) - whole
        rates = (7.0, 7.45, 8.36, 8.73, 8.91, 9.04)
        print("by rate:", *(round(rate * rest) + 77_914 for rate in rates))

    a.named = b.named = []  # every table runs on to the next code
    wide = Counter(r["class"] for r in al.rows())
    print("\nroutines with other tables, if none ended at a name:", wide["tables"])


main()
