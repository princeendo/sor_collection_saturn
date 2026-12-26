"""M4.1b: aligning two editions of one program, on synthetic cartridges."""

from __future__ import annotations

import json
import random
import struct
from pathlib import Path
from types import SimpleNamespace
from typing import Any

import pytest

from tools.decomp import callgraph, editions

DATA = 0x1000
RTS = 0x4E75
Item = int | tuple[str, str]


def words(*ws: int) -> bytes:
    return struct.pack(f">{len(ws)}H", *ws)


def longs(*vs: int) -> bytes:
    return struct.pack(f">{len(vs)}I", *vs)


def table(seed: int, size: int = 0x80) -> bytes:
    """Bytes that are not code: the first word is no instruction."""
    return bytes([0xA0 + seed, seed]) + random.Random(seed).randbytes(size - 2)


# Bodies that differ in shape. ("bsr", r) and ("lea", d) name what they refer to.
ROUTINES: dict[str, list[Item]] = {
    "count": [0x3017, 0x5340, 0x0C40, 0x0012, 0x6702, 0x4E71, 0xD040, RTS],
    "reader": [("lea", "art"), 0x3017, 0x3230, 0x0000, 0x4A41, RTS],
    "store": [0x31FC, 0x0005, 0xF600, 0x4278, 0xF602, ("bsr", "count"), RTS],
    "move": [0x2200, 0xE389, 0xD280, 0x4840, 0x2F00, 0x201F, ("bsr", "store"), RTS],
    "other": [("lea", "map"), 0x3017, 0x4440, 0x4640, 0x4840, ("bsr", "reader"), RTS],
}
TABLES = {"art": table(1), "map": table(2)}


def cartridge(
    routines: dict[str, list[Item]],
    tables: dict[str, bytes] = TABLES,
    shift: int = 0,
    data: int = DATA,
    inside: int = 0,
) -> tuple[bytes, dict[str, int]]:
    """The reset routine calls each routine, by name, and names the end of the
    tables; ``shift`` moves the routines."""
    rom = bytearray(b"\xff" * 0x2000)
    rom[0:8] = struct.pack(">II", 0x00FFFE00, 0x200)
    at: dict[str, int] = {}
    pc = 0x300 + shift
    for name, body in routines.items():
        at[name] = pc
        pc += sum(2 if isinstance(i, int) else 6 if i[0] == "lea" else 4 for i in body)
    for name, content in tables.items():
        at[name] = data
        rom[data : data + len(content)] = content
        data += len(content)
    at["end"] = data
    if inside:
        at["inside"] = at["count"] + inside

    def put(pc: int, body: list[Item]) -> None:
        for item in body:
            if isinstance(item, int):
                code = words(item)
            elif item[0] == "lea":  # LEA (d).L,A0
                code = words(0x41F9) + struct.pack(">I", at[item[1]])
            else:  # BSR.W
                code = words(0x6100, (at[item[1]] - pc - 2) & 0xFFFF)
            rom[pc : pc + len(code)] = code
            pc += len(code)

    put(
        0x200, [*(("bsr", n) for n in sorted(routines)), ("lea", "end"), 0x4E72, 0x2700]
    )
    for name, body in routines.items():
        put(at[name], body)
    return bytes(rom), at


def rom_of(chunks: dict[int, bytes], size: int = 0x1000) -> bytes:
    """The program starts at $200; a byte not given is $FF, which is no code."""
    rom = bytearray(b"\xff" * size)
    rom[0:8] = longs(0x00FFFE00, 0x200)
    for at, code in chunks.items():
        rom[at : at + len(code)] = code
    return bytes(rom)


def compare(
    b: tuple[bytes, dict[str, int]],
) -> tuple[dict[str, str], editions.Alignment]:
    a, at = cartridge(ROUTINES)
    al = editions.Alignment(
        editions.Program("a", a, "test"), editions.Program("b", b[0], "test")
    )
    names = {v: k for k, v in at.items()}
    rows = [r for r in al.rows() if r.get("a") in names]
    for r in rows:
        if "b" in r:
            assert r["b"] == b[1].get(names[r["a"]])
    return {names[r["a"]]: r["class"] for r in rows}, al


def planted(name: str, at: int, item: Item) -> dict[str, list[Item]]:
    body = list(ROUTINES[name])
    body[at] = item
    return ROUTINES | {name: body}


SAME = dict.fromkeys(ROUTINES, "same")


def test_the_same_program_is_the_same() -> None:
    found, al = compare(cartridge(ROUTINES))
    assert found == SAME
    assert set(al.data_classes()[0]) == {0, 1 + editions.DATA_CLASSES.index("same")}


def test_a_moved_program_is_moved_only_where_its_addresses_show() -> None:
    found, _ = compare(cartridge(ROUTINES, shift=0x40, data=DATA + 0x100))
    # A branch inside the program keeps its distance; the two LEAs do not.
    assert found == SAME | {"reader": "moved", "other": "moved"}


@pytest.mark.parametrize(
    ("name", "at", "item", "kind"),
    [
        ("count", 3, 0x0013, "constants"),  # the number compared with
        ("store", 4, 0xF600, "constants"),  # the variable cleared
        ("move", 1, 0xE589, "constants"),  # the shift count
        ("count", 4, 0x6602, "changed"),  # BEQ to BNE
        ("count", 0, 0x3018, "changed"),  # where its caller enters it
        ("count", 4, 0x6704, "changed"),  # BEQ to the next instruction
        ("move", 6, ("bsr", "count"), "changed"),  # another routine called
        ("move", 3, 0x4841, "changed"),  # another register
        ("reader", 0, ("lea", "map"), "constants"),  # another table read
    ],
)
def test_a_planted_change_is_found_and_classed(
    name: str, at: int, item: Item, kind: str
) -> None:
    for shift in (0, 0x40):
        found, _ = compare(cartridge(planted(name, at, item), shift=shift))
        expected = SAME | {name: kind}
        if shift:  # the call to a routine at another distance is no difference
            assert found == expected
        assert {n for n, c in found.items() if c != "same"} == {name}
        assert found[name] == kind


@pytest.mark.parametrize(
    ("body", "item", "kind"),
    [
        # move.l #$60000003,d5: the byte above the 24 bits of an address counts
        ([0x2A3C, 0x6000, 0x0003, RTS], 0x6100, "constants"),
        ([0x3230, 0x0000, 0x4A41, RTS], 0x1000, "changed"),  # another index register
        ([0x48E7, 0xC000, 0x4CDF, 0x0003, RTS], 0x8000, "changed"),  # MOVEM's list
    ],
)
def test_a_planted_change_in_an_extension_word(
    body: list[Item], item: int, kind: str
) -> None:
    for word, expected in ((body[1], "same"), (item, kind)):
        a, at = cartridge(ROUTINES | {"more": body})
        b, _ = cartridge(ROUTINES | {"more": [body[0], word, *body[2:]]})
        al = editions.Alignment(
            editions.Program("a", a, "test"), editions.Program("b", b, "test")
        )
        assert {r["a"]: r["class"] for r in al.rows()}[at["more"]] == expected


def test_a_routine_that_moved_past_others(monkeypatch: pytest.MonkeyPatch) -> None:
    # "store" is too short to be known by its body alone; its callers name it.
    found, _ = compare(
        cartridge(
            {n: ROUTINES[n] for n in ("store", "count", "reader", "move", "other")}
        )
    )
    assert set(found.values()) <= {"same", "moved"}
    # "move" is long enough without them.
    monkeypatch.setattr(editions.Alignment, "_by_votes", lambda *_: None)
    found, _ = compare(
        cartridge(
            {n: ROUTINES[n] for n in ("move", "count", "reader", "store", "other")}
        )
    )
    assert found["move"] in ("same", "moved")


