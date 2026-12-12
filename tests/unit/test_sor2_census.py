"""The M2.1a size census (tools/pack/sor2_census.py) on synthetic data."""

from __future__ import annotations

from pathlib import Path
from typing import Any

from tools.pack import sor2_census as sc


def regs(source: int) -> bytes:
    """A DMA source register block for a cartridge address."""
    v = source >> 1
    return bytes([0x95, v & 0xFF, 0x96, (v >> 8) & 0xFF, 0x97, (v >> 16) & 0x7F])


def test_find_dma_source_blocks_reads_even_register_blocks() -> None:
    rom = bytearray(0x400)
    rom[0x100:0x106] = regs(0x081770)
    rom[0x201:0x207] = regs(0x081CB0)  # odd: not a table entry
    rom[0x300:0x306] = bytes([0x95, 0x10, 0x96, 0x00, 0x97, 0x7F])  # not cartridge
    assert sc.find_dma_source_blocks(bytes(rom)) == [(0x100, 0x081770)]


def test_group_tables_needs_four_close_blocks() -> None:
    blocks = [(0x1000 + 12 * i, 0x8000 + 0x100 * i) for i in range(5)]
    blocks += [(0x5000, 0x9000), (0x5010, 0x9100)]  # too few
    (table,) = sc.group_tables(blocks)
    assert (table.first, table.last) == (0x1000, 0x1000 + 48)
    assert table.targets == tuple(0x8000 + 0x100 * i for i in range(5))
    assert table.table_bytes == 54


def test_art_lengths_prefers_observed_then_contiguous_then_estimate() -> None:
    table = sc.ArtTable(0, 36, (0x8000, 0x8400, 0x8800, 0x20000))
    lengths = sc.art_lengths([table], {0x8000: 0x3E0, 0x8800: 0x500})
    assert lengths[0x8000] == (0x3E0, "observed")
    assert lengths[0x8400] == (0x400, "contiguous")
    assert lengths[0x8800] == (0x500, "observed")
    assert lengths[0x20000] == (0x500, "estimate")  # the table's longest known
    art, estimated = sc.table_art_bytes(table, lengths)
    assert art == 0x3E0 + 0x400 + 0x500 + 0x500
    assert estimated == 0x500


def test_byteset_operations_and_ranges() -> None:
    a = sc.ByteSet.from_ranges(16, [(2, 3), (10, 2)])
    b = sc.ByteSet.from_ranges(16, [(3, 8)])
    assert a.count() == 5
    assert (a | b).ranges() == [(2, 10)]
    assert (a & b).ranges() == [(3, 2), (10, 1)]
    assert (a - b).ranges() == [(2, 1), (11, 1)]
    assert (~a).count() == 11


def test_flag_set_and_or_planes() -> None:
    p1 = bytes([sc.READ, 0, sc.FETCH, sc.READ | sc.DMA])
    p2 = bytes([0, sc.READ, 0, 0])
    merged = sc.or_planes([p1, p2], 4)
    assert sc.flag_set(merged, sc.READ).ranges() == [(0, 2), (3, 1)]
    assert sc.flag_set(merged, sc.DMA).ranges() == [(3, 1)]


def test_fill_runs_finds_long_ff_and_zero_runs_only() -> None:
    rom = (
        b"\x12" * 10 + b"\xff" * 300 + b"\x34" + b"\x00" * 300 + b"\x56" + b"\xff" * 255
    )
    assert sc.fill_runs(rom).ranges() == [(10, 300), (311, 300)]


def test_parse_events_and_menu_end() -> None:
    lines = [
        "lz 900 0 025722 2237 FFA900 4480 0",
        "lz 1648 1 1078A0 7673 FF0000 40960 0",
        "dma 2000 1 083E50 1312 21 3000 2",
        "dac 2001 1 0A0000 600",
        "sat 2002 1 10 8",
        "sat-total 5 frames 50 cells 48 tiles 1 shared",
    ]
    events, total = sc.parse_events(lines)
    assert [e.kind for e in events] == ["lz", "lz", "dma", "dac", "sat"]
    assert events[1].fields == (0x1078A0, 7673, 0xFF0000, 40960)
    assert events[2].section == 2 and events[3].section == -1
    assert total == (5, 50, 48, 1)
    assert sc.menu_end(events) == 1648 - sc.MENU_LEAD_FRAMES


