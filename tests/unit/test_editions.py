"""M4.1b: aligning two editions of one program, on synthetic cartridges."""

from __future__ import annotations

import json
import random
import struct
from pathlib import Path

import pytest

from tools.decomp import callgraph, editions

DATA = 0x1000
RTS = 0x4E75
Item = int | tuple[str, str]


def words(*ws: int) -> bytes:
    return struct.pack(f">{len(ws)}H", *ws)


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
) -> tuple[bytes, dict[str, int]]:
    """The reset routine calls each routine, by name; ``shift`` moves them all."""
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

    put(0x200, [*(("bsr", n) for n in sorted(routines)), 0x4E72, 0x2700])
    for name, body in routines.items():
        put(at[name], body)
    return bytes(rom), at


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
    assert found == SAME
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


def longs(*vs: int) -> bytes:
    return struct.pack(f">{len(vs)}I", *vs)


def code_of(chunks: dict[int, bytes], game: str = "test") -> callgraph.Graph:
    """The program starts at $200; a byte not given is $FF, which is no code."""
    rom = bytearray(b"\xff" * (0x50000 if game == "sor3" else 0x1000))
    rom[0:8] = longs(0x00FFFE00, 0x200)
    for at, code in chunks.items():
        rom[at : at + len(code)] = code
    g = callgraph.Graph(bytes(rom), game)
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