def test_the_partner_of_an_address_is_the_most_frequent() -> None:
    votes = editions.Votes()
    for a, b in ((1, 2), (1, 2), (1, 1), (5, 6), (5, 5), (7, 8), (7, 9)):
        votes.add(a, b)
    assert votes.table() == {1: 2, 5: 5}


def test_a_routine_of_one_edition_only() -> None:
    less = {n: b for n, b in ROUTINES.items() if n != "other"}
    found, al = compare(cartridge(less))
    assert found == SAME | {"other": "only"}
    more = ROUTINES | {"new": [0x4C9F, 0x00FF, 0x4E40, 0x4E41, 0x4E42, RTS]}
    b, at = cartridge(more)
    found, al = compare((b, at))
    assert found == SAME
    assert [r["b"] for r in al.rows() if "a" not in r] == [at["new"]]


def test_a_moved_table_and_its_reader() -> None:
    swapped = {"map": TABLES["map"], "art": TABLES["art"]}
    found, al = compare(cartridge(ROUTINES, swapped))
    assert found == SAME | {"reader": "moved", "other": "moved"}
    here, there = al.data_classes()
    moved = 1 + editions.DATA_CLASSES.index("moved")
    assert set(here[DATA : DATA + 0x100]) == {moved}
    assert set(there[DATA : DATA + 0x100]) == {moved}


def test_data_that_differs() -> None:
    art = bytearray(TABLES["art"])
    art[0x41] ^= 0x10
    b, _ = cartridge(ROUTINES, {"art": bytes(art), "map": TABLES["map"]})
    found, al = compare((b, cartridge(ROUTINES)[1]))
    assert found == SAME | {"reader": "tables"}
    kinds = al.data_classes()[0]
    changed = 1 + editions.DATA_CLASSES.index("changed")
    assert [i for i, k in enumerate(kinds) if k > 1] == [DATA + 0x41]
    assert kinds[DATA + 0x41] == changed


def test_a_pointer_in_data_that_follows_its_table() -> None:
    def tables(art: int) -> dict[str, bytes]:
        names = b"\xa2\x02" + struct.pack(">I", art) + TABLES["map"][2:]
        return {"map": names, "art": TABLES["art"]}

    a, _ = cartridge(ROUTINES, tables(DATA + 0x84))
    pad = {"pad": table(3, 0x40)}
    for art, kind in ((DATA + 0xC4, "pointers"), (DATA + 0xC8, "changed")):
        b, _ = cartridge(ROUTINES, pad | tables(art))
        al = editions.Alignment(
            editions.Program("a", a, "test"), editions.Program("b", b, "test")
        )
        assert al.data_classes()[0][DATA + 5] == 1 + editions.DATA_CLASSES.index(kind)


def test_the_report_of_three_editions(tmp_path: Path) -> None:
    less = {n: b for n, b in planted("count", 3, 0x0013).items() if n != "other"}
    roms = {
        "x": cartridge(ROUTINES)[0],
        "y": cartridge(less, shift=0x40)[0],
        "z": cartridge(planted("count", 4, 0x6602))[0],
    }
    for name, rom in roms.items():
        (tmp_path / name).write_bytes(rom)
    out = tmp_path / "out.json"
    args = [str(out), *(f"{n}={tmp_path / n}" for n in roms), "--game", "test"]
    assert editions.main(args) == 0
    report = json.loads(out.read_text())
    at = cartridge(ROUTINES)[1]
    classes = {row[1]: row[0] for row in report["rows"]}
    # x-y constants, x-z changed: the farthest apart counts.
    assert classes[f"{at['count']:06X}"] == "changed"
    assert classes[f"{at['other']:06X}"] == "only"
    assert classes[f"{at['store']:06X}"] == "same"
    assert report["torn"] == 0
    assert report["pairs"]["x-z"]["routines"]["changed"]["routines"] == 1
    assert sum(c["routines"] for c in report["all"].values()) == len(report["rows"])


# ------------------------------------------ the enumeration's strict rules
# Each table's targets come right after an RTS, so that a sweep of the data may
# find them too: ``how`` says which rule did.
ENDED = words(RTS, 0x4E71, RTS)  # at t - 2: code that starts at t
LOOSE = words(0x4E71, RTS)  # at t: code after no ending instruction


def code_of(chunks: dict[int, bytes], game: str = "test") -> callgraph.Graph:
    g = callgraph.Graph(rom_of(chunks, 0x50000 if game == "sor3" else 0x1000), game)
    g.build()
    return g


def jumps(g: callgraph.Graph) -> set[int]:
    return {s for s, r in g.routines.items() if r.how == "jump-table"}


def test_a_longword_table_serves_the_register_it_loaded() -> None:
    chunks = {
        # movea.l $240(pc,d0.w),a1; movea.l $260(pc,d0.w),a0; jmp (a0)
        0x200: words(0x227B, 0x003E, 0x207B, 0x005A, 0x4ED0),
        0x240: longs(0x300, 0x310),
        0x260: longs(0x400, 0x410),
    } | {t - 2: ENDED for t in (0x300, 0x310, 0x400, 0x410)}
    assert jumps(code_of(chunks)) == {0x400, 0x410}


def test_unused_first_slots_of_a_longword_table() -> None:
    chunks = {
        0x200: words(0x207B, 0x003E, 0x4ED0),
        0x240: longs(1, 0x90000001, 0x400, 0x410),
    } | {t - 2: ENDED for t in (0x400, 0x410)}
    assert jumps(code_of(chunks)) == {0x400, 0x410}


def test_a_handler_right_after_its_table() -> None:
    chunks = {
        0x200: words(0x207B, 0x003E, 0x4ED0),
        0x240: longs(0x400, 0x248),
        0x248: LOOSE,
        0x3FE: ENDED,
    }
    assert jumps(code_of(chunks)) == {0x248, 0x400}


def test_a_stage_by_section_jump() -> None:
    chunks = {
        # move.w $240(pc,d0.w),d0; lea $240(pc,d0.w),a1; adda.w 0(a1,d0.w),a1;
        # jmp (a1)
        0x200: words(0x303B, 0x003E, 0x43FB, 0x003A, 0xD2F1, 0x0000, 0x4ED1),
        0x240: words(4, 8),  # -> the word tables at $244 and $248
        0x244: words(0x300 - 0x244, 0x310 - 0x244, 0x320 - 0x248, 0x330 - 0x248),
    } | dict.fromkeys((0x300, 0x310, 0x320, 0x330), LOOSE)
    assert {0x300, 0x310, 0x320, 0x330} <= set(code_of(chunks).code)


def test_an_unused_slot_inside_a_word_table() -> None:
    # move.w (a7),d0; lea $20A(pc,d0.w),a0; adda.w (a0),a0; jmp (a0)
    code = words(0x3017, 0x41FB, 0x0006, 0xD0D0, 0x4ED0)
    table = words(0x300 - 0x20A, 0, 0x310 - 0x20E)
    g = code_of({0x200: code + table} | dict.fromkeys((0x300, 0x310), LOOSE))
    assert {0x300, 0x310} <= set(g.code)


def test_a_table_ends_where_the_walk_found_code() -> None:
    # The same jump, with a BEQ over it and its table of one entry to an
    # ORI.W #1,D0, whose first word would be an entry that leads to $24E.
    table = words(0x300 - 0x20C)
    code = words(0x3017, 0x670A, 0x41FB, 0x0006, 0xD0D0, 0x4ED0) + table
    after = words(0x0040, 0x0001, RTS)
    g = code_of({0x200: code + after, 0x24E: LOOSE, 0x300: LOOSE})
    assert {0x20E, 0x300} <= set(g.code)
    assert 0x24E not in g.code


