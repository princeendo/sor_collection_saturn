"""SoR3's sound (M4.1d-sound): the driver's log on a made-up cartridge, the loop
rules that log needs, and the table of songs."""

from __future__ import annotations

import json
import os
import shutil
import subprocess
from array import array
from pathlib import Path

import pytest

from tools.pack import render_bgm_streams as bgm

REPO = Path(__file__).resolve().parents[2]
F = bgm.FRAME_MCLK

# A driver with SoR3's entries: the start loads a Z80 program, a request keeps
# D0's low byte and writes the PSG, a tick hands it over at Z80 $0017 with flag $0004
# and writes the PSG.
START = """33FC0100 00A11100 33FC0100 00A11200 43F9001A 8100 45F900A0 0000 303C07FF
14D9 51C8FFFC 33FC0000 00A11200 33FC0000 00A11100 33FC0100 00A11200 4E75"""
REQUEST = "13C000FF 9F08 13FC00BF 00C00011 4E75"
TICK = """33FC0100 00A11100 13F900FF 9F0800A0 0017 50F900A0 0004 33FC0000 00A11100
13FC009F 00C00011 4E75"""
# Bank $1D0000 bit by bit, then a loop: waits for the flag, plays the number at $0017
# (below $60: the number to $28, then the cartridge's first byte of the bank to the DAC,
# each once the chip is not busy) and is busy for more than a frame. The player is at
# $0490, where the log looks for a song's sample, the way there leads through $0331,
# where it looks for a tick's FM writes.
Z80 = """31F01F FD210040 210080 D9 3E3A 0609 320060 0F 10FA
3A0400 B7 28FA C33103"""
PLAY = """7E FE60 3017 FD360028 FD7701 FDCB007E 20FA FD36002A D9 7E D9 FD7701
0E13 0600 10FE 0D 20F9 AF 320400 C33500"""


