"""M4.1e: the budget's own logic, on made-up data. No cartridge."""

from __future__ import annotations

import re
from array import array
from collections import defaultdict
from dataclasses import replace
from pathlib import Path
from threading import Event
from types import SimpleNamespace
from typing import Any

import pytest

from tools.decomp.callgraph import Graph, Routine
from tools.decomp.m68k_decode import decode
from tools.pack import sor3_budget, sor3_code
from tools.pack.sor3_budget import (
    BANKS,
    CORE,
    EDITIONS,
    HIGH,
    LATE,
    PLAYERS,
    REGIONS,
    REQUESTS,
    RING,
    ROOM,
    SECTOR,
    SLOT,
    Animations,
    At,
    Lists,
    Section,
    Seen,
    Use,
    animations,
    as_expected,
    cartridges,
    crowd,
    drawn,
    faults,
    filled,
    followed,
    inside,
    left_over,
    lent,
    listed,
    main,
    merge,
    missing,
    near,
    outgrown,
    pack,
    partition,
    pokes,
    program,
    ready,
    record,
    routes,
    sectors,
    sorts,
    sound,
    span_list,
    spans_of,
    unheard,
    unheld,
    unlike,
    uses,
    whole,
    without,
    worst,
)


def test_animations_follow_offsets_both_ways_and_leave_out_art_in_work_ram() -> None:
    rom = bytearray(0x101000)

    def put(at: int, *words: int) -> None:
        for i, w in enumerate(words):
            rom[at + 2 * i : at + 2 * i + 2] = w.to_bytes(2, "big")

    table = 0x100
    rom[table - 16 : table] = bytes(range(1, 17))  # cells by sprite size
    put(table, 0x10, 0x0100)  # kind 0; kind 2 has none; kind 4:
    put(table + 8, 0x10, 0x0200)
    put(0x100100, 4, 2 + 0x40)  # two pictures, behind the table
    # One frame each with art: metasprite $100300, source $080000 and one in work RAM.
    put(0x100104, 1, 6, 0x0010, 0x0300, 0, 0x9500, 0x9600, 0x9704)
    put(0x100144, 1, 6, 0x0010, 0x0301, 0, 0x9500, 0x9680, 0x977F)
    put(0x100200, 0x10000 - 0x80, 4)  # one before the table, one behind it
    put(0x100180, 1, 4, 0x0010, 0x0300, 0)  # 8 bytes: no art
    put(0x100206, 2, 4, 0x0010, 0x0300, 0, 0x9500, 0x9690, 0x9704)  # with art,
    put(0x100216, 4, 0x0010, 0x0300, 0)  # then a frame of 8 bytes without
    put(0x100300, 1, 0, 0)  # two pieces
    rom[0x100307], rom[0x100309] = 2, 5  # size 2: 3 cells, from tile 5
    first, second = animations(bytes(rom), table, 3)
    assert (first.kinds, second.kinds) == ([0], [4])
    assert (first.pictures, second.pictures) == (2, 2)
    assert first.art == [(0x080000, 0x080000 + 8 * 32)]
    assert (0x100300, 0x100310) in first.data
    assert (0x100180, 0x10018A) in second.data
    assert (0x100206, 0x10021E) in second.data
    assert second.art == [(0x092000, 0x092000 + 8 * 32)]


def test_every_byte_used_at_a_place_must_be_in_its_packs() -> None:
    layout = {
        "core": ["000200+256"],
        "songs": ["1B0000+16"],
        "not_in_packs": ["000000+512"],
        "kinds": {
            "6 36": {"art": ["050000+64"], "animations": ["100000+32"]},
            "8": {"art": ["060000+64"], "animations": []},
        },
        "places": {
            "2.2": {
                **{"nem": ["200000"], "eni": [], "kinds": ["36"]},
                **{"other_art": ["070000+32"], "data": ["180000+8"]},
            },
            "mode 14": {"animations_of": ["6"]},
        },
    }
    used = [(0x0, 0x300), (0x50000, 0x50040), (0x70010, 0x70020), (0x180000, 0x180008)]
    assert missing(layout, "2.2", used, ["200000"]) == []
    assert missing(layout, "2.2", [(0x60000, 0x60010)], []) == ["060000+16"]
    assert missing(layout, "2.2", [(0x60000, 0x60010)], [], ["8"]) == []  # his player
    assert missing(layout, "2.2", [(0x18000, 0x180009)], ["2B0000"])[-1] == "2B0000"
    assert missing(layout, "2.2", [(0x17FFFE, 0x180009)], []) == [
        *("17FFFE+2", "180008+1"),
    ]
    # A screen has a kind's animations, not its art; an unknown place only the core.
    both = [(0x50000, 0x50001), (0x100000, 0x100001)]
    assert missing(layout, "mode 14", both, []) == ["050000+1"]
    assert missing(layout, "3.0", [(0x200, 0x301)], []) == ["000300+1"]
    # The sound driver runs everywhere.
    assert missing(layout, "3.0", [(0x1B0000, 0x1B0011)], []) == ["1B0010+1"]