def test_a_table_that_code_reads_is_not_code() -> None:
    # move.w $20A(pc,d0.w),d1; rts, and the table right behind it
    code = words(0x323B, 0x0004, RTS)
    assert 0x206 not in code_of({0x200: code + LOOSE}).code
    assert 0x206 in code_of({0x200: words(0x323B, 0x0044, RTS) + LOOSE}).code


def test_a_table_slot_that_leads_into_an_instruction_spoils_no_routine() -> None:
    # A handler: move.w 0(a0),d0; lea $40C(pc,d0.w),a1; adda.w (a1),a1; jmp (a1)
    body = words(RTS, 0x3028, 0x0000, 0x43FB, 0x0006, 0xD2D1, 0x4ED1)
    slots = words(0x420 - 0x40C, 0x202 - 0x40E & 0xFFFF, 0x430 - 0x410)
    g = code_of(
        {
            0x200: words(0x203C, 0x4E71, 0x4E71, RTS),  # move.l #$4E714E71,d0
            0x3FE: body + slots,
            0x420: LOOSE,
            0x430: LOOSE,
            0x44E: ENDED,
            0x500: longs(0x400, 0x450),
        }
    )
    assert {0x400, 0x420, 0x430} <= set(g.code)


def test_a_pointer_starts_a_routine_only_where_one_can_start() -> None:
    chunks = {
        # move.l #$300,d0; move.l #$310,d1; nop; rts
        0x200: words(0x203C, 0, 0x300, 0x223C, 0, 0x310, 0x4E71, RTS),
        0x300: LOOSE,  # nothing ends before it
        0x30E: ENDED,
        0x400: longs(0x206, 0x20C, 0x310),  # two are inside the first routine
    }
    assert set(code_of(chunks).routines) == {0x200, 0x310}


def test_pointers_of_sor3_are_read_below_its_art_only() -> None:
    for at, found in ((0x4000, True), (0x4D400, False)):
        g = code_of(
            {0x200: words(RTS), 0x5FE: ENDED, 0x60E: ENDED, at: longs(0x600, 0x610)},
            "sor3",
        )
        assert ({0x600, 0x610} <= set(g.routines)) is found
    # Nor does one lead into the art.
    g = code_of(
        {
            0x200: words(RTS),
            0x5FE: ENDED,
            0x4DFFE: ENDED,
            0x4000: longs(0x600, 0x4E000),
        },
        "sor3",
    )
    assert set(g.routines) & {0x600, 0x4E000} == {0x600}


# ------------------------------------------------ rules that one test each holds


def aligned(a: bytes, b: bytes) -> editions.Alignment:
    return editions.Alignment(
        editions.Program("a", a, "test"), editions.Program("b", b, "test")
    )


def test_shared_code_belongs_to_the_nearest_start_before_it() -> None:
    # $300 runs on into $304, which is called too; $310 jumps back into $304.
    p = editions.Program(
        "a",
        rom_of(
            {
                0x200: words(0x6100, 0xFE, 0x6100, 0xFE, 0x6100, 0x106, RTS),
                0x300: words(0x7001, 0x7002, 0x7003, RTS),
                0x310: words(0x7004, 0x60F0),
            }
        ),
        "test",
    )
    assert set(p.starts) == {0x200, 0x300, 0x304, 0x310}
    assert p.own[0x300] == [0x300, 0x302]
    assert p.own[0x304] == [0x304, 0x306]
    assert p.own[0x310] == [0x310, 0x312]


def test_a_number_equal_in_both_is_not_an_address_that_moved() -> None:
    # move.l #$1000,d1, and a table that moved from $1000 with its reader
    body: dict[str, list[Item]] = {"number": [0x223C, 0, DATA, 0x4E71, RTS]}
    a, at = cartridge(ROUTINES | body)
    b, _ = cartridge(ROUTINES | body, data=DATA + 0x100)
    al = aligned(a, b)
    assert al.refs[DATA] == DATA + 0x100
    assert al.classify(at["number"], at["number"]) == "same"


def test_an_offset_in_data_that_follows_its_routine() -> None:
    def rom(shift: int, more: int) -> bytes:
        c, at = cartridge(ROUTINES, shift=shift)
        lead = at["other"] + more - (DATA + 0x20)
        return c[: DATA + 0x20] + words(lead & 0xFFFF) + c[DATA + 0x22 :]

    for more, kind in ((0, "pointers"), (2, "changed")):
        al = aligned(rom(0, 0), rom(0x40, more))
        got = al.kinds[0][DATA + 0x20 : DATA + 0x22]
        assert got[1] == 1 + editions.DATA_CLASSES.index(kind)


def test_one_partner_each() -> None:
    # Two routines of a are like one of b: only the more alike of them gets it.
    long = [0x4C9F, 0x00FF, 0x4840, 0x4841, 0x4842, 0x4843, 0x4844, 0x4845, 0x4846]
    less = [*long[:5], 0xD040, 0xD041, 0xD042, 0xD043]
    for order, first in (
        (o, f) for o in (("near", "far"), ("far", "near")) for f in (0, 1)
    ):
        bodies: dict[str, list[Item]] = {
            "near": [*long, 0x4847, RTS],
            "far": [*less, 0x4847, RTS],
        }
        a, at = cartridge(ROUTINES | {n: bodies[n] for n in order})
        one: dict[str, list[Item]] = {"one": [*long, 0x4847, 0x4847, RTS]}
        b, there = cartridge(one | ROUTINES if first else ROUTINES | one)
        al = aligned(a, b)
        assert al.pairs[at["near"]] == there["one"]
        assert at["far"] not in al.pairs
    al._pair(at["far"], there["one"])
    assert at["near"] not in al.pairs


def test_twins_are_told_apart_by_their_numbers() -> None:
    twins: dict[str, list[Item]] = {
        n: [0x3038, 0xF606, 0x0C40, limit, 0x6702, 0x4E71, RTS]
        for n, limit in (("six", 6), ("twelve", 12))
    }
    a, at = cartridge(ROUTINES | twins)
    al = aligned(a, a)
    crossed = editions.Votes()
    crossed.add(at["six"], at["twelve"])
    al._by_votes(crossed)
    assert al.pairs[at["six"]] == at["six"]


def test_routines_that_are_not_alike_are_no_pair() -> None:
    a, at = cartridge(ROUTINES)
    al = aligned(a, a)
    al.pairs.clear()
    vote = editions.Votes()
    vote.add(at["store"], at["count"])  # they share the RTS
    vote.add(at["move"], at["move"])
    al._by_votes(vote)
    assert al.pairs == {at["move"]: at["move"]}
    one: dict[str, list[Item]] = {"one": [*(0x4840 + i for i in range(8)), RTS]}
    two: dict[str, list[Item]] = {"two": [*(0x4480 + i for i in range(8)), RTS]}
    a, at = cartridge(ROUTINES | one)
    for order in (ROUTINES | two, two | ROUTINES):  # as a neighbour, and anywhere
        b, there = cartridge(order)
        al = aligned(a, b)
        assert at["one"] not in al.pairs
        assert there["two"] not in al.pairs.values()


@pytest.mark.parametrize("more", [[0x4E71], [0x4847, 0x4846]])
def test_an_instruction_more_or_less(more: list[Item]) -> None:
    longer = ROUTINES | {"count": [*ROUTINES["count"][:-1], *more, RTS]}
    for x, y in ((ROUTINES, longer), (longer, ROUTINES)):
        a, at = cartridge(x)
        b, there = cartridge(y)
        assert aligned(a, b).classify(at["count"], there["count"]) == "changed"


