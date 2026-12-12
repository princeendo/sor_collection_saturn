"""Find the retail ROMs in local/inputs/ and the editions they enable (§6.1).

Every file under the input folder is a candidate: loose ROM images
(`.md`, `.gen`, `.bin`, ...) and the members of `.zip` archives. Each is
matched by SHA-256 against `references/source_inventory.json`; the editions
table below maps the verified cartridge images to the collection's
editions (`boot_handoff_t.edition_id`, `src/common/sat_bup.h`). Anything
missing is reported, not fatal: the collection builds from whatever is
present.

    python -m tools.pack.rom_catalog [INPUT_DIR] [--json OUT]
"""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
import zipfile
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import Any

REPO = Path(__file__).resolve().parents[2]
INVENTORY = REPO / "references" / "source_inventory.json"

SOR1_WORLD = "dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0"
SOR2_USA = "4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1"
SOR2_JPEU = "edeb8a10ab697b4719e3284f7713d8e3a2e06d3aafd077fcb4833fed871b59dc"
SOR3_USA = "c29f54a1f4aa65e5d2494b9e0b7da66a298fdc35e09e604acac315b5e9aaed7b"
SOR3_JP = "70d40c55c40a1db40be7e5845aaa60a39b123362b8c48a21cec7ebe6f6d1cd60"
SOR3_EU = "e9ab569b114ff1e58fc2fdc44d266858770a5b7a58f6cdd6cb491d3f71cd7a82"

# (edition, numeric id as src/common/sat_bup.h, game, cartridge SHA-256)
EDITIONS: tuple[tuple[str, int, int, str], ...] = (
    ("SOR1_USA", 0, 1, SOR1_WORLD),
    ("SOR1_JP", 1, 1, SOR1_WORLD),
    ("SOR2_USA", 2, 2, SOR2_USA),
    (
        "SOR2_JP",
        3,
        2,
        SOR2_JPEU,
    ),  # Bare Knuckle II: the JP/EU cartridge on a Japanese console
    ("SOR3_USA", 4, 3, SOR3_USA),
    ("SOR3_JP", 5, 3, SOR3_JP),
    ("SOR3_EU", 6, 3, SOR3_EU),
    (
        "SOR2_EU",
        7,
        2,
        SOR2_JPEU,
    ),  # the same cartridge on an overseas console (Q-001 (A))
)
ROM_SUFFIXES = {".md", ".gen", ".bin", ".smd"}
MAX_ROM = 4 * 1024 * 1024


@dataclass
class Found:
    sha256: str
    path: str  # file, or "archive.zip:member"
    size: int


def inventory() -> dict[str, dict[str, Any]]:
    out = {}
    for archive in json.loads(INVENTORY.read_text(encoding="utf-8")):
        for m in archive["members"]:
            out[m["sha256"]] = m
    return out


def _shown(path: Path) -> str:
    """Repo-relative when inside the repository (no home paths in records)."""
    try:
        return str(path.resolve().relative_to(REPO))
    except ValueError:
        return str(path)


def scan(input_dir: Path) -> dict[str, Found]:
    """SHA-256 -> where it was found, for every candidate image."""
    found: dict[str, Found] = {}
    if not input_dir.is_dir():
        return found
    for path in sorted(input_dir.rglob("*")):
        if not path.is_file():
            continue
        if path.suffix.lower() == ".zip":
            try:
                with zipfile.ZipFile(path) as z:
                    for info in z.infolist():
                        if info.is_dir() or info.file_size > MAX_ROM:
                            continue
                        data = z.read(info)
                        sha = hashlib.sha256(data).hexdigest()
                        found.setdefault(
                            sha,
                            Found(sha, f"{_shown(path)}:{info.filename}", len(data)),
                        )
            except zipfile.BadZipFile:
                continue
        elif path.suffix.lower() in ROM_SUFFIXES and path.stat().st_size <= MAX_ROM:
            data = path.read_bytes()
            sha = hashlib.sha256(data).hexdigest()
            found.setdefault(sha, Found(sha, _shown(path), len(data)))
    return found


def catalog(input_dir: Path) -> dict[str, Any]:
    inv = inventory()
    found = scan(input_dir)
    editions: list[dict[str, Any]] = []
    for name, eid, game, sha in EDITIONS:
        f = found.get(sha)
        editions.append(
            {
                "edition": name,
                "id": eid,
                "game": game,
                "sha256": sha,
                "present": f is not None,
                "source": f.path if f else None,
                "catalog_name": inv.get(sha, {}).get("catalog_name"),
            }
        )
    known = {sha for *_, sha in EDITIONS}
    others = [
        {"sha256": f.sha256, "source": f.path, "inventory": f.sha256 in inv}
        for f in found.values()
        if f.sha256 not in known
    ]
    games = sorted({e["game"] for e in editions if e["present"]})
    return {
        "input_dir": _shown(input_dir),
        "editions": editions,
        "games": games,
        "other_files": others,
    }


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument(
        "input_dir", type=Path, nargs="?", default=REPO / "local" / "inputs"
    )
    ap.add_argument("--json", type=Path)
    args = ap.parse_args(argv)
    cat = catalog(args.input_dir)
    for e in cat["editions"]:
        print(
            f"{e['edition']:<10} {'present' if e['present'] else 'absent '}  "
            f"{e['source'] or ''}"
        )
    print(
        f"games: {', '.join(f'SOR{g}' for g in cat['games']) or 'none'}; "
        f"{len(cat['other_files'])} other images (not editions)"
    )
    if args.json:
        args.json.write_text(json.dumps(cat, indent=1) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
