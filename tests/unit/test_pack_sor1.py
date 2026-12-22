"""The SoR1 packer's address split and its tracked stream list (no cartridge)."""

from __future__ import annotations

import json
import shutil
import subprocess
from pathlib import Path

import pytest

from tools.pack import pack_sor1, render_bgm_streams, spak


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
