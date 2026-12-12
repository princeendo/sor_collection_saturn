import json
import subprocess
import sys
from pathlib import Path

import pytest

from tools.decomp import coverage_gate as gate


@pytest.fixture
def scope(tmp_path: Path) -> Path:
    for name in gate.ROUTES:
        (tmp_path / f"{name}.targets").write_bytes(b"000000 000002 1\n")
    routines = [{"start": f"{i * 2:06X}"} for i in range(2300)]
    (tmp_path / gate.MANIFEST).write_text(
        json.dumps({"game": "sor2", "routines": routines})
    )
    return tmp_path


def test_route_inventory(scope: Path) -> None:
    assert len(gate.ROUTES) == len(set(gate.ROUTES)) == 24
    assert len(gate.inventory(scope).splitlines()) == 28
    (scope / "extra.targets").touch()
    with pytest.raises(ValueError, match=r"extra\.targets"):
        gate.inventory(scope)


@pytest.mark.parametrize(
    "name", [gate.MANIFEST, "join.targets", *gate.LEDGERS.values()]
)
def test_missing_and_empty(scope: Path, name: str) -> None:
    research = scope / "research"
    research.mkdir()
    for ledger in gate.LEDGERS.values():
        (research / ledger).write_text("a\tb\n1\t2\n")
    gate.inventory(scope, scope)
    path = (research if name.endswith(".tsv") else scope) / name
    path.unlink()
    with pytest.raises((ValueError, FileNotFoundError)):
        gate.inventory(scope, scope)
    path.touch()
    with pytest.raises(ValueError):
        gate.inventory(scope, scope)


def test_duplicate_start(scope: Path) -> None:
    path = scope / gate.MANIFEST
    path.write_text(path.read_text().replace("000002", "000000"))
    with pytest.raises(ValueError, match="duplicate"):
        gate.inventory(scope)


def test_acceptance(scope: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    pin = scope / "review.sha256"
    argv = ["coverage_gate", str(scope), "--draft", str(pin)]
    monkeypatch.setattr(sys, "argv", argv)
    calls = []

    def run(cmd: list[str], *, cwd: Path) -> subprocess.CompletedProcess[list[str]]:
        assert cwd == gate.ROOT
        calls.append(cmd)
        return subprocess.CompletedProcess(cmd, 7)

    monkeypatch.setattr(subprocess, "run", run)
    assert gate.main() == 0
    assert gate.main() == 1  # refuses to overwrite
    argv[2] = "--approved"
    target = scope / "join.targets"
    target.write_bytes(b"000000 000002 2\n")
    assert gate.main() == 1
    assert not calls
    target.write_bytes(b"000000 000002 1\r\n")
    assert gate.main() == 7
    assert calls[0].count("--targets") == 24
    assert set(gate.LEDGERS).issubset(calls[0])
    assert "--defer-sound" not in calls[0]
    assert "--allow-unported" not in calls[0]
