"""M2.2b gate driver on synthetic data (no cartridge)."""

from __future__ import annotations

from pathlib import Path

import pytest

from tools.decomp import sor2_m22b
from tools.saturn.pad_script import parse


def routine(start: int, *pcs: int) -> dict:
    # one range per instruction, each two bytes long
    return {"start": f"{start:06X}", "ranges": [[f"{pc:06X}", 0, [1]] for pc in pcs]}


def test_cut_script_keeps_ticks_and_strips_player_2() -> None:
    lines = parse("3:S/A 4:-/B 5:R")
    assert sor2_m22b.cut_script(lines, 5) == "3:S/A 2:-/B\n"
    assert sor2_m22b.cut_script(lines, 5, strip_p2=True) == "3:S/- 2:-/-\n"
    assert parse(sor2_m22b.cut_script(lines, 12))[-1].ticks == 5
    with pytest.raises(ValueError):
        sor2_m22b.cut_script(lines, 13)


def test_p2_object_diff_sees_only_player_2_slot() -> None:
    ref = bytearray(0x10000)
    cand = bytearray(ref)
    cand[0xEF01] = 1  # player 1's object: not this clause
    cand[0xF100] = 1  # past player 2's object
    assert sor2_m22b.p2_object_diff(bytes(ref), bytes(cand)) == []
    cand[0xF03B] = 0x42
    assert sor2_m22b.p2_object_diff(bytes(ref), bytes(cand)) == [(0xFFF03B, 0, 0x42)]
    with pytest.raises(ValueError):
        sor2_m22b.p2_object_diff(bytes(ref), bytes(0x8000))


def test_slice_scope_counts_entries_before_stage_2() -> None:
    routines = [routine(0x1000, 0x1000, 0x1002), routine(0x2000, 0x2000),
                routine(0x41000, 0x41000), routine(0x3000, 0x3000)]
    first = {0x1000: 5, 0x1002: 5, 0x2000: 50, 0x41000: 7, 0x3000: 200}
    sc = sor2_m22b.slice_scope(routines, first, end_tick=100)
    assert (sc["entries"], sc["game_entries"], sc["sound_driver_entries"]) == (3, 2, 1)
    assert sc["instructions_in_entries"] == 4
    assert sc["instruction_starts_executed"] == 4
    assert sc["entry_set"] == [0x1000, 0x2000, 0x41000]


def test_hot_set_skips_frame_wait_and_ranks_by_work() -> None:
    routines = [routine(0x1000, 0x1000, 0x1002), routine(0x1002, 0x1002),
                routine(0x2000, 0x2000), routine(0x1A4E, 0x1A4E, 0x1A52)]
    counts = {0x1000: 10, 0x1002: 80, 0x2000: 10, 0x1A4E: 10_000, 0x1A52: 10_000, 0x9000: 0}
    hot = sor2_m22b.hot_set(routines, counts, ticks=10, seeds={0x2000})
    # shared $1002 belongs to the lowest entry, $1000; polls are idle
    assert hot["non_idle_instructions_per_tick_mean"] == 10.0
    assert hot["entries_for_share"]["0.50"] == 1
    assert hot["entries_for_share"]["0.99"] == 2
    assert hot["seed_share"] == 0.1
    assert [h["entry"] for h in hot["hot_99"]] == ["$001000", "$002000"]


def test_stage1_window_and_tags(tmp_path: Path) -> None:
    ctx = {1: (0x04, 0, 0), 10: (0x14, 0, 0), 11: (0x14, 0, 0), 20: (0x14, 2, 0)}
    assert sor2_m22b.stage1_window(ctx) == (10, 20)
    with pytest.raises(ValueError):
        sor2_m22b.stage1_window({1: (0x14, 0, 0)})
    (tmp_path / "a.c").write_text("/* @routine $020D0E */\n/* @routine $0030c0 */\n")
    assert sor2_m22b.lifted_entries(tmp_path) == {0x020D0E, 0x0030C0}
    assert sor2_m22b.lifted_entries(tmp_path / "missing") == set()
    seeds = tmp_path / "seeds"
    seeds.mkdir()
    for name in ("sor2_020d0e.c", "sor2_natives.c", "sor2_snd.c"):
        (seeds / name).write_text("")
    assert sor2_m22b.seed_entries(seeds) == {0x020D0E}


def test_parity_clause_reads_the_report(tmp_path: Path) -> None:
    assert sor2_m22b.parity_clause(set(), None)["pass"] is None
    assert sor2_m22b.parity_clause({0x020D0E}, None)["pass"] is False
    report = tmp_path / "parity.txt"
    report.write_text("020D0E plain pass: ...\n020D0E mutant [x] rejected\nparity: PASS\n")
    assert sor2_m22b.parity_clause({0x020D0E}, report)["pass"] is True
    missing = sor2_m22b.parity_clause({0x020D0E, 0x021F6A}, report)
    assert missing["pass"] is False and missing["missing"] == ["$021F6A"]
    report.write_text("020D0E plain pass: ...\nparity: FAIL\n")
    assert sor2_m22b.parity_clause({0x020D0E}, report)["pass"] is False
