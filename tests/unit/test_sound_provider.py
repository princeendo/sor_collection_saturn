"""The Sound Room providers' tables (src/sor?/saturn/sor?_sat_provider.c)
against tools/pack/bgm_tables.json and SFX.PAK's recorded entry counts."""

import json
import re
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]


def test_tracks_match_bgm_tables() -> None:
    src = (REPO / "src/sor2/saturn/sor2_sat_provider.c").read_text()
    rows = [
        (n, int(r, 16))
        for n, r in re.findall(r'\{ "(S2_[0-9A-F]{2})", (0x[0-9A-F]{4})u \}', src)
    ]
    tracks = json.loads((REPO / "tools/pack/bgm_tables.json").read_text())["sor2"][
        "tracks"
    ]
    assert rows == [(t["name"], int(t["request"], 16)) for t in tracks]
    assert len(rows) == 26


def test_sfx_count_matches_the_pack() -> None:
    src = (REPO / "src/sor2/saturn/sor2_sat_provider.c").read_text()
    match = re.search(r"k_tracks\[0\]\)\), (\d+)u,", src)
    assert match is not None
    count = int(match.group(1))
    report = json.loads((REPO / "research/m2.1b-sor2-packer.json").read_text())[
        "pack_report"
    ]["sfx"]
    assert count == report["effects"] == 58


def test_sor1_tracks_and_counts() -> None:
    src = (REPO / "src/sor1/saturn/sor1_sat_provider.c").read_text()
    rows = [
        (n, int(r, 16))
        for n, r in re.findall(r'\{ "(S1_[0-9A-F]{2})", (0x[0-9A-F]{2})u \}', src)
    ]
    tracks = json.loads((REPO / "tools/pack/bgm_tables.json").read_text())["sor1"][
        "tracks"
    ]
    assert rows == [(t["name"], int(t["request"], 16)) for t in tracks]
    assert len(rows) == 17
    assert "sizeof k_tracks[0]), 16u," in src