def test_spans() -> None:
    assert spans_of([0, 1, 3, 2, 1], 1) == [(1, 3), (4, 5)]
    assert without([(0, 10), (20, 30)], [(2, 4), (8, 25)]) == [(0, 2), (4, 8), (25, 30)]
    assert near([(0, 4), (10, 12), (100, 101)]) == [(0, 12), (100, 101)]


def test_a_use_keeps_its_run_and_whether_it_was_in_play() -> None:
    lines = ["run a", "que 3 2B0 40 0 5 1 9 99 60008", "vdp 3 1 2 3 4 5 6"]
    (use,) = uses([*lines])
    assert (use.run, use.kind, use.place, use.source) == ("a", "nem", 3, 0x2B0)
    assert (use.in_play, use.players) == (True, (6, 8))


def player(start: int, art: int) -> Animations:
    return Animations([0], 1, [(0, 100)], [(start, start + art)])


def test_the_worst_pair_counts_a_shared_enemy_twice_and_a_double_once() -> None:
    players = {0: player(0, 9000), 2: player(100_000, 5000)}
    assert pack(players[0]) == 9100 + 32 + 2 * 19
    assert (filled(0, 0), filled(10, 2)) == (0, 10 + 32 + 2 * 19)
    # An enemy with player 0's art: the section's pack holds it, whoever plays.
    foe = Section(10, 20, 30, 40, 40, [(0, 9000)], (1, 2, 3, 4))
    # Three packs, each with its header and its entries.
    assert foe.packs() == [10 + 51, 20 + 70, 9110 + 165]
    assert (foe.taken(), foe.taken(in_play=True)) == (7 * SECTOR, 6 * SECTOR)
    assert Section(0, 0, 0, 40, 0, [], (0, 0, 1, 0)).packs() == [0, 0, 91]
    assert worst(foe, players) == ((5 + 3 + 7) * SECTOR, 0, 2)
    assert worst(foe, {2: players[2]}) == ((3 + 7) * SECTOR, 2, 2)
    # Uncompressed data with the set-up's streams, the rest after it.
    foe.art = [(0, 2 * SECTOR)]
    assert foe.two_steps() == {
        **{"first": 2 * SECTOR, "second": (3 + 1) * SECTOR, "in_play": 5 * SECTOR},
    }
    # So many bytes that it needs the two steps: the data's own pack counts everywhere.
    foe.art = [(0, ROOM)]
    steps = foe.two_steps()
    assert foe.taken() == steps["first"] + steps["second"]
    assert foe.taken(in_play=True) == steps["in_play"]
    assert foe.taken() == sum(map(sectors, foe.packs())) + SECTOR
    small = Section(0, 0, 0, 40, 0, [], (0, 0, 1, 0))
    assert followed({"2.0": small, "2.2": foe}) == [
        (ROOM - LATE - SECTOR - foe.taken(), "2.0", "2.2"),
        (ROOM - LATE - steps["in_play"] - SECTOR, "2.2", "2.0"),
    ]
    assert small.most() == SECTOR
    assert foe.most() == max(steps["first"], steps["in_play"])
    # The cartridge, a sector of index, and two streams with 8 B before each.
    assert whole(2 * SECTOR, [SECTOR - 16, 1]) == 5 * SECTOR


def test_the_regions_meet_and_high_wram_adds_up() -> None:
    assert REGIONS["player 2"] - REGIONS["player 1"] == SLOT == 107 * SECTOR
    assert REGIONS["core"] - REGIONS["player 2"] == SLOT
    assert REGIONS["section"] - REGIONS["core"] == CORE == 48 * SECTOR
    assert REGIONS["section"] + ROOM == REGIONS["end"] == REGIONS["songs"] == 0x002CF000
    assert program(8.0, 1000, 500) - program(8.0, 0, 0) == -8500
    assert program(8.0, 0, 0) == HIGH - 323_936 - 107_280 - 9_370


def test_a_pack_larger_than_its_region_is_named() -> None:
    assert outgrown({"Axel": SLOT, "Roo": 1}, CORE, RING) == []
    assert outgrown({"Axel": SLOT + 1, "Roo": 1}, CORE + 1, RING + 1) == [
        *(f"Axel: {SLOT + 1} B for {SLOT}", f"core: {CORE + 1} B for {CORE}"),
        f"songs: {RING + 1} B for {RING}",
    ]


