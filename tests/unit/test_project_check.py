from pathlib import Path

import pytest

from tools import project_check as check


def fixture_kit(root: Path) -> Path:
    rows = []
    for variant in check.VARIANTS:
        folder = root / variant
        folder.mkdir()
        (folder / "sor-collection.bin").write_bytes(b"fixture")
        (folder / "sor-collection.cue").write_bytes(
            b'FILE "sor-collection.bin" BINARY\n'
        )
    for name in check.DOCUMENTS:
        (root / name).write_bytes(b"notes")
    for path in sorted(root.rglob("*")):
        if path.is_file():
            rows.append(f"{check.digest(path)}  {path.relative_to(root).as_posix()}")
    pin = root / "trusted"
    pin.write_text("\n".join(rows))
    (root / "SHA256SUMS").write_bytes(pin.read_bytes())
    return pin


def test_full_and_partial(tmp_path: Path) -> None:
    pin = fixture_kit(tmp_path)
    assert not check.kit(tmp_path, pin=pin)
    (tmp_path / "SOR2-M23-JP/sor-collection.bin").unlink()
    assert check.kit(tmp_path, pin=pin)
    assert not check.kit(tmp_path, partial=True, pin=pin)
    (tmp_path / "SOR2-M23/sor-collection.bin").write_bytes(b"bad")
    assert check.kit(tmp_path, partial=True, pin=pin)


def test_cue_reference(tmp_path: Path) -> None:
    pin = fixture_kit(tmp_path)
    cue = tmp_path / "SOR2-M23/sor-collection.cue"
    old = check.digest(cue)
    cue.write_bytes(b'FILE "../wrong.bin" BINARY\n')
    pin.write_text(pin.read_text().replace(old, check.digest(cue), 1))
    assert any("reference" in err for err in check.kit(tmp_path, True, pin))


@pytest.mark.parametrize(
    "line", ["a" * 64 + "  ../other", "bad", "a" * 64 + "  README.txt"]
)
def test_untrusted_manifest(tmp_path: Path, line: str) -> None:
    pin = fixture_kit(tmp_path)
    with (tmp_path / "SHA256SUMS").open("a") as f:
        f.write("\n" + line)
    assert check.kit(tmp_path, pin=pin)


def test_memory(tmp_path: Path) -> None:
    path = tmp_path / "footprint.txt"
    most = "SOR{} __end=0x060F8000 bin=353894\n"
    over = "SOR{} __end=0x060F8001 bin=353895\n"
    path.write_text(most.format(1) + most.format(2))
    assert not check.footprint(path)
    path.write_text(over.format(1) + most.format(2))
    assert len(check.footprint(path)) == 2
    path.write_text(most.format(1) + over.format(2))
    assert len(check.footprint(path)) == 2
    path.write_text(most.format(2))
    with pytest.raises(ValueError):
        check.footprint(path)


def test_board(tmp_path: Path) -> None:
    path = tmp_path / "tasks.md"
    tick = chr(96)
    path.write_text(
        """## Completed Foundation
| 'A' | Done | 'B' | [record](missing.md) |
| 'B' | Ready | 'A', 'Z' | b |
| 'C' | Blocked (roll-up) | 'A' | c |
""".replace("'", tick)
    )
    errors = str(check.board(path))
    for reason in ("missing.md", "unknown", "Cycle", "waiting", "stale"):
        assert reason in errors


def test_repository_inventory_and_board() -> None:
    inventory = check.manifest(check.PIN)
    record = (check.ROOT / "research/m2.3-hardware-signoff.md").read_text(
        encoding="utf-8"
    )
    assert len(inventory) == 12
    for variant in check.VARIANTS:
        row = next(
            line
            for line in record.splitlines()
            if line.startswith(f"| `{variant}` | `")
            and inventory[f"{variant}/sor-collection.bin"] in line
        )
        assert row
        assert inventory[f"{variant}/sor-collection.cue"] in record
    assert not check.board(check.ROOT / "TASKS.md")
