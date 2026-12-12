"""M2.2b gate driver on synthetic data (no cartridge)."""

from __future__ import annotations

from pathlib import Path

import pytest

from tools.decomp import sor2_m22b
from tools.decomp.batches import read_ctx
from tools.saturn.pad_script import parse


def routine(start: int, *pcs: int) -> dict[str, object]:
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
    routines = [
        routine(0x1000, 0x1000, 0x1002),
        routine(0x2000, 0x2000),
        routine(0x41000, 0x41000),
        routine(0x3000, 0x3000),
    ]
    first = {0x1000: 5, 0x1002: 5, 0x2000: 50, 0x41000: 7, 0x3000: 200}
    sc = sor2_m22b.slice_scope(routines, first, end_tick=100)
    assert (sc["entries"], sc["game_entries"], sc["sound_driver_entries"]) == (3, 2, 1)
    assert sc["instructions_in_entries"] == 4
    assert sc["instruction_starts_executed"] == 4
    assert sc["entry_set"] == [0x1000, 0x2000, 0x41000]


def test_inner_entries_are_points_inside_called_code() -> None:
    called = routine(0x1000, 0x1000, 0x1002, 0x1004)
    inside = {**routine(0x1002, 0x1002, 0x1004), "how": "data-pointer"}
    chain_a = {**routine(0x2000, 0x2000, 0x2002), "how": "data-pointer"}
    chain_b = {**routine(0x2002, 0x2002), "how": "record-pointer"}
    alone = {**routine(0x3000, 0x3000), "how": "data-pointer"}
    tail = routine(0x1004, 0x1004)  # called: an entry of its own
    got = sor2_m22b.inner_entries([called, inside, chain_a, chain_b, alone, tail])
    assert got == {0x1002, 0x2002}


def test_dispatch_targets_from_other_code_stay_entries() -> None:
    loop = routine(0x0400, 0x0400, 0x0402, 0x0404)  # JSR (A0) at $0402
    handler = {**routine(0x0600, 0x0600), "how": "pointer"}
    body = routine(0x05F0, 0x05F0, 0x0600)  # falls into $0600
    table = routine(0x0800, 0x0800, 0x0802)  # JMP (PC,D0) at $0800
    case = {**routine(0x0802, 0x0802), "how": "pointer"}
    rs = [loop, handler, body, table, case]
    pairs = [(0x0600, 0x0402), (0x0802, 0x0800)]
    got = sor2_m22b.dispatch_targets(rs, pairs)
    assert got == {0x0600}  # the in-routine jump table's case is not
    assert sor2_m22b.inner_entries(rs) == {0x0600, 0x0802}
    assert sor2_m22b.inner_entries(rs, got) == {0x0802}


def test_hot_set_skips_frame_wait_and_ranks_by_work() -> None:
    routines = [
        routine(0x1000, 0x1000, 0x1002),
        routine(0x1002, 0x1002),
        routine(0x2000, 0x2000),
        routine(0x1A4E, 0x1A4E, 0x1A52),
    ]
    counts = {
        0x1000: 10,
        0x1002: 80,
        0x2000: 10,
        0x1A4E: 10_000,
        0x1A52: 10_000,
        0x9000: 0,
    }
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
    (tmp_path / "a.c").write_text(
        "/* @routine $020D0E */\n/* @routine $0030c0 */\n/* @inside $00ADB0 */\n"
    )
    assert sor2_m22b.lifted_entries(tmp_path) == {0x020D0E, 0x0030C0, 0x00ADB0}
    assert sor2_m22b.lifted_entries(tmp_path / "missing") == set()
    assert sor2_m22b.inside_entries(tmp_path) == {0x00ADB0: {0x020D0E, 0x0030C0}}
    seeds = tmp_path / "seeds"
    seeds.mkdir()
    for name in ("sor2_020d0e.c", "sor2_natives.c", "sor2_snd.c"):
        (seeds / name).write_text("")
    assert sor2_m22b.seed_entries(seeds) == {0x020D0E}