def write_run(prefix: Path, planes: list[bytes], events: list[str]) -> sc.Run:
    size = len(planes[0])
    Path(f"{prefix}.map").write_bytes(b"".join(planes))
    Path(f"{prefix}.reader").write_bytes(bytes(4 * size))
    Path(f"{prefix}.events").write_text("\n".join(events) + "\n")
    return sc.load_run(prefix, size)


def test_census_end_to_end_on_a_synthetic_cartridge(tmp_path: Path) -> None:
    size = 0x40000
    rom = bytearray(b"\x5a" * size)
    # Player table: four 0x200-byte frames at 0x10000.
    for i in range(4):
        rom[0x30000 + 12 * i : 0x30006 + 12 * i] = regs(0x10000 + 0x200 * i)
    # Object table: four 0x400-byte frames at 0x20000.
    for i in range(4):
        rom[0x31000 + 12 * i : 0x31006 + 12 * i] = regs(0x20000 + 0x400 * i)
    rom[0x38000:0x40000] = b"\xff" * 0x8000  # padding
    planes = [bytearray(size) for _ in range(sc.CONTEXTS)]
    planes[1][0x0200:0x0400] = bytes([sc.FETCH]) * 0x200  # code
    planes[1][0x1000:0x1100] = bytes([sc.READ]) * 0x100  # stage 1 only
    planes[1][0x1100:0x1180] = bytes([sc.READ]) * 0x80  # both stages
    planes[2][0x1100:0x1180] = bytes([sc.READ]) * 0x80
    planes[2][0x2000:0x2100] = bytes([sc.SND]) * 0x100  # sound sequences
    planes[1][0x3000:0x3800] = bytes([sc.LZ]) * 0x800  # LZ input
    planes[1][0x10000:0x10200] = bytes([sc.DMA]) * 0x200
    events = [
        "lz 100 1 003000 1024 FFA900 4096 0",
        "lz 110 1 003400 1024 FF0000 8192 0",
        "lz 300 2 003400 1024 FF0000 8192 0",
        "dma 200 1 010000 512 21 3000 0",
        "dma 210 1 020000 1024 21 AA00 4",
        "dma 220 1 020400 1024 21 AA00 6",
        "sat-total 1 frames 16 cells 16 tiles 0 shared",
    ]
    run = write_run(tmp_path / "r", [bytes(p) for p in planes], events)
    result = sc.census(bytes(rom), [run], player_tables={0x30000: "TEST"})

    player = result["players"]["TEST"]
    assert player["art_bytes"] == 4 * 0x200
    assert player["frames_observed"] == 1
    assert player["pack_bytes"] == 4 * 0x200 + 42

    stage1, stage2 = result["stages"][0], result["stages"][1]
    assert stage1["lz_unpacked_bytes"] == 4096 + 8192
    assert stage1["lz_block_map_bytes"] == 8192
    assert stage1["object_art_bytes"] == 4 * 0x400
    assert stage1["stage_only_data_bytes"] == 0x100
    assert stage1["object_sections"] == {"4": ["031000"], "6": ["031000"]}
    obj = result["object_packs"]["031000"]
    assert obj["pack_bytes"] == 4 * 0x400 + 42 and obj["stages"] == [1]
    base = 4096 + 8192 + 0x100
    assert stage1["base_bytes"] == base
    # One pack shown in two sections is counted once.
    assert stage1["objects_two_sections_bytes"] == obj["pack_bytes"]
    assert stage1["region_bytes"] == base + obj["pack_bytes"]  # no common streams
    assert stage2["lz_unpacked_bytes"] == 8192
    assert stage2["objects_two_sections_bytes"] == 0
    assert player["worst_case_bytes"] == 4 * 0x200 + 42
    assert player["art_range"] == "010000-0107FF"

    core = result["core"]
    assert core["lower_bytes"] == 0x180
    assert core["lower_many_stage_bytes"] == 0x80
    assert core["sound_sequence_bytes"] == 0x100
    # Not code, graphics, sound or fill: everything else of the cartridge.
    graphics = 0x800 + 4 * 0x200 + 4 * 0x400 + 2 * 42
    assert core["upper_bytes"] == size - 0x200 - graphics - 0x100 - 0x8000
    # Plus the sound sequences and the two estimated blocks (each table's
    # last frame); nothing here is DMA'd from elsewhere or read as graphics.
    assert core["estimated_art_bytes"] == 0x200 + 0x400
    assert core["upper_conservative_bytes"] == core["upper_bytes"] + 0x100 + 0x600
    assert result["runs"]["r"]["character"] == "TEST"
    assert result["verdict"]["player"] == "confirmed"
    report = sc.markdown(result, "cmd")
    assert "`P_TEST.PAK`" in report and "`STG1.PAK`" in report


