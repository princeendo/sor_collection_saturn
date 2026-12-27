"""The Sound Room (M1.3-sound): the songs' titles and composers in
tools/pack/bgm_tables.json, and the room's rules (its C suite) on a disc made
from them."""

from __future__ import annotations

import json
import shutil
import struct
import subprocess
import zlib
from pathlib import Path
from typing import Any

import pytest

from tools.disc import manifest
from tools.pack import pack_gallery, spak

REPO = Path(__file__).resolve().parents[2]
TABLES: dict[str, Any] = json.loads(pack_gallery.TABLES.read_text(encoding="utf-8"))
SHOWN = {
    "Yuzo Koshiro": "YUZO KOSHIRO",
    "Motohiro Kawashima": "MOTOHIRO KAWASHIMA",
    "Yuzo Koshiro, Motohiro Kawashima": "Y. KOSHIRO AND M. KAWASHIMA",
}


def header(track: dict[str, Any]) -> bytes:
    """An .ADP's header with the song's loop, its intro as the survey's run
    (frames: the intro, two loops and 600 frames) gives it."""
    loop = track.get("period_frames", 0) * 1600 // 3
    total = (track["frames"] - 600) * 1600 // 3 - loop
    start = total - loop if loop else 0
    body = struct.pack(
        ">4sHHIIII", b"SADP", 1, int(loop > 0), 32000, total, start, total
    )
    body = body.ljust(60, b"\0")
    return body + struct.pack(">I", zlib.crc32(body))


def disc(games: tuple[str, ...], packs: tuple[str, ...] = ()) -> bytes:
    songs = [
        (f"AUDIO/{t['name']}.ADP", header(t))
        for g in games
        for t in TABLES[g]["tracks"]
    ]
    return manifest.build(
        [("LAUNCHER.BIN", b"l")], songs + [(p, p.encode()) for p in packs]
    )


def test_every_song_has_a_title_and_a_composer() -> None:
    for game, count in (("sor1", 17), ("sor2", 26)):
        tracks = TABLES[game]["tracks"]
        assert len(tracks) == count
        for t in tracks:
            assert 0 < len(t["title"]) <= pack_gallery.TITLE and t["title"].isascii()
            assert t.get("composer", TABLES[game].get("composer")) in SHOWN, t["name"]
        titles = [t["title"] for t in tracks]
        assert len(set(titles)) == count or game == "sor1"  # $8D is $8E's data
    credited = {t["name"]: t["composer"] for t in TABLES["sor2"]["tracks"]}
    assert {n for n, c in credited.items() if "Kawashima" in c} == {
        "S2_05",
        "S2_09",
        "S2_0E",
        "S2_15",
    }
    assert credited["S2_05"] == "Yuzo Koshiro, Motohiro Kawashima"


def test_a_title_that_does_not_fit_or_an_unknown_composer_stops_the_pack() -> None:
    song = {"name": "S2_00", "request": "0x0100", "title": "x" * 30}
    with pytest.raises(ValueError, match="title of 30 bytes"):
        pack_gallery.pack_sound_room({"sor2": {"tracks": [song]}})
    song["title"] = ""
    with pytest.raises(ValueError, match="title of 0 bytes"):
        pack_gallery.pack_sound_room({"sor2": {"tracks": [song]}})
    song["title"] = "x" * 29
    pack = spak.parse(pack_gallery.pack_sound_room({"sor2": {"tracks": [song]}}))
    assert pack.edition == 0
    # the request, nobody credited, 0, the title and its NULs
    assert pack.data == b"\x01\0\0\0" + b"x" * 29 + bytes(7)
    song |= {"title": "x", "composer": "Somebody"}
    with pytest.raises(KeyError):
        pack_gallery.pack_sound_room({"sor2": {"tracks": [song]}})


