"""Every @mutant of the parity specs still changes its routine's source.

The parity gates report a mutant whose text is gone, but they need the
cartridge and are seldom run whole; a rewritten source leaves such a mutant
behind (M2.3-stale-mutants). The expressions go through sed, as there.
"""

from __future__ import annotations

import re
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import pytest

from tools.decomp import sor3_parity

REPO_ROOT = Path(__file__).resolve().parents[2]


def stale(source: Path, expressions: list[str]) -> list[str]:
    """The expressions that substitute nothing.

    One sed run tries them all on each line: a run each took half a minute.
    """
    script = "h\n" + "".join(
        f"g\nt r{i}\n:r{i}\n{expr}\nt h{i}\nb n{i}\n:h{i}\ns/.*/{i}/p\n:n{i}\n"
        for i, expr in enumerate(expressions)
    )
    run = subprocess.run(
        ["sed", "-n", "-f", "/dev/stdin", str(source)],
        input=script,
        capture_output=True,
        text=True,
        check=True,
    )
    return [
        expr for i, expr in enumerate(expressions) if str(i) not in run.stdout.split()
    ]


def test_stale_finds_the_dead_one(tmp_path: Path) -> None:
    source = tmp_path / "a.c"
    source.write_text("x = 1;\ny = 2;\n")
    assert stale(source, ["s/x = 1/x = 2/", "s/z = 1/z = 2/", "s/y = 2;//"]) == [
        "s/z = 1/z = 2/"
    ]


@pytest.mark.parametrize("game", ["sor1", "sor2"])
def test_every_mutant_changes_its_source(game: str) -> None:
    jobs: dict[Path, list[str]] = {}
    for source in (REPO_ROOT / "src" / game / "game").glob("*.c"):
        for entry in re.findall(r"@routine \$([0-9A-F]{6})", source.read_text()):
            spec = REPO_ROOT / "tests/parity" / game / f"{entry}.c"
            if spec.exists():
                jobs.setdefault(source, []).extend(
                    re.findall(r"^ \* @mutant (.*)$", spec.read_text(), re.M)
                )
    assert jobs
    with ThreadPoolExecutor() as pool:
        dead = list(pool.map(stale, jobs, jobs.values()))
    assert [
        (source.name, expr)
        for source, exprs in zip(jobs, dead, strict=True)
        for expr in exprs
    ] == []


def test_every_mutant_of_sor3_finds_its_place() -> None:
    # Its specs give two texts; mutate() stops if the first is not there once.
    sources = [p.read_text() for p in (REPO_ROOT / "src/sor3/game").glob("*_b*.c")]
    specs = list((REPO_ROOT / "tests/parity/sor3").glob("*.c"))
    assert specs
    for spec in specs:
        tag = f"@routine ${spec.stem}".replace("$JP", "JP $")
        [source] = [s for s in sources if tag in s]
        for old, new in sor3_parity.read_spec(spec.read_text()).mutants:
            sor3_parity.mutate(source, spec.stem, old, new)
