"""tools/pack/rom_catalog.py on synthetic inputs (no ROMs needed)."""

from __future__ import annotations

import hashlib
import zipfile
from pathlib import Path

import pytest

from tools.pack import rom_catalog


def test_loose_and_zipped_images_map_to_editions(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    usa, jp = b"usa cart" * 64, b"jp cart" * 64
    monkeypatch.setattr(
        rom_catalog,
        "EDITIONS",
        (
            ("SOR2_USA", 2, 2, hashlib.sha256(usa).hexdigest()),
            ("SOR2_JP", 3, 2, hashlib.sha256(jp).hexdigest()),
            ("SOR3_USA", 4, 3, "0" * 64),
        ),
    )
    (tmp_path / "a.md").write_bytes(usa)
    with zipfile.ZipFile(tmp_path / "b.zip", "w") as z:
        z.writestr("inner/b.md", jp)
        z.writestr("readme.txt", b"not a rom")
    (tmp_path / "c.md").write_bytes(b"unknown image")
    cat = rom_catalog.catalog(tmp_path)
    eds = {e["edition"]: e for e in cat["editions"]}
    assert eds["SOR2_USA"]["present"] and eds["SOR2_USA"]["source"].endswith("a.md")
    assert eds["SOR2_JP"]["present"] and eds["SOR2_JP"]["source"].endswith(
        "b.zip:inner/b.md"
    )
    assert not eds["SOR3_USA"]["present"]
    assert cat["games"] == [2]
    assert len(cat["other_files"]) == 2  # c.md and the zip's readme


def test_missing_folder_is_not_fatal(tmp_path: Path) -> None:
    cat = rom_catalog.catalog(tmp_path / "absent")
    assert cat["games"] == [] and not any(e["present"] for e in cat["editions"])


def test_edition_ids_match_sat_bup() -> None:
    text = (Path(__file__).resolve().parents[2] / "src/common/sat_bup.h").read_text()
    for name, eid, _, _ in rom_catalog.EDITIONS:
        assert f"ED_{name} = {eid}" in text
