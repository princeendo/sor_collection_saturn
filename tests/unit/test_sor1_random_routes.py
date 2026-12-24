"""The random *SoR1* input scripts are repeatable, and a cut game with random pads."""

import subprocess
from pathlib import Path

from tests.parity.sor1_random_routes import ROUTES, TICKS, main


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
        whole = sum(
            int(s.split(":")[0])
            for s in (ROUTES / f"{game}.txt").read_text(encoding="utf-8").split()
        )
        assert 2_000 + TICKS <= sum(n for n, _ in steps) < whole + TICKS + 30
        assert all(p.count("/") == int(game[0]) - 1 for _, p in steps[-100:])
