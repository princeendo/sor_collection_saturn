"""M2.2a enumeration and parity tools on synthetic data (no cartridge)."""

from __future__ import annotations

import hashlib
import json
import shutil
import struct
import subprocess
from pathlib import Path

import pytest

from tools.decomp import batches, callgraph, parity, sor2_m22b, verify_coverage
from tools.decomp.m68k_decode import (
    KIND_BRANCH,
    KIND_CALL,
    KIND_JUMP,
    KIND_PLAIN,
    KIND_RETURN,
    decode,
)
from tools.saturn import pad_script

REPO = Path(__file__).resolve().parents[2]


def words(*ws: int) -> bytes:
    return b"".join(struct.pack(">H", w) for w in ws)


# ----------------------------------------------------------------- decoder
@pytest.mark.parametrize(
    ("code", "length", "kind", "target"),
    [
        (words(0x4E71), 2, KIND_PLAIN, None),  # NOP
        (words(0x4E75), 2, KIND_RETURN, None),  # RTS
        (words(0x4E73), 2, KIND_RETURN, None),  # RTE
        (words(0x6100, 0x0010), 4, KIND_CALL, 0x112),  # BSR.W
        (words(0x60FE), 2, KIND_JUMP, 0x100),  # BRA.S to itself
        (words(0x6604), 2, KIND_BRANCH, 0x106),  # BNE.S
        (words(0x51C8, 0xFFFC), 4, KIND_BRANCH, 0xFE),  # DBF
        (words(0x4EB9, 0x0000, 0x1234), 6, KIND_CALL, 0x1234),  # JSR abs.L
        (words(0x4EF8, 0x0400), 4, KIND_JUMP, 0x400),  # JMP abs.W
        (words(0x4ED0), 2, KIND_JUMP, None),  # JMP (A0)
        (words(0x027C, 0xF8FF), 4, KIND_PLAIN, None),  # ANDI #,SR
        (words(0x4E66), 2, KIND_PLAIN, None),  # MOVE A6,USP
        (words(0x48E7, 0xFFFE), 4, KIND_PLAIN, None),  # MOVEM.L regs,-(A7)
        (words(0x4CDF, 0x7FFF), 4, KIND_PLAIN, None),  # MOVEM.L (A7)+,regs
        (words(0x0188, 0x0010), 4, KIND_PLAIN, None),  # MOVEP
        (
            words(0x23FC, 0x7F00, 0x0003, 0x00C0, 0x0004),
            10,
            KIND_PLAIN,
            None,
        ),  # MOVE.L #,abs.L
    ],
)
def test_decode_length_and_flow(
    code: bytes, length: int, kind: str, target: int | None
) -> None:
    rom = bytes(0x100) + code + bytes(16)
    insn = decode(rom, 0x100)
    assert insn is not None
    assert (insn.length, insn.kind, insn.target) == (length, kind, target)


@pytest.mark.parametrize(
    "code",
    [
        words(0xA000),  # line A
        words(0xF000),  # line F
        words(0x4AFA),  # unassigned
        words(0x0000, 0xED46),  # ORI.B #imm with a non-zero high byte: data
        words(0x0800, 0x0020),  # BTST #32,D0... legal only up to 31
        words(0x0810, 0x0008),  # BTST #8,(A0): memory bit numbers stop at 7
        words(0x60FF),  # Bcc.L (68020)
    ],
)
def test_decode_rejects_illegal(code: bytes) -> None:
    assert decode(bytes(0x100) + code + bytes(16), 0x100) is None


def test_decode_reports_address_operands() -> None:
    rom = (
        bytes(0x100) + words(0x41FA, 0x0100) + words(0x2F3C, 0x0001, 0x2345) + bytes(16)
    )
    first, second = decode(rom, 0x100), decode(rom, 0x104)
    assert first is not None and second is not None
    assert first.addresses == (("pcrel", 0x202),)
    assert second.addresses == (("imm32", 0x12345),)


# --------------------------------------------------------------- call graph
def synthetic_rom() -> bytes:
    """Reset at $200 calls $300 (BSR) and dispatches through a pointer table
    named by LEA to $400 and $420; $300 jumps through a self-relative word
    table to $340 and $350; a data record (no code names it) points at the
    handler $500 next to the known $420."""
    rom = bytearray(0x1000)
    rom[0:4] = struct.pack(">I", 0x00FFFE00)
    rom[4:8] = struct.pack(">I", 0x200)
    # reset: bsr $300; lea $600(pc),a0; move.w (a7),d0 (index unknown);
    # movea.l (a0,d0.w),a1; jsr (a1); bra.s reset
    rom[0x200 : 0x200 + 18] = words(
        0x6100, 0x00FE, 0x41FA, 0x03FA, 0x3017, 0x2270, 0x0000, 0x4E91, 0x60EE
    )
    # $300: move.w (a7),d0; lea $30A(pc,d0.w),a0; adda.w (a0),a0; jmp (a0)
    rom[0x300:0x308] = words(0x3017, 0x41FB, 0x0006, 0xD0D0)
    rom[0x308:0x30A] = words(0x4ED0)
    rom[0x30A:0x30E] = words(
        0x0036, 0x0044
    )  # table at $30A: $30A+$36=$340, $30C+$44=$350
    rom[0x340:0x342] = words(0x4E75)
    rom[0x350:0x354] = words(0x4E71, 0x4E75)
    rom[0x600:0x608] = struct.pack(">II", 0x400, 0x420)  # pointer table named by LEA
    rom[0x3FE:0x402] = words(0x4E75, 0x4E75)
    rom[0x41E:0x420] = words(0x4E75)
    rom[0x420:0x424] = words(0x4E71, 0x4E75)
    rom[0x4FE:0x500] = words(0x4E75)  # an RTS ends the routine before $500
    rom[0x500:0x504] = words(0x4E71, 0x4E75)
    rom[0x800:0x80C] = struct.pack(
        ">IHHI", 0x420, 0x1234, 0x5678, 0x500
    )  # a data record
    return bytes(rom)