def test_parity_clause_reads_the_report(tmp_path: Path) -> None:
    assert sor2_m22b.parity_clause(set(), None)["pass"] is None
    assert sor2_m22b.parity_clause({0x020D0E}, None)["pass"] is False
    report = tmp_path / "parity.txt"
    report.write_text(
        "020D0E plain pass: ...\n020D0E mutant [x] rejected\nparity: PASS\n"
    )
    native = tmp_path / "native_run.txt"
    native.write_text("route pass: ...\nnative run: PASS\n")
    assert sor2_m22b.parity_clause({0x020D0E}, report, native)["pass"] is True
    # The whole-game native run must pass too.
    assert sor2_m22b.parity_clause({0x020D0E}, report)["pass"] is False
    native.write_text("route FAIL: ...\nnative run: FAIL\n")
    assert sor2_m22b.parity_clause({0x020D0E}, report, native)["pass"] is False
    native.write_text("native run: PASS\n")
    missing = sor2_m22b.parity_clause({0x020D0E, 0x021F6A}, report, native)
    assert missing["pass"] is False and missing["missing"] == ["$021F6A"]
    # An @inside entry passes with a routine of its file, and only then.
    assert (
        sor2_m22b.parity_clause(
            {0x020D0E, 0x00ADB0}, report, native, {0x00ADB0: {0x020D0E}}
        )["pass"]
        is True
    )
    inner = sor2_m22b.parity_clause(
        {0x020D0E, 0x00ADB0}, report, native, {0x00ADB0: {0x021F6A}}
    )
    assert inner["pass"] is False and inner["missing"] == ["$00ADB0"]
    report.write_text("020D0E plain pass: ...\nparity: FAIL\n")
    assert sor2_m22b.parity_clause({0x020D0E}, report, native)["pass"] is False


@pytest.mark.parametrize(
    "verdict, status", [("native run: PASS", 0), ("native run: FAIL", 1)]
)
def test_parity_takes_whole_game_entries_from_the_native_run(
    tmp_path: Path, verdict: str, status: int
) -> None:
    """sor2_parity.sh: the @whole-game specs ($000208, $00046A) pass or fail
    with the native run's report; nothing is captured or built for them."""
    import os
    import subprocess

    repo = Path(__file__).resolve().parents[2]
    for entry in ("000208", "00046A"):
        assert (
            " * @whole-game\n"
            in (repo / "tests" / "parity" / "sor2" / f"{entry}.c").read_text()
        )
    native = tmp_path / "native_run.txt"
    native.write_text(f"route ...\n{verdict}\n")
    env = dict(
        os.environ,
        ENTRIES="000208 00046A",
        NATIVE_RUN=str(native),
        ROM=str(tmp_path / "no-rom"),
    )
    r = subprocess.run(
        [
            "sh",
            str(repo / "tests" / "parity" / "sor2_parity.sh"),
            str(tmp_path / "out"),
        ],
        env=env,
        capture_output=True,
        text=True,
        check=False,
    )
    assert r.returncode == status, r.stdout + r.stderr
    lines = (tmp_path / "out" / "parity.txt").read_text().splitlines()
    if status == 0:
        assert lines == [
            f"{e} plain pass: the whole-game native run passes ({native})"
            for e in ("000208", "00046A")
        ] + ["parity: PASS"]
    else:
        assert [line.split(":")[0] for line in lines] == [
            "000208 FAIL",
            "00046A FAIL",
            "parity",
        ]
        assert lines[-1] == "parity: FAIL"
    assert sorted(p.name for p in (tmp_path / "out").iterdir()) == ["parity.txt"]


