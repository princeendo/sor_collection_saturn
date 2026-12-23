"""The SoR1 packer's address split and its tracked stream list (no cartridge)."""

from __future__ import annotations

import hashlib
import json
import shutil
import subprocess
from collections import defaultdict
from pathlib import Path
from types import SimpleNamespace
from typing import Any

import pytest

from tools.pack import pack_sor1, render_bgm_streams, spak
from tools.saturn import exec_gate


def test_rest_covers_every_byte_the_ranges_leave() -> None:
    rom = bytes(range(64))
    entries = pack_sor1.rest(rom, [(40, 8), (8, 4), (12, 4)])
    assert [(e.address, e.rom_bytes) for e in entries] == [(0, 8), (16, 24), (48, 16)]
    pack = spak.parse(spak.build(spak.KIND_CORE, 0, entries))
    assert pack.lookup(20) == rom[20:40]
    assert pack.lookup(9) is None


def test_rest_refuses_overlapping_ranges() -> None:
    with pytest.raises(ValueError, match="overlap"):
        pack_sor1.rest(bytes(64), [(0, 10), (8, 4)])


def test_layout_lists_each_stream_once_in_order() -> None:
    layout = json.loads(pack_sor1.LAYOUT.read_text())
    addresses = [int(a, 16) for _, a in layout["streams"]]
    assert addresses == sorted(set(addresses))
    assert {k for k, _ in layout["streams"]} == set(pack_sor1.UNPACK)


def test_a_stream_the_cartridge_reads_differently_stops_the_build(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    """Its extra bytes would be in no pack."""
    rom = tmp_path / "rom"
    rom.write_bytes(bytes(64))
    layout = tmp_path / "layout.json"
    digest = hashlib.sha256(bytes(64)).hexdigest()
    streams = [["kos", "000000"], ["nem", "000020"]]
    layout.write_text(json.dumps({"rom_sha256": digest, "streams": streams}))
    monkeypatch.setattr(pack_sor1, "LAYOUT", layout)
    art = [spak.Entry(0, 9, b"a"), spak.Entry(32, 8, b"b")]
    monkeypatch.setattr(pack_sor1, "unpack_streams", lambda *_: art)
    monkeypatch.setattr(pack_sor1, "reference", lambda *_: [(b"a", 8), (b"b", 10)])
    with pytest.raises(ValueError, match=r"differently: \['\$000000'\]"):
        pack_sor1.build(rom, tmp_path, tmp_path)
    # The right lengths, but other bytes than the cartridge unpacks.
    monkeypatch.setattr(pack_sor1, "reference", lambda *_: [(b"a", 9), (b"x", 8)])
    with pytest.raises(ValueError, match=r"differently: \['\$000020'\]"):
        pack_sor1.build(rom, tmp_path, tmp_path)


def test_check_streams_refuses_a_song_that_is_not_the_tables(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    (tmp_path / "AUDIO").mkdir()
    (tmp_path / "AUDIO" / "S1_81.ADP").write_bytes(b"swapped")
    header = SimpleNamespace(looping=True)
    monkeypatch.setattr(
        "tools.pack.render_bgm_streams.adp.parse", lambda _: (header, None, None)
    )
    problems = render_bgm_streams.check_streams(tmp_path, ["S1_81"], "sor1")
    assert problems == ["S1_81: not the stream bgm_tables.json names"]
    tables = json.loads(render_bgm_streams.TABLES.read_text())
    # $8D and $8E are one tune.
    for game, songs, tunes in (("sor1", 17, 16), ("sor2", 26, 26)):
        tracks = tables[game]["tracks"]
        assert (len(tracks), len({t["adp_sha256"] for t in tracks})) == (songs, tunes)


def test_the_pack_gate_fails_without_the_builds_report(tmp_path: Path) -> None:
    diag: Any = defaultdict(int)
    checks = exec_gate.check_packs(diag, "none", tmp_path, game=1)
    assert ("the build has its pack report", False) in [c[:2] for c in checks]


@pytest.mark.skipif(shutil.which("clang") is None, reason="needs clang")
def test_reference_tool_builds_and_refuses_a_missing_cartridge(tmp_path: Path) -> None:
    with pytest.raises(subprocess.CalledProcessError):
        pack_sor1.reference(tmp_path / "none", [["kos", "000000"]])


def test_a_one_shot_still_playing_when_its_log_ends_is_refused(tmp_path: Path) -> None:
    """$83 was cut at 30 s of 98.6 s and passed as a jingle."""
    frame = render_bgm_streams.FRAME_MCLK
    events = [
        (at * frame, p, v) for at in (10, 1700) for p, v in ((0, 0x28), (1, 0xF0))
    ]
    track = {"name": "S1_83", "request": "0x0083", "frames": 1800}
    with pytest.raises(ValueError, match="before the log ends"):
        render_bgm_streams.render_oneshot(
            track, {}, tmp_path, tmp_path, tmp_path, tmp_path / "log", events, 10
        )


def test_sounding_samples_ignores_the_final_constant_level() -> None:
    assert render_bgm_streams.sounding_samples([0, 900, -900, 40, 7, 8, 7, 7]) == 4
    assert render_bgm_streams.sounding_samples([7, 7]) == 0
