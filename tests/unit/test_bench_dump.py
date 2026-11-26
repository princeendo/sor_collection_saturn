"""Synthetic tests for the route benchmark dump reader."""

from __future__ import annotations

import pytest

from tools.saturn.bench_dump import (
    COMBAT_ROUTE_TOTALS,
    ROUTE_TOTALS,
    SKIPPED,
    cmd_summary,
    parse_dump,
    percentile,
    solve_least_squares,
    totals_line,
)


def _dump(
    magic: bytes, frames: list[list[int]], totals: list[int] | None = None
) -> bytes:
    width = len(frames[0])
    data = bytearray(magic)
    data += len(frames).to_bytes(2, "big") + width.to_bytes(2, "big")
    for value in totals or []:
        data += value.to_bytes(4, "big")
    for frame in frames:
        for value in frame:
            data += value.to_bytes(2, "big")
    return bytes(data.ljust(32768, b"\0"))


def test_parse_first_format_without_totals() -> None:
    dump = parse_dump(_dump(b"SBD1", [[100, 20, 3507], [4000, 30, 7014]]))
    assert dump.fields == ("step", "conv", "total")
    assert dump.frames == ((100, 20, 3507), (4000, 30, 7014))
    assert dump.totals is None
    assert dump.column("step") == [100, 4000]
    assert "not recorded" in totals_line(dump)


def test_parse_second_format_checks_route_totals() -> None:
    totals = [ROUTE_TOTALS[name] for name in ("insns", "cycles", "wram", "vdp2")]
    frames = [[1, 2, 3, 4, 5, 6, 7, 8], [9, SKIPPED, 11, 12, 13, 14, 15, 16]]
    dump = parse_dump(_dump(b"SBD2", frames, totals))
    assert dump.fields[3:] == ("run", "aot", "idle", "interp", "vdpw")
    assert dump.frames[1][1] == SKIPPED
    assert dump.totals == ROUTE_TOTALS
    assert totals_line(dump).endswith("MATCH with the reference route")

    totals[2] ^= 1
    changed = parse_dump(_dump(b"SBD2", frames, totals))
    assert "MISMATCH" in totals_line(changed)


def test_parse_third_format_adds_video_checks() -> None:
    totals = [ROUTE_TOTALS[name] for name in ("insns", "cycles", "wram", "vdp2")]
    dump = parse_dump(_dump(b"SBD3", [[1, 2, 3]], [*totals, 5, 0x1234ABCD]))
    assert dump.totals is not None
    assert dump.totals["tiles_bad"] == 5
    line = totals_line(dump)
    assert "MATCH with the reference route" in line
    assert "5 tile store mismatches, frame digest 1234ABCD" in line


def test_parse_rejects_other_backup_ram_and_truncation() -> None:
    with pytest.raises(ValueError, match="no SBD"):
        parse_dump(b"BackUpRam Format".ljust(32768, b"\0"))
    with pytest.raises(ValueError, match="unsupported field count"):
        parse_dump(_dump(b"SBD1", [[1, 2]]))
    data = _dump(b"SBD1", [[1, 2, 3]] * 4)
    with pytest.raises(ValueError, match="truncated"):
        parse_dump(data[:20])


def test_percentile_and_fit_recover_known_costs() -> None:
    assert percentile([5, 1, 3, 2, 4], 0.5) == 3
    assert percentile([5, 1, 3, 2, 4], 0.99) == 5
    # ticks = 40 + 0.5 * a + 3 * b, exactly.
    rows = [
        [1.0, float(a), float(b)] for a in range(0, 2000, 137) for b in (0, 60, 124)
    ]
    targets = [40.0 + 0.5 * row[1] + 3.0 * row[2] for row in rows]
    constant, per_a, per_b = solve_least_squares(rows, targets)
    assert constant == pytest.approx(40.0, abs=1e-6)
    assert per_a == pytest.approx(0.5, abs=1e-9)
    assert per_b == pytest.approx(3.0, abs=1e-9)
    with pytest.raises(ValueError, match="singular"):
        solve_least_squares(
            [[1.0, 2.0, 2.0], [1.0, 3.0, 3.0], [1.0, 5.0, 5.0]], [1.0, 2.0, 3.0]
        )


def test_combat_totals_and_summary_windows(capsys: pytest.CaptureFixture[str]) -> None:
    totals = [COMBAT_ROUTE_TOTALS[name] for name in ("insns", "cycles", "wram", "vdp2")]
    frames = [[1500, 30, 3507] for _ in range(2580)]
    dump = parse_dump(_dump(b"SBD3", frames, [*totals, 0, 0x811C9DC5]))
    line = totals_line(dump)
    assert "MATCH with the reference route" in line
    assert "0 tile store mismatches" in line

    cmd_summary(dump, 3507)
    out = capsys.readouterr().out
    assert "combat     660  shown 660" in out
    assert "load        54  shown 54" in out
    assert "busy       116  shown 116" in out

    totals[0] += 1
    mismatch = parse_dump(_dump(b"SBD3", frames, [*totals, 0, 0x811C9DC5]))
    assert "MISMATCH with the reference route" in totals_line(mismatch)


def test_fourth_format_counts_refreshes_by_vblank(
    capsys: pytest.CaptureFixture[str],
) -> None:
    totals = [ROUTE_TOTALS[name] for name in ("insns", "cycles", "wram", "vdp2")]
    # Every frame shown on time: ticks read 3507 or 3508 against a refresh
    # slightly longer than 3507 ticks, and each frame spans one VBlank.
    frames = [[1500, 30, 3507 + (k % 9 == 0), 1] for k in range(1920)]
    # One burst in the load window: three refreshes, repaid by two frames
    # that start late and share the following refreshes.
    frames[1309] = [9000, 30, 3 * 3507, 3]
    frames[1310] = [1000, SKIPPED, 1000, 0]
    frames[1311] = [1000, SKIPPED, 1000, 0]
    dump = parse_dump(_dump(b"SBD4", frames, [*totals, 0, 0x811C9DC5]))
    assert dump.fields == ("step", "conv", "total", "vblanks")
    cmd_summary(dump, 3507)
    out = capsys.readouterr().out
    assert "stage1     820  shown 818, 820 refreshes (VBlanks), speed 100.0%" in out
    assert "load        54  shown 52, 54 refreshes (VBlanks), speed 100.0%" in out

    profiled = [[*frame[:3], 1, 2, 3, 4, 5, frame[3]] for frame in frames[:2]]
    dump = parse_dump(_dump(b"SBD4", profiled, [*totals, 0, 0]))
    assert dump.fields[-1] == "vblanks"
    assert dump.column("vblanks") == [1, 1]