@pytest.mark.parametrize("game", ["sor2", "test"])  # its rules; the strict ones
def test_callgraph_finds_calls_tables_and_records(game: str) -> None:
    g = callgraph.Graph(synthetic_rom(), game)
    g.build()
    found = {r: g.routines[r].how for r in g.routines}
    assert found[0x200] == "vector"
    assert found[0x300] == "call"
    assert {0x400, 0x420} <= set(found)
    assert {0x340, 0x350} <= set(g.code)  # cases of the self-relative table
    assert found.get(0x500) == "record-pointer"
    m = g.manifest()
    starts = verify_coverage.instruction_starts(m)
    assert {0x200, 0x204, 0x300, 0x340, 0x350, 0x400, 0x420, 0x500} <= set(starts)


def jump_table_rom() -> bytes:
    """Reset at $200 calls three dispatchers:

    - $300 jumps through a table picked from a table (two indexed reads of
      self-relative word tables, as SoR2's stage x area dispatch at
      $009382): $400 -> $410 / $420; $410 -> $500, $520; $420 -> $540;
    - $380 jumps through one inline self-relative table (a switch on an
      object's move index): $38A -> $3A0, $3A4;
    - $3C0 jumps through a longword table read by MOVEA.L d8(PC,Xn): $3C8
      -> $3E0, $3F0 (each after an RTS).

    Unused bytes are $FF (line F: not code), so no sweep finds more."""
    rom = bytearray(b"\xff" * 0x1000)
    rom[0:4] = struct.pack(">I", 0x00FFFE00)
    rom[4:8] = struct.pack(">I", 0x200)
    # bsr $300; bsr $380; bsr $3C0; bra.s reset
    rom[0x200:0x20E] = words(0x6100, 0x00FE, 0x6100, 0x017A, 0x6100, 0x01B6, 0x60F2)
    # $300: lea $400(pc),a0; move.w (a7),d0; lea 0(a0,d0.w),a0; adda.w (a0),a0;
    #       move.w (a7),d0; lea 0(a0,d0.w),a0; adda.w (a0),a0; jmp (a0)
    rom[0x300:0x316] = words(
        0x41FA,
        0x00FE,
        0x3017,
        0x41F0,
        0x0000,
        0xD0D0,
        0x3017,
        0x41F0,
        0x0000,
        0xD0D0,
        0x4ED0,
    )
    rom[0x400:0x404] = words(0x0010, 0x001E)  # $400 -> $410, $402 -> $420
    rom[0x410:0x414] = words(0x00F0, 0x010E)  # $410 -> $500, $412 -> $520
    rom[0x420:0x422] = words(0x0120)  # $420 -> $540
    rom[0x500:0x504] = words(0x4E71, 0x4E75)
    rom[0x520:0x522] = words(0x4E75)
    rom[0x540:0x544] = words(0x4E71, 0x4E75)
    # $380: move.w (a7),d0; lea $38A(pc,d0.w),a0; adda.w (a0),a0; jmp (a0)
    rom[0x380:0x38A] = words(0x3017, 0x41FB, 0x0006, 0xD0D0, 0x4ED0)
    rom[0x38A:0x38E] = words(0x0016, 0x0018)  # $38A -> $3A0, $38C -> $3A4
    rom[0x3A0:0x3A6] = words(0x4E71, 0x4E75, 0x4E75)
    # $3C0: move.w (a7),d0; movea.l $3C8(pc,d0.w),a0; jmp (a0)
    rom[0x3C0:0x3C8] = words(0x3017, 0x207B, 0x0004, 0x4ED0)
    rom[0x3C8:0x3D0] = struct.pack(">II", 0x3E0, 0x3F0)
    rom[0x3DE:0x3E2] = words(0x4E75, 0x4E75)
    rom[0x3EE:0x3F2] = words(0x4E75, 0x4E75)
    return bytes(rom)


@pytest.mark.parametrize("game", ["sor2", "test"])  # its rules; the strict ones
def test_callgraph_roots_jump_table_handlers(game: str) -> None:
    g = callgraph.Graph(jump_table_rom(), game)
    g.build()
    found = {r: g.routines[r].how for r in g.routines}
    # A table picked from a table, and a longword table: each target is a
    # routine of its own, its caller the JMP.
    for handler, site in (
        (0x500, 0x314),
        (0x520, 0x314),
        (0x540, 0x314),
        (0x3E0, 0x3C6),
        (0x3F0, 0x3C6),
    ):
        assert found.get(handler) == "jump-table", hex(handler)
        assert g.routines[handler].callers == {site}
    # The jumping routines end at their JMP.
    assert max(g.routines[0x300].insns) == 0x314
    assert max(g.routines[0x3C0].insns) == 0x3C6
    assert 0x500 not in g.routines[0x300].insns
    # One inline table: its cases stay code of the switch, not routines.
    assert {0x3A0, 0x3A2} <= g.routines[0x380].insns
    assert 0x3A0 not in g.routines and 0x3A4 not in g.routines
    # The manifest names the new roots and the tables.
    m = g.manifest()
    rows = {r["start"]: r for r in m["routines"]}
    assert rows["000500"]["how"] == "jump-table" and rows["000500"]["callers"] == [
        "000314"
    ]
    assert m["by_how"]["jump-table"] == 5
    tables = {t["base"]: t for t in m["tables"]}
    assert tables["000314"]["kind"] == "tracked"
    assert tables["000314"]["entries"] == ["000500", "000520", "000540"]
    assert tables["0003C8"]["kind"] == "ptr32"