def test_lift_queue_puts_callees_first_and_hot_work_early() -> None:
    from tools.decomp.sor2_m22b import call_edges, lift_queue

    def routine(
        start: int, insns: int, callers: tuple[int, ...] = ()
    ) -> dict[str, object]:
        return {
            "start": f"{start:06X}",
            "ranges": [[f"{start:06X}", f"{start + 2 * insns:06X}", "1" * insns]],
            "callers": [f"{c:06X}" for c in callers],
        }

    # 0x100 (hot) calls 0x200, which calls 0x300; 0x400 and 0x500 call each
    # other; 0x600 (cold) calls 0x700; a table read at 0x102 names 0x800.
    manifest = {
        "routines": [
            routine(0x100, 4),
            routine(0x200, 4, (0x102,)),
            routine(0x300, 2, (0x202,)),
            routine(0x400, 2, (0x502,)),
            routine(0x500, 2, (0x402,)),
            routine(0x600, 2),
            routine(0x700, 2, (0x602,)),
            routine(0x800, 2),
            routine(0x900, 2, (0x102,)),
        ],
        "tables": [
            {
                "base": "000A00",
                "kind": "jump",
                "entries": ["000800"],
                "sites": ["000104"],
            }
        ],
    }
    within = {0x100, 0x200, 0x300, 0x400, 0x500, 0x600, 0x700, 0x800}  # 0x900 outside
    edges = call_edges(manifest, within)
    assert edges[0x100] == {0x200, 0x800}
    assert (
        edges[0x200] == {0x300} and edges[0x400] == {0x500} and edges[0x500] == {0x400}
    )
    rows = lift_queue(edges, {0x100: 50.0, 0x400: 5.0}, done={0x300}, seeds={0x600})
    order = [r["entry"] for r in rows]
    assert 0x300 not in order  # already lifted
    assert order.index(0x200) < order.index(0x100) and order.index(0x800) < order.index(
        0x100
    )
    assert order.index(0x700) < order.index(0x600)
    assert order[:2] in (
        [0x200, 0x800],
        [0x800, 0x200],
    )  # under the hottest caller first
    assert {r["entry"]: r["group"] for r in rows}[0x400] == 2
    assert {r["entry"]: r["kind"] for r in rows}[0x600] == "seed"
    assert order.index(0x400) < order.index(0x600)  # 5 a tick before 0


SUMMARY = (
    "probe version 6; frames 15490  route ticks 15491  VBlank-in 16042\n"
    "stop: no pack $10ABD0; stop tick 0 reached at frame 0\n"
    "late commits 4  listed: [1, 2, 1633, 8992]\n"
    "VDP1 lists dropped (the last plot had not ended by V(n)): 0  listed: []\n"
    "stream: playing 1 wraps 0 rejoins 0 starves 0 late 0 min_lead 454\n"
    "lost ticks (no logic: the last handler's long display-on stage DMA, D-107): "
    "2  frames: [665, 1766]\n"
    "pads: new SMPC results at 2048 of 2048 pad steps\n"
    "  sample to V(n+1) (plane latch), ticks: mean 3773.7 p50 3773.7  = 1.08 frames\n"
    "VDP1: first plot end seen for 2048 of 2048 frames\n"
    "  ended before V(n+1) in 2048 frames; least slack 32 lines (427 ticks)\n"
)


def test_stage1_play_starts_with_the_display(tmp_path: Path) -> None:
    ctx = tmp_path / "2p.ctx"
    regs_off, regs_on = "0424" + "00" * 22, "0464" + "00" * 22
    rows = [
        (9, 0x04, 0, regs_on),
        (10, 0x14, 0, regs_off),
        (11, 0x14, 0, regs_off),
        (12, 0x14, 0, regs_on),
        (13, 0x14, 0, regs_on),
        (14, 0x14, 2, regs_on),
    ]
    ctx.write_text(
        "".join(f"{t} {r} 0 0 0 00 {m:02X} 00 {s:02X} 00 00\n" for t, m, s, r in rows)
    )
    assert sor2_m22b.read_display(ctx) == {
        9: True,
        10: False,
        11: False,
        12: True,
        13: True,
        14: True,
    }
    assert sor2_m22b.stage1_play(read_ctx(ctx), sor2_m22b.read_display(ctx)) == (12, 14)


HEAVY = "frame,logic,busy,ends_at\n8992,900,5330,5330\n9001,800,2700,2700\n"
REF_LOST = [665, 1766]


