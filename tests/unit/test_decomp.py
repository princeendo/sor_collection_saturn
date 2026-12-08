"""M2.2a enumeration and parity tools on synthetic data (no cartridge)."""

from __future__ import annotations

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
        (words(0x23FC, 0x7F00, 0x0003, 0x00C0, 0x0004), 10, KIND_PLAIN, None),  # MOVE.L #,abs.L
    ],
)
def test_decode_length_and_flow(code: bytes, length: int, kind: str, target: int | None) -> None:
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
    rom = bytes(0x100) + words(0x41FA, 0x0100) + words(0x2F3C, 0x0001, 0x2345) + bytes(16)
    assert decode(rom, 0x100).addresses == (("pcrel", 0x202),)
    assert decode(rom, 0x104).addresses == (("imm32", 0x12345),)


# --------------------------------------------------------------- call graph
def synthetic_rom() -> bytes:
    """Reset at $200 calls $300 (BSR) and dispatches through a pointer table
    named by LEA to $400 and $420; $300 jumps through a self-relative word
    table to $340 and $350; a data record (no code names it) points at the
    handler $500 next to the known $420."""
    rom = bytearray(0x1000)
    rom[0:4] = struct.pack(">I", 0x00FFFE00)
    rom[4:8] = struct.pack(">I", 0x200)
    # reset: bsr $300; lea $600(pc),a0; move.w (a7),d0 (index unknown); movea.l (a0,d0.w),a1; jsr (a1); bra.s reset
    rom[0x200:0x200 + 18] = words(0x6100, 0x00FE, 0x41FA, 0x03FA, 0x3017, 0x2270, 0x0000, 0x4E91, 0x60EE)
    # $300: move.w (a7),d0; lea $30A(pc,d0.w),a0; adda.w (a0),a0; jmp (a0)
    rom[0x300:0x308] = words(0x3017, 0x41FB, 0x0006, 0xD0D0)
    rom[0x308:0x30A] = words(0x4ED0)
    rom[0x30A:0x30E] = words(0x0036, 0x0044)  # table at $30A: $30A+$36=$340, $30C+$44=$350
    rom[0x340:0x342] = words(0x4E75)
    rom[0x350:0x354] = words(0x4E71, 0x4E75)
    rom[0x600:0x608] = struct.pack(">II", 0x400, 0x420)  # pointer table named by LEA
    rom[0x3FE:0x402] = words(0x4E75, 0x4E75)
    rom[0x41E:0x420] = words(0x4E75)
    rom[0x420:0x424] = words(0x4E71, 0x4E75)
    rom[0x4FE:0x500] = words(0x4E75)  # an RTS ends the routine before $500
    rom[0x500:0x504] = words(0x4E71, 0x4E75)
    rom[0x800:0x80C] = struct.pack(">IHHI", 0x420, 0x1234, 0x5678, 0x500)  # a data record
    return bytes(rom)


def test_callgraph_finds_calls_tables_and_records() -> None:
    g = callgraph.Graph(synthetic_rom(), "test")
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
    routines = [r("000100", "call", "11111"), r("000104", "pointer", "111"),
                r("000106", "pointer", "11"), r("000108", "pointer", "1"),
                r("000200", "call", "11"), r("000202", "pointer", "1"),
                r("000300", "record-pointer", "1"), r("000310", "pointer", "1"),
                r("000320", "call", "1"), r("000500", "call", "1"), r("000600", "call", "1"),
                r("040000", "call", "1")]
    manifest = tmp_path / "scope" / "m.json"
    manifest.parent.mkdir()
    manifest.write_text(json.dumps({"game": "test", "routines": routines}))
    (manifest.parent / "route.targets").write_text("000108 000200 3\n")
    triage = tmp_path / "triage.tsv"
    triage.write_text("entry\tclass\treason\n$000300\ta\tdata\n$000310\tb\tdead\n"
                      "$000320\tc\tJapan\n$000106\te\tstate $28\n")
    src = tmp_path / "src"
    src.mkdir()
    (src / "a.c").write_text("/* @routine $000100 */\n/* @inside $000500 */\n/* @stub $000600 vblank */\n")
    return manifest, triage, src, manifest.parent / "route.targets"


