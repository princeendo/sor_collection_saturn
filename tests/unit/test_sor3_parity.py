"""The parity harness of SoR3's rows (M4.2d) on a made-up cartridge: what it refuses."""

from __future__ import annotations

import shutil
import struct
import subprocess
from types import SimpleNamespace
from typing import Any

import pytest

from tools.decomp import sor3_parity as run
from tools.decomp.editions import Token
from tools.decomp.sor3_brief import brief
from tools.decomp.sor3_m42 import REPO
from tools.decomp.sor3_rows import alike, told_apart, want
from tools.pack import spak

ROW = 0x1000
CASES = {0: 0x100E, 2: 0x1016, 4: 0x101E}
JUMP = 0x1004
VALUE = {"us": 0x11, "jp": 0x22, "eu": 0x33}
CORE = 1

SOURCE = """
#include "sor3_spec.h"
SOR3_VALUE(uint16_t, k_first, 0x11, 0x22, 0x33);
/* @routine $001000 */
static void jump(uint32_t place) {
    switch (sor3_index(0x1004u, place, 2u, 3u)) {
    case 0u: sor3_w16(0xFFF700, SOR3_ED(k_first)); break;
    case 1u: sor3_w16(0xFFF700, 2u); break;
    default: sor3_w16(0xFFF700, 3u); break;
    }
}
SOR3_SPEC(001000) { jump(in->d[0] & 0xFFFFu); return true; }
/* $001100: PEA (A0), RTS: the original runs off to where A0 points. */
SOR3_SPEC(001100) { sor3_stop(SOR3_STOP_FAULT, 0x1102u, 0u); }
/* $001110: ADDQ.W #8,A7; RTS. */
SOR3_SPEC(001110) { return sor3_spec_dropped() == 2u; }
SOR3_SPEC(001120) { return true; }
/* $001130: JSR $0011B8 (the frame wait), D0 to $FFF700. */
SOR3_SPEC(001130) {
    sor3_w8(0xFFF501, 0xFFu);
    do sor_yield_frame(); while (sor3_r8(0xFFF501) != 0u);
    sor3_w16(0xFFF700, (uint16_t)in->d[0]);
    return true;
}
/* $001140: a request for the sound driver; its answer to $FFF700. */
SOR3_SPEC(001140) {
    sor3_w32(0xFFF700, sor3_sound_request(in->d[0]));
    return sor3_r32(0xFFF700) == ref->end.d[0];
}
/* $001060: the word at $001008 or, by D0, one that no pack has. */
SOR3_SPEC(001060) {
    sor3_w16(0xFFF700, sor3_be16(sor3_data(0x1008u + in->d[0], 2u)));
    return true;
}
/* $001200: D0 to $FFF700 and to the VDP, the wait, $FFF700 to 0. */
SOR3_SPEC(001200) {
    sor3_w16(0xFFF700, (uint16_t)in->d[0]);
    sor3_dev_write(SOR3_VDP_DATA, (uint16_t)in->d[0], 2u);
    sor3_w8(0xFFF501, 0xFFu);
    sor_yield_frame();
    sor3_w16(0xFFF700, 0u);
    return true;
}
/* $001220: the wait, the word at $001008 to $FFF700. */
SOR3_SPEC(001220) {
    sor3_w8(0xFFF501, 0xFFu);
    sor_yield_frame();
    const uint8_t *const p = sor3_data(0x1008u, 2u);
    sor3_w16(0xFFF700, sor3_be16(p));
    return true;
}
/* $001240: D0, one more if it is not 0, to $FFF700. */
SOR3_SPEC(001240) {
    sor3_w16(0xFFF700, (uint16_t)(in->d[0] + ((uint16_t)in->d[0] != 0u)));
    return true;
}
/* $001250: MOVEQ #5,D0, which the caller reads after a frame wait. */
SOR3_SPEC(001250) { return true; }
/* $001260: CLR.B $FFF700; bit 7 of $FFF701 set. */
SOR3_SPEC(001260) {
    sor3_w8(0xFFF700, 0u);
    sor3_w8(0xFFF701, sor3_r8(0xFFF701) | 0x80u);
    return true;
}
/* $001280: the word at $001008 to $FFF700. */
SOR3_SPEC(001280) {
    const uint8_t *const p = sor3_data(0x1008u, 2u);
    (void)sor3_data(0x100Au, 2u);
    (void)sor3_data(0x100Cu, 2u);
    if (in->d[0] != 0u) (void)sor3_stream_size(0x1700u);
    sor3_w16(0xFFF700, sor3_be16(p));
    return true;
}
"""


