"""Frame pacing replay (EXP-0087), on synthetic frame times."""

from collections.abc import Callable
from itertools import pairwise

from tools.saturn.pace_replay import (
    REFRESH_TICKS,
    Outcome,
    ahead,
    current,
    fifo,
    outcome,
)

FAST = 2000
SLOW = 4500  # one frame over a refresh
CONV = 200


def _run(
    policy: Callable[..., tuple[float, list[tuple[int, int]]]],
    steps: list[int],
    *args: int,
) -> Outcome:
    t, shows = policy(steps, [CONV] * len(steps), *args)
    return outcome(t, shows, len(steps))


def test_fast_frames_take_one_refresh_each() -> None:
    steps = [FAST] * 100
    for o in (_run(current, steps), _run(ahead, steps), _run(fifo, steps, 2)):
        assert o.shown == 100
        assert o.repeated == 0 and o.skipped == 0
        assert o.lost <= 1


def test_one_slow_frame_costs_current_pacing_a_refresh_but_not_step_ahead() -> None:
    steps = [FAST] * 50 + [SLOW] + [FAST] * 50
    cur = _run(current, steps)
    assert cur.repeated + cur.skipped >= 1
    ah = _run(ahead, steps)
    assert ah.repeated == 0 and ah.skipped == 0 and ah.shown == len(steps)


def test_step_ahead_shows_every_frame_in_order() -> None:
    steps = [FAST, SLOW, SLOW, FAST, SLOW, FAST] * 20
    t, shows = ahead(steps, [CONV] * len(steps))
    assert [f for _, f in shows] == list(range(len(steps)))
    vbs = [v for v, _ in shows]
    assert all(b > a for a, b in pairwise(vbs))
    assert shows[-1][0] * REFRESH_TICKS >= t


def test_fifo_one_waits_for_every_commit() -> None:
    steps = [FAST] * 10
    o = _run(fifo, steps, 1)
    assert o.shown == 10 and o.skipped == 0
