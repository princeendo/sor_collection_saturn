"""The parity harness of SoR3's rows (M4.2d) on a made-up cartridge: what it refuses."""

from __future__ import annotations

import shutil
import struct
import subprocess

import pytest

from tools.decomp import sor3_parity as run
from tools.decomp.sor3_brief import brief
from tools.decomp.sor3_m42 import REPO
from tools.decomp.sor3_rows import want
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
        (tmp / "all").write_bytes(rom.ljust(0x300000, b"\0") + b"\xff" * 4096)
        wram = bytearray(0x10000)
        caller = 0x1800 if row == 0x1120 else 0x1804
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
    return {"insns": insns, "jumps": dict.fromkeys(VALUE, jumps)}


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


def test_directives() -> None:
    spec = run.read_spec(
        "/*\n * @returns D0.w Z\n * @try from 01BCD2 D0.w=0..4/2 x4\n"
        " * @unreached 001000-001004 dead\n * @mutant a => b\n"
        " * @mutant c =>\n * @faults 015D88 no slot\n */"
    )
    assert spec.returns == ["D0.w", "Z"]
    assert spec.tries == [("01BCD2", "D0.w=0..4/2 x4")]
    assert spec.mutants == [("a", "b"), ("c", "")]
    assert spec.options == ["--faults", "015D88"]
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


def test_brief_shows_each_editions_number() -> None:
    row = {**facts(), "at": dict.fromkeys(VALUE, ROW)}
    lines = list(brief(row, {ed: cartridge(ed) for ed in VALUE}))
    values = [x for x in lines if "00100E" in x and "jumps" not in x]
    assert [x.split()[0] for x in values] == ["us", "jp", "eu"]
    assert all(f"v = ${n:X}" in x for x, n in zip(values, VALUE.values(), strict=True))
    assert sum("001016" in x and "jumps" not in x for x in lines) == 1