def test_fps_clause_counts_late_commits_in_stage1_play(tmp_path: Path) -> None:
    (tmp_path / "summary.txt").write_text(SUMMARY)
    (tmp_path / "heavy.csv").write_text(HEAVY)
    run = sor2_m22b.read_route_run(tmp_path / "summary.txt")
    assert run["late_listed"] == [1, 2, 1633, 8992] and run["lost"] == [665, 1766]
    assert (
        run["latency_frames"] == 1.076
        and run["plots_seen"] == run["plots_before"] == 2048
    )
    assert run["heavy_busy"] == {8992: 5330, 9001: 2700}
    play = (1635, 15490)
    assert sor2_m22b.fps_clause(None, play)["pass"] is None
    ok = sor2_m22b.fps_clause(run, play, reference_lost=REF_LOST)
    assert (
        ok["pass"] is True
        and ok["late_in_play"] == [8992]
        and ok["failure_case_rejected"] is True
    )
    assert ok["accepted_late_busy_pct"] == {"8992": 152.0}
    assert ok["failure_cases"] == {
        "one_more_late_frame": True,
        "accepted_frame_at_busy_bound": True,
        "one_lost_tick_missing": True,
    }
    # Without Colin's accepted frames, or with the stage load counted, it fails.
    bad = sor2_m22b.fps_clause(run, play, frozenset(), REF_LOST)
    assert bad["pass"] is False and bad["late_not_accepted"] == [8992]
    assert sor2_m22b.fps_clause(run, (1623, 15490), reference_lost=REF_LOST)[
        "late_not_accepted"
    ] == [1633]
    # A run that stops before Stage 1's end, or drops a VDP1 list, fails.
    assert (
        sor2_m22b.fps_clause(
            {**run, "route_ticks": 9000}, play, reference_lost=REF_LOST
        )["pass"]
        is False
    )
    assert (
        sor2_m22b.fps_clause({**run, "v1_dropped": 1}, play, reference_lost=REF_LOST)[
            "pass"
        ]
        is False
    )
    # A truncated late list cannot pass.
    assert (
        sor2_m22b.fps_clause({**run, "late": 70}, play, reference_lost=REF_LOST)["pass"]
        is False
    )


def test_fps_clause_checks_lost_ticks_starves_busy_and_probe(tmp_path: Path) -> None:
    (tmp_path / "summary.txt").write_text(SUMMARY)
    (tmp_path / "heavy.csv").write_text(HEAVY)
    run = sor2_m22b.read_route_run(tmp_path / "summary.txt")
    play = (1635, 15490)

    def why(r: dict[str, object], lost: list[int] | None = REF_LOST) -> str:
        out = sor2_m22b.fps_clause(r, play, reference_lost=lost)
        assert out["pass"] is False
        assert isinstance(out["why"], str)
        return out["why"]

    assert "no reference lost ticks" in why(run, None)
    assert "not the reference's" in why(run, [665, 1766, 1769])
    assert "starved 3 times" in why({**run, "starves": 3})
    assert "probe version 5" in why({**run, "probe_version": 5})
    assert "busy not recorded" in why({**run, "heavy_busy": {}})
    assert "bound 200%" in why({**run, "heavy_busy": {8992: 7100}})


def test_read_native_lost(tmp_path: Path) -> None:
    report = tmp_path / "native_run.txt"
    report.write_text(
        "route pass: native run pass: ...\n"
        "route lost ticks: 665 1766 1769 \n"
        "join lost ticks: 665 \n"
    )
    assert sor2_m22b.read_native_lost(report) == [665, 1766, 1769]
    assert sor2_m22b.read_native_lost(None) is None
    report.write_text("route FAIL: ...\n")
    assert sor2_m22b.read_native_lost(report) is None


GENESIS = {
    "frames": [13443, 15490],
    "samples": 2048,
    "missing": 0,
    "mean": 0.9962,
    "min": 0.996,
    "max": 0.9962,
}