def cartridge(ed: str) -> bytes:
    rom = bytearray(0x2000)

    def put(at: int, *words: int) -> None:
        rom[at : at + 2 * len(words)] = struct.pack(f">{len(words)}H", *words)

    # MOVE.W ($1008,D0.W),D0; JMP ($1008,D0.W); three words; three cases.
    put(ROW, 0x303B, 0x0006, 0x4EFB, 0x0002, *(to - 0x1008 for to in CASES.values()))
    for n, to in enumerate(CASES.values()):
        put(to, 0x31FC, n + 1 if n else VALUE[ed], 0xF700, 0x4E75)
    put(0x1100, 0x4850, 0x4E75)
    put(0x1110, 0x504F, 0x4E75)
    put(0x1120, 0x7005, 0x4E75)  # MOVEQ #5,D0, which the caller reads
    put(0x1130, 0x4EB8, 0x11B8, 0x31C0, 0xF700, 0x4E75)
    put(0x1140, 0x4EB9, 0x001A, 0x8004, 0x21C0, 0xF700, 0x4E75)
    put(0x1060, 0x303B, 0x00A6, 0x31C0, 0xF700, 0x4E75)  # ($1008,D0.W)
    put(0x11B8, 0x50F8, 0xF501, 0x4E71, 0x4E71, 0x4A38, 0xF501, 0x66FA, 0x4E75)
    put(0x1200, 0x31C0, 0xF700, 0x33C0, 0x00C0, 0x0000, 0x4EB8, 0x11B8)
    put(0x120E, 0x4278, 0xF700, 0x4E75)
    put(0x1220, 0x4EB8, 0x11B8, 0x31F8, 0x1008, 0xF700, 0x4E75)
    put(0x1240, 0x4A40, 0x6702, 0x5240, 0x31C0, 0xF700, 0x4E75)  # TST; BEQ; ADDQ
    put(0x1250, 0x7005, 0x4E75)
    put(0x1260, 0x4238, 0xF700, 0x08F8, 0x0007, 0xF701, 0x4E75)
    put(0x1280, 0x31F8, 0x1008, 0xF700, 0x4E75)
    put(0x1808, 0x4EB8, 0x11B8, 0x31C0, 0xF702, 0x60FE)  # reads D0 after a wait
    put(0x1800, 0x31C0, 0xF702)  # a caller that reads D0: MOVE.W D0,$FFF702
    put(0x1804, 0x60FE)  # the others' caller, for ever
    return bytes(rom)


