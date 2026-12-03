"""The RENDER default and its validation (EXP-0099): saturn/port/render_default.sh."""

from __future__ import annotations

import subprocess
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
MESSAGE = "RENDER must be native or emulated (native: sor2 only)"


def _render(game: str, render: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        ["sh", "-c", '. saturn/port/render_default.sh; render_default "$1" "$2"', "sh", game, render],
        cwd=REPO_ROOT,
        capture_output=True,
        text=True,
        check=False,
    )


def test_sor2_defaults_to_native() -> None:
    out = _render("sor2", "")
    assert out.returncode == 0 and out.stdout.strip() == "native"


def test_other_games_default_to_emulated() -> None:
    out = _render("sor1", "")
    assert out.returncode == 0 and out.stdout.strip() == "emulated"


def test_explicit_emulated_for_sor2() -> None:
    out = _render("sor2", "emulated")
    assert out.returncode == 0 and out.stdout.strip() == "emulated"


def test_unknown_render_fails() -> None:
    out = _render("sor2", "nativ")
    assert out.returncode != 0 and MESSAGE in out.stderr


def test_native_needs_sor2() -> None:
    out = _render("sor1", "native")
    assert out.returncode != 0 and MESSAGE in out.stderr