def test_object_window_takes_the_largest_run_of_consecutive_sections() -> None:
    sections = {0: [1], 2: [2], 4: [3], 6: [2, 3]}
    sizes = {1: 50, 2: 10, 3: 30}
    assert sc.object_window(sections, 1, sizes) == (50, [0])
    assert sc.object_window(sections, 2, sizes) == (60, [0, 2])
    # 2, 4, 6 show packs 2 and 3 only: each counted once.
    assert sc.object_window(sections, 3, sizes) == (90, [0, 2, 4])
    assert sc.object_window({}, 2, sizes) == (0, [])
    assert sc.object_window({8: [3]}, 2, sizes) == (30, [8])


def test_census_script_refuses_another_cartridge(tmp_path: Path) -> None:
    import subprocess

    rom = tmp_path / "other.md"
    rom.write_bytes(b"\0" * 1024)
    script = Path(__file__).resolve().parents[2] / "tools/pack/sor2_census.sh"
    done = subprocess.run(
        ["sh", str(script), str(tmp_path / "out")],
        env={"ROM": str(rom), "PATH": "/usr/bin:/bin"},
        capture_output=True,
        text=True,
        check=False,
    )
    assert done.returncode == 1
    assert "expected 4a314edb" in done.stderr


def test_ending_streams_follow_stage_8_only(tmp_path: Path) -> None:
    """Context 9 after a run has played Stage 8 is the ending (ENDING.PAK);
    context 9 in a run that never played Stage 8 (Duel) stays with the menus."""
    size = 0x40000
    rom = bytearray(b"\x5a" * size)
    for i in range(4):
        rom[0x30000 + 12 * i : 0x30006 + 12 * i] = regs(0x10000 + 0x200 * i)
    planes = [bytes(size) for _ in range(sc.CONTEXTS)]
    full = write_run(
        tmp_path / "full",
        planes,
        [
            "lz 2000 1 003000 1024 FFA900 4096 0",
            "dma 2100 8 010000 512 21 3000 0",
            "lz 2200 9 004000 1024 FFA900 6848 0",
            "sat-total 1 frames 16 cells 16 tiles 0 shared",
        ],
    )
    duel = write_run(
        tmp_path / "duel",
        planes,
        [
            "lz 2000 9 005000 1024 FFA900 2048 0",
            "sat-total 1 frames 16 cells 16 tiles 0 shared",
        ],
    )
    detail: dict[str, Any] = {}
    sc.census(bytes(rom), [full, duel], player_tables={0x30000: "TEST"}, detail=detail)
    assert set(detail["ending_lz"]) == {0x4000}
    assert 0x5000 in detail["menu_lz"] and 0x4000 not in detail["menu_lz"]