def test_every_byte_of_the_sound_has_one_use_and_the_runs_agree() -> None:
    rom = bytearray(b"\xff" * BANKS)
    rom[REQUESTS : REQUESTS + 1024 + 30] = bytes(1024 + 30)
    # Songs 0 and 1 of 10 and 8 bytes, effect $40 of 12.
    for n, at in ((0, 1024), (1, 1034), (0x40, 1042)):
        rom[REQUESTS + 4 * n + 2 : REQUESTS + 4 * n + 4] = at.to_bytes(2, "big")
    first = REQUESTS + 1024
    parts = sound(bytes(rom), [(0x200, 0x300), (0x1A8000, 0x1A9000)])
    assert parts["driver"] == [(0x1A8000, 0x1A9000)]
    assert parts["songs"] == [(first, first + 18)]
    assert parts["effects"] == [(first + 18, first + 30)]
    starts = [(0, first), (1, first + 10), (0x40, first + 18)]
    assert sor3_budget.entries(bytes(rom)) == starts
    whole = f"{first:X}+30"
    text = f"0 {first:X}+10\n1 4+4 {REQUESTS:X}+8\n64 1A9EFA+36\n-1 {whole}"
    strange, heard = unheard(text, starts, parts)
    assert (strange, heard["songs"], heard["effects"]) == ([], 18, 12)
    assert heard["requests"] == 8
    text = f"0 {first:X}+11\n1 8+1\n-1 {whole}"
    assert unheard(text, starts, parts)[0] == [
        *(f"00 read {first + 10:06X}+1", "01 read 000008+1", "40 was not asked for"),
    ]
    rom[REQUESTS + 4 + 2 : REQUESTS + 8] = (1024).to_bytes(2, "big")  # 1 is 0
    with pytest.raises(SystemExit, match="order of their numbers"):
        sound(bytes(rom), [])
    rom[REQUESTS + 4 + 2 : REQUESTS + 8] = (1034).to_bytes(2, "big")
    rom[REQUESTS + 2 : REQUESTS + 4] = (1026).to_bytes(2, "big")  # nobody's 2 bytes
    with pytest.raises(SystemExit, match="overlap or leave a hole"):
        sound(bytes(rom), [])


def hall() -> dict[str, Any]:
    """A section that names an enemy with player 6's art, and not player 8's."""
    return {
        "players": {"Axel": "6", "Blaze": "8"},
        "core": ["000200+256"],
        "songs": [],
        "code": ["000300+326912"],
        "not_in_packs": ["000000+512"],
        "blank": [],
        "in_no_pack": ["060040+16"],
        "streams_in_no_place": [],
        "kinds": {
            "6 36": {"art": ["050000+64"], "animations": ["050040+32"]},
            "8": {"art": ["060000+64"], "animations": []},
        },
        "places": {
            "2.2": {
                **{"players": ["6", "8"], "kinds": ["36"]},
                **{"other_art": ["050060+32"], "data": []},
                **{"nem": ["050080"], "eni": []},
            }
        },
    }


def test_an_enemy_that_the_place_does_not_name_is_found() -> None:
    layout = hall()
    here = layout["places"]["2.2"]
    assert faults(layout, "2.2") == []
    here["other_art"] = ["050010+128"]  # Axel's art, his animations and nobody's
    assert faults(layout, "2.2") == ["050010+80 of a kind not named"]
    assert faults(layout, "2.2", ["050010+48"]) == ["050040+32 of a kind not named"]
    here["data"] = ["000400+43"]  # code read as data, or a table that the core lost
    assert faults(layout, "2.2")[-1] == "43 B of tables that the core lacks"
    here["data"] = ["000400+42"]
    assert faults(layout, "2.2") == ["050010+80 of a kind not named"]
    del here["kinds"]  # a screen may show a player, but must name his animations
    assert faults(layout, "2.2") == ["050040+32 of a kind not named"]


def test_every_byte_of_the_cartridge_is_in_a_pack_or_a_list() -> None:
    layout = hall()
    assert partition(layout, [(0x50080, 0x60000)], 0x60050) == []
    assert partition(layout, [(0x50080, 0x5FFFF)], 0x60051) == [
        *((0x5FFFF, 0x60000), (0x60050, 0x60051)),
    ]
    layout["not_in_packs"] = ["000000+256"]  # the songs are listed too
    layout["songs"] = ["000100+256"]
    assert partition(layout, [(0x50080, 0x60000)], 0x60050) == []
    layout["places"]["2.2"]["other_art"] = []
    assert partition(layout, [(0x50080, 0x60000)], 0x60050) == [(0x50060, 0x50080)]
    layout["places"]["2.2"]["nem"] = []
    assert partition(layout, [(0x50080, 0x60000)], 0x60050) == [(0x50060, 0x60000)]


def test_what_only_a_place_without_packs_uses_is_listed() -> None:
    layout = hall()
    layout["kinds"]["B4"] = {"art": [], "animations": ["050090+8"]}  # inside a stream
    seven = {"players": [], "kinds": ["36", "B4"], "nem": ["060060"], "eni": []}
    seven |= {"other_art": ["060040+32"], "data": ["000300+64"]}  # his data is code
    layout["places"]["7.0"] = seven
    left = [(0x50090, 0x50098), (0x60040, 0x60060)]
    assert left_over(layout) == left
    streams = [(0x50080, 0x60000), (0x60060, 0x60070)]
    layout["in_no_pack"] = ["050090+8", "060040+32"]
    assert partition(layout, streams, 0x60070) == [(0x60060, 0x60070)]
    layout["streams_in_no_place"] = [["nem", "060060"]]
    assert partition(layout, streams, 0x60070) == []