def test_a_base_that_lies_inside_code() -> None:
    # adda.l #<inside the CMPI of "count">,a1: the routine moved, and the number with it
    def rom(shift: int, more: int) -> tuple[bytes, dict[str, int]]:
        c, at = cartridge(
            ROUTINES | {"base": [0xD3FC, 0, 0xFFFF, 0x4E71, RTS]}, shift=shift
        )
        put = at["base"] + 4
        return c[:put] + words(at["count"] + 6 + more) + c[put + 2 :], at

    a, at = rom(0, 0)
    for more, kind in ((0, "moved"), (4, "constants")):
        b, there = rom(0x40, more)
        assert aligned(a, b).classify(at["base"], there["base"]) == kind


@pytest.mark.parametrize("shift", [0, 0x100])
def test_a_table_with_other_content(shift: int) -> None:
    a, at = cartridge(ROUTINES)
    for spot, kind in ((0x41, "tables"), (0x7F, "tables"), (0x80, None)):
        both = bytearray(TABLES["art"] + TABLES["map"])
        both[spot] ^= 0x10
        changed = {"art": bytes(both[:0x80]), "map": bytes(both[0x80:])}
        b, there = cartridge(ROUTINES, changed, data=DATA + shift)
        al = aligned(a, b)
        fine = "moved" if shift else "same"
        reader = al.classify(at["reader"], there["reader"])
        other = al.classify(at["other"], there["other"])
        # The table ends where the next one that an instruction names begins.
        assert (reader, other) == ((kind, fine) if kind else (fine, "tables"))


def test_a_reference_where_the_other_routine_starts() -> None:
    found, _ = compare(cartridge(planted("count", 0, ("lea", "art"))))
    assert found == SAME | {"count": "changed", "store": "moved"}


def test_a_table_base_over_code_that_changed() -> None:
    # The CMPI that the base lies in became three instructions: only the LEA says
    # that the bases are one.
    longer: dict[str, list[Item]] = ROUTINES | {
        "count": [0x3017, 0x5340, 0x4E71, 0x4840, 0x4841, 0xD040, RTS]
    }
    a, at = cartridge(ROUTINES | {"base": [("lea", "inside"), RTS]}, inside=6)
    b, there = cartridge(longer | {"base": [("lea", "inside"), RTS]}, inside=8)
    assert aligned(a, b).classify(at["base"], there["base"]) == "moved"


def test_another_table_that_one_instruction_names() -> None:
    # The only LEA of each: the votes would pair them; their content does not.
    more = {n: table(i) for i, n in ((4, "one"), (5, "two"))}
    a, at = cartridge(ROUTINES | {"solo": [("lea", "one"), RTS]}, TABLES | more)
    b, _ = cartridge(ROUTINES | {"solo": [("lea", "two"), RTS]}, TABLES | more)
    al = aligned(a, b)
    assert al.classify(at["solo"], at["solo"]) == "constants"


def test_a_table_with_more_at_its_end() -> None:
    a, at = cartridge(ROUTINES)
    b, _ = cartridge(ROUTINES, TABLES | {"art": TABLES["art"] + words(1, 2, 3, 4)})
    for x, y in ((a, b), (b, a)):
        assert aligned(x, y).classify(at["reader"], at["reader"]) == "tables"


def test_a_repeated_block_that_did_not_move() -> None:
    # No part of it occurs once, and what follows it has another length.
    block = {"block": table(6, 0x20) * 4}
    a, at = cartridge(ROUTINES, TABLES | block | {"tail": table(7, 0x40)})
    b, _ = cartridge(
        ROUTINES, TABLES | {"map": table(9)} | block | {"tail": table(8, 0x60)}
    )
    kinds = aligned(a, b).kinds[0][at["block"] : at["tail"]]
    assert set(kinds) == {1 + editions.DATA_CLASSES.index("same")}


@pytest.mark.parametrize(
    ("first", "then", "gap", "found"),
    [
        # A short piece between placed data; one that crosses a longer one; a piece
        # in a gap too long to search.
        ("xsyyy", "xxsyy", 0, True),
        ("sxl", "lxs", 0, False),
        ("xsy", "xsyy", 0x20000, False),
    ],
)
def test_short_pieces_of_equal_data(
    first: str, then: str, gap: int, found: bool
) -> None:
    # s and l are the same bytes in both; every x and y is other bytes.
    piece = {"s": table(20, 8), "l": table(21, 14)}

    def rom(order: str, seed: int, more: int) -> tuple[bytes, dict[str, int]]:
        parts = {
            f"{c}{i}": piece.get(c) or table(seed + i, 10) for i, c in enumerate(order)
        }
        if more:
            parts["more"] = b"\xee" * more
        return cartridge(ROUTINES, {**TABLES, **parts, "tail": table(9, 0x40)})

    a, at = rom(first, 30, 0)
    b, there = rom(then, 40, gap)
    s, t = f"s{first.index('s')}", f"s{then.index('s')}"
    al = aligned(a, b)
    assert a[at["tail"] :][:0x40] == b[there["tail"] :][:0x40]
    assert (al.place[at[s] + 2] == there[t] + 2) == found


def test_a_short_routine_is_not_known_by_its_likeness_alone() -> None:
    short: dict[str, list[Item]] = {"short": [0x4840, 0x4841, RTS]}
    a, at = cartridge(short | ROUTINES)
    b, there = cartridge(ROUTINES | {"last": [0x4840, 0x4841, 0x4E71, RTS]})
    al = aligned(a, b)
    assert at["short"] not in al.pairs
    assert there["last"] not in al.pairs.values()


def test_a_table_ends_at_code() -> None:
    # lea $240(pc),a0; move.w (a0),d0; rts, and code right behind the table
    def rom(n: int) -> bytes:
        return rom_of(
            {
                0x200: words(0x41FA, 0x3E, 0x6100, 0x7A, RTS),
                0x240: table(1, 0x40),
                0x280: words(0x7000 + n, RTS),
            }
        )

    al = aligned(rom(1), rom(2))
    assert al.a.table(0x200, 0x240) == range(0x240, 0x280)
    assert [r["class"] for r in al.rows()] == ["same", "constants"]


def test_a_number_that_equals_an_address_names_no_table() -> None:
    # move.l #$1000,d1 reads nothing; movea.l #$1000,a1 may, and so may a number
    # that moved with the table.
    for op, shift, kind in (
        (0x223C, 0, "same"),
        (0x227C, 0, "tables"),
        (0x223C, 0x100, "tables"),
    ):
        a, at = cartridge(ROUTINES | {"number": [op, 0, DATA, 0x4E71, RTS]})
        b, _ = cartridge(
            ROUTINES | {"number": [op, 0, DATA + shift, 0x4E71, RTS]},
            {"art": bytes([*TABLES["art"][:-1], 0]), "map": TABLES["map"]},
            data=DATA + shift,
        )
        assert aligned(a, b).classify(at["number"], at["number"]) == kind


def test_three_editions_that_disagree() -> None:
    def pair(*found: tuple[int | None, int | None]) -> Any:
        rows = []
        for x, y in found:
            row = {"class": "same", "a_bytes": 2, "b_bytes": 2}
            row |= {"a": x} if x is not None else {}
            row |= {"b": y} if y is not None else {}
            rows.append(row)
        return SimpleNamespace(rows=lambda: rows)

    names = ("x", "y", "z")
    good = {
        ("x", "y"): pair((1, 11), (2, None)),
        ("x", "z"): pair((1, 21), (2, 22)),
        ("y", "z"): pair((11, 21), (None, 22)),
    }
    rows, torn = editions.grouped(names, good)
    assert torn == 0
    assert [r["at"] for r in rows] == [{"x": 1, "y": 11, "z": 21}, {"x": 2, "z": 22}]
    assert [r["class"] for r in rows] == ["same", "only"]
    # y-z gives 11 another partner than x does: one row, or two rows, disagree
    for last in (pair((11, 29), (None, 21)), pair((11, 22), (None, 21))):
        rows, torn = editions.grouped(names, good | {("y", "z"): last})
        assert torn >= 1
        assert rows[0]["at"] == {"x": 1, "y": 11, "z": 21}


