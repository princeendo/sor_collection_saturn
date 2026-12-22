"""The M3.2 lift queue's batches (tools/decomp/sor1_m32.py)."""

from typing import Any

from tools.decomp.sor1_m32 import batches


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