def test_the_list_finds_the_span_that_reaches_furthest() -> None:
    # The enemy $42's art, $162A12-$16F332, and two parts of it that Shiva, a
    # player, has, one with the same start: a plain sorted list loses what is behind.
    # One that overlaps the end; one in a pack twice.
    packs = [
        [(0x162A12, 0x16F332), (0x1000, 0x1010)],
        [(0x162A12, 0x16ABB2), (0x16B152, 0x16DFD2), (0x16F000, 0x170000)],
        [(0x1000, 0x1010)],
    ]
    out = span_list(packs)
    assert out == [(0x1000, 0x1010), (0x162A12, 0x16F332), (0x16F000, 0x170000)]
    for at in range(0x162A00, 0x170010, 2):
        ends = [b for p in packs for a, b in p if a <= at < b]
        _, b = max(x for x in out if x[0] <= at)
        assert (b if at < b else None) == max(ends, default=None)


def test_a_place_with_two_players_counts_a_shared_span_once() -> None:
    # Core, art and animations of 6, art of 8, other art; $050000 has three starts.
    assert crowd(hall()) == {
        "spans": (5, "2.2", "8 8"),
        "in_a_page": (4, "2.2", "8 8"),
        "steps": 3,
    }


def test_a_hole_between_two_pictures_stops_the_tool() -> None:
    rom = bytearray(0x101000)
    words = {0: 0x10, 2: 0x100, 0x100100: 6, 0x100102: 0xF00, 0x100104: 2}
    # Both good entries lead to one picture of one frame, metasprite $100300.
    for at, w in {
        **words,
        0x100106: 1,
        0x100108: 4,
        0x10010A: 0x10,
        0x10010C: 0x300,
    }.items():
        rom[at : at + 2] = w.to_bytes(2, "big")
    with pytest.raises(ValueError, match="100102"):
        animations(bytes(rom), 0, 1)