def test_a_jump_without_a_table_is_listed() -> None:
    # movea.l $240(pc,d0.w),a0; jmp (a0), and no pointer at $240
    g = code_of({0x200: words(0x207B, 0x003E, 0x4ED0)})
    assert g.routines[0x200].dynamic_sites == {0x204}
    g = code_of(
        {0x200: words(0x207B, 0x003E, 0x4ED0), 0x240: longs(0x300), 0x300: LOOSE}
    )
    assert g.routines[0x200].dynamic_sites == set()


def test_the_end_of_a_longword_table() -> None:
    jump = {0x200: words(0x207B, 0x003E, 0x4ED0)}
    code = dict.fromkeys((0x260, 0x270, 0x280), LOOSE)
    # A zero is an unused slot, before a target that lies above the table;
    g = code_of(jump | code | {0x240: longs(0x270, 0, 0x280, 0xFFFFFFFF, 0x260)})
    assert jumps(g) == {0x270, 0x280}
    # a table ends at such a target, though its code (ori.b #$70,d1) reads as a
    # pointer too;
    ends = {
        0x240: longs(0x248, 0x10080),
        0x248: longs(0x10070) + words(RTS),
        0x10070: LOOSE,
        0x10080: LOOSE,
    }
    assert jumps(code_of(jump | ends, "sor3")) == {0x248, 0x10080}
    # with none, a zero ends it.
    g = code_of(jump | code | {0x240: longs(0x208, 0, 0x260), 0x208: LOOSE})
    assert jumps(g) == {0x208}


def test_a_two_level_jump_through_an_index() -> None:
    chunks = {
        # move.w $240(pc,d0.w),d0; lea $240(pc,d0.w),a1; move.w 0(a1,d0.w),d0;
        # beq; jmp 0(a1,d0.w); rts
        0x200: words(0x303B, 0x3E, 0x43FB, 0x3A, 0x3031, 0, 0x6704, 0x4EF1, 0, RTS),
        0x240: words(4, 14),
        # Unused: a zero, though its own address decodes (ori.b #$BC,d0; rts), and
        # one that leads to no code, into the table.
        0x244: words(0, 0x300 - 0x244, RTS, 0x246 - 0x244, 0x310 - 0x244),
        0x24E: words(0x320 - 0x24E, 0x330 - 0x24E),
    } | dict.fromkeys((0x300, 0x310, 0x320, 0x330), LOOSE)
    g = code_of(chunks)
    assert {0x300, 0x310, 0x320, 0x330} <= set(g.code)
    assert 0x244 not in g.code
    assert not g.routines[0x200].dynamic_sites


def test_pairs_of_numbers_are_no_pointers() -> None:
    # Records with a pointer each and a word between them. Where most lead right
    # after an RTS, the others count too.
    def found(*to: int) -> set[int]:
        record = b"".join(longs(t) + words(0x8001) for t in to)
        ends = {t - 2: ENDED for t in (0x310, 0x320)}
        chunks = {0x200: words(RTS), 0x500: record} | ends
        return set(code_of(chunks | {0x330: LOOSE, 0x340: LOOSE}).routines)

    assert found(0x310, 0x330) == {0x200, 0x310, 0x330}
    assert found(0x310, 0x330, 0x340) & {0x330, 0x340} == set()


def test_a_call_to_no_code_pairs_nothing() -> None:
    a = rom_of({0x200: words(0x6100, 0x7E, 0x6100, 0x3A, RTS), 0x240: LOOSE})
    b = rom_of({0x200: words(0x6100, 0x6E, 0x6100, 0x3A, RTS), 0x240: LOOSE})
    assert aligned(a, b).pairs == {0x200: 0x200, 0x240: 0x240}


LEA = (0x41F8, 0x0240)  # lea $240.w,a0


@pytest.mark.parametrize(
    ("code", "listed"),
    [
        ((*LEA, 0x3018), False),  # move.w (a0)+,d0
        ((*LEA, 0x30C0), False),  # move.w d0,(a0)+
        ((*LEA, 0x4850, 0x3018), False),  # pea (a0), then it reads
        ((*LEA, 0x4EB8, 0x0300), False),  # jsr to a routine that reads (a0)
        ((*LEA, 0x4E71, 0x6702, 0x4E71, 0x3018), False),  # after a branch
        ((0x207C, 0, 0x0240, 0xD058), False),  # movea.l #$240,a0; add.w (a0)+,d0
        ((0x3038, 0x0240), False),  # move.w $240.w,d0
        ((0x217C, 0, 0x0240, 0x0078), False),  # move.l #$240,$78(a0)
        ((0x41F8, 0x0248, 0x3020), False),  # lea $248.w,a0; move.w -(a0),d0
        ((0x41F8, 0x0248, 0x3018), True),  # it reads from $248 on, not before it
        ((*LEA, 0x204D, 0x3018), True),  # a0 gets another value first
        ((*LEA, 0x3019), True),  # move.w (a1)+,d0
        ((*LEA, 0x4850), True),  # pea (a0)
        ((*LEA, 0x43D0), True),  # lea (a0),a1
        ((*LEA, 0xE558), True),  # rol.w #2,d0, whose low bits look like (a0)+
        ((*LEA, 0x7018), True),  # moveq #$18,d0: the same
        ((*LEA, 0x4E75, 0x3018), True),  # it returns before it reads
        ((0x4878, 0x0240), True),  # pea: a return address
        ((0x203C, 0, 0x0240), True),  # move.l #$240,d0: any number
    ],
)
def test_data_that_an_instruction_names_is_no_routine(
    code: tuple[int, ...], listed: bool
) -> None:
    # Eight zeros decode as ORI.B #0,D0, twice. They stand after an RTS and before
    # code, so only the instruction that names them says what they are.
    g = code_of(
        {
            0x200: words(0x4EB8, 0x023C, *code, RTS),  # jsr $23C.w
            0x23C: words(0x4E71, RTS) + bytes(8) + words(0x7001, RTS),
            0x300: words(0x3018, RTS),
        }
    )
    assert (0x240 in g.routines) is listed


def test_code_that_a_register_leads_to() -> None:
    # lea $240.w,a6; jsr $300.w, which calls and ends in jmp (a6) or jsr (a6). No code
    # ends before $240.
    for jump in (0x4ED6, 0x4E96):
        g = code_of(
            {
                0x200: words(0x4DF8, 0x0240, 0x4EB8, 0x0300, RTS),
                0x240: LOOSE,
                0x300: words(0x4EB8, 0x0310, jump, RTS),
                0x310: LOOSE,
            }
        )
        assert 0x240 in g.routines


def test_more_unused_slots_before_a_longword_table() -> None:
    for unused, found in ((7, {0x400, 0x410}), (8, set())):
        chunks = {
            0x200: words(0x207B, 0x003E, 0x4ED0),
            0x240: longs(*[1] * unused, 0x400, 0x410),
        } | {t - 2: ENDED for t in (0x400, 0x410)}
        assert jumps(code_of(chunks)) == found


def test_a_zero_ends_a_self_relative_table_of_the_pinned_games() -> None:
    g = callgraph.Graph(rom_of({0x240: words(0x40, 0, 0x40), 0x280: LOOSE}), "sor2")
    assert g.self_relative([0x240]) == {0x280}


