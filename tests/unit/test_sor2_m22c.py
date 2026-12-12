"""M2.2c lift queue (tools/decomp/sor2_m22c.py): synthetic runs, no cartridge."""

from __future__ import annotations

from pathlib import Path

from tools.decomp import sor2_m22c


def test_order_queue_puts_callees_first_then_the_earliest_route_and_tick() -> None:
    # 0x100 calls 0x200; 0x300 and 0x310 call each other; 0x400 only a
    # one-player route runs; 0x500 is lifted.
    edges = {
        0x100: {0x200},
        0x200: set(),
        0x300: {0x310},
        0x310: {0x300},
        0x400: set(),
        0x500: set(),
    }
    runs = {
        0x100: (0, "2p-ab-brawl", 20000, "stage 2"),
        0x200: (0, "2p-ab-brawl", 30000, "stage 3"),
        0x300: (0, "2p-ab-brawl", 25000, "stage 2"),
        0x310: (0, "2p-ab-brawl", 26000, "stage 2"),
        0x400: (4, "1p-brawl", 100, "boot, logos, title and attract"),
        0x500: (0, "2p-ab-brawl", 10, "boot, logos, title and attract"),
    }
    rows = sor2_m22c.order_queue(edges, {0x500}, runs)
    order = [r["entry"] for r in rows]
    assert order == [0x300, 0x310, 0x200, 0x100, 0x400]
    by = {r["entry"]: r for r in rows}
    assert by[0x300]["group"] == 2
    assert by[0x400]["route"] == "1p-brawl" and by[0x400]["first_tick"] == 100
    assert by[0x100]["callees"] == 1 and by[0x200]["callers"] == 1


def test_first_runs_prefers_the_earlier_route(tmp_path: Path) -> None:
    ctx = "0 00 14 00 02 00 00\n5 00 14 00 02 00 00\n"
    (tmp_path / "a.first").write_text("000100 5\n")
    (tmp_path / "a.ctx").write_text(ctx)
    (tmp_path / "b.first").write_text("000100 0\n000200 0\n")
    (tmp_path / "b.ctx").write_text(ctx)
    runs = sor2_m22c.first_runs(tmp_path, ("a", "b"))
    assert runs[0x100] == (0, "a", 5, "stage 2")
    assert runs[0x200] == (1, "b", 0, "stage 2")


def test_tail_edges_point_at_the_owner_of_shared_code() -> None:
    # 0x100 runs 0x100-0x10A; 0x200 runs 0x200-0x204 then jumps to 0x106,
    # inside 0x100's body.
    def r(start: str, ranges: list[list[str]]) -> dict[str, object]:
        return {"start": start, "ranges": ranges}

    routines = [
        r("000100", [["000100", "00010A", "3111"]]),
        r("000200", [["000200", "000204", "22"], ["000106", "00010A", "11"]]),
    ]
    tails = sor2_m22c.tail_edges(routines, {0x100, 0x200})
    assert tails == {0x100: set(), 0x200: {0x100}}
    runs = {0x100: (0, "a", 50, "stage 2"), 0x200: (0, "a", 10, "stage 2")}
    rows = sor2_m22c.order_queue({0x100: set(), 0x200: set()}, set(), runs, tails)
    assert [x["entry"] for x in rows] == [0x100, 0x200]
    assert rows[1]["tails"] == "$000100" and rows[0]["tails"] == "-"


def test_every_route_has_a_run_and_a_script() -> None:
    """Each name in ROUTES is run by tools/decomp/sor2_m22c.sh, and each
    hand route has its input script (nohold and join come from elsewhere)."""
    repo = Path(__file__).resolve().parents[2]
    sh = (repo / "tools" / "decomp" / "sor2_m22c.sh").read_text()
    for route in sor2_m22c.ROUTES:
        assert f" {route} " in sh or f" {route}\n" in sh or f" {route};" in sh, route
        if route not in ("nohold", "join"):
            assert (repo / "research" / "m2.2a-routes" / f"{route}.txt").is_file(), (
                route
            )
    assert len(set(sor2_m22c.ROUTES)) == len(sor2_m22c.ROUTES)