def test_a_missing_or_wrong_cartridge_and_a_step_left_out_stop_the_tool(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    names = [name for _, name in EDITIONS.values()]
    for name in names[:2]:
        (tmp_path / name).write_bytes(b"")
    empty = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
    monkeypatch.setattr(sor3_budget, "SHA256", dict.fromkeys(EDITIONS, empty))
    with pytest.raises(SystemExit, match=f"{names[2]}: this cartridge is missing"):
        cartridges(tmp_path)
    (tmp_path / names[2]).write_bytes(b"x")
    with pytest.raises(SystemExit, match=f"{names[2]}: not the known"):
        cartridges(tmp_path)
    (tmp_path / names[2]).write_bytes(b"")
    cartridges(tmp_path)
    for edition in EDITIONS:
        (tmp_path / f"{edition}.routes.txt").touch()
    ready(tmp_path, ["routes"])
    with pytest.raises(SystemExit, match=r"us\.searches\.txt: missing"):
        ready(tmp_path, ["routes", "searches"])


def test_a_missing_route_stops_the_tool(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    assert [len(list(routes(e))) for e in EDITIONS] == [9, 9, 4]
    monkeypatch.setattr(sor3_budget, "ROUTES", tmp_path)
    with pytest.raises(SystemExit, match=r"eu-1p-axel\.txt: this route is missing"):
        list(routes("eu"))


def test_only_the_known_runs_may_fault() -> None:
    good, bad = "mdrt pal, 9 frames, faulted=0, x", "mdrt pal, 9 frames, faulted=1, x"
    assert as_expected("us", "us-2p", 0, good)
    assert as_expected("eu", "play-6.0-A", 1, bad)
    assert not as_expected("us", "us-2p", 1, bad)
    assert not as_expected("us", "us-2p", 1, good)  # its record could not be written
    assert not as_expected("us", "us-2p", 2, "BUDGET_OUT cannot be read")
    assert not as_expected("jp", "play-6.0-A", 1, bad)
    assert not as_expected("eu", "play-6.0-A", 0, good)


def test_a_failed_run_leaves_no_record_and_no_older_counts(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    def runs(edition: str) -> list[tuple[str, list[str], str]]:
        return [("one", [], ""), ("two", [], "")]

    monkeypatch.setattr(sor3_budget, "routes", runs)
    recorder = tmp_path / "budget"
    recorder.write_text(
        '#!/bin/sh\n: >> "$BUDGET_OUT"\necho "run $BUDGET_NAME" >> "$BUDGET_OUT.txt"\n'
        'echo "mdrt faulted=0"\n[ "$BUDGET_NAME" != "$FAIL" ]\n'
    )
    recorder.chmod(0o755)
    kept = tmp_path / "us.routes.txt"
    counts = tmp_path / "us.searches.txt"
    counts.touch()
    record(tmp_path, "us", "routes", Event())
    assert kept.read_text() == "run one\nrun two\n"
    assert not counts.exists()
    monkeypatch.setenv("FAIL", "two")
    stop = Event()
    with pytest.raises(SystemExit, match="us routes: run two ended with 1"):
        record(tmp_path, "us", "routes", stop)
    assert stop.is_set()
    assert not kept.exists()


def test_an_unknown_step_stops_the_tool_before_anything_runs(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    monkeypatch.setenv("OUT", str(tmp_path / "new"))
    monkeypatch.setattr("sys.argv", ["sor3_budget", "record", "reprot"])
    with pytest.raises(
        SystemExit, match="reprot: not a step; they are record, sound, spans"
    ):
        main()
    assert not (tmp_path / "new").exists()


NONE = sor3_code.Made({}, {}, set())


def put(rom: bytearray, at: int, *words: int) -> None:
    for i, w in enumerate(words):
        rom[at + 2 * i : at + 2 * i + 2] = w.to_bytes(2, "big")


def test_the_lists_of_a_section_name_its_kinds_and_are_walked_whole() -> None:
    rom = bytearray(0x22C000)
    enemy = [0xFFE0, 0, 0x10, 0x1700, *[0] * 9]  # kind $20, name $17
    put(rom, 0x22A802, 0x2E)  # stage 1: $22A830
    put(rom, 0x22A834, 0x22, 0xB000)  # section 1
    put(rom, 0x22B000, 0x22, 0xB100, 0x22, 0xB200, 0x22, 0xB300, 0x22, 0xB320)
    put(rom, 0x22B010, 0, 0x20, 0x1234, 0x4000, 0, 0xFFFF, 0x22, 0xB400)
    put(rom, 0x22B400, 0x1EFE, 0x2232, 0x36BF)  # palettes: the last word is odd
    put(rom, 0x22B410, 0x1EFF)
    put(rom, 0x22B100, 0x22, 0xB110, 0xFFFF)
    # A control entry of each length, an enemy; then the wave is over before its count.
    wave = [9, 0xFFFB, 0, 0xFFFC, 0x22, 0xB410, 0xFFFD, 0, 0, 0, *enemy, 0xFFFE, *enemy]
    put(rom, 0x22B110, *wave)
    put(rom, 0x22B200, 1, 0, 0, 0x2F, *[0] * 10)  # kind $5E
    put(rom, 0x22B300, 1, 0x52, 0, 0, 0, 0, 3, 0x54, 0, 0, 0, 0, 0xFFFF)  # 1 of 3
    put(rom, 0x22B320, 1, 0x6C, 0, 0, 0, 0, 0xFFFF)
    put(rom, 0x100, 0x80, *range(0x100, 0x500, 0x80))  # name tiles: a table of offsets
    put(rom, 0x100 + 2 * 0x17, 0x900)
    # In code: $5E makes $84, and that makes $9E; section 1.1 makes $C8, every $66.
    made = sor3_code.Made({0x5E: {0x84}, 0x84: {0x9E}}, {"1.1": {0xC8}}, {2, 0x66})
    marks = sor3_code.Made({0x9E: {2}, 0x40: {3}}, {}, set())
    out = listed(bytes(rom), At(0, 0, 0x1000, 0x100), 1, 1, made, marks)
    assert out.kinds == {0x20, 0x5E, 0x52, 0x54, 0x6C, 0x84, 0x9E, 0xC8, 0x66}
    assert {(0x180, 0x200), (0xA00, 0xA80)} <= {*out.names}
    assert (out.streams, out.later) == ({("nem", 0x201234)}, set())
    assert merge(out.spans) == [
        (0x100, 0x180),
        *((0x22A802, 0x22A804), (0x22A834, 0x22A838), (0x22B000, 0x22B020)),
        *((0x22B100, 0x22B106), (0x22B110, 0x22B110 + 2 + 18 + 26 + 2)),
        *((0x22B200, 0x22B21C), (0x22B300, 0x22B31A), (0x22B320, 0x22B32C)),
        *((0x22B400, 0x22B406), (0x22B410, 0x22B412)),
    ]


def test_containers_and_first_actions_name_the_weapons_that_no_run_needs_to_meet() -> (
    None
):
    def kinds(items: list[int], first: list[int]) -> set[int]:
        rom = bytearray(0x22C000)
        put(rom, 0x22A802, 0x2E)  # stage 1: $22A830
        put(rom, 0x22A834, 0x22, 0xB000)  # section 1
        put(rom, 0x22B000, 0x22, 0xB100, 0x22, 0xB200, 0x22, 0xB300, 0x22, 0xB100)
        put(rom, 0x22B010, 0, 0xFFFF, 0xFFFF)
        put(rom, 0x22B100, 0xFFFF)
        put(rom, 0x22B200, 1, 0, 0, *first, *[0] * 13)
        put(rom, 0x22B300, 1, *items, 0xFFFF, 0xFFFF)
        put(rom, 0x1000 + 2 * 4, 0x585C)  # the fifth section's pair of weapons
        rom[0x1000 + 0x89 + 0x26] = 0x62
        return listed(bytes(rom), At(0, 0, 0x1000, 0x100), 1, 1, made, NONE).kinds

    weapons = {k: {0x84} for k in (0x58, 0x5C, 0x62)}
    made = sor3_code.Made({**weapons, 0x2A: {0x12A}}, {}, set())
    nobody = [0x10, 0]  # kind $20
    assert kinds([0x6A, 0, 0, 0x34 << 8, 0], nobody) == {
        *(0x20, 0x6A, 0x58, 0x5C, 0x56, 0x84)
    }
    assert kinds([0x6A, 0, 0, 0xA6 << 8, 0], nobody) == {0x20, 0x6A, 0x62, 0x84}
    assert kinds([0x6A, 0, 0, 0x33 << 8, 0], nobody) == {
        *(0x20, 0x6A, 0x4E, 0x50, 0x52, 0x54, 0x56)
    }
    assert kinds([0x6A, 0, 0, 0, 0], nobody) == {0x20, 0x6A}
    # Not a container; $E draws a knife ($58), $2A leaves a part ($12A).
    assert kinds([0x52, 0, 0, 0x34 << 8, 0], [7, 0, 0, 4]) == {0x52, 0xE, 0x58, 0x84}
    assert kinds([0x52, 0, 0, 0, 0], [0x15, 0, 0, 4]) == {0x52, 0x2A, 0x12A}


def test_every_player_is_asked_for_in_every_section_and_every_arena() -> None:
    who: dict[str, set[int]] = defaultdict(set)
    arenas = 0
    for name, script, words in pokes("us"):
        at = [x.split() for x in re.findall(r"\d+ \w+ \w+", words)]
        if name.startswith("play-"):
            who[name.split("-")[1]] |= {
                int(v, 16) for _, a, v in at if a in ("DF0C", "E00C")
            }
        arenas += name == f"battle-{sum(x == '4:R' for x in script)}"
    assert len(who) == 37
    assert all(kinds == {*PLAYERS} for kinds in who.values())
    assert arenas == 10


def test_the_rows_and_floors_of_5_0_name_streams_that_no_run_needs_to_meet() -> None:
    rom = bytearray(0x22E000)
    put(rom, 0x22A80A, 0x26)  # stage 5: $22A830
    put(rom, 0x22A830, 0x22, 0xB000)
    put(rom, 0x22B010, 0, 0xFFFF, 0xFFFF)
    put(rom, 0x22B100, 0xFFFF)  # every list is empty, but the waves of row 7
    for i in range(8):
        lists = [0x22, 0xB110 if i == 7 else 0xB100, *[0x22, 0xB100] * 3]
        put(rom, 0x22C000 + 26 * i, *lists, 0x20, i, 0, 0xFFFF, 0xFFFF)
    put(rom, 0x22B110, 1, 0, 0, 0x2F, *[0] * 10, 0xFFFF)
    for floor in range(4):
        tiles, plan = 0x22D000 + 32 * floor, 0x22D100 + 32 * floor
        put(rom, 0x22D80C + 2 * floor, tiles - 0x21D800)
        put(rom, 0x22D816 + 2 * floor, plan - 0x21D800)
        put(rom, tiles, 0, 0, 0, 0x21, floor)
        put(rom, plan, 1, 0, 0, 0x22, floor, 0, 0, 0, 0x23, floor, 0)
    out = listed(bytes(rom), At(0x22C000, 0x22D800, 0x1000, 0x100), 5, 0, NONE, NONE)
    assert out.kinds == {0x5E}
    # The section begins with the last floor; the others are for later.
    assert out.streams == {("nem", 0x210003), ("eni", 0x220003), ("eni", 0x230003)}
    assert ("nem", 0x200007) in out.later and ("eni", 0x230000) in out.later
    assert len(out.later) == 8 + 3 * 3
    for span in ((0x22C000, 0x22C0D0), (0x22B110, 0x22B12E), (0x22D000, 0x22D00A)):
        assert inside(merge(out.spans), *span)


def test_what_one_editions_runs_used_counts_in_the_others() -> None:
    # Kinds $20 in both editions' lists of 0.0, $3E only in the other's. The other's
    # $50000-$50060 is at $50010 here, but for the byte at $50008.
    here = Animations([0x20], 1, [(0x50010, 0x50020)], [])
    there = Animations([0x20], 1, [(0x50000, 0x50010)], [])
    only = Animations([0x3E], 1, [(0x50020, 0x50030)], [(0x50030, 0x50040)])
    twin = array("i", [-1]) * 0x50060
    for x in range(0x50000, 0x50060):
        twin[x] = x + 0x10 if x != 0x50008 else -1

    def seen(kinds: list[Animations], lists: set[int]) -> Seen:
        read = array("Q", [0]) * 0x50080
        return Seen(
            bytes(0x50080),
            kinds,
            {},
            {},
            {},
            {},
            read,
            {0: Lists(lists, set(), set(), [], [])},
            sor3_code.Code(b"", {}, {}, {}, {}),
        )

    one, other = seen([here], {0x20}), seen([there, only], {0x20, 0x3E})
    other.there = {0: {0x20, 0x3E, 0x52}, 28: {0x20}}  # 28: 6.0, which has no packs
    for x in range(0x50000, 0x50060):
        other.read[x] = 1 | 1 << 28 | 1 << 1
    other.uses = {"routes": [Use("a", "dma", 0, 0x50028, 0x30, True, (6, 8))]}
    out = lent(one, other, twin)
    assert out.there == {0: {0x20, 0x52}}
    assert spans_of(out.read, 1) == [
        *((0x50010, 0x50018), (0x50019, 0x50030)),
        (0x50050, 0x50070),
    ]
    assert spans_of(out.read, 2) == [(0x50010, 0x50018), (0x50019, 0x50070)]
    assert spans_of(out.read, 1 << 28) == []
    assert [(u.source, u.length) for u in out.uses["lent"]] == [(0x50050, 0x18)]


def test_a_player_who_only_shares_what_was_read_is_not_drawn() -> None:
    shiva = Animations([2], 1, [(100, 120), (200, 210)], [])
    enemy = Animations([0x42], 1, [(110, 130)], [])
    assert not drawn(2, [shiva, enemy], [(110, 125)])
    assert drawn(2, [shiva, enemy], [(110, 125), (204, 205)])


def test_the_code_names_kinds_and_addresses_by_who_can_run_it() -> None:
    rom = bytearray(0x60000)
    put(rom, 0x1000, 0x317C, 0x84, 0x0C)  # MOVE.W #$84,$C(A0)
    put(rom, 0x1006, 0x357C, 0x9E, 0x0C)  # MOVE.W #$9E,$C(A2)
    put(rom, 0x100C, 0x317C, 0x99, 0x0E)  # another field
    put(rom, 0x1012, 0x41F9, 5, 0x1000)  # LEA $51000.L,A0
    put(rom, 0x1018, 0xD0F9, 5, 0x1002)  # ADDA.W $51002.L,A0
    put(rom, 0x101E, 0x43F9, 5, 0x2000)  # LEA $52000.L,A1
    put(rom, 0x1024, 0x0C80, 5, 0x3000)  # CMPI.L #$53000,D0: a number
    put(rom, 0x51002, 0xFFF0)
    insns, pc = {}, 0x1000
    while pc < 0x102A:
        insn = decode(bytes(rom), pc)
        assert insn is not None
        insns[pc], pc = insn, pc + insn.length
    code = sor3_code.Code(
        bytes(rom),
        insns,
        {0x58: {0x1000}, 0x84: {0x1006}, 0x20: {0x1012, 0x1018}},
        {"1.1": {0x101E}, "2.0": set()},
        {m: {0x1024} for m in sor3_code.PLAY},
    )
    made = sor3_code.made(code, sor3_code.KIND)
    assert made == sor3_code.Made(
        {0x58: {0x84}, 0x84: {0x9E}, 0x20: set()}, {"1.1": set(), "2.0": set()}, set()
    )
    assert sor3_code.spread({0x58}, made.kinds) == {0x58, 0x84, 0x9E}
    named = sor3_code.named(code)
    assert named == {0x50FF0: {0x1012}, 0x51002: {0x1018}, 0x52000: {0x101E}}
    there = {"1.1": set(), "2.0": {0x20}}
    assert sor3_code.users(code, there, named[0x50FF0]) == ({"2.0"}, set())
    assert sor3_code.users(code, there, named[0x52000]) == ({"1.1"}, set())
    # What nothing known runs counts for every section.
    more = replace(code, insns={**insns, 0x2000: insns[0x1000]})
    assert more.common == {0x100C, 0x1024, 0x2000}


def test_a_section_gets_the_actors_of_its_own_talks_only() -> None:
    rom = bytearray(0x2000)
    # MOVE.W $FF884A.L,D1; ADD.W D1,D1 twice; JMP 2(PC,D1.W); then the table
    put(rom, 0x1000, 0x3239, 0xFF, 0x884A, 0xD241, 0xD241, 0x4EFB, 0x1002)
    talks = {1: (0x10C, 0x10E), 5: (0x110, 0x112), 6: (0x114,), 7: (0x116,)}
    for n in range(8):
        put(rom, 0x100E + 4 * n, 0x6000, 0x100 + 0x20 * n - 0x10 - 4 * n)
        for i, kind in enumerate(talks.get(n, ())):
            put(rom, 0x1100 + 0x20 * n + 6 * i, 0x317C, kind, 0x0C)  # its kind
        put(rom, 0x1100 + 0x20 * n + 6 * len(talks.get(n, ())), 0x4E75)
    cartridge = bytes(rom)
    graph = Graph(cartridge, "sor3")
    routine = graph.walk(0x1000)[0]

    def actors(numbers: tuple[int, ...]) -> set[int]:
        part = sor3_code.of_talks(cartridge, graph, 0x1000, routine, numbers)[0]
        return {sor3_code.word(cartridge, at + 2) for at in part if rom[at] == 0x31}

    assert actors(sor3_code.TALKS["5.7"]) == {0x10C, 0x10E}
    assert actors(sor3_code.TALKS["6.4"]) == {0x110, 0x112, 0x114, 0x116}
    assert actors(()) == {k for x in talks.values() for k in x}


def test_a_stream_that_a_kind_names_must_be_there_in_play(
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    monkeypatch.setattr(sor3_code, "queued", lambda code: {})
    rom = bytearray(0x60000)
    put(rom, 0x1000, 0x41F9, 5, 0x0080)  # LEA $50080.L,A0
    insn = decode(bytes(rom), 0x1000)
    assert insn is not None
    code = sor3_code.Code(
        bytes(rom),
        {0x1000: insn},
        {0x36: {0x1000}},
        {"2.2": set()},
        {m: set() for m in sor3_code.PLAY},
    )
    seen: Any = SimpleNamespace(code=code)
    layout = hall()
    here = layout["places"]["2.2"]
    here["in_play"] = ["050080"]
    assert unheld(seen, layout, {}) == ({}, [])
    here["in_play"] = []
    assert unheld(seen, layout, {}) == ({}, ["050080: 2.2, only at the set-up"])
    number, elsewhere = (sor3_code.NUMBER, ()), (sor3_code.BASE, ())
    assert unheld(seen, layout, {0x50080: number}) == ({}, [])
    here["nem"] = []
    assert unheld(seen, layout, {}) == ({}, ["050080: 2.2"])
    # What the list excuses must be somewhere, and where the list says.
    out = {sor3_code.NUMBER: ["050080: 2.2"]}
    assert unheld(seen, layout, {0x50080: number}) == (out, [])
    assert unheld(seen, layout, {0x50080: elsewhere})[1]
    screen = {k: x for k, x in here.items() if k != "kinds"}
    layout["places"]["mode 38"] = {**screen, "nem": ["050080"]}
    assert not unheld(seen, layout, {0x50080: elsewhere})[1]
    assert not unheld(seen, layout, {0x50080: ("text", ("mode 38",))})[1]
    lost = unheld(seen, layout, {0x50080: ("text", ("mode 38", "mode 3C"))})[1]
    assert lost == ["050080: mode 3C, text"]


def test_a_stream_asked_for_by_number_is_found_behind_a_branch_too() -> None:
    rom = bytearray(0x60000)
    put(rom, 0x100E, 0x41FA, 0xFF0)  # the routine: LEA $2000(PC),A0
    put(rom, 0x1012, 0x2AB0, 0x10F8)  # MOVE.L -8(A0,D1.W),(A5)
    for n in range(1, 6):
        put(rom, 0x2000 + 8 * n - 4, 5, 0x100 * n)
    put(rom, 0x3000, 0x203C, 0, 0x0005)  # MOVE.L #5,D0: loaded over again
    put(rom, 0x3006, 0x203C, 0, 0x0102)  # MOVE.L #$102,D0
    put(rom, 0x300C, 0x6702)  # BEQ around the next
    put(rom, 0x300E, 0x7003)  # MOVEQ #3,D0
    put(rom, 0x3010, 0x4EB9, 0, 0x100E)  # JSR
    put(rom, 0x3016, 0x203C, 0, 0x0004)  # MOVE.L #4,D0
    put(rom, 0x301C, 0x6708)  # BEQ around the call too, so it never asks for 4
    put(rom, 0x301E, 0x7005)  # MOVEQ #5,D0
    put(rom, 0x3020, 0x4EB9, 0, 0x100E)  # JSR
    insns, pc = {}, 0x3000
    while pc < 0x3026:
        insn = decode(bytes(rom), pc)
        assert insn is not None
        insns[pc], pc = insn, pc + insn.length
    code = sor3_code.Code(bytes(rom), insns, {}, {}, {})
    asked = {0x50000 + 0x100 * n: {0x3010} for n in (1, 2, 3)}
    assert sor3_code.queued(code) == {**asked, 0x50500: {0x3020}}


def test_what_two_editions_do_not_share_at_a_place_is_printed() -> None:
    one, other = hall(), hall()
    assert unlike({"us": one, "eu": other}, "us", "eu") == {}
    other["places"]["2.2"] |= {"data": ["050060+33"], "kinds": ["36", "40"]}
    assert unlike({"us": one, "eu": other}, "us", "eu") == {
        "2.2": ["050080+1", "kinds 40"]
    }


def test_what_no_pack_has_is_put_in_sorts() -> None:
    left = [
        (0x50010, 0x50020),
        (0x50030, 0x50032),
        (0x50050, 0x50060),
        (0x50070, 0x50080),
    ]
    out = sorts(left, {"texts": [(0x50000, 0x50018)]}, [(0x50040, 0x50070)], 0x50090)
    assert out == {
        "texts": [1, 8],
        "under 4 B": [1, 2],
        "between kinds' art or frames": [1, 16],
        "others": ["050018+8", "050070+16"],
    }


def test_a_tag_counts_its_own_instructions_and_not_the_routine_it_runs_on_into(
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    monkeypatch.syspath_prepend(
        str(Path(__file__).parents[2] / "research/m4.1e-probes")
    )
    lifted = __import__("owners").lifted
    routines = {
        0x10: Routine(0x10, "call", {0x10, 0x12, 0x20, 0x22, 0x30}),
        0x20: Routine(0x20, "call", {0x20, 0x22}),
        0x22: Routine(0x22, "data-pointer", {0x22}),
        0x30: Routine(0x30, "call", {0x30}),
    }
    assert lifted(routines, {0x10}) == {0x10, 0x12}
    assert lifted(routines, {0x10, 0x20}) == {0x10, 0x12, 0x20, 0x22}