def table_rom(handler: int) -> bytes:
    """movea.l $24A(pc,d0.w),a1; jsr (a1); jmp $254, whose last word is $24A: the base
    lies before the table of two handlers, inside code."""
    return rom_of(
        {
            0x200: words(0x4EB8, 0x0240, RTS),
            0x240: words(0x227B, 0x0008, 0x4E91, 0x4EF9, 0, 0x254),
            0x24C: longs(0x310, handler),
            0x254: words(0x4E71, 0x4E71, RTS),
            0x310: words(0x7001, 0xD040, RTS),
            0x320: words(0x7001, 0xD041, 0xD042, RTS),
        }
    )


def test_a_table_whose_base_lies_in_code() -> None:
    al = aligned(table_rom(0x310), table_rom(0x320))
    assert al.a.graph.covered[0x24A]
    assert al.a.table(0x240, 0x24A) == range(0x24C, 0x254)
    assert al.classify(0x240, 0x240) == "tables"
    al = aligned(table_rom(0x310), table_rom(0x310))
    assert al.classify(0x240, 0x240) == "same"


def test_a_table_read_backwards_and_an_address_of_code() -> None:
    def rom(n: int, read: int) -> bytes:
        code = words(0x4EB8, 0x023C, 0x41F8, 0x0248, read, RTS)
        zeros = bytes(7) + bytes([n])
        return rom_of(
            {0x200: code, 0x23C: words(0x4E71, RTS) + zeros + words(0x7001, RTS)}
        )

    al = aligned(rom(0, 0x3020), rom(1, 0x3020))  # move.w -(a0),d0
    assert al.a.table(0x204, 0x248) == range(0x240, 0x248)
    assert al.classify(0x200, 0x200) == "tables"
    al = aligned(rom(0, 0x4E90), rom(1, 0x4E90))  # jsr (a0)
    assert not al.a.table(0x204, 0x248)


def test_a_byte_has_one_partner() -> None:
    # A piece that one edition holds twice and the other once.
    one, two = table(40, 0x40), table(41, 0x40)
    end = {"q": table(42, 0x40)}
    for x, y in (((one, two, one), (one, two)), ((one, two), (one, two, one))):
        a, at = cartridge(
            ROUTINES, TABLES | {f"p{i}": p for i, p in enumerate(x)} | end
        )
        b, there = cartridge(
            ROUTINES, TABLES | {f"p{i}": p for i, p in enumerate(y)} | end
        )
        place = aligned(a, b).place
        found = [p for p in place if p >= 0]
        assert len(found) == len(set(found))
        assert place[at["p0"]] == there["p0"]


@pytest.mark.parametrize("blank", [bytes(0x40), bytes([0, 1] * 0x20)])
def test_zeros_at_one_address_are_no_evidence(blank: bytes) -> None:
    # b has 32 bytes more before the zeros: they moved with what stands around them.
    around = {"p": table(50, 0x40), "z": blank, "q": table(51)}
    a, at = cartridge(ROUTINES, TABLES | around)
    b, there = cartridge(ROUTINES, TABLES | {"n": table(52, 0x20)} | around)
    place = aligned(a, b).place
    assert [place[at["z"] + k] - there["z"] for k in (0, 0x20, 0x3F)] == [0, 0x20, 0x3F]