@pytest.fixture(scope="module")
def tried(tmp_path_factory: pytest.TempPathFactory):  # type: ignore[no-untyped-def]
    if shutil.which("clang") is None:
        pytest.skip("clang not available")
    tmp = tmp_path_factory.mktemp("sor3")
    build = run.Build(tmp)
    common = [REPO / "src/common" / f for f in ("sat_spak.c", "sat_crc32.c")]
    lookup = [run.GAME / f"sor3_{f}.c" for f in ("data", "packs", "late")]
    base = [REPO / "tests/parity/sor3_parity.c", run.MDRT / "m68k.c"]
    objects = [build.object(p) for p in [*common, *lookup, *base]]

    def go(
        row: int, d0: list[int], *options: str, source: str = SOURCE, ed: str = "us"
    ) -> tuple[bool, str, set[str]]:
        rom = cartridge(ed)
        (tmp / "rom").write_bytes(rom)
        number = list(VALUE).index(ed)
        core = spak.build(CORE, 0, [spak.Entry(ROW, 0x40, rom[ROW : ROW + 0x40])])
        whole = spak.build(11, number, [spak.Entry(0, len(core), core)])
        (tmp / "packs").write_bytes(whole)
        index = bytes([0, 0x17, 0, 0, 0, 0]).ljust(4096, b"\xff")  # one stream, $1700
        stream = struct.pack(">3I", 4, 0, 0)
        (tmp / "all").write_bytes(rom.ljust(0x300000, b"\0") + index + stream)
        wram = bytearray(0x10000)
        caller = {0x1120: 0x1800, 0x1250: 0x1808}.get(row, 0x1804)
        wram[0xFE00:0xFE0C] = struct.pack(">3I", *[caller] * 3)
        with (tmp / "caps").open("wb") as f:
            for value in d0:
                a = [0xFF9000, 0, 0, 0, 0, 0, 0, 0xFFFFFE00]
                f.write(struct.pack("=I8I8IHxxI", 1, value, *[0] * 7, *a, 0x2700, row))
                f.write(wram)
        spec = build.object(tmp / "spec.c", source, "-Wno-unused-parameter -Wno-error")
        ran = tmp / "ran"
        ran.unlink(missing_ok=True)
        done = subprocess.run(
            [
                str(x)
                for x in (
                    build.program([*objects, spec]),
                    f"{row:06X}",
                    f"{row:X}",
                    tmp / "rom",
                    tmp / "packs",
                    tmp / "all",
                    ran,
                    tmp / "caps",
                    *options,
                )
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        places = set(ran.read_text().split()) if ran.exists() else set()
        return done.returncode == 0, done.stdout + done.stderr, places

    return go


def facts() -> dict[str, object]:
    code = [ROW, JUMP, *(pc for to in CASES.values() for pc in (to, to + 6))]
    # The number in the first case is another one in each edition.
    insns = {
        ed: {f"{pc}": f"{pc:06X}" + (f" {n}" if pc == CASES[0] else "") for pc in code}
        for n, ed in enumerate(VALUE)
    }
    jumps = [[JUMP, to, f"{JUMP:06X}", f"{to:06X}"] for to in CASES.values()]
    none: dict[str, Any] = {ed: {} for ed in VALUE}
    marks = {ed: {f"{CASES[0]}": "other number"} for ed in VALUE}
    jumps_ = dict.fromkeys(VALUE, jumps)
    return {"insns": insns, "jumps": jumps_, "ways": none, "marks": marks}


def test_a_jump_and_an_edition_value(tried) -> None:  # type: ignore[no-untyped-def]
    ran = {}
    for ed in VALUE:
        ok, text, ran[ed] = tried(ROW, [0, 2, 4], ed=ed)
        assert ok, text
    assert run.missing(facts(), ran, []) == ([], [])
    # A case that no capture runs is named, and so is one edition's own number.
    ok, _, places = tried(ROW, [2, 4])
    assert ok
    assert run.missing(facts(), {**ran, "us": places}, [])[0] == ["00100E 0"]
    two = {"us": tried(ROW, [0, 2])[2]}
    left, _ = run.missing(facts(), two, [])
    assert left == ["001004>00101E", "00101E", "001024"]
    assert run.missing(facts(), two, ["001004-001024"]) == (
        [],
        [],
    )
    # Asked for, the case that the C has not stops it; and Europe's number, forgotten.
    short = SOURCE.replace("2u, 3u)", "2u, 2u)")
    ok, text, _ = tried(ROW, [0, 2], "--try", "-", "D0.w=0..4/2", source=short)
    assert not ok and "no case for the jump, $001004, 4" in text
    forgot = SOURCE.replace("0x33", "0x11")
    assert tried(ROW, [0], source=forgot)[0]
    ok, text, _ = tried(ROW, [0], source=forgot, ed="eu")
    assert not ok and "$FFF701: 11, the original 33" in text


def test_odd_ways_out(tried) -> None:  # type: ignore[no-untyped-def]
    # The original's own fault: the C must stop there, and only with the directive.
    assert tried(0x1100, [0], "--faults", "1102")[0]
    assert not tried(0x1100, [0])[0]
    quiet = SOURCE.replace("sor3_stop(SOR3_STOP_FAULT, 0x1102u, 0u);", "return true;")
    assert (
        "the C does not stop" in tried(0x1100, [0], "--faults", "1102", source=quiet)[1]
    )
    # Two callers left; a spec that does not ask; one that says one.
    assert tried(0x1110, [0])[0]
    asks = "sor3_spec_dropped() == 2u"
    assert "does not ask" in tried(0x1110, [0], source=SOURCE.replace(asks, "true"))[1]
    assert not tried(0x1110, [0], source=SOURCE.replace(asks, asks[:-2] + "1u"))[0]


def test_what_callers_read(tried) -> None:  # type: ignore[no-untyped-def]
    ok, text, _ = tried(0x1120, [1])
    assert not ok and "callers read D0.b after the return" in text
    ok, text, _ = tried(0x1120, [1], "--returns", "D0.w")
    assert not ok and "does not compare what @returns names: D0" in text
    compares = SOURCE.replace(
        "(001120) { return true; }", "(001120) { return ref->end.d[0] == 5u; }"
    )
    assert tried(0x1120, [1], "--returns", "D0.w", source=compares)[0]


def test_waits_sound_and_data(tried) -> None:  # type: ignore[no-untyped-def]
    assert tried(0x1130, [7])[0]
    no_wait = SOURCE.replace("do sor_yield_frame(); while", "while")
    no_wait = no_wait.replace("sor3_w8(0xFFF501, 0xFFu);", "")
    assert "0 frame waits, the original 1" in tried(0x1130, [7], source=no_wait)[1]
    assert tried(0x1140, list(range(8)))[0]
    assert not tried(
        0x1140, [5], source=SOURCE.replace("request(in->d[0])", "request(1u)")
    )[0]
    assert tried(0x1060, [0])[0]
    # An object's address that is 0 is no work RAM.
    null = SOURCE.replace(
        "(uint16_t)in->d[0]);\n    return", "sor3_r16(12u));\n    return"
    )
    assert "not work RAM" in tried(0x1130, [7], source=null)[1]
    # $1048 is in the cartridge and in no pack: a recorded game must not ask for it ...
    ok, text, _ = tried(0x1060, [0x40])
    assert not ok and "no pack has the byte or stream at $001048" in text
    # ... chosen values may, and with --late every byte comes that way.
    assert "1 late reads in tries" in tried(0x1060, [0], "--try", "-", "D0.w=40")[1]
    assert tried(0x1060, [0, 0x40], "--late")[0]


def test_each_wait_is_compared(tried) -> None:  # type: ignore[no-untyped-def]
    assert tried(0x1200, [7])[0]
    first = "    sor3_w16(0xFFF700, (uint16_t)in->d[0]);\n    sor3_dev_write"
    text = tried(0x1200, [7], source=SOURCE.replace(first, "    sor3_dev_write"))[1]
    assert "differ at frame wait 1, first $FFF701: 00, the original 07" in text
    write = "    sor3_dev_write(SOR3_VDP_DATA, (uint16_t)in->d[0], 2u);\n"
    late = SOURCE.replace(write, "").replace(
        "sor_yield_frame();\n    sor3_w16(0xFFF700, 0u);",
        f"sor_yield_frame();\n{write}    sor3_w16(0xFFF700, 0u);",
    )
    assert "device access 0 of 2" in tried(0x1200, [7], source=late)[1]
    flag = "2u);\n    sor3_w8(0xFFF501, 0xFFu);"
    text = tried(0x1200, [7], source=SOURCE.replace(flag, "2u);"))[1]
    assert "differ at frame wait 1, first $FFF501: 00, the original FF" in text
    # Bytes of the cartridge held over a wait.
    assert tried(0x1220, [0])[0]
    get = "    const uint8_t *const p = sor3_data(0x1008u, 2u);\n"
    wait = "    sor3_w8(0xFFF501, 0xFFu);\n    sor_yield_frame();\n"
    held = SOURCE.replace(wait + get, get + wait)
    assert "heap-use-after-free" in tried(0x1220, [0], source=held)[1]


def test_both_ways_of_a_branch(tried) -> None:  # type: ignore[no-untyped-def]
    # Added to what is there: 1 - 1.
    less = tried(0x1240, [1], "--try", "-", "D0.w+=FFFF")
    assert less[0] and "001242>001246" in less[2]
    ways = {"001242>001244", "001242>001246"}
    assert tried(0x1240, [0])[2] & ways == {"001242>001246"}
    assert tried(0x1240, [0, 3])[2] >= ways
    way = [0x1242, 0x1244, "001242", "001244"]
    row = {"insns": {"us": {}}, "jumps": {}, "ways": {"us": [way]}}
    assert run.missing(row, {"us": tried(0x1240, [0])[2]}, [])[0] == ["001242>001244"]


def test_a_result_held_over_a_wait(tried) -> None:  # type: ignore[no-untyped-def]
    assert "callers read D0.b after the return" in tried(0x1250, [1])[1]
    # Where no replay returns to a caller, that was not looked for.
    assert "results not checked: no capture" in tried(0x1130, [7], "--waits", "0")[1]
    assert "results not checked" not in tried(0x1130, [7])[1]


def test_each_part_of_a_result(tried) -> None:  # type: ignore[no-untyped-def]
    for cast, left in (("uint8_t", "D0.w"), ("uint16_t", "D0"), ("uint32_t", "")):
        compares = SOURCE.replace(
            "(001120) { return true; }",
            f"(001120) {{ return ({cast})ref->end.d[0] == 5u; }}",
        )
        ok, text, _ = tried(0x1120, [1], "--returns", "D0", source=compares)
        assert ok == (left == "")
        assert ok or f"does not compare what @returns names: {left}\n" in text


def test_a_write_of_what_was_there(tried) -> None:  # type: ignore[no-untyped-def]
    set_bit = ("--try", "-", "FFF701.b=80")
    assert tried(0x1260, [0], *set_bit)[0]
    for line in (
        "    sor3_w8(0xFFF700, 0u);\n",
        "    sor3_w8(0xFFF701, sor3_r8(0xFFF701) | 0x80u);\n",
    ):
        ok, text, _ = tried(0x1260, [0], *set_bit, source=SOURCE.replace(line, ""))
        assert not ok and "spoilt 0 frame 1: 1 bytes of work RAM differ" in text


def test_a_streams_size_is_an_ask(tried) -> None:  # type: ignore[no-untyped-def]
    assert tried(0x1280, [0])[0]
    text = tried(0x1280, [0], "--try", "-", "D0.w=1")[1]
    assert "heap-use-after-free" in text


def test_directives() -> None:
    spec = run.read_spec(
        "/*\n * @returns D0.w Z\n * @try from 01BCD2 D0.w=0..4/2 x4\n"
        " * @unreached 001000-001004 dead\n * @mutant a => b\n"
        " * @mutant c =>\n * @faults 015D88 no slot\n */"
    )
    assert spec.returns == ["D0.w", "Z"]
    assert spec.tries == [("01BCD2", "D0.w=0..4/2 x4")]
    assert spec.mutants == [("a", "b"), ("c", "")]
    assert spec.faults == "015D88"
    # Japan's instruction lies elsewhere; Europe's code leaves it out.
    code = {"us": {"89480": "015D88 1"}, "jp": {"93146": "015D88 0"}, "eu": {}}
    row = {"insns": code}
    assert run.fault_at(row, "us", "015D88") == ["--faults", "15D88"]
    assert run.fault_at(row, "jp", "015D88") == ["--faults", "16BDA"]
    assert run.fault_at(row, "eu", "015D88") == []
    with pytest.raises(SystemExit):
        run.fault_at(row, "us", "015D8A")
    for wrong in (
        "@retuns D0",
        "@unreached 001000",
        "@unread D0",
        "@dead FFF800 FFF9FF",
    ):
        with pytest.raises(SystemExit):
            run.read_spec(f"/*\n * @mutant a => b\n * {wrong}\n */")
    with pytest.raises(SystemExit):
        run.read_spec("/*\n * @try D0.w=0\n */")


def test_mutants_and_literals() -> None:
    source = (
        "static int help(void) { return 1; }\n"
        "/* @routine $001000 */\nint a(void) { return 2; }\n"
        "/* @routine JP $002000 */\nint b(void) { return 2; }\n"
    )
    assert run.mutate(source, "001000", "2;", "3;").count("3;") == 1
    assert "return 3; }\n/* @routine $001000" in run.mutate(
        source, "001000", "1;", "3;"
    )
    for old in ("return", "4;"):
        with pytest.raises(SystemExit):
            run.mutate(source, "JP002000" if old == "4;" else "001000", old + " ;", "x")
    named = "SOR3_ADDR(k, 0x012345, 0x023456, 0x012345);\n/* 0x012345 */\n"
    assert run.cartridge_literals(named, [0x12345, 0x23456]) == []
    assert run.cartridge_literals(named + "x = 0x012345u;", [0x12345]) == ["012345"]


def test_what_a_row_must_run() -> None:
    names = want(facts(), ["us", "eu"])
    assert names["00100E 0"] == ["us:00100E"] and names["00100E 2"] == ["eu:00100E"]
    assert names["001016"] == ["us:001016", "eu:001016"]
    assert run.waived("001004>00101E", ["001004>00101E"])
    assert not run.waived("001004>00101E", ["001004>001016"])


def test_what_one_edition_leaves_out_or_sends_elsewhere() -> None:
    """Japan's code without the USA's second instruction and with another target."""

    def program(*code: tuple[int, int | None]) -> Any:
        tokens = {
            pc: Token((0,), (0, b""), (("code", to),) if to else ()) for pc, to in code
        }
        return SimpleNamespace(tokens=tokens)

    us = program((0x10, None), (0x12, None), (0x14, None), (0x16, 0x40), (0x18, None))
    jp = program((0x20, None), (0x22, None), (0x24, 0x60), (0x26, None))
    names = {
        "us": {pc: f"{pc:06X}" for pc in (*us.tokens, 0x40)},
        "jp": {0x20: "000010", 0x22: "000014", 0x24: "000016", 0x26: "000018"},
    }
    names["jp"][0x60] = "JP000060"
    cells = {
        ed: {
            f"{pc}": (names[ed][pc], alike(p, names[ed], list(p.tokens), i))
            for i, pc in enumerate(p.tokens)
        }
        for ed, p in (("us", us), ("jp", jp))
    }
    insns, marks = told_apart(cells)
    row = {"insns": insns, "jumps": {}, "ways": {}}
    ran = {"us": {f"{pc:06X}" for pc in us.tokens}, "jp": set()}
    left, _ = run.missing(row, ran, [])
    assert [n.split(" ")[0] for n in left] == ["000010", "000014", "000016"]
    beside, goes = "other code beside it", "goes elsewhere"
    assert marks["jp"] == {"32": beside, "34": beside, "36": goes}


def test_brief_shows_each_editions_number() -> None:
    row = {**facts(), "at": dict.fromkeys(VALUE, ROW)}
    lines = list(brief(row, {ed: cartridge(ed) for ed in VALUE}))
    values = [x for x in lines if "00100E" in x and "jumps" not in x]
    assert [x.split()[0] for x in values] == ["us", "jp", "eu"]
    assert all(x.endswith("<- other number") for x in values)
    assert all(f"v = ${n:X}" in x for x, n in zip(values, VALUE.values(), strict=True))
    assert sum("001016" in x and "jumps" not in x for x in lines) == 1
