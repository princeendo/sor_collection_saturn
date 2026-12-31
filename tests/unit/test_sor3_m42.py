"""The M4.2 lift queue's own parts (tools/decomp/sor3_m42.py), without a cartridge."""

from types import SimpleNamespace
from typing import Any

import pytest

from tools.decomp import verify_coverage
from tools.decomp.m68k_decode import decode
from tools.decomp.sor1_m32 import batches
from tools.decomp.sor2_m22b import dispatch_targets, inner_entries, table_pairs
from tools.decomp.sor3_m42 import (
    JAPAN,
    address,
    after_call,
    cell,
    closest,
    closure,
    left_out,
    link,
    neighbours,
    words_to,
)
from tools.decomp.sor3_tables import Slot, differences, slots
from tools.decomp.stack_walk import Walk


def _routine(start: int, insns: int, how: str, *callers: int) -> dict[str, Any]:
    end = start + 2 * insns
    return {
        "start": f"{start:06X}",
        "how": how,
        "ranges": [[f"{start:06X}", f"{end:06X}", "1" * insns]],
        "callers": [f"{c:06X}" for c in callers],
    }


def test_what_the_vectors_lead_to() -> None:
    manifest = {
        "routines": [
            _routine(0x100, 8, "vector"),
            _routine(0x10C, 2, "after-return"),  # $100 runs on into it
            _routine(0x200, 1, "call", 0x102),
            _routine(0x300, 1, "pointer"),  # in the table that $200 reads
            _routine(0x400, 1, "pointer"),  # its address is taken in $300
            _routine(0x500, 1, "pointer"),  # a route jumped to it from $400
            _routine(0x600, 4, "after-return"),
            _routine(0x700, 1, "call", 0x602),  # called by dead code only
        ],
        "tables": [{"base": "000280", "sites": ["000200"], "entries": ["000300"]}],
    }
    edges = link(manifest, jumps=[(0x500, 0x400)], named=[(0x400, 0x300)])
    came = closure(edges, [0x100])
    assert set(came) == {0x100, 0x10C, 0x200, 0x300, 0x400, 0x500}
    assert came[0x100] is None and came[0x500] == 0x400
    assert edges[0x200] == {0x300: "in table $000280"}
    assert edges[0x600] == {0x700: "called at $000602"}


def test_code_named_inside_a_routine_needs_that_routine() -> None:
    """$200 pushes $104, a point inside $100; what $100 names in itself is no edge, nor
    is a table's entry inside code (it ran past its end)."""
    manifest = {
        "routines": [_routine(0x100, 8, "vector"), _routine(0x200, 4, "call", 0x102)],
        "tables": [{"base": "000280", "sites": ["000200"], "entries": ["000106"]}],
    }
    edges = link(manifest, named=[(0x104, 0x202), (0x108, 0x102)])
    assert edges == {
        0x100: {0x200: "called at $000102"},
        0x200: {0x100: "named at $000202"},
    }


def test_a_state_in_another_routines_table_is_a_routine() -> None:
    """$200 jumps through a table to $104, a point inside $100's code; no route did.
    $300, which reads the table too, is no code."""
    routines = [
        _routine(0x100, 4, "call"),
        _routine(0x104, 2, "pointer"),
        _routine(0x200, 2, "call"),
    ]
    tables = [{"sites": ["000200", "000300"], "entries": ["000104"]}]
    pairs = table_pairs({"routines": routines, "tables": tables})
    assert pairs == [(0x104, 0x200)]
    assert inner_entries(routines) == {0x104}
    assert inner_entries(routines, dispatch_targets(routines, pairs)) == set()


def test_a_table_is_read_to_the_code_after_it() -> None:
    """At $10: code, no code, nothing, code; then code that would read as an address."""
    words = (0, 0, 0, 0, 0x100, 0x200, 0, 0x104, 0x108)
    rom = b"".join(w.to_bytes(4, "big") for w in words)
    code = {0x20, 0x100, 0x104, 0x108}
    assert left_out(rom, code, 0x10, ["000100"]) == ["000104"]
    assert left_out(rom, code, 0x10, ["000100", "000104"]) == []


def test_a_table_of_words_ends_at_the_code_after_it() -> None:
    rom = bytes.fromhex("0008 0010 FFFE 4E75")
    assert words_to(rom, {6}, 0) == {8, 0x12, 2}


