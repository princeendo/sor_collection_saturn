"""Synthetic tests of the INV-005 residency replay (no cartridge needed)."""

from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

from tools.pack import sor2_residency as rz
from tools.pack import spak

REPO = Path(__file__).resolve().parents[2]

REGS_ON = "0464" + "00" * 22  # VDP register 1 = $64: display on
REGS_OFF = "0424" + "00" * 22


def ctx_line(
    tick: int,
    mode: int,
    stage: int = 0,
    section: int = 0,
    p1: int = 2,
    p2: int = 4,
    p1_state: int = 0,
    p2_state: int = 0x36,
    display: bool = True,
) -> str:
    words = [mode, stage, section, p1, p2, 0, p1_state, p2_state]
    b = " ".join(f"{w >> 8:02X} {w & 0xFF:02X}" for w in words)
    return f"{tick} {REGS_ON if display else REGS_OFF} 0 0 0 {b}"


def packs() -> rz.PackSet:
    ps = rz.PackSet()
    # (address, cartridge bytes, offset, unpacked bytes): LZ entries differ.
    ps.add("MENU", 3000, [(0x1000, 100, 0, 3000)])
    ps.add("COMMON", 5000, [(0x2000, 200, 0, 5000)])
    ps.add("STG1", 9000, [(0x3000, 300, 0, 9000)])
    ps.add("OBJ1", 4000, [(0x40000, 4000, 0, 4000)])
    ps.add("OBJ2", 4000, [(0x50000, 4000, 0, 4000)])
    ps.add("P_AXEL", 6000, [(0x80000, 6000, 0, 6000)])
    return ps


RULE = rz.Rule({1: {6: ["OBJ1"], 10: ["OBJ2"]}})


def run(ctx: list[str], events: list[str], lit: list[str] | None = None) -> rz.Result:
    states = rz.read_states(ctx, lit or [])
    return rz.replay("t", states, rz.read_accesses(events), packs(), RULE)


def test_parse_states_and_events() -> None:
    st = rz.read_states([ctx_line(5, 0x14, 2, 6, display=False)], ["5 0"])[5]
    assert (st.mode, st.stage, st.section, st.p1, st.p2_state) == (0x14, 2, 6, 2, 0x36)
    assert st.screen == "display-off"
    acc = rz.read_accesses(
        [
            "lz 7 2 003000 300 FFA900 9000 6",
            "dma 7 2 FF0000 64 21 3000 6",
            "dma 8 2 040010 32 21 AA00 6",
            "dac 9 2 001234 10",
        ]
    )
    assert [(a.kind, a.address, a.stage, a.section) for a in acc] == [
        ("lz", 0x3000, 2, 6),
        ("art", 0x40010, 2, 6),
    ]  # work RAM DMA and DAC dropped


def test_object_window_takes_current_and_next_section() -> None:
    sections = {0: ["OBJ4"], 4: ["OBJ3"], 10: ["OBJ6", "OBJ7"]}
    assert rz.object_window(sections, 2) == ["OBJ4", "OBJ3"]
    assert rz.object_window(sections, 4) == ["OBJ3", "OBJ6", "OBJ7"]
    assert rz.object_window(sections, 12) == ["OBJ6", "OBJ7"]


def test_route_passes_and_reports_loads() -> None:
    ctx = [
        ctx_line(1, 0x0C, display=False),
        ctx_line(2, 0x0C),
        ctx_line(3, 0x14, 0, 0, p1_state=0, display=False),
        ctx_line(4, 0x14, 0, 0),
        ctx_line(5, 0x14, 0, 6),
        ctx_line(6, 0x14, 0, 8),
    ]
    events = [
        "lz 2 0 001000 100 FFA900 3000 0",  # menu stream
        "lz 3 1 003000 300 FFA900 9000 0",  # stage 1 stream at the stage's start
        "dma 4 1 080000 64 21 3000 0",  # player art
        "dma 6 1 040000 64 21 AA00 8",  # OBJ1, still in the window at section 8
        "dma 6 1 050000 64 21 AA00 8",
    ]  # OBJ2: next section's, preloaded
    res = run(ctx, events)
    assert res.passed, res.misses
    assert res.accesses == 5
    obj2 = next(ld for ld in res.loads if ld.pack == "OBJ2")
    assert (obj2.tick, obj2.first_read, obj2.screen, obj2.lead) == (5, 6, "live", 1)
    stg = next(ld for ld in res.loads if ld.pack == "STG1")
    assert stg.lead == 0 and stg.source == "cd"
    assert res.peak_region == sum(rz.sectors(n) for n in (5000, 9000, 4000, 4000))


def test_access_outside_the_window_is_a_miss() -> None:
    ctx = [ctx_line(1, 0x14, 0, 0), ctx_line(2, 0x14, 0, 12)]
    # Section 12 keeps OBJ2 (section 10) only; OBJ1's art is not resident.
    res = run(ctx, ["dma 2 1 040000 64 21 AA00 12"])
    assert not res.passed
    assert res.misses[0]["holders"] == ["OBJ1"]