def test_timeline_clause_wants_the_sample_shown_at_the_next_vblank(
    tmp_path: Path,
) -> None:
    (tmp_path / "summary.txt").write_text(SUMMARY)
    run = sor2_m22b.read_route_run(tmp_path / "summary.txt")
    assert run["pads_fresh"] == run["pad_steps"] == 2048
    assert sor2_m22b.timeline_clause(None)["pass"] is None
    ok = sor2_m22b.timeline_clause(run, GENESIS)
    assert (
        ok["pass"] is True
        and ok["failure_case_rejected"] is True
        and ok["added_frames"] == 0.0798
    )
    assert ok["failure_cases"] == {
        "sample_a_frame_later": True,
        "one_pad_step_stale": True,
    }

    def why(r: dict[str, object], genesis: dict[str, object] | None = GENESIS) -> str:
        out = sor2_m22b.timeline_clause(r, genesis)
        assert out["pass"] is False
        assert isinstance(out["why"], str)
        return out["why"]

    assert "at most 1.5" in why({**run, "latency_frames": 1.81})
    assert "no Genesis pad sample timing" in why(run, None)
    assert "against the Genesis's 0.4" in why(run, {**GENESIS, "mean": 0.4})
    assert "new SMPC results at 2047 of 2048" in why({**run, "pads_fresh": 2047})
    assert "VDP1 plots before V(n+1) 2047" in why({**run, "plots_before": 2047})


def test_genesis_latency_reads_the_pad_log(tmp_path: Path) -> None:
    pads = tmp_path / "2p.pads"
    pads.write_text("9 100\n10 3420\n11 0\n13 6840\n")
    g = sor2_m22b.genesis_latency(pads, (10, 14))
    assert g == {
        "frames": [10, 13],
        "samples": 3,
        "missing": 1,
        "mean": round(1 - 10260 / 3 / 896040, 4),
        "min": round(1 - 6840 / 896040, 4),
        "max": 1.0,
    }
    assert sor2_m22b.genesis_latency(None, (10, 14)) is None
    assert sor2_m22b.genesis_latency(pads, (20, 30)) is None


def _write_pair(out: Path, tick: int, stale: tuple[int, int] | None = None) -> None:
    """A host picture (320x224, Genesis levels) and the Saturn capture of the
    same picture (320x240, 8 lines down, 5-bit levels); `stale` changes one
    Saturn pixel of the picture."""
    host = bytes(
        (73 if (x + y) % 3 else 219)
        for y in range(224)
        for x in range(320)
        for _ in range(3)
    )
    sat = bytearray(320 * 240 * 3)
    for y in range(224):
        for x in range(320):
            v = 9 << 3 if (x + y) % 3 else 27 << 3
            i = 3 * ((y + 8) * 320 + x)
            sat[i : i + 3] = bytes((v, v, v))
    if stale is not None:
        x, y = stale
        sat[3 * ((y + 8) * 320 + x)] ^= 0xF8
    (out / f"host-{tick}.ppm").write_bytes(b"P6\n320 224\n255\n" + host)
    (out / f"saturn-{tick}.ppm").write_bytes(b"P6\n320 240\n255\n" + bytes(sat))


def test_picture_clause_wants_every_tick_to_match_in_every_pixel(
    tmp_path: Path,
) -> None:
    ticks = (4260, 7462)
    assert sor2_m22b.picture_clause(None, ticks)["pass"] is None
    _write_pair(tmp_path, 4260)
    missing = sor2_m22b.picture_clause(tmp_path, ticks)
    assert missing["pass"] is False and missing["missing"] == [7462]
    _write_pair(tmp_path, 7462)
    ok = sor2_m22b.picture_clause(tmp_path, ticks)
    assert ok["pass"] is True and ok["failure_case_rejected"] is True
    assert ok["mismatched"] == {"4260": 0, "7462": 0}
    _write_pair(tmp_path, 7462, stale=(5, 220))  # a sprite trail below line 197
    bad = sor2_m22b.picture_clause(tmp_path, ticks)
    assert bad["pass"] is False and bad["mismatched"]["7462"] == 1


def test_nohold_script_cuts_the_route() -> None:
    text = sor2_m22b.nohold_script("# a route\n3:S 4:R/R 5:-", 5)
    assert parse(text) == parse("3:S/- 2:R/R")
    with pytest.raises(ValueError):
        sor2_m22b.nohold_script("3:S", 4)