def test_c_suite(tmp_path: Path) -> None:
    if shutil.which("clang") is None:
        pytest.skip("clang not available")
    exe = tmp_path / "test_jukebox_model"
    common, launcher = REPO / "src" / "common", REPO / "src" / "launcher"
    subprocess.run(
        [
            *("clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1"),
            *("-fsanitize=address,undefined", "-fno-sanitize-recover=all"),
            *("-DSAT_PAD_HOST", f"-I{common}", f"-I{launcher}"),
            str(REPO / "tests" / "c" / "test_jukebox_model.c"),
            *(str(launcher / n) for n in ("jukebox_model.c", "shelf_model.c")),
            *(
                str(common / n)
                for n in ("sat_crc32.c", "sat_save.c", "sat_pad.c", "sat_spak.c")
            ),
            *("-o", str(exe)),
        ],
        check=True,
    )
    packs = ("SOR1/SFX.PAK", "SOR2J/CORE_US.PAK", "SOR2J/SFX.PAK")
    (tmp_path / "both").write_bytes(disc(("sor1", "sor2"), packs))
    (tmp_path / "one").write_bytes(disc(("sor1",)))
    (tmp_path / "pak").write_bytes(pack_gallery.pack_sound_room(TABLES))
    two = (*packs, "SOR2/CORE_US.PAK", "SOR2/SFX.PAK")
    (tmp_path / "all").write_bytes(disc(("sor2",), two))
    s3 = [(f"AUDIO/S3_{n:02X}.ADP", header({"frames": 3000})) for n in range(60)]
    songs = [
        (f"AUDIO/{t['name']}.ADP", header(t))
        for g in ("sor1", "sor2")
        for t in TABLES[g]["tracks"]
    ]
    editions = ((1, 1, True, 0), (2, 2, False, 0))
    packs3 = [("SOR3/SFX_JP.PAK", b"j"), ("SOR3/SFX.PAK", b"x")]
    three = manifest.build([("LAUNCHER.BIN", b"l")], [*songs, *s3, *packs3], editions)
    (tmp_path / "three").write_bytes(three)
    (tmp_path / "japan").write_bytes(disc(("sor3",), ("SOR3/SFX_JP.PAK",)))
    discs = ("both", "one", "pak", "all", "three", "japan")
    args = [str(tmp_path / n) for n in discs]
    run = subprocess.run([str(exe), *args], capture_output=True, text=True, check=False)
    assert run.returncode == 0, run.stdout + run.stderr
    *listed, last = run.stdout.splitlines()
    assert last == "jukebox_model OK"
    assert listed == [
        f"{t['name']}|{int(t['request'], 16):04X}|{t['title']}|"
        + SHOWN[t.get("composer", TABLES[g].get("composer"))]
        for g in ("sor1", "sor2")
        for t in TABLES[g]["tracks"]
    ]


def test_two_remembered_ranges_give_what_a_search_gives(tmp_path: Path) -> None:
    if shutil.which("clang") is None:
        pytest.skip("clang not available")
    for k in range(2):
        entries = [
            spak.Entry(
                at,
                300,
                bytes((a * 7 + a // 256 + k) & 0xFF for a in range(at, at + 300)),
            )
            for at in (0x40000, 0x40200, 0x41000, 0x432F0, 0x50000)
        ]
        (tmp_path / f"{k}").write_bytes(spak.build(spak.KIND_CORE, 0, entries))
    exe, src = tmp_path / "two_hits", REPO / "src"
    subprocess.run(
        [
            *("clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1"),
            *("-fsanitize=address,undefined", "-fno-sanitize-recover=all"),
            *(f"-I{src / d}" for d in ("common", "sor2/game")),
            str(REPO / "tests" / "c" / "test_sor2_data_two_hits.c"),
            *(str(src / "common" / n) for n in ("sat_spak.c", "sat_crc32.c")),
            *("-o", str(exe)),
        ],
        check=True,
    )
    subprocess.run([str(exe), str(tmp_path / "0"), str(tmp_path / "1")], check=True)