def test_verify_coverage_counts_jump_table_handlers(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    """A tag on a jump-table handler names a manifest entry; an untagged
    handler is open even when its dispatcher is lifted."""
    g = callgraph.Graph(jump_table_rom(), "test")
    g.build()
    manifest = tmp_path / "m.json"
    manifest.write_text(json.dumps(g.manifest()))
    src = tmp_path / "src"
    src.mkdir()
    lifted = [0x200, 0x300, 0x380, 0x3C0, 0x500, 0x520, 0x3E0, 0x3F0]
    (src / "a.c").write_text("".join(f"/* @routine ${a:06X} */\n" for a in lifted))
    base = [
        "static",
        str(manifest),
        "--src",
        str(src),
        "--targets",
        str(tmp_path / "none.targets"),
    ]
    (tmp_path / "none.targets").write_text("")
    assert verify_coverage.main(base) == 1
    out = capsys.readouterr().out
    assert "open (1): $000540" in out
    assert "tags naming no manifest entry" not in out
    (src / "b.c").write_text("/* @routine $000540 */\n")
    assert verify_coverage.main(base) == 0


def test_verify_coverage_dynamic_and_static(tmp_path: Path) -> None:
    g = callgraph.Graph(synthetic_rom(), "test")
    g.build()
    manifest = tmp_path / "m.json"
    manifest.write_text(json.dumps(g.manifest()))
    good = tmp_path / "good.first"
    good.write_text("000200 1\n000300 1\n000340 2\n")
    assert verify_coverage.main(["dynamic", str(manifest), str(good)]) == 0
    bad = tmp_path / "bad.first"
    bad.write_text("000202 1\n")  # inside an instruction
    assert verify_coverage.main(["dynamic", str(manifest), str(bad)]) == 1
    src = tmp_path / "src"
    src.mkdir()
    assert verify_coverage.main(["static", str(manifest), "--src", str(src)]) == 1
    tags = "".join(f"/* @routine ${r:06X} */\n" for r in g.routines)
    (src / "all.c").write_text(tags)
    assert verify_coverage.main(["static", str(manifest), "--src", str(src)]) == 0


def coverage_fixture(tmp_path: Path) -> tuple[Path, Path, Path, Path]:
    """A synthetic manifest, triage TSV, route targets and source folder.

    $100 (called, $100-$108) holds the pointer entries $104, $106 and $108;
    $200 (called) holds $202; $300/$310/$320 are triage classes a/b/c and
    $106 class e; $108 is the target of an indirect jump from $200 (a
    dispatched handler, never inner); $500 is @inside, $600 @stub;
    $040000 is in the sound driver."""

    def r(start: str, how: str, lens: str) -> dict[str, object]:
        return {"start": start, "how": how, "ranges": [[start, start, lens]]}

    routines = [
        r("000100", "call", "11111"),
        r("000104", "pointer", "111"),
        r("000106", "pointer", "11"),
        r("000108", "pointer", "1"),
        r("000200", "call", "11"),
        r("000202", "pointer", "1"),
        r("000300", "record-pointer", "1"),
        r("000310", "pointer", "1"),
        r("000320", "call", "1"),
        r("000500", "call", "1"),
        r("000600", "call", "1"),
        r("040000", "call", "1"),
    ]
    manifest = tmp_path / "scope" / "m.json"
    manifest.parent.mkdir()
    manifest.write_text(json.dumps({"game": "test", "routines": routines}))
    (manifest.parent / "route.targets").write_text("000108 000200 3\n")
    triage = tmp_path / "triage.tsv"
    triage.write_text(
        "entry\tclass\treason\n$000300\ta\tdata\n$000310\tb\tdead\n"
        "$000320\tc\tJapan\n$000106\te\tstate $28\n"
    )
    src = tmp_path / "src"
    src.mkdir()
    (src / "a.c").write_text(
        "/* @routine $000100 */\n/* @inside $000500 */\n/* @stub $000600 vblank */\n"
    )
    return manifest, triage, src, manifest.parent / "route.targets"


def test_verify_coverage_buckets_every_entry(tmp_path: Path) -> None:
    manifest, triage, src, targets = coverage_fixture(tmp_path)
    m = json.loads(manifest.read_text())
    tags = verify_coverage.scan_tags([src])
    pairs = sor2_m22b.read_targets(targets)
    inner = sor2_m22b.inner_entries(
        m["routines"], sor2_m22b.dispatch_targets(m["routines"], pairs)
    )
    got = verify_coverage.classify(
        m, tags, inner, verify_coverage.read_triage(triage), 0x040000
    )
    assert got == {
        0x100: "lifted",
        0x104: "inner",
        0x106: "open",
        0x108: "open",
        0x200: "open",
        0x202: "open",
        0x300: "not code",
        0x310: "unreachable",
        0x320: "Japan only",
        0x500: "lifted",
        0x600: "stub",
        0x40000: "sound",
    }
    # Lifting $200 makes $202 inner (its holder now counts); $106 (class e)
    # and $108 (dispatched) stay open until lifted themselves.
    tags[0x200] = [("routine", "b.c")]
    got = verify_coverage.classify(
        m, tags, inner, verify_coverage.read_triage(triage), 0x040000
    )
    assert got[0x202] == "inner" and got[0x106] == "open" and got[0x108] == "open"
    # A driver entry triaged s is deferred with the driver; one of class e is not.
    for cls, want in (("s", "sound"), ("e", "open")):
        got = verify_coverage.classify(m, tags, inner, {0x40000: cls}, 0x040000)
        assert got[0x40000] == want


def test_verify_coverage_static_gate(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    manifest, triage, src, _ = coverage_fixture(tmp_path)
    base = [
        "static",
        str(manifest),
        "--src",
        str(src),
        "--triage",
        str(triage),
        "--sound-base",
        "040000",
    ]
    assert verify_coverage.main([*base, "--defer-sound"]) == 1
    out = capsys.readouterr().out
    assert "open (4): $000106(e) $000108 $000200 $000202" in out
    assert (
        "12 entries; lifted 2, stub 1, sound 1, inner 1, not code 1, unreachable 1, "
        "Japan only 1, open 4" in out
    )
    assert verify_coverage.main([*base, "--defer-sound", "--allow-unported"]) == 0
    (src / "b.c").write_text(
        "/* @routine $000106 */ /* @routine $000108 */ /* @routine $000200 */\n"
        "/* @routine $000999 */\n"
    )
    assert verify_coverage.main(base) == 1  # the sound entry, not deferred
    assert "fails without --defer-sound" in capsys.readouterr().out
    assert verify_coverage.main([*base, "--defer-sound"]) == 0
    out = capsys.readouterr().out
    assert "open 0" in out and "open (" not in out
    assert "tags naming no manifest entry (1): $000999" in out
    (src / "c.c").write_text("/* @routine $000100 */\n")  # a second owner for $100
    assert verify_coverage.main([*base, "--defer-sound"]) == 1
    assert "@routine $000100 in more than one place" in capsys.readouterr().out


# ------------------------------------------ V12: gameplay ownership (static)
OWN_DISPATCH = """\
/* @routine $000100: the dispatcher; its JMP at $000108 reaches $000200, $000220. */
static void run(uint32_t h) {
    switch (h) {
    case 0x000200u: a(); break;
    case 0x000220u: b(); break;
    default: test_outside_slice(h); break; /* "test_outside_slice(x)" */
    }
}
"""
OWN_HANDLERS = """\
/* @routine $000200 */
void a(void) {}
/* @routine $000220 */
void b(void) {}
"""
OWN_HEAD = "file\tfunction\tcall\ttarget\thow_reached\tclass\tevidence\n"
OWN_ROW = "disp.c\trun\th\t-\tindex past the table\toob-guard\tno write reaches 2\n"
CapOut = pytest.CaptureFixture[str]


def own_row(target: str, cls: str, evidence: str, call: str = "h") -> str:
    return f"disp.c\trun\t{call}\t{target}\tslot\t{cls}\t{evidence}\n"


def ownership_fixture(tmp_path: Path) -> list[str]:
    """A manifest whose dispatcher $000100 jumps (at $000108) to the
    handlers $000200 and $000220, all lifted; one outside_slice call with
    its ledger row; one tag ($000999) outside the manifest, allowlisted.
    Returns the static command line, which exits 0."""

    def r(start: str, lens: str) -> dict[str, object]:
        return {"start": start, "how": "call", "ranges": [[start, start, lens]]}

    scope = tmp_path / "scope"
    scope.mkdir()
    manifest = scope / "m.json"
    routines = [
        r("000100", "11111"),
        r("000200", "1"),
        r("000220", "1"),
        r("000240", "1"),
    ]
    manifest.write_text(json.dumps({"game": "test", "routines": routines}))
    (scope / "route.targets").write_text("000200 000108 5\n000220 000108 6\n")
    src = tmp_path / "src"
    src.mkdir()
    (src / "disp.c").write_text(OWN_DISPATCH)
    (src / "handlers.c").write_text(
        OWN_HANDLERS + "/* @routine $000240 */\nvoid c(void) {}\n"
        "/* @inside $000999 a branch target */\n"
    )
    (tmp_path / "sites.tsv").write_text(OWN_HEAD + OWN_ROW)
    (tmp_path / "allow.tsv").write_text(
        "address\treason\n$000999\ta branch target inside $000240\n"
    )
    return [
        "static",
        str(manifest),
        "--src",
        str(src),
        "--sites",
        str(tmp_path / "sites.tsv"),
        "--tags-allow",
        str(tmp_path / "allow.tsv"),
    ]


def test_ownership_passes(tmp_path: Path, capsys: CapOut) -> None:
    base = ownership_fixture(tmp_path)
    assert verify_coverage.main(base) == 0
    out = capsys.readouterr().out
    assert "outside_slice: 1 calls, 1 ledger rows (oob-guard 1)" in out
    assert "FAIL" not in out


def test_ownership_rejects_missing_owner(tmp_path: Path, capsys: CapOut) -> None:
    base = ownership_fixture(tmp_path)
    handlers = tmp_path / "src" / "handlers.c"
    handlers.write_text(OWN_HANDLERS + "/* @inside $000999 */\n")
    assert verify_coverage.main(base) == 1
    assert "open (1): $000240" in capsys.readouterr().out


def test_ownership_rejects_duplicate_routine(tmp_path: Path, capsys: CapOut) -> None:
    base = ownership_fixture(tmp_path)
    (tmp_path / "src" / "again.c").write_text("/* @routine $000200 */\n")
    assert verify_coverage.main(base) == 1
    assert "@routine $000200 in more than one place" in capsys.readouterr().out


def test_ownership_rejects_stray_tag(tmp_path: Path, capsys: CapOut) -> None:
    base = ownership_fixture(tmp_path)
    (tmp_path / "src" / "stray.c").write_text("/* @routine $000777 */\n")
    assert verify_coverage.main(base) == 1
    assert (
        "FAIL stray tag $000777: names no manifest entry and is not in allow.tsv"
        in capsys.readouterr().out
    )
    # Listed with no reason still fails; a row for a tag that is gone fails
    # too, and --allow-unported does not hide either.
    (tmp_path / "allow.tsv").write_text(
        "address\treason\n$000999\tbranch\n$000777\t\n$000555\told\n"
    )
    assert verify_coverage.main([*base, "--allow-unported"]) == 1
    out = capsys.readouterr().out
    assert "FAIL stray tag $000777: no reason in allow.tsv" in out
    assert "FAIL tags allowlist $000555: no longer a tag outside the manifest" in out


def test_ownership_rejects_unledgered_call(tmp_path: Path, capsys: CapOut) -> None:
    base = ownership_fixture(tmp_path)
    (tmp_path / "src" / "more.c").write_text(
        "void d(void) {\n    if (x) test_outside_slice(0x000300u);\n}\n"
    )
    assert verify_coverage.main(base) == 1
    assert (
        "FAIL outside_slice call with no ledger row: more.c:2 in d(0x000300u)"
        in capsys.readouterr().out
    )
    # A ledger row whose call is gone also fails.
    (tmp_path / "src" / "more.c").unlink()
    gone = own_row("-", "unreachable", "was here", call="h#2")
    (tmp_path / "sites.tsv").write_text(OWN_HEAD + OWN_ROW + gone)
    assert verify_coverage.main(base) == 1
    assert (
        "ledger row for a call that no longer exists: disp.c in run(h#2)"
        in capsys.readouterr().out
    )
    # A row for a dispatcher with no call ("-") needs only its function.
    for fn, code in (("run", 0), ("gone", 1)):
        row = own_row("$000220", "has-case", "case 1", call="-").replace("run", fn)
        (tmp_path / "sites.tsv").write_text(OWN_HEAD + OWN_ROW + row)
        assert verify_coverage.main(base) == code, fn
    assert (
        "ledger row for a function that no longer exists: disp.c gone"
        in capsys.readouterr().out
    )


def test_ownership_rejects_table_target_without_case(
    tmp_path: Path, capsys: CapOut
) -> None:
    base = ownership_fixture(tmp_path)
    targets = tmp_path / "scope" / "route.targets"
    targets.write_text("000200 000108 5\n000240 000108 9\n")
    assert verify_coverage.main(base) == 1
    assert (
        "FAIL jump $000108 target $000240: no case in disp.c "
        "and no has-case ledger row" in capsys.readouterr().out
    )
    # A row in another file answers it only when it names the jump.
    for jump, code in (("$000108", 0), ("$00010A", 1)):
        row = own_row("$000240", "has-case", "case 2", call="-")
        row = row.replace("disp.c\trun", "handlers.c\tc").replace(
            "slot", f"jump {jump}"
        )
        (tmp_path / "sites.tsv").write_text(OWN_HEAD + OWN_ROW + row)
        assert verify_coverage.main(base) == code, jump
    # An index switch: a has-case ledger row in the dispatcher's file answers it.
    row = own_row("$000240", "has-case", "case 2 in run")
    (tmp_path / "sites.tsv").write_text(OWN_HEAD + OWN_ROW + row)
    assert verify_coverage.main(base) == 0


@pytest.mark.parametrize(
    ("jump", "code"), [("4EBA", 0), ("4EFA", 0), ("4EFB", 1), ("4ED0", 1)]
)
def test_a_fixed_jump_needs_no_case(tmp_path: Path, jump: str, code: int) -> None:
    base = ownership_fixture(tmp_path)
    (tmp_path / "scope" / "route.targets").write_text("000240 000108 9\n")
    rom = bytes(0x108) + bytes.fromhex(jump) + bytes(2)
    (tmp_path / "rom.bin").write_bytes(rom)
    manifest = tmp_path / "scope" / "m.json"
    m = json.loads(manifest.read_text())
    m["rom_sha256"] = hashlib.sha256(rom).hexdigest()
    manifest.write_text(json.dumps(m))
    with_rom = [*base, "--rom", str(tmp_path / "rom.bin")]
    assert verify_coverage.main(base) == 1  # without the cartridge every pair counts
    assert verify_coverage.main(with_rom) == code
    (tmp_path / "rom.bin").write_bytes(rom + b"x")
    with pytest.raises(SystemExit, match="not the manifest's cartridge"):
        verify_coverage.main(with_rom)


@pytest.mark.parametrize(("vblank", "code"), [(0x240, 0), (0x242, 1)])
def test_an_interrupt_after_a_jump_is_no_target(
    tmp_path: Path, vblank: int, code: int
) -> None:
    base = ownership_fixture(tmp_path)
    (tmp_path / "scope" / "route.targets").write_text("000240 000108 9\n")
    rom = bytes(0x78) + vblank.to_bytes(4) + bytes(0x90)
    (tmp_path / "rom.bin").write_bytes(rom)
    manifest = tmp_path / "scope" / "m.json"
    m = json.loads(manifest.read_text())
    m["rom_sha256"] = hashlib.sha256(rom).hexdigest()
    manifest.write_text(json.dumps(m))
    assert verify_coverage.main([*base, "--rom", str(tmp_path / "rom.bin")]) == code


def test_ownership_rejects_bad_and_stale_rows(tmp_path: Path, capsys: CapOut) -> None:
    base = ownership_fixture(tmp_path)
    cases = [
        (
            own_row("$000300", "to-lift", "no case yet"),
            "FAIL to-lift (reachable, no case): disp.c run(h) target $000300",
        ),
        (own_row("$000300", "maybe", "unsure"), "FAIL ledger class 'maybe' not one of"),
        (own_row("$000300", "unreachable", ""), "FAIL ledger row with no evidence"),
        (
            own_row("$000220", "unreachable", "no writer"),
            "FAIL stale ledger row: target $000220 has a case in disp.c",
        ),
        (
            own_row("$000240", "unreachable", "no writer"),
            "FAIL stale ledger row: target $000240 is lifted (handlers.c)",
        ),
    ]
    for row, want in cases:
        (tmp_path / "sites.tsv").write_text(OWN_HEAD + OWN_ROW + row)
        assert verify_coverage.main(base) == 1, row
        assert want in capsys.readouterr().out, row
    # A lifted target unreachable through this table passes once the
    # evidence names the file that lifts it.
    row = own_row("$000240", "unreachable", "no writer; lifted as code in handlers.c")
    (tmp_path / "sites.tsv").write_text(OWN_HEAD + OWN_ROW + row)
    assert verify_coverage.main(base) == 0


def test_ownership_off_without_ledger(tmp_path: Path, capsys: CapOut) -> None:
    """A game with no ledger or allowlist (SoR1/SoR3 today) keeps the old
    check: stray tags and calls are listed, not failed."""
    base = ownership_fixture(tmp_path)[:4]
    (tmp_path / "src" / "more.c").write_text(
        "void d(void) { test_outside_slice(1u); }\n/* @routine $000777 */\n"
    )
    assert verify_coverage.main(base) == 0
    out = capsys.readouterr().out
    assert "tags naming no manifest entry (2): $000777, $000999" in out
    assert "FAIL" not in out


def test_outside_slice_sites_keyed_by_function_and_argument(tmp_path: Path) -> None:
    (tmp_path / "a.c").write_text(
        '#include "x.h"\nstatic const uint32_t t[] = { 1u, 2u };\n'
        "void test_outside_slice(uint32_t pc);\n"
        "/* void fake(void) { test_outside_slice(9u); } */\n"
        "static void f(int i) {\n"
        '    const char *s = "test_outside_slice(8u)";\n'
        "    if (i) { test_outside_slice(0x10u + 4u *\n        i); }\n"
        "    else test_outside_slice(0x10u + 4u * i);\n}\n"
        "int g(void) { test_outside_slice(sor2_be16(x)); return 0; }\n"
    )
    sites = verify_coverage.outside_slice_sites([tmp_path], "test")
    assert [(s.function, s.call, s.line) for s in sites] == [
        ("f", "0x10u + 4u * i", 7),
        ("f", "0x10u + 4u * i#2", 9),
        ("g", "sor2_be16(x)", 11),
    ]


def test_batches_by_first_context(tmp_path: Path) -> None:
    g = callgraph.Graph(synthetic_rom(), "test")
    g.build()
    manifest = g.manifest()

    def ctx(mode: int, stage: int) -> str:
        return f"1 {'00' * 24} 0 0 0 80 {mode:02X} 00 {stage:02X} 00 00\n"

    (tmp_path / "1p-a.first").write_text("000200 1\n000300 1\n")
    (tmp_path / "1p-a.ctx").write_text(ctx(0x14, 2))
    (tmp_path / "2p-b.first").write_text("000400 1\n")
    (tmp_path / "2p-b.ctx").write_text(ctx(0x14, 0))
    result = batches.batches(manifest, tmp_path)
    by_name = {b["name"]: b["starts"] for b in result["batches"]}
    assert "000200" in by_name["stage 2"]
    assert by_name["two-player only"] == ["000400"]
    assert any(name.startswith("static only") for name in by_name)


# ------------------------------------------------------------------ parity
def test_parity_helpers(tmp_path: Path) -> None:
    script = tmp_path / "s.txt"
    script.write_text("# x\n10:R/S 5:-  # y\n3:B/L\n")
    assert parity.strip_p2(script, tmp_path / "o.txt").read_text().split() == [
        "10:R",
        "5:-",
        "3:B",
    ]
    assert parity.first_difference(["a", "b", "c"], ["a", "b", "c"]) is None
    assert parity.first_difference(["a", "b", "c"], ["a", "x", "c"]) == 2
    assert parity.first_difference(["a", "b"], ["a", "b", "c"]) == 3


def test_saturn_pad_script_reads_route_files() -> None:
    lines = pad_script.parse("300:- 12:S  # boot\n6:R/L\n")
    assert [(x.ticks, x.p1, x.p2) for x in lines] == [
        (300, "", ""),
        (12, "S", ""),
        (6, "R", "L"),
    ]
    for path in (REPO / "tests" / "parity" / "scripts").glob("*.txt"):
        assert pad_script.total_ticks(pad_script.parse(path.read_text())) == 3150


def test_join_scripts_differ_only_in_player_2() -> None:
    d = REPO / "tests" / "parity" / "scripts"
    join = pad_script.parse((d / "sor2_p2_join.txt").read_text())
    idle = pad_script.parse((d / "sor2_p2_idle.txt").read_text())
    assert [(x.ticks, x.p1) for x in join] == [(x.ticks, x.p1) for x in idle]
    assert all(x.p2 == "" for x in idle)
    ticks = 0
    for x in join:
        if x.p2:
            assert ticks + 1 == parity.JOIN_TICK
            break
        ticks += x.ticks


def test_c_pad_script_parser(tmp_path: Path) -> None:
    cc = shutil.which("clang") or shutil.which("cc")
    if cc is None:
        pytest.skip("C compiler not available")
    exe = tmp_path / "test_pad_script"
    subprocess.run(
        [
            cc,
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-O2",
            f"-I{REPO / 'tools' / 'host_ref' / 'mdrt'}",
            str(REPO / "tests" / "c" / "test_pad_script.c"),
            "-o",
            str(exe),
        ],
        check=True,
    )
    run = subprocess.run(
        [str(exe), str(tmp_path / "script.txt")], capture_output=True, text=True
    )
    assert run.returncode == 0, run.stderr


def test_callgraph_sor1_skips_header_region() -> None:
    rom = bytearray(0x400)
    # Reset vector points to $000200; place a bogus NOP inside $000100..$0001FF.
    struct.pack_into(">II", rom, 0, 0xFFFFFE, 0x000200)
    struct.pack_into(">H", rom, 0x0100, 0x4E71)
    # At $000200: BSR.S $000100 (into header DATA_REGION) then RTS.
    struct.pack_into(">HH", rom, 0x0200, 0x6100, 0xFEFE)
    struct.pack_into(">H", rom, 0x0204, 0x4E75)
    g = callgraph.Graph(bytes(rom), "sor1")
    g.build()
    m = g.manifest()
    assert m["game"] == "sor1"
    starts = {r["start"] for r in m["routines"]}
    assert "000200" in starts
    assert "000100" not in starts


def test_verify_coverage_sor1_outside_slice_and_tags(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    monkeypatch.delitem(verify_coverage.SITES, "sor1")
    monkeypatch.delitem(verify_coverage.TAGS_ALLOW, "sor1")
    src = tmp_path / "src" / "sor1" / "game"
    src.mkdir(parents=True)
    (src / "sor1_main.c").write_text(
        "/* @routine $000200 */\n"
        "void sor1_main(void) {\n"
        "    sor1_outside_slice(0x000300u);\n"
        "}\n"
    )
    manifest = {
        "game": "sor1",
        "routines": [
            {
                "start": "000200",
                "end": "000202",
                "how": "vector",
                "insns": 1,
                "ranges": [["000200", "000202", [2]]],
                "callers": [],
                "jump_tables": [],
                "dynamic_sites": [],
            }
        ],
    }
    manifest_path = tmp_path / "sor1_manifest.json"
    manifest_path.write_text(json.dumps(manifest))
    tags = verify_coverage.scan_tags([src])
    assert tags[0x000200][0][0] == "routine"
    sites = verify_coverage.outside_slice_sites([src], "sor1")
    assert [(s.file, s.function, s.call) for s in sites] == [
        ("sor1_main.c", "sor1_main", "0x000300u")
    ]
    assert verify_coverage.outside_slice_sites([src], "sor2") == []
    # Without a sites ledger, the tagged routine alone passes static coverage.
    assert verify_coverage.main(["static", str(manifest_path), "--src", str(src)]) == 0
    # With an empty sites ledger, the unrecorded sor1_outside_slice call fails.
    ledger = tmp_path / "sites.tsv"
    ledger.write_text("\t".join(verify_coverage.SITE_COLUMNS) + "\n")
    assert (
        verify_coverage.main(
            ["static", str(manifest_path), "--src", str(src), "--sites", str(ledger)]
        )
        == 1
    )


def _sor1_graph(*chunks: tuple[int, str]) -> callgraph.Graph:
    """A 128 KiB image whose reset vector is $000200, with `chunks` of hex."""
    rom = bytearray(0x20000)
    rom[4:8] = (0x200).to_bytes(4, "big")
    for at, text in chunks:
        code = bytes.fromhex(text)
        rom[at : at + len(code)] = code
    g = callgraph.Graph(bytes(rom), "sor1")
    g.build()
    return g


def _reached(g: callgraph.Graph) -> set[int]:
    return {pc for r in g.routines.values() for pc in r.insns}


def test_word_table_through_a_base_register() -> None:
    # LEA t(PC),A1; MOVE.W (A1,D0.W),D0; JMP (A1,D0.W); t: +4, +8
    g = _sor1_graph((0x200, "43FA000A 30310000 4EF10000 0004 0008 7001 4E75 7002 4E75"))
    assert {0x210, 0x214} <= g.routines[0x200].insns  # case arms of the JMP


def test_word_table_passed_to_a_shared_dispatcher() -> None:
    # Two callers pass different address tables in A1 to the dispatcher at $400:
    # MOVEQ #0,D0; MOVE.W (A1,D0.W),D0; MOVEA.L D0,A1; JMP (A1)
    g = _sor1_graph(
        (0x200, "43F80300 4EB80400 43F80310 4EB80400 4E75"),
        (0x300, "0500 0508"),
        (0x310, "4E75 0510"),  # slot 0 unused
        (0x400, "7000 30310000 2240 4ED1"),
        (0x500, "7001 4E75"),
        (0x508, "7002 4E75"),
        (0x510, "7003 4E75"),
    )
    assert {0x500, 0x508, 0x510} <= _reached(g)


def test_word_table_goes_on_past_an_unused_slot() -> None:
    # MOVEQ #0,D0; MOVE.W (A1,D0.W),D0; MOVEA.L D0,A1; JMP (A1); slot 1 is 0.
    g = _sor1_graph(
        (0x200, "43F80300 7000 30310000 2240 4ED1"),
        (0x300, "0500 0000 0508"),
        (0x500, "7001 4E75"),
        (0x508, "7002 4E75"),
    )
    assert {0x500, 0x508} <= g.routines[0x200].insns


def test_word_table_of_addresses_above_64k() -> None:
    # MOVEQ #1,D0; SWAP D0 before the read: the handlers are at $01xxxx.
    g = _sor1_graph(
        (0x200, "43F80300 7001 4840 30310000 2240 4ED1"),
        (0x300, "2000 2004"),
        (0x12000, "7001 4E75 7002 4E75"),
    )
    assert {0x12000, 0x12004} <= _reached(g)


@pytest.mark.parametrize(
    "tag",
    [
        "000100",
        "$100",
        " $000100",
        "$00010G",
        "JP 000100",
        "JP $100",
        "JP  $000100",
        "jp $000100",
        "JP$000100",
    ],
)
def test_a_malformed_tag_stops_the_scan(tmp_path: Path, tag: str) -> None:
    (tmp_path / "a.c").write_text(f"/* @routine {tag} */\n")
    with pytest.raises(SystemExit, match="malformed tag"):
        verify_coverage.scan_tags([tmp_path])


def test_a_tag_belongs_to_one_edition(tmp_path: Path) -> None:
    (tmp_path / "a.c").write_text(
        "/* @routine $000100, @routine JP $000180; @inside JP $00018A */\n"
    )
    assert set(verify_coverage.scan_tags([tmp_path])) == {0x100}
    japan = verify_coverage.scan_tags([tmp_path], japan=True)
    assert {e: k for e, [(k, _)] in japan.items()} == {
        0x180: "routine",
        0x18A: "inside",
    }


def test_a_tag_begins_a_line_of_a_comment(tmp_path: Path) -> None:
    (tmp_path / "a.c").write_text(
        'const char *s = "/* @routine $000100 */ @routine $000102";\n'
        "/* not lifted yet: @routine $000104 */\n"
        "/** Text.\n *\n * @routine $000106\n */\n"
        "// @inside $000108 its other end\nint f(void) { /* @inside $00010A */ }\n"
    )
    assert set(verify_coverage.scan_tags([tmp_path])) == {0x106, 0x108, 0x10A}


def test_coverage_of_japan_needs_a_tag_where_its_code_differs(
    tmp_path: Path, capsys: CapOut
) -> None:
    """The USA's $100, $200 and $300 are Japan's $180, $280 (other code) and $380 (other
    tables); $480 is Japan's alone; $580 nothing reaches; $680 is one with $180."""

    def manifest(name: str, *starts: int) -> str:
        path = tmp_path / name
        routines = [
            {
                "start": f"{s:06X}",
                "how": "call",
                "ranges": [[f"{s:06X}", f"{s + 2:06X}", "1"]],
            }
            for s in starts
        ]
        path.write_text(json.dumps({"game": "test", "routines": routines}))
        return str(path)

    usa = manifest("us.json", 0x100, 0x200, 0x300)
    japan = manifest("jp.json", 0x180, 0x280, 0x380, 0x480, 0x580, 0x680)
    rows = tmp_path / "queue.tsv"
    rows.write_text(
        "entry\tjp\tjoined\tclass\n$000100\t$000180\tJP $000680\tmoved\n"
        "$000200\t$000280\t-\tchanged\n$000300\t$000380\t-\ttables\n"
        "JP $000480\t$000480\t-\tonly\n"
    )
    triage = tmp_path / "triage.tsv"
    triage.write_text("entry\tclass\treason\n$000580\ta\tx\nJP $000580\tb\ty\n")
    src = tmp_path / "src"
    src.mkdir()
    (src / "a.c").write_text("/* @routine $000100 */\n/* @routine $000200 */\n")
    (src / "b.c").write_text("/* @routine $000300 */\n")
    common = ["--src", str(src), "--triage", str(triage), "--map", str(rows)]
    assert verify_coverage.main(["static", usa, *common]) == 0
    assert verify_coverage.main(["static", japan, *common, "--japan"]) == 1
    out = capsys.readouterr().out
    assert "6 entries; lifted 3, " in out and "unreachable 1, " in out
    assert "open (2): $000280 $000480" in out
    assert "(1; Japan's code differs): JP $000280($000200)" in out
    (src / "c.c").write_text("/* @routine JP $000280 @routine JP $000480 */\n")
    assert verify_coverage.main(["static", japan, *common, "--japan"]) == 0
    assert verify_coverage.main(["static", usa, *common]) == 0
    capsys.readouterr()
    (src / "d.c").write_text("/* @routine JP $000480 @routine JP $000482 */\n")
    assert verify_coverage.main(["static", japan, *common, "--japan"]) == 1
    out = capsys.readouterr().out
    assert "tags naming no manifest entry (1): $000482" in out
    assert "@routine $000480 in more than one place" in out


def test_japans_cartridge_is_known_by_its_hash() -> None:
    editions = json.loads(
        (verify_coverage.REPO / "research" / "m4.1b-sor3-editions.json").read_text()
    )["editions"]
    assert {
        n for n, e in editions.items() if e["rom_sha256"] in verify_coverage.JAPANESE
    } == {"jp"}