def test_unpacked_access_and_oversized_object_fail() -> None:
    res = run([ctx_line(1, 0x0C)], ["lz 1 0 00F000 10 FFA900 20 0"])
    assert len(res.unpacked) == 1 and not res.passed
    region = rz.Region(rz.STAGE_REGION)
    assert not region.place_object("BIG", rz.OBJECT_SLOT + rz.SECTOR)
    assert region.place_object("A", 100) and region.place_object("B", 100)
    assert not region.place_object("C", 100)  # two object slots only


def test_select_keeps_every_player_pack_and_copies_the_choice() -> None:
    ps = packs()
    for name in ("P_MAX", "P_BLAZE", "P_SKATE"):
        ps.add(name, 6000, [(0x90000 + len(ps.size) * 0x10000, 6000, 0, 6000)])
    # Player 1 leaves select on Blaze, player 2's cursor on Skate (both in
    # the stage region during select): both are copied, none read again.
    states = rz.read_states(
        [ctx_line(1, 0x18), ctx_line(2, 0x14, 0, 0, p1=4, p2=6)], []
    )
    res = rz.replay("t", states, [], ps, RULE)
    players = [
        (ld.pack, ld.where, ld.source) for ld in res.loads if ld.pack.startswith("P_")
    ]
    assert players[-2:] == [("P_BLAZE", "slot1", "copy"), ("P_SKATE", "slot2", "copy")]
    assert [p for p in players if p[2] == "cd"] == [
        ("P_MAX", "slot1", "cd"),
        ("P_AXEL", "slot2", "cd"),
        ("P_BLAZE", "stage", "cd"),
        ("P_SKATE", "stage", "cd"),
    ]


def test_c_section_table_matches_layout() -> None:
    """src/sor2/saturn/sor2_residency.c keeps a copy of the layout's object
    packs by stage section (bit k: OBJ<k+1>)."""
    import json
    import re

    repo = Path(__file__).resolve().parents[2]
    src = (repo / "src" / "sor2" / "saturn" / "sor2_residency.c").read_text()
    layout = json.loads((repo / "tools" / "pack" / "sor2_layout.json").read_text())
    arrays = {
        int(n): [
            (int(a), int(b, 16))
            for a, b in re.findall(r"\{(\d+), 0x([0-9A-Fa-f]+)\}", body)
        ]
        for n, body in re.findall(r"static const sec_t k_s(\d)\[\] = \{(.*?)\};", src)
    }
    for st in layout["stages"]:
        want = sorted(
            (int(sec), sum(1 << (int(o[3:]) - 1) for o in objs))
            for sec, objs in st["sections"].items()
        )
        assert arrays.get(st["stage"], []) == want, st["stage"]


def test_a_miss_loads_its_pack_at_once(tmp_path: Path) -> None:
    """tests/c/test_sor2_residency.c: the attract demo's set-up names its players
    and their art is sent in the same frame, so the read over frames that the pack
    would get in play comes too late (M2.3-demo-halt)."""
    compiler = shutil.which("clang") or shutil.which("cc")
    if compiler is None:
        pytest.skip("C compiler not available")
    names = "MENU COMMON STG1 STG2 STG3 STG4 STG5 STG6 STG7 STG8 OBJ1 OBJ2 OBJ3 OBJ4"
    names += " OBJ5 OBJ6 OBJ7 P_MAX P_AXEL P_BLAZE P_SKATE ENDING"
    kinds = {"P": spak.KIND_PLAYER, "O": spak.KIND_OBJECT}
    first_words = []
    for p, name in enumerate(names.split(), 1):
        entry = spak.Entry(p << 16, 1056, bytes([p]) * 1056)
        # enough more that a check of the pack's CRC takes several updates
        more = spak.Entry((p << 16) + 0x1000, 6144, bytes(6144))
        first_words.append(spak.Entry(p << 16, 2, bytes([p]) * 2))
        kind = kinds.get(name[0], spak.KIND_STAGE)
        (tmp_path / f"{name}.PAK").write_bytes(spak.build(kind, 0, [entry, more]))
    core = spak.build(spak.KIND_CORE, 0, first_words)
    (tmp_path / "CORE_US.PAK").write_bytes(core)
    src = REPO / "src"
    exe = tmp_path / "test_sor2_residency"
    subprocess.run(
        [
            *(compiler, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1"),
            *("-fsanitize=address,undefined", "-fno-sanitize-recover=all"),
            *(f"-I{src / d}" for d in ("common", "sor2/game", "sor2/render")),
            f"-I{src / 'sor2/saturn'}",
            str(REPO / "tests" / "c" / "test_sor2_residency.c"),
            str(src / "sor2" / "saturn" / "sor2_residency.c"),
            str(src / "sor2" / "game" / "sor2_data.c"),
            str(src / "sor2" / "render" / "sor2_vdp_port.c"),
            str(src / "common" / "sat_spak.c"),
            str(src / "common" / "sat_crc32.c"),
            *("-o", str(exe)),
        ],
        check=True,
    )
    run = subprocess.run([exe, tmp_path], capture_output=True, text=True, check=False)
    assert run.returncode == 0, run.stdout + run.stderr