def _program(code: str, *starts: int) -> Any:
    """A program of one-word instructions, one letter each; every routine runs on to the
    end."""
    pcs = range(0, 2 * len(code), 2)
    routines = {s: SimpleNamespace(insns={pc for pc in pcs if pc >= s}) for s in starts}
    return SimpleNamespace(
        starts=list(starts),
        own={
            s: [p for p in pcs if max(x for x in starts if x <= p) == s] for s in starts
        },
        tokens={pc: SimpleNamespace(shape=code[pc // 2]) for pc in pcs},
        graph=SimpleNamespace(routines=routines),
    )


def test_neighbours_that_are_one_routine_in_the_other_edition_join() -> None:
    split = _program("abcdefgh", 0, 10)
    assert neighbours(split, _program("abcdefgh", 0), {0: 0}) == {10: 0}
    assert neighbours(split, _program("abcdefgh", 0), {10: 0}) == {10: 0}
    assert neighbours(split, _program("abcdexyz", 0), {0: 0}) == {}


@pytest.mark.parametrize(
    ("code", "answer"),
    [
        ("4E75 4E75 6102", True),  # BSR.S
        ("4E75 6100 0010", True),  # BSR.W
        ("4EB9 0001 2345", True),  # JSR
        ("4E71 4E71 4E90", True),  # JSR (A0)
        ("4EF9 0001 2345", False),  # JMP
        ("4E71 4E71 4E75", False),
    ],
)
def test_a_return_after_a_call_is_no_jump(code: str, answer: bool) -> None:
    assert after_call(bytes.fromhex(code), 6) == answer


def test_the_closest_routine_is_the_one_with_most_in_the_same_order() -> None:
    want = {1: list("abcdefgh"), 2: list("abc"), 3: list("zzzzzzzz")}
    have = {
        10: list("hgfedcba"),  # the same instructions, the other way round
        11: list("abcdefxx"),
        12: list("abcdxxxx"),
        13: list("abc"),
    }
    assert closest(want, have) == {1: (0.75, 11)}


def test_a_wave_goes_by_place_and_a_batch_by_size() -> None:
    needs: dict[int, set[int]] = {30: set(), 10: set(), 20: set(), 40: {10}}
    rows: list[dict[str, Any]] = [{"entry": e} for e in needs]
    out = batches(rows, needs, dict.fromkeys(needs, 50), 100, lambda e: e)
    assert [(r["entry"], r["batch"]) for r in out] == [
        (10, 1),
        (20, 1),
        (30, 2),
        (40, 3),
    ]


def test_cells_of_the_queue() -> None:
    assert address(0x10BCA) == "$010BCA" and address(JAPAN + 0x10BCA) == "JP $010BCA"
    assert cell("callees", [0x200, JAPAN + 0x300]) == "$000200, JP $000300"
    assert cell("callers", list(range(14))).endswith("$00000B, +2")
    assert cell("callees", list(range(14))).endswith("$00000D")
    assert cell("callees", []) == cell("jp", None) == "-"
    assert [cell("play", x) for x in (0, 0.2, 99.6)] == ["0", "<1", "100"]


def test_the_queue_can_be_lifted_in_its_order() -> None:
    """What a routine calls or runs on into is in an earlier wave or its own batch, no
    file belongs to two batches, and the totals add up."""
    rows = verify_coverage.read_tsv(
        verify_coverage.REPO / "research" / "m4.2-lift-queue.tsv"
    )
    at = {r["entry"]: (int(r["wave"]), int(r["batch"])) for r in rows}
    assert len(at) == len(rows)
    files: dict[str, set[str]] = {}
    total = 0
    for r in rows:
        wave, batch = at[r["entry"]]
        for name in ("callees", "tails"):
            for need in r[name].split(", ") if r[name] != "-" else ():
                assert at[need][0] < wave or at[need][1] == batch, (r["entry"], need)
        files.setdefault(r["file"], set()).add(r["batch"])
        total += int(r["insns"]) + int(r["jp_new"])
        assert int(r["total"]) == total
    assert all(len(batches) == 1 for batches in files.values())
    jp = [r["jp"] for r in rows if r["jp"] != "-"]
    assert len(set(jp)) == len(jp)


def _walk(rom: dict[int, str], *entries: int) -> Walk:
    image = bytearray(0x1000)
    for at, code in rom.items():
        words = bytes.fromhex(code)
        image[at : at + len(words)] = words
    data = bytes(image)
    walk = Walk(data, lambda pc: decode(data, pc), {})
    walk.run(entries)
    return walk


def test_how_routines_leave() -> None:
    walk = _walk(
        {
            0x200: "6100 00FE 4E75",  # BSR $300, which may go back to $200's caller
            0x300: "6702 584F 4E75",  # BEQ; ADDQ #4,A7; RTS
            0x400: "4E71 60FE",  # never leaves
            0x500: "4EF8 0300",  # JMP $300
            0x600: "6702 504F 4E75",  # drops two
            0x700: "6100 FEFE 4E75",  # BSR $600: the one who calls this is told too
            0x800: "48E7 8000 6602 2F00 4CDF 0001 4E75",  # a D0 left on the stack
        },
        *range(0x200, 0x900, 0x100),
    )
    assert walk.leaves == {
        0x200: {0},
        0x300: {0, 4},
        0x400: set(),
        0x500: {0, 4},
        0x600: {0, 8},
        0x700: {0, 4},
        0x800: {0},
    }
    assert walk.unknown == {0x80C} and not walk.pushed
    assert walk.reach(0x300) == {0x200} and walk.reach(0x600) == {0x700}


def test_the_same_drop_after_a_push_and_a_call_or_a_jump() -> None:
    """$200 pushes $280, then calls or jumps to $300, which drops one address: after the
    jump $280 is lost and the way out is plain; after the call control goes to $280."""
    walk = _walk(
        {
            0x200: "4878 0280 6704 6000 00F8 6100 00F4 4E75",
            0x280: "4E75",
            0x300: "584F 4E75",
        },
        0x200,
        0x300,
    )
    assert walk.leaves == {0x200: {0}, 0x300: {4}}
    assert walk.pushed == {(0x280, 0x20A)}
    assert {(pc, len(words)) for pc, (words, _) in walk.entered[0x300]} == {(0x206, 2)}


def test_a_loop_that_pushes_ends() -> None:
    walk = _walk({0x200: "4878 0280 66FA 4E75", 0x280: "4E75"}, 0x200)
    assert walk.leaves == {0x200: {0}} and walk.pushed == {
        (0x280, 0x206),
        (0x280, 0x280),
    }
    with pytest.raises(ValueError, match="lost"):
        _walk({0x200: "584F 60FC"}, 0x200)  # pops without end


def test_a_table_is_compared_past_an_address_that_code_names() -> None:
    """At $10 longwords to $80, $90 (code names this place) and $80; at $20 words from
    themselves to $80 and $90; at $30 a jump's words from $30. In b all lie $100 on, but
    the third longword leads to $90's partner; $11C, behind them, is b's alone."""
    rom = bytearray(0x200)
    for at, words in {
        0x10: "0000 0080 0000 0090 0000 0080",
        0x20: "0060 006E 1111",
        0x30: "0050 0060",
        0x110: "0000 0180 0000 0190 0000 0190",
        0x120: "0060 006E 1111",
        0x130: "0050 0060",
    }.items():
        rom[at : at + len(bytes.fromhex(words))] = bytes.fromhex(words)
    covered = [0x34 <= at < 0x100 for at in range(0x200)]
    tables = [
        {"kind": k, "base": b, "entries": ["000080", "000090"]}
        for k, b in (("ptr32", "10"), ("tracked", "20"), ("pc16", "30"))
    ]
    found = slots(bytes(rom), covered, tables, {0x80, 0x90}, 0x100)
    assert found == {
        0x10: Slot(4, 0, 0x80),
        0x14: Slot(4, 0, 0x90),
        0x18: Slot(4, 0, 0x80),
        0x20: Slot(2, 0x20, 0x80),
        0x22: Slot(2, 0x22, 0x90),
        0x30: Slot(2, 0x30, 0x80),
        0x32: Slot(2, 0x30, 0x90),
    }
    both: Any = SimpleNamespace(
        a=SimpleNamespace(owner={0x80: 0x80, 0x90: 0x90}),
        b=SimpleNamespace(owner={0x180: 0x180, 0x190: 0x190}, rom=bytes(rom)),
        code={0x80: 0x180, 0x90: 0x190},
        pairs={0x80: 0x180, 0x90: 0x190},
        refs={0x10: 0x110, 0x14: 0x114, 0x20: 0x120, 0x30: 0x130},
        place=[-1] * 0x200,
    )
    there = {at + 0x100: Slot(s.size, 0, s.to + 0x100) for at, s in found.items()}
    there[0x11C] = Slot(4, 0, 0x180)
    other = [(0x18, 0x80, 0x118, 0x190)]
    assert differences(both, found, there) == (other, [(0x11C, 0x180)])