def _nohold_ctx(modes: list[int], stage: int = 0) -> dict[int, tuple[int, int, int]]:
    return {t: (m, stage, 0) for t, m in enumerate(modes)}


def test_nohold_clause_wants_game_over_then_title_and_the_native_run(
    tmp_path: Path,
) -> None:
    n = sor2_m22b.NOHOLD_TICKS
    modes = [0x04] * 10 + [0x14] * (n - 30) + [0x28] * 10 + [0x04] * 10
    native = tmp_path / "native_run.txt"
    native.write_text(
        "route pass: x\nnohold pass: native run pass: 45390 ticks\nnative run: PASS\n"
    )
    pictures = tmp_path / "pictures"
    pictures.mkdir()
    for tick in sor2_m22b.NOHOLD_PICTURE_TICKS:
        _write_pair(pictures, tick)
    ok = sor2_m22b.nohold_clause(_nohold_ctx(modes), native, pictures)
    assert (
        ok["pass"] is True
        and ok["game_over_tick"] == n - 20
        and ok["title_tick"] == n - 10
    )
    # Without the pictures the clause is open; one stale pixel fails it.
    assert sor2_m22b.nohold_clause(_nohold_ctx(modes), native)["pass"] is None
    _write_pair(pictures, sor2_m22b.NOHOLD_PICTURE_TICKS[1], stale=(5, 220))
    assert (
        sor2_m22b.nohold_clause(_nohold_ctx(modes), native, pictures)["pass"] is False
    )
    _write_pair(pictures, sor2_m22b.NOHOLD_PICTURE_TICKS[1])
    # Failure cases: no best players screen, no title after it, Stage 2,
    # too few ticks, and the native run failing or missing.
    assert (
        sor2_m22b.nohold_clause(_nohold_ctx([0x14] * n), native, pictures)["pass"]
        is False
    )
    assert (
        sor2_m22b.nohold_clause(
            _nohold_ctx(modes[:-10] + [0x28] * 10), native, pictures
        )["pass"]
        is False
    )
    assert (
        sor2_m22b.nohold_clause(_nohold_ctx(modes, stage=1), native, pictures)["pass"]
        is False
    )
    assert (
        sor2_m22b.nohold_clause(_nohold_ctx(modes[:-1]), native, pictures)["pass"]
        is False
    )
    assert sor2_m22b.nohold_clause(_nohold_ctx(modes), None, pictures)["pass"] is False
    native.write_text("nohold FAIL: tick 9\nnative run: FAIL\n")
    assert (
        sor2_m22b.nohold_clause(_nohold_ctx(modes), native, pictures)["pass"] is False
    )


def test_cold_code_clause_rejects_a_hot_entry_in_a_cold_file(tmp_path: Path) -> None:
    (tmp_path / "sor2_a.c").write_text(
        '#include "sor2_game.h"\nSOR2_COLD_CODE\n/* @routine $00B988 */\n'
    )
    (tmp_path / "sor2_b.c").write_text(
        '#include "sor2_game.h"\n/* @routine $0012AB */\n'
    )
    ok = sor2_m22b.cold_code_clause([0x0012AB], tmp_path)
    assert ok["pass"] is True and ok["cold_files"] == 1
    bad = sor2_m22b.cold_code_clause([0x00B988], tmp_path)
    assert bad["pass"] is False and bad["hot_in_cold_files"] == ["sor2_a.c: $00B988"]


def test_cold_code_files_hold_no_stage1_hot_entry() -> None:
    # The live tree: no SOR2_COLD_CODE file holds a liftbench (hot) entry.
    import re

    bench = (
        Path(__file__).resolve().parents[2] / "saturn/liftbench/liftbench.h"
    ).read_text()
    hot = [int(h, 16) for h in re.findall(r"case 0x([0-9A-Fa-f]{6})", bench)]
    assert hot
    assert sor2_m22b.cold_code_clause(hot)["pass"] is True
