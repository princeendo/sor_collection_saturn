"""SoR3's sound (M4.1d-sound): the driver's log on a made-up cartridge, the loop
rules that log needs, and the table of songs."""

from __future__ import annotations

import json
import shutil
import subprocess
from pathlib import Path

import pytest

from tools.pack import render_bgm_streams as bgm

REPO = Path(__file__).resolve().parents[2]
F = bgm.FRAME_MCLK

# A driver with SoR3's entries: the start loads a Z80 program, a request keeps D0's
# low byte, and a tick hands it over at Z80 $0017 with the flag $0004 and writes the PSG.
START = """33FC0100 00A11100 33FC0100 00A11200 43F9001A 8100 45F900A0 0000 303C00FF
14D9 51C8FFFC 33FC0000 00A11200 33FC0000 00A11100 33FC0100 00A11200 4E75"""
REQUEST = "13C000FF 9F08 4E75"
TICK = """33FC0100 00A11100 13F900FF 9F0800A0 0017 50F900A0 0004 33FC0000 00A11100
13FC009F 00C00011 4E75"""
# Waits for the flag, writes the byte to $28 once the chip is not busy, then the DAC.
Z80 = """31001F FD210040 3A0400 B7 28FA FD360028 3A1700 FDCB007E 20FA FD7701
FD36002A FD360180 AF 320400 18DC"""


def cartridge() -> bytes:
    rom = bytearray(0x200000)
    at = {0x1A8020: START, 0x1A8080: REQUEST, 0x1A8090: TICK, 0x1A8120: Z80}
    for a, code in at.items():
        b = bytes.fromhex(code)
        rom[a : a + len(b)] = b
    for entry, to in ((0x1A8000, 0x1A8090), (0x1A8004, 0x1A8080), (0x1A8008, 0x1A8020)):
        rom[entry : entry + 4] = b"\x60\x00" + (to - entry - 2).to_bytes(2, "big")
    rom[0x1A8010:0x1A801D] = b"Ancient Music"
    rom[0x1A8100:0x1A8103] = b"\xc3\x20\x00"  # jp $0020
    return bytes(rom)


def test_the_log_of_a_made_up_driver(tmp_path: Path) -> None:
    if shutil.which("clang") is None:
        pytest.skip("clang not available")
    mdrt = REPO / "tools" / "host_ref" / "mdrt"
    exe, rom, log = tmp_path / "log", tmp_path / "rom", tmp_path / "out.snd"
    flags = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", f"-I{mdrt}"]
    src = [str(REPO / "tools/audio/sor3_sound_log.c"), str(mdrt / "m68k.c")]
    subprocess.run(["clang", *flags, *src, "-o", str(exe)], check=True)
    rom.write_bytes(cartridge())
    args = [str(exe), str(rom), "12", str(log), "10:300155"]
    subprocess.run(args, check=True, capture_output=True)
    events = bgm.read_log(log)
    for frame, byte in ((9, 0x00), (10, 0x55), (11, 0x55)):
        tick = [e for e in events if e[0] // F == frame]
        assert sorted((p, v) for _, p, v in tick) == [
            (0, 0x28),
            (1, byte),
            (4, 0x9F),
            (5, 0x80),
        ]
        at = {p: m for m, p, _ in tick}
        assert at[1] - at[0] == 59 * 15  # ld a,(nn); bit; jr; ld (iy+1),a
        assert at[5] - at[1] == 38 * 15
    rom.write_bytes(bytes(0x200000))
    assert subprocess.run(args, check=False, capture_output=True).returncode == 1


def test_loops_of_a_log_whose_writes_move_in_the_frame() -> None:
    events = []
    for f in range(100, 3000):
        phase = f - 100 if f < 350 else 250 + (f - 350) % 700
        late = f * 7919 % 5000  # the Z80 is between two steps of a sample
        events += [(f * F + late, 0, phase % 256), (f * F + late, 1, phase * 7 % 256)]
    with pytest.raises(ValueError, match="no loop"):
        bgm.find_loop(events, 100)
    loop = bgm.find_loop(events, 100, timed=False)
    assert (loop["period_frames"], loop["start_frame"]) == (700, 250)


def notes(period: int, passes: int, move: int) -> list[tuple[int, int, int]]:
    """Samples ($00-$04, port 6) in a pass, one of the last pass `move` frames late."""
    out = []
    for k in range(passes * 20):
        late = move if k == passes * 20 - 5 else 0
        out.append(((100 + k * period // 20 + late) * F, 6, k % 20 % 7))
    return out


def test_a_note_may_cross_a_frames_end() -> None:
    one = notes(400, 5, 1)
    assert bgm.find_musical_loop(one, 100, slack=1)["period_frames"] == 400
    with pytest.raises(ValueError, match="1 notes not one period"):
        bgm.find_musical_loop(one, 100)
    with pytest.raises(ValueError, match="1 notes not one period"):
        bgm.find_musical_loop(notes(400, 5, 2), 100, slack=1)


def test_the_table() -> None:
    table = json.loads(bgm.TABLES.read_text())["sor3"]
    assert table["driver_alone"]
    asked = {0x100 + n for n in range(1, 0x24)} - {0x11A, 0x11B, 0x121}
    assert [int(t["request"], 16) for t in table["tracks"]] == sorted(asked)
    for t in table["tracks"]:
        assert t["name"] == f"S3_{t['request'][-2:]}"
        assert t.get("oneshot", False) == ("period_frames" not in t)
        assert len(t["adp_sha256"]) == 64
