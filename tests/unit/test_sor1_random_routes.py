"""The random *SoR1* input scripts are repeatable, and a cut game with random pads."""

import subprocess
from pathlib import Path

import pytest

from tests.parity import sor1_random_routes
from tests.parity.sor1_random_routes import GAMES, ROUTES, TICKS, main, recording


def test_scripts(tmp_path: Path) -> None:
    main(str(tmp_path / "a"), "24", "7")
    main(str(tmp_path / "b"), "24", "7")
    files = sorted((tmp_path / "a").iterdir())
    assert len(files) == 24
    assert sum(f.name.startswith("jp-") for f in files) == 12
    assert sum("free-" in f.name for f in files) == 12
    hold = subprocess.run(
        [
            "sh",
            "-c",
            ". tools/decomp/sor1_routes.sh; for r; do echo $r $(sor1_hold $r); done",
            "-",
        ]
        + [f.stem for f in files],
        cwd=ROUTES.parents[1],
        capture_output=True,
        text=True,
        check=True,
    ).stdout.splitlines()
    assert hold == [
        f.stem + ("" if "free-" in f.stem else " --hold-life") for f in files
    ]
    for f in files:
        text = f.read_text(encoding="utf-8")
        assert text == (tmp_path / "b" / f.name).read_text(encoding="utf-8")
        game = f.stem.removeprefix("jp-").removeprefix("free-").rsplit("-", 2)[0]
        steps = [(int(n), pads) for n, pads in (s.split(":") for s in text.split())]
        jp = "jp-" if f.stem.startswith("jp-") else ""
        own = [
            (int(n), pads)
            for n, pads in (
                s.split(":") for s in recording(jp, game).read_text("utf-8").split()
            )
        ]
        assert (
            2_000 + TICKS
            <= sum(n for n, _ in steps)
            < sum(n for n, _ in own) + TICKS + 30
        )
        same = next(
            i for i, (a, b) in enumerate(zip(own, steps, strict=False)) if a != b
        )
        # the last step taken over may be cut short
        cut_at = sum(n for n, _ in steps) - TICKS
        assert sum(n for n, _ in steps[: same + 1]) >= cut_at - 30
        assert all(p.count("/") == int(game[0]) - 1 for _, p in steps[-100:])


def test_japanese_games_are_cut_from_japanese_recordings(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    routes = tmp_path / "routes"
    routes.mkdir()
    for game in GAMES:
        (routes / f"{game}.txt").write_text("3000:L\n", encoding="utf-8")
    (routes / "jp-1p-axel.txt").write_text("3000:R\n", encoding="utf-8")
    monkeypatch.setattr(sor1_random_routes, "ROUTES", routes)
    main(str(tmp_path / "out"), "24")
    for f in (tmp_path / "out").iterdir():
        own = f.name.startswith("jp-") and "1p-axel" in f.name
        assert f.read_text(encoding="utf-8").split()[0].endswith("R" if own else "L")