def test_verify_coverage_buckets_every_entry(tmp_path: Path) -> None:
    manifest, triage, src, targets = coverage_fixture(tmp_path)
    m = json.loads(manifest.read_text())
    tags = verify_coverage.scan_tags([src])
    pairs = sor2_m22b.read_targets(targets)
    inner = sor2_m22b.inner_entries(m["routines"], sor2_m22b.dispatch_targets(m["routines"], pairs))
    got = verify_coverage.classify(m, tags, inner, verify_coverage.read_triage(triage), 0x040000)
    assert got == {0x100: "lifted", 0x104: "inner", 0x106: "open", 0x108: "open",
                   0x200: "open", 0x202: "open", 0x300: "not code", 0x310: "unreachable",
                   0x320: "Japan only", 0x500: "lifted", 0x600: "stub", 0x40000: "sound"}
    # Lifting $200 makes $202 inner (its holder now counts); $106 (class e)
    # and $108 (dispatched) stay open until lifted themselves.
    tags[0x200] = [("routine", "b.c")]
    got = verify_coverage.classify(m, tags, inner, verify_coverage.read_triage(triage), 0x040000)
    assert got[0x202] == "inner" and got[0x106] == "open" and got[0x108] == "open"


def test_verify_coverage_static_gate(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    manifest, triage, src, _ = coverage_fixture(tmp_path)
    base = ["static", str(manifest), "--src", str(src), "--triage", str(triage),
            "--sound-base", "040000"]
    assert verify_coverage.main([*base, "--defer-sound"]) == 1
    out = capsys.readouterr().out
    assert "open (4): $000106(e) $000108 $000200 $000202" in out
    assert "12 entries; lifted 2, stub 1, sound 1, inner 1, not code 1, unreachable 1, " \
           "Japan only 1, open 4" in out
    assert verify_coverage.main([*base, "--defer-sound", "--allow-unported"]) == 0
    (src / "b.c").write_text("/* @routine $000106 */ /* @routine $000108 */ /* @routine $000200 */\n"
                             "/* @routine $000999 */\n")
    assert verify_coverage.main(base) == 1  # the sound entry, not deferred
    assert "fails without --defer-sound" in capsys.readouterr().out
    assert verify_coverage.main([*base, "--defer-sound"]) == 0
    out = capsys.readouterr().out
    assert "open 0" in out and "open (" not in out
    assert "tags naming no manifest entry (1): $000999" in out
    (src / "c.c").write_text("/* @routine $000100 */\n")  # a second owner for $100
    assert verify_coverage.main([*base, "--defer-sound"]) == 1
    assert "@routine $000100 in more than one place" in capsys.readouterr().out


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
    assert parity.strip_p2(script, tmp_path / "o.txt").read_text().split() == ["10:R", "5:-", "3:B"]
    assert parity.first_difference(["a", "b", "c"], ["a", "b", "c"]) is None
    assert parity.first_difference(["a", "b", "c"], ["a", "x", "c"]) == 2
    assert parity.first_difference(["a", "b"], ["a", "b", "c"]) == 3


def test_saturn_pad_script_reads_route_files() -> None:
    lines = pad_script.parse("300:- 12:S  # boot\n6:R/L\n")
    assert [(x.ticks, x.p1, x.p2) for x in lines] == [(300, "", ""), (12, "S", ""), (6, "R", "L")]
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
    subprocess.run([cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
                    f"-I{REPO / 'tools' / 'host_ref' / 'mdrt'}", str(REPO / "tests" / "c" / "test_pad_script.c"),
                    "-o", str(exe)], check=True)
    run = subprocess.run([str(exe), str(tmp_path / "script.txt")], capture_output=True, text=True)
    assert run.returncode == 0, run.stderr