@pytest.mark.parametrize("size", [0x80, 0x1C])  # anywhere; only between neighbours
def test_the_longer_of_two_runs_gets_the_bytes(size: int) -> None:
    # a has a piece alone, and later the whole; b has the whole once.
    whole, p, q = table(20, size), table(21), table(22)
    piece = whole[size // 4 : 3 * size // 4]
    ours = {"p": p, "piece": piece, "whole": whole, "m": table(24, 0x20), "q": q}
    theirs = {"p": p, "n": table(23, 0x60), "whole": whole, "m": table(25), "q": q}
    a, at = cartridge(ROUTINES, TABLES | ours)
    b, there = cartridge(ROUTINES, TABLES | theirs)
    place = aligned(a, b).place
    found = [place[at["whole"] + k] - there["whole"] for k in range(size)]
    assert found == list(range(size))


def test_the_first_place_of_a_byte_stays() -> None:
    # A block three times in a and four times in b, and then the same data, which
    # would take the last block along.
    r = table(80, 0x20)
    a, at = cartridge(ROUTINES, TABLES | {"r": r * 3, "u": table(81)})
    b, _ = cartridge(ROUTINES, TABLES | {"map": table(9), "r": r * 4, "u": table(81)})
    place = aligned(a, b).place
    assert [place[at["r"] + k] - at["r"] for k in (0, 0x40, 0x5F)] == [0, 0x40, 0x5F]


def test_code_is_placed_by_its_pairs_when_as_long() -> None:
    # The BEQ of "count", short in a and long in b, to the same instruction.
    far: list[Item] = [
        0x3017,
        0x5340,
        0x0C40,
        0x0012,
        0x6700,
        0x0004,
        0x4E71,
        0xD040,
        RTS,
    ]
    a, at = cartridge(ROUTINES, shift=0x20)
    b, there = cartridge(ROUTINES | {"count": far})
    place = aligned(a, b).place
    assert place[at["count"]] == there["count"]
    assert place[at["count"] + 9] == -1  # the short distance
    assert place[at["count"] + 10] == there["count"] + 12


@pytest.mark.parametrize(
    ("size", "found"), [(4, [0x30, 0x31, 0x32, 0x33]), (6, [-1] * 4)]
)
def test_a_pair_alone_places_code_of_one_length(size: int, found: list[int]) -> None:
    al = loose([], [], {})
    al.a.rom, al.b.rom = bytes(range(0x40)), bytes(range(0x80, 0xD0))
    graphs: list[Any] = [
        SimpleNamespace(code=c, covered=bytes(0x50)) for c in ({0x10: 4}, {0x30: size})
    ]
    al.a.graph, al.b.graph = graphs
    al.code, al.refs = {0x10: 0x30}, {}
    al.place = [-1] * 0x40  # type: ignore[assignment]
    al._place()
    assert list(al.place[0x10:0x14]) == found


def test_a_gap_is_filled_only_when_it_is_as_long() -> None:
    for more, found in ((0, True), (8, False), (-8, False)):
        a, at = cartridge(ROUTINES, TABLES | {"g": table(60, 0x20), "q": table(61)})
        b, there = cartridge(
            ROUTINES, TABLES | {"g": table(62, 0x20 + more), "q": table(61)}
        )
        assert (aligned(a, b).place[at["g"] + 4] == there["g"] + 4) is found


def token_of(*ws: int) -> editions.Token:
    rom = rom_of({0x200: words(*ws, 0x4E71, 0x4E71)})
    insn = callgraph.Graph(rom, "test").decode(0x200)
    assert insn is not None
    return editions.token(rom, insn)


@pytest.mark.parametrize(
    ("one", "two", "shape", "constants"),
    [
        ((0x5247,), (0x5447,), True, False),  # addq #1 and #2: a number
        ((0x51C8, 4), (0x50C8, 4), False, None),  # dbf and dbt: another operation
        ((0x4240,), (0x4440,), False, None),  # clr and neg
        ((0xE24F,), (0xE44F,), True, False),  # lsr #1 and #2
        ((0xE26F,), (0xE46F,), False, None),  # lsr by d1 and by d2: a register
        ((0xE2D0,), (0xE4D0,), False, None),  # lsr (a0) and roxr (a0)
        ((0x6704,), (0x6700, 0x0010), True, True),  # beq.s and beq.w elsewhere
        ((0x3038, 0xF600), (0x3038, 0xF700), True, True),  # two addresses
        ((0x3039, 0xFF, 0xF600), (0x3039, 0, 0xF600), True, True),  # two of 24 bits
        ((0x3039, 0xFF, 0xF600), (0x3039, 0xFFFF, 0xF600), True, False),  # above them
        ((0x4CD0, 1), (0x4CD0, 2), False, None),  # movem of d0 and of d1
    ],
)
def test_what_an_instruction_is_compared_by(
    one: tuple[int, ...], two: tuple[int, ...], shape: bool, constants: bool | None
) -> None:
    x, y = token_of(*one), token_of(*two)
    assert (x.shape == y.shape) is shape
    if constants is not None:
        assert (x.constants == y.constants) is constants


def test_the_kinds_of_reference() -> None:
    for ws, refs in (
        ((0x4EFB, 0x0010), (("data", 0x212),)),  # jmp $212(pc,d0.w): a table
        ((0x4EB8, 0x0300), (("code", 0x300),)),
        ((0x3039, 0x00C0, 0x0004), (("number", 0xC00004),)),
        ((0x3039, 0x00FF, 0xF600), (("data", 0xFFF600),)),
        ((0x203C, 0x0000, 0x0300), (("imm32", 0x300),)),
    ):
        assert token_of(*ws).refs == refs


def test_equal_runs_grow_both_ways_and_do_not_overlap() -> None:
    a = b"abcdefghijklmnopqrstuvwx"
    assert editions.runs(a, b"--" + a, 0, 24, 0, 26, 4) == [(0, 2, 24)]
    # From an odd shift only a window that starts at an even address of b is found.
    assert editions.runs(b"XYabcdefgh", b"ZWVUTSabcdefgh", 0, 10, 0, 14, 4) == [
        (2, 6, 8)
    ]
    # An odd way off, after a byte that is not in b: every start in a is tried.
    assert editions.runs(b"QRabcdefgh", b"Zabcdefgh", 0, 10, 0, 9, 4) == [(2, 1, 8)]
    # So also right after a run of an odd length.
    a, b = b"abcdeQRSTU", b"abcdeZQRSTU"
    assert editions.runs(a, b, 0, 10, 0, 11, 4) == [(0, 0, 5), (5, 6, 5)]
    assert editions.runs(b"Xbcdefgh", b"Ybcdefgh", 0, 8, 0, 8, 4) == [(1, 1, 7)]
    assert editions.runs(b"abcd", b"abcd", 0, 4, 0, 4, 4) == [(0, 0, 4)]
    assert editions.runs(b"abcd", b"abcdabcd", 0, 4, 0, 8, 4) == []  # twice
    # The second run does not grow back into the first.
    a, b = b"abcdefQRefgh", b"abcdefghijklefgh"[:8] + b"SSefQRef"
    found = editions.runs(a, b, 0, 12, 0, 16, 4)
    ends = [x + n for x, _, n in found]
    assert all(e <= x for e, (x, _, _) in zip(ends, found[1:], strict=False))


def loose(
    a: list[int], b: list[int], like: dict[tuple[int, int], float]
) -> editions.Alignment:
    """An alignment before its first pair, with routines of eight instructions."""
    al = editions.Alignment.__new__(editions.Alignment)
    sides: list[Any] = [
        SimpleNamespace(starts=s, own={x: [x + k for k in range(8)] for x in s})
        for s in (a, b)
    ]
    al.a, al.b = sides
    al.pairs = {}
    al.similar = lambda x, y: like.get((x, y), 0.0)  # type: ignore[method-assign]
    al.alike = lambda x, y: 0  # type: ignore[method-assign]
    return al


def test_neighbours_are_paired_in_their_gap() -> None:
    al = loose(
        [10, 20, 30, 40], [1, 2, 3, 4], {(20, 2): 0.5, (30, 2): 0.4, (40, 4): 0.9}
    )
    al.pairs = {10: 1}
    al._by_neighbours()
    assert al.pairs == {
        10: 1,
        20: 2,
        40: 4,
    }  # also behind the last pair; half is enough
    al = loose([10, 20], [1, 2], {(10, 1): 0.9, (10, 2): 0.8, (20, 1): 0.7})
    al._by_neighbours()
    assert al.pairs == {10: 1}  # each gets one partner
    # A gap starts behind the pair before it: 1 lies before 10's partner.
    al = loose([10, 20], [1, 2, 3], {(20, 1): 0.9, (20, 3): 0.6})
    al.pairs = {10: 2}
    al._by_neighbours()
    assert al.pairs == {10: 2, 20: 3}


def test_likeness_pairs_what_is_left_and_long_enough() -> None:
    like = {(10, 1): 1.0, (20, 2): 1.0, (30, 3): 1.0, (40, 4): 1.0}
    al = loose([10, 20, 30, 40], [1, 2, 3, 4], like)
    al.pairs = {40: 1}
    al.a.own[20] = [20] * 7
    al.b.own[3] = [3] * 7
    al._by_likeness()
    assert al.pairs == {40: 1}
    # The best partner on each side, not the last one looked at.
    al = loose([10], [1, 2], {(10, 1): 0.9, (10, 2): 0.6})
    al._by_likeness()
    assert al.pairs == {10: 1}
    al = loose([10, 20], [1], {(10, 1): 0.9, (20, 1): 0.6})
    al._by_likeness()
    assert al.pairs == {10: 1}


def test_votes_for_what_is_no_routine_pair_nothing() -> None:
    al = loose([10, 20], [1, 2], {(10, 1): 1.0, (10, 9): 1.0, (90, 2): 1.0})
    al.pairs = {20: 2}
    calls = editions.Votes()
    for x, y in ((10, 9), (90, 2)):
        calls.add(x, y)
    al._by_votes(calls)
    assert al.pairs == {20: 2}
    al._pair(10, 2)  # takes the partner of 20, and of no other
    al.pairs[30] = 3
    al._pair(10, 1)
    assert al.pairs == {10: 1, 30: 3}


def test_what_an_address_leads_to() -> None:
    al = loose([], [], {})
    graph: Any = SimpleNamespace(covered=bytearray(0x20))
    al.a.rom, al.a.graph = bytes(0x20), graph
    graph.covered[4] = graph.covered[5] = 1
    al.code, al.refs = {2: 8}, {4: 10, 6: 12, 0xFF0000: 0xFF0002, 8: 14}
    al.place = [-1] * 0x20  # type: ignore[assignment]
    al.place[4], al.place[5], al.place[6] = 9, 11, 13
    for kind, x, y, found in (
        ("code", 2, 8, True),
        ("data", 0xFF0000, 0xFF0002, True),
        ("data", 0xFF0000, 0xFF0000, False),  # equal, but the map says otherwise
        ("imm32", 0xFF0000, 0xFF0000, True),  # an equal number
        ("data", 4, 10, True),  # a base in code: the references say where
        ("data", 5, 11, True),  # or its place
        ("data", 5, 12, False),
        ("data", 6, 13, True),  # data: its content does,
        ("data", 6, 12, False),  # and the references do not
        ("data", 8, 14, True),  # unless it has no place
    ):
        assert al.agrees(kind, x, y) is found


@pytest.mark.parametrize("listed_in", ["a", "b"])
def test_code_that_one_edition_does_not_list_is_no_moved_data(listed_in: str) -> None:
    # The same bytes: a routine that a pointer names in one, and that nothing calls
    # in the other. Every byte is code or data, once, on both sides.
    body: list[Item] = [*(w for k in range(20) for w in (0x0640, 0x1100 + k)), RTS]
    dead = {"dead": words(*(w for w in body if isinstance(w, int)))}
    one = cartridge(ROUTINES, dead | TABLES)
    routines: dict[str, list[Item]] = {**ROUTINES, "live": body}
    two = cartridge(routines, TABLES)
    (a, at), (b, there) = (two, one) if listed_in == "a" else (one, two)
    al = aligned(a, b)
    x, y = (
        (at["live"], there["dead"]) if listed_in == "a" else (at["dead"], there["live"])
    )
    assert a[x : x + 82] == b[y : y + 82]
    only = 1 + editions.DATA_CLASSES.index("only")
    here, there_kinds = (
        set(k[z : z + 82]) for k, z in zip(al.kinds, (x, y), strict=True)
    )
    assert (here, there_kinds) == (({0}, {only}) if listed_in == "a" else ({only}, {0}))
    data = editions.summary(al)["data"].values()
    for side, p in (("a_bytes", al.a), ("b_bytes", al.b)):
        code = len(p.rom) - p.graph.covered.count(0)
        assert sum(d[side] for d in data) + code == len(p.rom)


def test_runs_of_equal_bytes_are_counted_alone() -> None:
    rom = b"ab" + b"\xff" * 32 + b"\n" * 40 + b"c" * 31
    assert editions.blank(rom) == bytes(2) + b"\1" * 72 + bytes(31)
    a, _ = cartridge(ROUTINES, TABLES)
    b, _ = cartridge(ROUTINES, TABLES | {"n": table(95, 0x40), "pad": b"\xa5" * 40})
    al = aligned(a, b)
    data = editions.summary(al)["data"]
    for side, kinds, p in (("a", al.kinds[0], al.a), ("b", al.kinds[1], al.b)):
        mask = editions.blank(p.rom)
        for i, c in enumerate(editions.DATA_CLASSES, 1):
            found = [pc for pc in range(len(p.rom)) if mask[pc] and kinds[pc] == i]
            assert data[c][f"{side}_blank"] == len(found)
    # The padding stands where a has only its fill; the tables are not blank.
    assert data["changed"]["b_blank"] == 40
    assert data["same"]["a_blank"] < data["same"]["a_bytes"]


def test_the_classes_of_the_bytes_and_of_the_rows() -> None:
    a, at = cartridge(ROUTINES, TABLES)
    more = ROUTINES | {"new": [0x4E71, 0x4840, 0x4841, 0x4842, RTS]}
    more["count"] = [
        0x3017,
        0x5340,
        0x4E71,
        0x0C40,
        0x0012,
        0x6702,
        0xD040,
        0xD040,
        RTS,
    ]
    b, there_at = cartridge(more, TABLES | {"added": table(70)})
    al = aligned(a, b)
    here, there = al.kinds
    for kinds, p in ((here, al.a), (there, al.b)):
        assert all(
            bool(k) != bool(c) for k, c in zip(kinds, p.graph.covered, strict=True)
        )
    only = 1 + editions.DATA_CLASSES.index("only")
    added = there_at["added"]
    assert here[0] == there[0] == 1 + editions.DATA_CLASSES.index("same")
    assert set(there[added : added + 0x80]) == {only}
    assert all((k == only) == (y < 0) for k, y in zip(here, al.place, strict=True) if k)
    row = next(r for r in al.rows() if r.get("a") == at["count"])
    assert row["class"] == "changed"
    assert (row["a_new"], row["b_new"]) == (2, 4)


def test_through() -> None:
    for ws, reg, mode in (
        ((0x3018,), 0, 3),  # move.w (a0)+,d0
        ((0x3018,), 1, 0),
        ((0x3080,), 0, 2),  # move.w d0,(a0)
        ((0x3080,), 1, 0),
        ((0x3140, 4), 0, 5),  # move.w d0,4(a0)
        ((0xD158,), 0, 3),  # add.w d0,(a0)+
        ((0x5280,), 1, 0),  # addq.l #1,d0, whose size bits look like (a1)
        ((0xD280,), 1, 0),  # add.l d0,d1
        ((0xE0D0,), 0, 2),  # asr.w (a0)
    ):
        insn = callgraph.Graph(rom_of({0x200: words(*ws)}), "test").decode(0x200)
        assert insn is not None
        assert callgraph.through(insn, reg) == mode


def bare(chunks: dict[int, bytes]) -> callgraph.Graph:
    return callgraph.Graph(rom_of(chunks), "test")


def test_where_tables_of_the_strict_rules_end() -> None:
    # Self-relative words: the table ends at its lowest target above it, here an
    # instruction whose own word would be an entry too.
    g = bare({0x240: words(4, 0x3E), 0x244: words(0x007C, 0x0700, RTS), 0x280: LOOSE})
    assert g.self_relative([0x240]) == {0x244, 0x280}
    g.known = {0x242}
    assert g.self_relative([0x240]) == {0x244}  # or where the walk found code
    # Longwords: a target below the table ends nothing.
    low = bare({0x210: LOOSE, 0x240: longs(0x210, 0x300), 0x300: LOOSE})
    assert low.long_table(0x240) == [0x210, 0x300]
    # Two levels: the first ends where a second begins, a second where the next one
    # does, the last at the code.
    two = {
        0x240: words(4, 8),
        0x244: words(0x0A, 0x30),
        0x248: words(0x1C, 0x0C),  # read from $244 it would lead to $260
        0x24E: words(0x0040, 0x0001, RTS),
    } | dict.fromkeys((0x254, 0x260, 0x264, 0x266, 0x274, 0x288), LOOSE)
    assert bare(two).nested_table(0x240) == [0x24E, 0x254, 0x264, 0x274]
    # A word read before a jump that it does not serve is no such table.
    jump = {0x200: words(0x303B, 0x003E, 0x4ED0)}  # move.w $240(pc,d0.w),d0; jmp (a0)
    assert set(code_of(two | jump).code) == {0x200, 0x204}
    # The words of one jump: jmp $240(pc,d0.w).
    g = code_of(
        {0x200: words(0x4EFB, 0x003E), 0x240: words(0x20, 0x30)}
        | {0x260: LOOSE, 0x270: LOOSE}
    )
    assert {0x260, 0x270} <= set(g.code)


def test_one_good_pointer_in_a_run_of_them() -> None:
    # Two of three lead to code that nothing ends before: only the third is taken.
    g = code_of(
        {
            0x200: words(0x4EB8, 0x0600, RTS),
            0x400: longs(0x500, 0x520, 0x540),
            0x500: LOOSE,
            0x520: LOOSE,
            0x53E: ENDED,
            0x600: LOOSE,
        }
    )
    assert set(g.routines) == {0x200, 0x540, 0x600}


def test_a_pointer_needs_sound_code_that_can_start() -> None:
    bad = words(0x4E71, 0xFFFF)  # nop, then no instruction
    for chunks, found in (
        ({0x400: longs(0x500, 0x510)}, {0x500, 0x510}),
        ({0x400: longs(0x500, 0x520)}, {0x500, 0x520}),  # nothing ends before $520
        ({0x400: longs(0x500, 0x602)}, {0x500}),  # in the middle of known code
        ({0x400: longs(0x500, 0x530)}, {0x500}),  # no code
    ):
        rom = {
            0x200: words(0x203C, 0, 0x400, 0x4EB8, 0x0600, RTS),  # move.l #$400,d0
            0x600: LOOSE,
            0x520: LOOSE,
            0x530: bad,
            0x4FE: ENDED,
            0x50E: ENDED,
            0x52E: words(RTS),
        }
        g = code_of(rom | chunks)
        assert set(g.routines) - {0x200, 0x600} == found
    # The same for one address: the table is of one.
    for at, found in ((0x500, {0x500}), (0x520, set()), (0x530, set())):
        g = code_of(rom | {0x200: words(0x203C, 0, at, 0x4EB8, 0x0600, RTS)})
        assert set(g.routines) - {0x200, 0x600} == found


def test_an_index_register_makes_a_table_only_for_pc() -> None:
    # move.w (a3)+,d0 has no t(PC,Xn), though $204 would be one.
    g = code_of({0x200: words(0x301B, 0x4E71, RTS)})
    assert g.data_bases == set()


def test_a_loop_that_never_reads_ends() -> None:
    # lea $240.w,a0; bra to itself
    g = code_of({0x200: words(0x41F8, 0x0240, 0x60FE)})
    assert g.names_data(0x200, 0x240) == ""