def cartridge() -> bytes:
    rom = bytearray(0x200000)
    at = {0x1A8020: START, 0x1A8080: REQUEST, 0x1A8090: TICK}
    at |= {0x1A8120: Z80, 0x1A8431: "211700 C39004", 0x1A8590: PLAY, 0x1D0000: "C5"}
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
    args = [str(exe), str(rom), "12", str(log), "10:300155", "11:300160"]
    out = subprocess.run(args, check=True, capture_output=True, text=True).stdout
    assert {"waits 7", "song_00 6", "song_55 1", "song_60 1"} <= set(out.splitlines())
    events = bgm.read_log(log)
    psg = [(m, v) for m, p, v in events if p == 4]
    assert [v for _, v in psg] == [0x9F] * 6 + [0xBF, 0x9F] * 2  # one a tick
    for frame, k in ((10, 6), (11, 8)):  # the request half a frame before its tick
        assert 0 < psg[k][0] - (frame * F - F // 2) < F // 100
    starts = [m for m, p, _ in events if p == 6]
    assert starts[-1] > 11 * F + 7 * 3000 * 15  # each tick waits for the one before
    copies = [m for m, p, _ in events if p == 7]
    assert [v for _, p, v in events if p == 7] == list(range(4, 12))
    assert [at - m for at, m in zip(starts, copies, strict=True)] == [20 * 15] * 8
    want = []
    for at, number in zip(starts, [0] * 6 + [0x55, 0x60], strict=True):
        want.append((at, 6, number))
        if number < 0x60:  # T-states: the chip is busy for 89.6 after 56, seen at 139
            want += [(at + 37 * 15, 0, 0x28), (at + 56 * 15, 1, number)]
            want.append((at + 235 * 15, 5, 0xC5))
    assert [e for e in events if e[1] not in (4, 7)] == want
    rom.write_bytes(bytes(0x200000))
    assert subprocess.run(args, check=False, capture_output=True).returncode == 1


def moving_log() -> list[tuple[int, int, int]]:
    """A start of 250 frames, then a loop of 700. Its FM writes repeat after 350; only
    the samples' numbers tell the halves apart. Some writes come after the frame; the
    PSG's come before the copy, and those of the loop's first 10 frames differ."""
    events = []
    for f in range(100, 3000):
        phase = f - 100 if f < 350 else 250 + (f - 350) % 700
        half = phase if phase < 250 else 250 + phase % 350
        copy = f * F + 150000 + f * 7919 % 60000  # the Z80 is between two steps
        events += [(copy, 7, 0), (copy, 0, half % 256)]
        events += [(copy + 700000, 1, half * 7 % 256), (copy + 700000, 6, phase // 350)]
        events.append((f * F + 1000, 4, half * 5 % 256 ^ (f < 360)))
    return sorted(events, key=lambda e: e[0])


def test_loops_of_a_log_whose_writes_move_in_the_frame() -> None:
    with pytest.raises(ValueError, match="no loop"):
        bgm.find_loop(moving_log(), 100)
    loop = bgm.find_loop(moving_log(), 100, timed=False)
    assert (loop["period_frames"], loop["start_frame"]) == (700, 260)


@pytest.mark.parametrize(
    ("rule", "silent", "start"),
    [("exact", 0, 260), ("musical", 0, 0), ("exact", 400, None)],
)
def test_a_game_whose_driver_runs_alone_is_rendered(
    tmp_path: Path,
    monkeypatch: pytest.MonkeyPatch,
    rule: str,
    silent: int,
    start: int | None,
) -> None:
    """render_track takes the rules above for it, by `driver_alone`, and begins at the
    request's tick. A loop whose first pass is ``silent`` for a while is refused."""
    (tmp_path / "local/inputs").mkdir(parents=True)
    (tmp_path / "local/inputs/rom").write_bytes(b"")
    log = tmp_path / "log"
    events = moving_log() if rule == "exact" else notes(400, 5, 1)
    events.insert(0, (99 * F + F // 2, 0, 0x28))  # the request
    log.write_text("".join(f"{m} {p} {v:X}\n" for m, p, v in events))
    monkeypatch.setattr(bgm, "REPO", tmp_path)
    monkeypatch.setattr(bgm, "tools_dir", lambda work: work)
    monkeypatch.setattr(bgm, "sound_log", lambda *a: log)

    def pcm(*a: object) -> tuple[array[int], array[int], dict[str, int]]:
        length = int(str(a[3]))
        wave = array("h", (k * 37 % 2000 - 1000 for k in range(length)))
        quiet = silent * F * 32000 // bgm.MCLK_HZ
        wave[:quiet] = array("h", bytes(2 * quiet))
        return wave, wave[:], {}

    monkeypatch.setattr(bgm, "render_pcm", pcm)
    monkeypatch.setattr(bgm, "check_pass_difference", lambda *a: None)
    period = 700 if rule == "exact" else 400
    track = {"name": "X", "request": "0x101", "frames": 1, "period_frames": period}
    game = {"rom": "rom", "inject_frame": 100, "driver_alone": True}
    if start is None:
        with pytest.raises(ValueError, match="the loop's passes differ"):
            bgm.render_track(track | {"loop": rule}, game, tmp_path, tmp_path)
        return
    report = bgm.render_track(track | {"loop": rule}, game, tmp_path, tmp_path)
    assert (report["first_frame"], report["start_frame"]) == (100, start)
    assert report["loop_samples"] == round(period * F * 32000 / bgm.MCLK_HZ)


def test_the_render_leaves_a_samples_number_out(tmp_path: Path) -> None:
    if not (REPO / "local/vendor-src/ymfm/src").is_dir() or not shutil.which("clang"):
        pytest.skip("clang or ymfm not available")
    tools = bgm.tools_dir(tmp_path)
    dac = [(9000, 0, 0x2B), (9100, 1, 0x80)]
    dac += [(k * 5000, 5, k * 40 % 256) for k in range(2, 200)]
    heard = []
    for extra in ([], [(k * 5000 + 9, 6, 0xFF) for k in range(2, 200)]):
        log = tmp_path / "log"
        lines = [f"{m} {p} {v:X}\n" for m, p, v in sorted(dac + extra)]
        log.write_text("".join(lines))
        heard.append(bgm.render_pcm(tools, log, 0, 600, 1678, 1, tmp_path / "raw"))
    assert heard[0] == heard[1]
    assert len(set(heard[0][0])) > 100


def test_a_tool_is_built_again_when_a_source_changed(tmp_path: Path) -> None:
    source, exe, log = tmp_path / "a.c", tmp_path / "a", tmp_path / "runs"
    tool = tmp_path / "cc"
    tool.write_text(f'#!/bin/sh\necho >> "{log}"\ntouch "$2"\n')
    tool.chmod(0o755)
    for text in ("old", "old", "new", "new"):
        source.write_text(text)
        os.utime(source, (0, 0))  # its date says nothing
        bgm.build_tool(exe, [source], str(tool))
    assert log.read_text() == "\n\n"
    exe.with_name("a.sources").unlink()  # built before the check
    bgm.build_tool(exe, [source], str(tool))
    assert log.read_text() == "\n\n\n"
    bgm.build_tool(exe, [source], "sh", str(tool))
    assert log.read_text() == "\n\n\n\n"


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


def test_the_survey_doubts_a_figure_at_the_runs_end(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]
) -> None:
    monkeypatch.setattr(bgm, "tools_dir", lambda work: work)
    # The real one looks for a cartridge, which an ordinary checkout does not have.
    table = {"driver_alone": True, "inject_frame": 60}
    monkeypatch.setattr(bgm, "game_table", lambda name: table)
    for unlike, doubted in ((1500, True), (300, False)):
        log = tmp_path / "log"
        phases = [*range(unlike), *(5000 + k % 330 for k in range(700))]
        lines = (f"{(100 + f) * F} 1 {p % 251:X}\n" for f, p in enumerate(phases))
        log.write_text("".join(lines))
        monkeypatch.setattr(bgm, "sound_log", lambda *a, log=log: log)
        row = bgm.survey(0x101, 0x101, 1, tmp_path, "sor3")[0]
        assert (row["period_frames"], "doubt" in row) == (330, doubted)
    capsys.readouterr()


@pytest.mark.parametrize("before", ["", "400:10A 44:1 4:0"])
def test_what_the_log_tool_is_asked_for(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, before: str
) -> None:
    """`before` moves the song back by its longest wait and is asked for ahead of it."""
    asked: list[str] = []

    def run(args: list[str], **_: object) -> None:
        asked.extend(args[2:])
        Path(args[3]).write_text(f"{int(args[-1].split(':')[0]) * F} 0 28\n")

    monkeypatch.setattr(bgm, "tools_dir", lambda work: work)
    monkeypatch.setattr(subprocess, "run", run)
    seen: list[object] = []
    monkeypatch.setattr(bgm, "render_oneshot", lambda *a: seen.append(a[-1]))
    track = {"name": "X", "request": "0x10B", "frames": 9, "oneshot": True}
    game = {"rom": "rom", "inject_frame": 60, "driver_alone": True}
    bgm.render_track(track | {"before": before}, game, tmp_path, tmp_path)
    first = 460 if before else 60
    ahead = ["60:10A", "416:1", "456:0"] if before else []
    log = str(tmp_path / "req010b.snd")
    assert asked == [str(first + 9), log, *ahead, f"{first}:10b"]
    assert seen == [first]


def test_the_table() -> None:
    table = json.loads(bgm.TABLES.read_text())["sor3"]
    assert table["driver_alone"]
    asked = {0x100 + n for n in range(1, 0x24)} - {0x11B}
    assert [int(t["request"], 16) for t in table["tracks"]] == sorted(asked)
    # The songs that sound with what the ones before have left.
    assert [t["name"] for t in table["tracks"] if "before" in t] == ["S3_0B", "S3_15"]
    for t in table["tracks"]:
        assert t["name"] == f"S3_{t['request'][-2:]}"
        assert t.get("oneshot", False) == ("period_frames" not in t)
        assert len(t["adp_sha256"]) == 64


def test_songs_render_from_any_of_the_three_cartridges(tmp_path: Path) -> None:
    with pytest.raises(FileNotFoundError, match="sor3: no cartridge"):
        bgm.game_table("sor3", tmp_path)
    for name in (
        "streets-of-rage-3-europe.md",
        "bare-knuckle-3-japan.md",
        "streets-of-rage-3-usa.md",
    ):  # each goes before the ones already there
        (tmp_path / name).touch()
        assert bgm.game_table("sor3", tmp_path)["rom"] == name
