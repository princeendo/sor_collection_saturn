"""The M3.2 lift queue's batches (tools/decomp/sor1_m32.py)."""

from typing import Any

import pytest

from tools.decomp.sor1_m32 import batches, check, reached


def _cut(needs: dict[int, set[int]], size: int, limit: int) -> list[tuple[int, ...]]:
    rows: list[dict[str, Any]] = [{"entry": e} for e in needs]
    out = batches(rows, needs, dict.fromkeys(needs, size), limit)
    return [(r["entry"], r["wave"], r["batch"]) for r in out]


def test_batches_of_a_wave_do_not_need_each_other() -> None:
    needs: dict[int, set[int]] = {1: set(), 2: set(), 3: set(), 4: {1, 99}, 5: {2}}
    assert _cut(needs, 50, 100) == [
        (1, 1, 1),
        (2, 1, 1),
        (3, 1, 2),
        (4, 2, 3),
        (5, 2, 3),
    ]


def test_small_levels_share_a_batch() -> None:
    assert _cut({1: set(), 2: {1}, 3: {2}}, 10, 100) == [
        (1, 1, 1),
        (2, 1, 1),
        (3, 1, 1),
    ]


def test_a_recursive_group_is_never_split() -> None:
    needs: dict[int, set[int]] = {1: set(), 2: {3}, 3: {2, 1}}
    assert _cut(needs, 60, 100) == [(1, 1, 1), (2, 2, 2), (3, 2, 2)]


def test_the_queue_stops_on_a_dropped_entry_or_a_table_cut_short() -> None:
    routine = {"how": "call", "ranges": [["000100", "000102", "1"]]}
    manifest = {
        "routines": [{"start": "000100", **routine}],
        "tables": [
            {"kind": "pc16", "entries": ["000200"], "sites": ["000100"]},
            {"kind": "passed", "entries": ["000200"], "sites": ["000120"]},
        ],
    }
    check(manifest, [(0x200, 0x100), (0x300, 0x110), (0x300, 0x120)], set())
    with pytest.raises(SystemExit, match=r"in no table: \$000100->\$000300"):
        check(manifest, [(0x300, 0x100)], set())
    with pytest.raises(SystemExit, match=r"dropped but reached: \$000200"):
        check(manifest, [], {0x200})


def test_an_entry_kept_code_needs_is_reached() -> None:
    def routine(start: str, end: str, *callers: str) -> dict[str, Any]:
        n = str((int(end, 16) - int(start, 16)) // 2)
        return {
            "start": start,
            "ranges": [[start, end, "1" * int(n)]],
            "callers": callers,
        }

    manifest = {
        "routines": [
            routine("000100", "000110"),
            routine("000108", "000110"),
            routine("000200", "000202", "000104"),
            routine("000300", "000302"),
            routine("000400", "000402", "000300"),
        ],
        "tables": [{"entries": ["000500"], "sites": ["000106"]}],
    }
    found = reached(manifest, {0x100})
    assert {0x108, 0x200, 0x500} <= found
    assert not found & {0x300, 0x400}
