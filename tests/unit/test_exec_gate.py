"""Host checks for the M0.2 disc and gate tooling (no emulator, no ROMs)."""

from __future__ import annotations

import hashlib
import os
import re
import signal
import struct
import time
import wave
import zlib
from collections import defaultdict
from dataclasses import replace
from pathlib import Path
from typing import Any

import pytest

from tools.disc import manifest
from tools.pack import adp
from tools.saturn import exec_gate

REPO_ROOT = Path(__file__).resolve().parents[2]


def test_manifest_round_trip_and_layout() -> None:
    files = [("SOR2.BIN", b"\x01" * 100), ("LAUNCHER.BIN", b"\x02" * 37)]
    blob = manifest.build(files)
    assert blob[:4] == b"SJMF"
    assert struct.unpack_from(">HH", blob, 4) == (2, 2)
    # sat_manifest.h: 24-byte entries + CRC, then the (empty) M0.3 extension.
    assert len(blob) == 8 + 2 * 24 + 4 + 12 + 4
    assert manifest.parse_extension(blob) == {"editions": [], "files": [], "tracks": []}
    entries = manifest.parse(blob)
    assert [e["name"] for e in entries] == ["LAUNCHER.BIN", "SOR2.BIN"]  # by target
    assert entries[1] == {
        "name": "SOR2.BIN",
        "target": 2,
        "size": 100,
        "crc32": zlib.crc32(b"\x01" * 100),
    }


@pytest.mark.parametrize(
    "files",
    [
        [("SOR1.BIN", b"x")],  # no launcher
        [("LAUNCHER.BIN", b"")],  # empty
        [("LAUNCHER.BIN", b"x" * (400 * 1024 + 1))],  # over the 400 KiB cap
        [("LAUNCHER.BIN", b"x"), ("SOR1.BIN", b"x" * 409_601)],
        [("LAUNCHER.BIN", b"x"), ("SOR2.BIN", b"x" * 409_601)],
        [("LAUNCHER.BIN", b"x"), ("SOR3.BIN", b"x" * 847_873)],  # its own limit
        [("LAUNCHER.BIN", b"x"), ("LAUNCHER.BIN", b"y")],  # duplicate
    ],
)
def test_manifest_rejects(files: list[tuple[str, bytes]]) -> None:
    with pytest.raises(ValueError):
        manifest.build(files)


def test_manifest_takes_each_program_at_its_limit() -> None:
    sizes = {"LAUNCHER.BIN": 409_600, "SOR1.BIN": 409_600, "SOR2.BIN": 409_600}
    sizes["SOR3.BIN"] = 847_872
    blob = manifest.build([(name, b"x" * n) for name, n in sizes.items()])
    assert {e["name"]: e["size"] for e in manifest.parse(blob)} == sizes


def test_every_place_holds_the_same_limits() -> None:
    """The link, the build, the manifest and the loader (tests/c/test_sat_exec.c
    checks the loader's two numbers against the same figures)."""

    def text(path: str) -> str:
        return (REPO_ROOT / path).read_text(encoding="utf-8")

    assert (manifest.MAX_EXEC_BYTES, manifest.MAX_SOR3_BYTES) == (409_600, 847_872)
    link = "<= (DEFINED (__exec_max) ? __exec_max : 409600)"
    assert link in text("saturn/disc/footprint.x")
    make = text("saturn/disc/Makefile")
    assert make.count("__exec_max=") == 1
    before_script = make.split("-T,footprint.x")[0]  # DEFINED sees no later symbol
    sor3 = before_script.split("ifeq ($(TARGET),sor3)")[1].split("\nelse\n")
    assert (
        len(sor3) == 2 and "\nSH_LDFLAGS += -Wl,--defsym=__exec_max=847872" in sor3[0]
    )
    build = text("saturn/disc/build_collection.sh")
    assert "max=409600\n" in build
    assert '[ "$target" != sor3 ] || max=847872\n' in build
    loader = text("tests/c/test_sat_exec.c")
    assert "SAT_EXEC_MAX_BYTES == 409600u" in loader
    assert "SAT_SOR3_MAX_BYTES == 847872u" in loader


def test_manifest_crc_is_checked() -> None:
    blob = bytearray(manifest.build([("LAUNCHER.BIN", b"abc")]))
    blob[10] ^= 1
    with pytest.raises(ValueError):
        manifest.parse(bytes(blob))


def test_manifest_extension_lists_packs_tracks_and_editions() -> None:
    from tools.pack import adp

    pcm = [int(1000 * (i % 50)) for i in range(40_000)]
    hb = adp.loop_head_bytes(500)
    stream, _hdr = adp.build(
        pcm[:36_000], pcm[:36_000], adp.RATE, (500, 36_000), (pcm[:hb], pcm[:hb])
    )
    packs = [("SOR2/SFX.PAK", b"\x05" * 300), ("AUDIO/S2_13.ADP", stream)]
    blob = manifest.build(
        [("LAUNCHER.BIN", b"x")], packs, [(2, 2, True, 0x4A314EDB), (3, 2, False, 1)]
    )
    ext = manifest.parse_extension(blob)
    assert [f["path"] for f in ext["files"]] == ["AUDIO/S2_13.ADP", "SOR2/SFX.PAK"]
    assert ext["files"][1] == {
        "path": "SOR2/SFX.PAK",
        "size": 300,
        "crc32": zlib.crc32(b"\x05" * 300),
    }
    assert ext["tracks"] == [
        {
            "game": 2,
            "number": 0x13,
            "file": 0,
            "loop_start": 500,
            "loop_end": 36_000,
            "total": 36_000,
            "loop": True,
        }
    ]
    assert ext["editions"][0] == {
        "id": 2,
        "game": 2,
        "present": True,
        "playable": False,  # one pack of the 24 is not enough
        "sha256_4": 0x4A314EDB,
    }
    assert (
        manifest.parse(blob)[0]["name"] == "LAUNCHER.BIN"
    )  # the launcher's view is unchanged
    bad = bytearray(blob)
    bad[-10] ^= 1
    with pytest.raises(ValueError):
        manifest.parse_extension(bytes(bad))


def test_manifest_entry_size_matches_c_header() -> None:
    text = (REPO_ROOT / "src" / "common" / "sat_manifest.h").read_text(encoding="utf-8")
    assert "sizeof(sat_manifest_entry_t) == 24" in text
    assert "0x534A4D46u" in text and manifest.MAGIC == b"SJMF"


def test_diag_fields_cover_the_struct() -> None:
    fields = exec_gate.diag_fields()
    assert fields[0] == "magic" and fields[-1] == "self_crc"
    # Low WRAM 0x002FE000 up to the switch stub's stack (top 0x002FEE00):
    # keep 1 KiB for it.
    assert 4 * len(fields) <= 0xE00 - 0x400
    assert len(fields) == len(set(fields))
    text = (REPO_ROOT / "src" / "common" / "sat_diag.h").read_text(encoding="utf-8")
    body = text.split("sat_diag fields begin")[1].split("sat_diag fields end")[0]
    # Every member is a uint32_t, so the parser's offsets are 4 * index.
    members = [m for m in re.findall(r"^\s*(\w+)\s+\w+;", body, re.MULTILINE)]
    assert set(members) == {"uint32_t"} and len(members) == len(fields)


def test_read_diag_handles_mednafen_word_order() -> None:
    fields = exec_gate.diag_fields()
    be = bytearray(0x100000)
    values = list(range(1, len(fields) + 1))
    values[0] = exec_gate.DIAG_MAGIC
    struct.pack_into(f">{len(fields)}I", be, exec_gate.DIAG_OFFSET, *values)
    swapped = bytearray(be)
    swapped[0::2], swapped[1::2] = be[1::2], be[0::2]  # host-order 16-bit words
    d = exec_gate.read_diag(exec_gate._saturn_order(bytes(swapped)))
    assert d["magic"] == exec_gate.DIAG_MAGIC and d[fields[1]] == 2


def _bup_image(files: list[tuple[str, str, bytes]]) -> bytes:
    """A synthetic image in the documented format (the parser's own docstring)."""
    blk = exec_gate.BLOCK
    image = bytearray(0x8000)
    image[0:16] = b"BackUpRam Format"
    nxt = 2
    for name, comment, data in files:
        header = (
            name.encode().ljust(11, b"\0")
            + b"\x01"
            + comment.encode().ljust(10, b"\0")
            + struct.pack(">II", 0, len(data))
        )
        # find how many extra blocks: stream = header + list + 0 + data over
        # 60-byte payloads
        extra = 0
        while True:
            stream_len = len(header) + 2 * extra + 2 + len(data)
            if (stream_len + (blk - 4) - 1) // (blk - 4) <= 1 + extra:
                break
            extra += 1
        blocks = list(range(nxt, nxt + 1 + extra))
        nxt += 1 + extra
        stream = (
            header + b"".join(struct.pack(">H", b) for b in blocks[1:]) + b"\0\0" + data
        )
        for i, b in enumerate(blocks):
            tag = b"\x80\0\0\0" if i == 0 else b"\0\0\0\0"
            chunk = stream[i * (blk - 4) : (i + 1) * (blk - 4)]
            image[b * blk : b * blk + 4 + len(chunk)] = tag + chunk
    return bytes(image)


def test_bup_parser_reads_block_lists_across_blocks() -> None:
    big = (
        bytes(range(256)) * 8
    )  # 2,048 bytes: the block list spills past the head block
    image = _bup_image(
        [("FOREIGN_SAV", "OTHER GAME", b"x" * 300), ("SOR_COLL_01", "SOR JAM", big)]
    )
    files = {f.name: f for f in exec_gate.bup_files(image)}
    assert (
        files["FOREIGN_SAV"].comment == "OTHER GAME"
        and files["FOREIGN_SAV"].size == 300
    )
    assert len(files["FOREIGN_SAV"].blocks) == 6  # as the BIOS counted it in M0.2
    assert len(files["SOR_COLL_01"].blocks) > 13
    assert files["SOR_COLL_01"].blocks[0] == 8


def test_bup_file_data_round_trip() -> None:
    big = bytes(range(256)) * 5  # 1,280 bytes, a v2 record's size
    image = bytearray(
        _bup_image(
            [("FOREIGN_SAV", "OTHER GAME", b"x" * 300), ("SOR_COLL_01", "SOR JAM", big)]
        )
    )
    files = {f.name: f for f in exec_gate.bup_files(bytes(image))}
    assert exec_gate.file_data(bytes(image), files["SOR_COLL_01"]) == big
    new = bytes(reversed(big))
    exec_gate.put_file_data(image, files["SOR_COLL_01"], new)
    assert exec_gate.file_data(bytes(image), files["SOR_COLL_01"]) == new
    assert exec_gate.file_data(bytes(image), files["FOREIGN_SAV"]) == b"x" * 300


def test_bup_check_flags_a_changed_foreign_save() -> None:
    before = _bup_image([("FOREIGN_SAV", "OTHER GAME", b"x" * 300)])
    after = bytearray(before)
    after[2 * exec_gate.BLOCK + 40] ^= 1
    d = {
        "magic": exec_gate.DIAG_MAGIC,
        "verdict": exec_gate.PASS,
        "script_tick": 1,
        "bup_block_size": 64,
        "bup_warned": 1,
        "bup_fit_count": 0,
        "boots_launcher": 2,
        "shelf_frames": 0,
    }
    checks = {
        name: ok
        for name, ok, _ in exec_gate.check_bup(d, before, bytes(after), full=True)
    }
    assert checks["foreign save FOREIGN_SAV unchanged"] is False
    same = {
        name: ok for name, ok, _ in exec_gate.check_bup(d, before, before, full=True)
    }
    assert all(same.values())


RECORD = REPO_ROOT / "research" / "m0.2-libsor-saturn.json"


def _recorded_diag(run: str) -> dict[str, int]:
    import json

    diag = json.loads(RECORD.read_text(encoding="utf-8"))["runs"][run]["diag"]
    assert isinstance(diag, dict)
    return diag


@pytest.mark.parametrize(
    "run,flow,cart",
    [
        ("switch-none", "switch", "none"),
        ("switch-extram4", "switch", "extram4"),
        ("fault-none", "fault", "none"),
        ("fault-extram4", "fault", "extram4"),
    ],
)
def test_recorded_runs_pass_the_tightened_checks(
    run: str, flow: str, cart: str
) -> None:
    checks = exec_gate.FLOWS[flow](_recorded_diag(run), cart)
    assert [name for name, ok, _ in checks if not ok] == []


def test_fault_check_asks_for_the_game_that_was_started() -> None:
    d = _recorded_diag("fault-none")
    d = d | {"boots_sor1": d["boots_sor2"], "boots_sor2": 0}
    last = "launcher reached once the failures cleared"
    for game, want in ((1, []), (2, [last])):
        checks = exec_gate.check_fault(d, "none", game)
        assert [name for name, ok, _ in checks if not ok] == want


def test_sor3_must_have_found_its_own_image_whole() -> None:
    own = "SoR3's image in High WRAM equals the disc's file at every start"
    d = _recorded_diag("switch-none")
    for starts, bad, want in (
        ((1, 1, 1), 0, []),
        ((0, 0, 1), 0, []),  # native games do not check themselves
        ((1, 1, 0), 0, [own]),  # the other stubs' checks are not SoR3's
        ((0, 0, 2), 0, [own]),
        ((1, 1, 1), 1, [own]),
    ):
        run = {f"self_sor{n}": k for n, k in enumerate(starts, 1)}
        run |= {"self_bad": bad, "self_bytes": 9, "self_crc": 1}
        got = exec_gate.check_switch(d | run, "none")
        assert [name for name, ok, _ in got if not ok] == want


def test_checks_fail_on_missing_evidence() -> None:
    d = dict(_recorded_diag("switch-none"))
    d["game_frame_at_stage"] = d["game_frame_at_jump"] = 0  # no frame counted at all
    d["crc_checks"] = 0  # switches never CRC-checked
    failed = {name for name, ok, _ in exec_gate.check_switch(d, "none") if not ok}
    assert failed == {
        "game frame did not advance after staging began",
        "every switch CRC-checked, no failure or retry",
    }


def test_bup_check_needs_a_foreign_save_and_an_unchanged_full_image() -> None:
    d = {
        "magic": exec_gate.DIAG_MAGIC,
        "verdict": exec_gate.PASS,
        "script_tick": 1,
        "bup_block_size": 64,
        "bup_warned": 1,
        "bup_fit_count": 0,
        "boots_launcher": 2,
        "shelf_frames": 0,
    }
    empty = _bup_image([])
    checks = {
        name: ok for name, ok, _ in exec_gate.check_bup(d, empty, empty, full=True)
    }
    assert checks["seed image holds a foreign save"] is False
    before = _bup_image([("FOREIGN_SAV", "OTHER GAME", b"x" * 300)])
    after = bytearray(before)
    after[40 * exec_gate.BLOCK] ^= 1  # a free block changes; no file's bytes do
    checks = {
        name: ok
        for name, ok, _ in exec_gate.check_bup(d, before, bytes(after), full=True)
    }
    assert checks["foreign save FOREIGN_SAV unchanged"] is True
    assert checks["full image: byte-identical after the run"] is False


def test_run_refuses_frame_times_without_the_capture(tmp_path: Path) -> None:
    (tmp_path / "satiator").mkdir()
    (tmp_path / "satiator" / "x.cue").write_text("", encoding="utf-8")
    with pytest.raises(ValueError):
        exec_gate.run(
            tmp_path,
            tmp_path / "raw",
            "t",
            1,
            "none",
            None,
            None,
            frame_times=(1.0,),
            record=False,
        )


class _Clock:
    """Stands in for the time module: the recording holds 0, then 0.5, then 1 s of
    sound, whatever the load of the machine."""

    def __init__(self, raw: Path, sizes: tuple[int, ...]) -> None:
        self.raw, self.sizes, self.now = raw, list(sizes), 0.0

    def monotonic(self) -> float:
        return self.now

    def sleep(self, seconds: float) -> None:
        self.now += seconds
        # The fake has started. Its shell runs no command of its own before `exec`: a
        # shell that waits for one can lose the interrupt.
        while not (pids := [p for p in self.raw.glob("t.*/pid") if p.stat().st_size]):
            time.sleep(0.01)
        if self.sizes:
            (pids[0].parent / "capture.wav").write_bytes(bytes(self.sizes.pop(0)))


def _fake_emulator(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, *sizes: int
) -> tuple[Path, Path]:
    sat = tmp_path / "satiator"
    sat.mkdir()
    (sat / "x.cue").write_bytes(b"")
    digest = hashlib.sha256(b"").hexdigest()
    (sat / "SHA256SUMS").write_text(f"{digest}  x.cue\n", encoding="utf-8")
    home = tmp_path / "home"
    home.mkdir()
    (home / "mednafen.cfg").write_text("", encoding="utf-8")
    fake = tmp_path / "emulator"
    fake.write_text(
        '#!/bin/sh\ncd "$MEDNAFEN_HOME"\necho $$ > pid\nexec sleep 60\n',
        encoding="utf-8",
    )
    fake.chmod(0o755)
    # A test run started with `&` ignores SIGINT, and so would the fake.
    signal.signal(signal.SIGINT, signal.default_int_handler)
    monkeypatch.setattr(exec_gate, "MEDNAFEN", str(fake))
    monkeypatch.setattr(exec_gate, "QUIET_HOME", home)
    monkeypatch.setattr(exec_gate, "time", _Clock(tmp_path / "raw", sizes))
    return tmp_path, tmp_path / "raw"


def test_run_waits_for_the_recording_to_hold_the_time(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    build, raw = _fake_emulator(tmp_path, monkeypatch, 0, 88200, 176400, 999)
    out = exec_gate.run(build, raw, "t", 1, "none", None, None, record=False, wav=True)
    assert (out / "capture.wav").stat().st_size == 176400


def test_run_stops_waiting_at_four_times_the_length(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    build, raw = _fake_emulator(tmp_path, monkeypatch, 1, 2, 3, 4, 5)
    out = exec_gate.run(build, raw, "t", 1, "none", None, None, record=False, wav=True)
    assert (out / "capture.wav").stat().st_size == 4


def test_run_ends_an_emulator_that_records_nothing(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    build, raw = _fake_emulator(tmp_path, monkeypatch)
    started = time.monotonic()
    with pytest.raises(FileNotFoundError):
        exec_gate.run(build, raw, "t", 1, "none", None, None, record=False, wav=True)
    assert time.monotonic() - started < 30  # the fake ends by itself after 60 s
    pid = int(next(raw.glob("t.*/pid")).read_text(encoding="utf-8"))
    with pytest.raises(ProcessLookupError):
        os.kill(pid, 0)


@pytest.mark.parametrize(
    ("locked", "seconds", "match_ok", "effects_ok"),
    [
        (True, 0.4, True, True),
        (False, 0.4, False, False),  # one channel lags the other
        (True, 4.5, True, False),  # one channel drops out
    ],
)
def test_the_song_test_judges_the_recording(
    locked: bool,
    seconds: float,
    match_ok: bool,
    effects_ok: bool,
    tmp_path: Path,
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    events = [
        {"side": side, "start": 0, "end": round(seconds * 44100)}
        for side in ("left", "right")
    ]
    play = {
        "seams": [],
        "locked": locked,
        "left_resid_db": -60.0,
        "right_resid_db": -60.0,
        "left_gain": 0.84,
        "events": events,
        "scan_complete": True,
        "stops_early": False,
        "quiet_max_rms": 1.0,
    }
    monkeypatch.setattr(
        "tools.saturn.audio_gate.check", lambda *_: {"plays": [play, play]}
    )
    run = tmp_path / "run"
    stream = tmp_path / "build" / "cd" / "AUDIO" / "X.ADP"
    for f in (run / "capture.wav", stream):
        f.parent.mkdir(parents=True)
        f.touch()
    header = adp.build([0], [0], adp.RATE, None)[1]
    stream.write_bytes(replace(header, looping=True).pack())
    diag = defaultdict(int, audio_sfx_played=4)
    checks = exec_gate.check_audio(diag, "none", tmp_path / "build", run, track="X.ADP")
    rows = [ok for name, ok, _ in checks if "host decode" in name]
    assert rows == [match_ok, match_ok, effects_ok]


@pytest.mark.parametrize(
    ("wraps", "sounds_on", "want"),
    [
        (0, False, [True, True, True, True]),
        (1, False, [False, True, True, True]),
        (0, True, [True, False, False, False]),
    ],
)
def test_a_song_that_does_not_loop_must_end(
    wraps: int,
    sounds_on: bool,
    want: list[bool],
    tmp_path: Path,
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    play = {
        "seams": [],
        "locked": True,
        "left_resid_db": -60.0,
        "right_resid_db": -60.0,
        "left_gain": 0.84,
        "events": [],
        "scan_complete": True,
        "stops_early": False,
        "sounds_on": sounds_on,
        "slips": [],
        "left_blocks": [9, 9, 0.1],
        "right_blocks": [9, 9, 0.1],
        "last_sound": {"left": (9, 9), "right": (9, 9)},
        "quiet_max_rms": 1.0,
    }
    asked: list[list[int]] = []

    def check(_wav: Path, _stream: Path, plays: list[int]) -> dict[str, Any]:
        asked.append(plays)
        return {"plays": [play, play]}

    monkeypatch.setattr("tools.saturn.audio_gate.check", check)
    run = tmp_path / "run"
    stream = tmp_path / "build" / "cd" / "AUDIO" / "X.ADP"
    for f in (run / "capture.wav", stream):
        f.parent.mkdir(parents=True)
        f.touch()
    stream.write_bytes(adp.build([0], [0], adp.RATE, None)[0])
    diag = defaultdict(int, audio_wraps_total=wraps)
    checks = exec_gate.check_audio(diag, "none", tmp_path / "build", run, track="X.ADP")
    rows = [
        ok
        for name, ok, _ in checks
        if "no wrap" in name or "then silence" in name or "SFX keyed differs" in name
    ]
    assert rows == want
    assert asked == [[0, 0]]


FOREIGN = ("FOREIGN_SAV", "OTHER GAME", b"x" * 300)
SHELF_DIAG = dict.fromkeys(exec_gate.diag_fields(), 0) | {
    **{"magic": exec_gate.DIAG_MAGIC, "verdict": exec_gate.PASS, "sound_tries": 1},
    **{"heap_probe_ok": 1, "end_symbol_max": 0x06029000, "bup_init_vector": 0x7D600},
    **{"bup_lib_used": 14394, "bup_block_size": 64},
    **{"game_frame_at_stage": 631, "game_frame_at_jump": 631},
    **{"shelf_frames": 900, "shelf_ticks_max": 1500, "shelf_v1_line_max": 150},
    **{"shelf_playable": 0x8C, "shelf_swaps": 2, "switches": 2},
    **{"boots_sor2": 1, "boots_launcher": 2},
}


def _shelf_run() -> tuple[bytearray, bytearray]:
    """Low WRAM and SOR_COLL_01 with what gates/m12_shelf.pad chooses."""
    wram = bytearray(exec_gate.HANDOFF_OFFSET + 96)
    at = exec_gate.HANDOFF_OFFSET
    wram[at + 7 : at + 13] = bytes([3, 1, 1, 0, 1, 2])
    wram[at + 21 : at + 31] = bytes([1, 2, 0, 3, 4, 5, 7, 255, 0, 1])
    record = bytearray(1280)
    record[8:12] = bytes([1, 1, 0, 1])
    record[13] = 3
    record[17:19] = bytes([1, 2])
    record[45:53] = bytes([1, 2, 0, 3, 4, 5, 7, 255])
    return wram, record


def _flipped(data: bytearray, at: int) -> bytearray:
    out = bytearray(data)
    out[at] ^= 1
    return out


def test_the_shelf_flow_fails_on_each_broken_rule() -> None:
    """M1.2: frame time, dropped frames, the launch, and that the handoff and
    the saved record hold what the script chose."""
    wram, record = _shelf_run()

    def failed(d: dict[str, int], w: bytearray = wram, cart: str = "none") -> int:
        bkr = _bup_image([("SOR_COLL_01", "SOR JAM", bytes(record))])
        checks = exec_gate.check_shelf(d, cart, bytes(w), bkr, "shelf")
        return sum(not ok for _, ok, _ in checks)

    assert failed(SHELF_DIAG) == 0
    for change in (
        {"shelf_ticks_max": 1501},
        {"shelf_frames": 200},
        {"shelf_v1_line_max": 0},
        {"shelf_v1_line_max": 263},
        # what every flow asks of a run (_common)
        {"magic": 0},
        {"verdict": 0},
        {"sound_tries": 0},
        {"heap_probe_ok": 0},
        {"heap_high_water": 32 * 1024 + 1},
        {"end_symbol_max": 0x060F8001},
        {"bup_init_vector": 0},
        {"bup_lib_used": 0},
        {"bup_guard_changed": 1},
        {"shelf_late": 1},
        {"shelf_v1_dropped": 1},
        {"shelf_playable": 0x84},
        {"boots_launcher": 1},
        {"shelf_failures": 1},
        {"bup_save_rc": 1},
        {"shelf_swaps": 1},
    ):
        assert failed(SHELF_DIAG | change) >= 1, change
    assert failed(SHELF_DIAG, cart="extram4") == 1
    assert failed(SHELF_DIAG | {"cart_id": 0x5C}) == 1
    assert failed(SHELF_DIAG | {"cart_id": 0x5C}, cart="extram4") == 0
    for i in (7, 8, 9, 10, 11, 12, 21, 28, 29, 30):
        assert failed(SHELF_DIAG, _flipped(wram, exec_gate.HANDOFF_OFFSET + i)) == 2, i


ROOM_DIAG = SHELF_DIAG | {
    **{"room_frames": 7000, "room_ticks_max": 1500, "room_v1_line_max": 60},
    **{"room_songs": 26, "room_starts": 90, "room_switches": 14, "room_samples": 50},
    **{"room_heard_sor2": 0x3FFFFFF, "room_heard_synth": 0x3FFFFFF},
    **{"room_bank_crc": 7, "room_pak_crc": 7, "room_loops_max": 3},
    **{"room_level_max_l": 9, "room_level_max_r": 9, "room_level_moves": 900},
    **{"room_opens": 2, "room_leaves": 2},
}


def test_the_sound_room_flows_fail_on_each_broken_rule() -> None:
    def failed(check: Any, d: dict[str, int], cart: str = "none") -> int:
        return sum(not ok for _, ok, _ in check(d, cart))

    both = (exec_gate.check_room, exec_gate.check_room_loop)
    for check in both:
        assert failed(check, ROOM_DIAG) == 0
        assert failed(check, ROOM_DIAG, "extram4") == 1
        assert failed(check, ROOM_DIAG | {"cart_id": 0x5C}, "extram4") == 0
        for change in (
            {"verdict": 0},
            {"room_frames": 200},
            {"room_ticks_max": 1501},
            {"room_late": 1},
            {"room_v1_dropped": 1},
            {"room_v1_line_max": 0},
            {"room_v1_line_max": 263},
            {"room_songs": 25},
            {"room_starts": 0},
            {"room_fails": 1},
            {"room_switches": 2},
            {"room_switch_fails": 1},
            {"room_bank_crc": 8},
            {"room_bank_crc": 0, "room_pak_crc": 0},
            {"room_cd_errors": 1},
            {"room_starves": 1},
            {"room_slips": 1},
            {"room_faults": 1},
            {"room_level_max_l": 0},
            {"room_level_max_r": 0},
            {"room_level_moves": 100},
        ):
            assert failed(check, ROOM_DIAG | change) == 1, change
        least = {"room_frames": 201, "room_starts": 1, "room_switches": 3}
        least |= {"room_v1_line_max": 262, "room_level_moves": 101}
        least |= {"room_level_max_l": 1, "room_level_max_r": 1}
        assert failed(check, ROOM_DIAG | least) == 0
    for change in (
        {"room_heard_sor2": 0x3FFFFFE},
        {"room_heard_synth": 0x1FFFFFF},
        {"room_samples": 49},
        {"room_opens": 1},
        {"room_leaves": 1},
        {"boots_sor2": 0},
        {"boots_launcher": 1},
        {"shelf_failures": 1},
        {"switches": 0},
        {"crc_fails": 1},
        {"retry_screens": 1},
    ):
        assert failed(exec_gate.check_room, ROOM_DIAG | change) == 1, change
    assert failed(exec_gate.check_room_loop, ROOM_DIAG | {"room_loops_max": 2}) == 1
    long = ROOM_DIAG | {"room_frames": 180000, "room_samples": 3000}
    assert failed(exec_gate.check_room_long, long) == 0
    for change in ({"room_heard_synth": 1}, {"room_samples": 9}, {"room_frames": 9000}):
        assert failed(exec_gate.check_room_long, long | change) == 1, change
    games = ROOM_DIAG | {
        **{"room_songs": 43, "room_heard_sor1": 0x1FFFF, "room_samples": 123},
        **{"room_heard_synth1": 0x1FFFF, "room_effects": 204},
    }
    assert failed(exec_gate.check_room_games, games) == 0
    for change in (
        {"room_songs": 42},
        {"room_heard_sor1": 1},
        {"room_heard_sor2": 0},
        {"room_heard_synth": 0},
        {"room_heard_synth1": 0xFFFF},
        {"room_samples": 122},
        {"room_effects": 203},
    ):
        assert failed(exec_gate.check_room_games, games | change) == 1, change


def test_the_menu_flow_fails_on_each_broken_rule() -> None:
    """M1.3-polish: the shelf's song, its switch, and the loading screen."""
    good = SHELF_DIAG | {
        **{"menu_starts": 5, "menu_plays": 5, "menu_ends": 3, "menu_toggles": 3},
        **{"room_opens": 1, "room_leaves": 1, "room_starts": 1},
        **{"boots_sor1": 2, "boots_sor2": 1, "boots_launcher": 4, "switches": 6},
        **{"loading_shown": 3, "loading_kept": 3},
    }

    def failed(d: dict[str, int], off: int = 1, cart: str = "none") -> int:
        record = bytearray(1280)
        record[exec_gate.MENU_MUSIC_OFF] = off
        bkr = _bup_image([("SOR_COLL_01", "SOR JAM", bytes(record))])
        return sum(not ok for _, ok, _ in exec_gate.check_menu(d, cart, bkr))

    assert failed(good) == 0
    assert failed(good, off=0) == failed(good, cart="extram4") == 1
    for change in (
        {"verdict": 0},
        {"shelf_ticks_max": 1501},
        {"shelf_late": 1},
        {"menu_starts": 6},
        {"menu_plays": 4},
        {"menu_ends": 2},
        {"menu_busy": 1},
        {"menu_cd_errors": 1},
        {"menu_starves": 1},
        {"menu_toggles": 2},
        {"room_leaves": 0},
        {"boots_sor2": 0},
        {"shelf_failures": 1},
        {"loading_kept": 2},
    ):
        assert failed(good | change) == 1, change
    empty = exec_gate.check_menu(good, "none", _bup_image([]))
    assert sum(not ok for _, ok, _ in empty) == 1


@pytest.mark.parametrize(
    ("spans", "ok"),
    [
        (((1, 7), (15, 35), (45, 60)), True),
        (((1, 7), (15, 60)), False),  # the last samples in a loop, then the song
        (((1, 7), (15, 35)), False),  # it never comes back
        (((1, 7), (15, 35), (45, 50)), False),  # and stops again
        (((1, 7), (15, 35), (37, 60)), False),  # no real silence: nothing was tried
        (((1, 7), (15, 35), (45, 46), (50, 60)), False),
        (((1, 7), (15, 18), (45, 60)), False),  # hardly any song before the fault
    ],
)
def test_the_dead_disc_flow_wants_silence_and_the_song_back(
    spans: tuple[tuple[int, int], ...], ok: bool, tmp_path: Path
) -> None:
    rate = 1000
    data = b"".join(
        struct.pack("<2h", *[3000 * any(a <= n / rate < b for a, b in spans)] * 2)
        for n in range(60 * rate)
    )
    with wave.open(str(tmp_path / "x.wav"), "wb") as f:
        f.setparams((2, 2, rate, 0, "NONE", ""))
        f.writeframes(data)
    checks = exec_gate.check_menu_dead(SHELF_DIAG, tmp_path / "x.wav")
    assert [passed for _, passed, _ in checks][-2:] == [True, ok]
    late = exec_gate.check_menu_dead(SHELF_DIAG | {"shelf_late": 1}, tmp_path / "x.wav")
    assert not late[-2][1]


def _defaults(edition: int, hz: int) -> tuple[bytearray, bytearray]:
    """Low WRAM and SOR_COLL_01 with nothing but the edition and timing chosen."""
    wram = bytearray(exec_gate.HANDOFF_OFFSET + 96)
    at = exec_gate.HANDOFF_OFFSET
    wram[at + 7 : at + 13] = bytes([edition, 0, 0, hz, 0, 0])
    wram[at + 21 : at + 31] = bytes([0, 1, 2, 3, 4, 5, 6, 6, 0, 1])
    record = bytearray(1280)
    record[10:12] = bytes([hz << edition, 1])
    record[13] = edition
    record[45:53] = bytes([0, 1, 2, 3, 4, 5, 6, 6])
    return wram, record


FAULT_DIAG = SHELF_DIAG | {"shelf_failures": 1, "crc_fails": 1, "crc_injected": 1}
FAULT_DIAG |= {"menu_starts": 3, "menu_plays": 3, "menu_ends": 2}


@pytest.mark.parametrize(
    ("flow", "diag", "edition", "hz", "wrong"),
    [
        ("shelf-fault", FAULT_DIAG, 3, 0, ((2, 0), (3, 1))),
        ("shelf-europe", SHELF_DIAG, 7, 1, ((7, 0), (3, 1))),
    ],
)
def test_the_other_shelf_flows_want_their_own_choice(
    flow: str,
    diag: dict[str, int],
    edition: int,
    hz: int,
    wrong: tuple[tuple[int, int], ...],
) -> None:
    def failed(e: int, h: int, d: dict[str, int] = diag) -> list[str]:
        wram, record = _defaults(e, h)
        bkr = _bup_image([("SOR_COLL_01", "SOR JAM", bytes(record))])
        checks = exec_gate.check_shelf(d, "none", bytes(wram), bkr, flow)
        return [name for name, ok, _ in checks if not ok]

    assert failed(edition, hz) == []
    for e, h in wrong:
        assert failed(e, h) == ["the script's choices reached boot_handoff_t"]
    song = "the song came back after the failed launch and after the game"
    for key in ("menu_starts", "menu_plays", "menu_ends", "menu_busy"):
        other = diag | {key: diag[key] + 1}
        assert failed(edition, hz, other) == ([song] if flow == "shelf-fault" else [])
    # The failed launch: neither missing nor another one, in any of the counters.
    for key in ("shelf_failures", "crc_fails", "crc_injected"):
        other = diag | {key: diag[key] ^ 1}
        assert failed(edition, hz, other) == ["failed launches stayed on the shelf"]


@pytest.mark.parametrize("full", [False, True])
def test_the_backup_ram_flows_on_the_shelf(full: bool) -> None:
    """The native game shows only its title there, so no stage number is asked
    for; the foreign saves, the launch and the choices are."""
    wram, record = _shelf_run()
    other = ("ZZ_TENCHARS", "1234567890", b"y" * 100)
    seed = _bup_image([FOREIGN, other])

    def after(mine: bytes | None) -> bytearray:
        files = [FOREIGN, other]
        if mine is not None:
            files.append(("SOR_COLL_01", "SOR JAM", mine))
        return bytearray(_bup_image(files))

    good = after(None if full else bytes(record))
    diag = SHELF_DIAG | {"bup_warned": int(full), "bup_fit_count": int(not full)}
    if not full:
        blocks = {f.name: len(f.blocks) for f in exec_gate.bup_files(bytes(good))}
        diag["bup_record_blocks"] = blocks["SOR_COLL_01"]

    def failed(d: dict[str, int], image: bytearray = good, w: bytearray = wram) -> bool:
        checks = exec_gate.check_bup(d, seed, bytes(image), full, bytes(w))
        return not all(ok for _, ok, _ in checks)

    assert not failed(diag)
    old = {f.name: f for f in exec_gate.bup_files(seed)}
    for name in ("FOREIGN_SAV", "ZZ_TENCHARS"):  # a byte of a foreign save
        assert failed(diag, _flipped(good, old[name].blocks[0] * 64 + 40)), name
    for i in (7, 8, 9, 11, 12, 21, 30):  # a choice that did not reach the game
        assert failed(diag, w=_flipped(wram, exec_gate.HANDOFF_OFFSET + i)), i
    assert failed(diag | {"boots_sor2": 0})  # no launch
    assert failed(diag | {"verdict": 0})
    if full:
        assert failed(diag, after(bytes(record)))
        assert failed(diag | {"bup_warned": 0})
    else:
        assert failed(diag, after(None))  # not written
        for at in (8, 9, 11, 13, 17, 45):  # a choice that was not saved
            assert failed(diag, after(bytes(_flipped(record, at)))), at
        assert failed(diag | {"bup_save_rc": 1})
        assert failed(diag | {"game_frame_at_jump": 632})
    if not full:
        # On the text shelf the stage number is still asked for.
        assert failed(diag | {"shelf_frames": 0})


def test_both_games_save_into_one_record(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    _, record = _shelf_run()
    record[:8] = bytes.fromhex("534a535600020500")
    record[712] = record[728 + 3] = 1  # the stage of SoR1 USA, SoR2 USA
    record[72:79] = bytes.fromhex("000186a0414141")
    record[780] = 0x10

    def sealed(data: bytes) -> bytes:
        return data[:-4] + zlib.crc32(data[:-4]).to_bytes(4, "big")

    seed = _bup_image([FOREIGN])

    def after(mine: bytes) -> bytes:
        return _bup_image([FOREIGN, ("SOR_COLL_01", "SOR JAM", mine)])

    good_record = sealed(bytes(record))
    crc = int.from_bytes(good_record[-4:], "big")
    monkeypatch.setattr(exec_gate, "BOTH_RECORD_CRC", crc)
    good = after(good_record)
    blocks = {f.name: len(f.blocks) for f in exec_gate.bup_files(good)}
    diag = SHELF_DIAG | {
        **{"shelf_frames": 0, "boots_sor1": 2, "boots_sor2": 1, "boots_launcher": 4},
        **{"switches": 6, "crc_checks": 6, "crc_fails": 0, "retry_screens": 0},
        **{"shelf_failures": 0, "bup_record_blocks": blocks["SOR_COLL_01"]},
        **{"progress_save_rc": 0, "progress_written": 1, "bup_highest_stage": 1},
    }

    def failed(d: dict[str, int], image: bytes = good) -> list[str]:
        return [n for n, ok, _ in exec_gate.check_both(d, seed, image) if not ok]

    assert not failed(diag)
    for at in range(1276):  # any byte: a score table, a setting, another edition
        stage = 712 <= at < 776
        changed = after(sealed(bytes(_flipped(record, at))))
        assert len(failed(diag, changed)) == 1 + stage, at
    crossed = bytearray(record)
    crossed[712:720], crossed[728:736] = record[728:736], record[712:720]
    assert len(failed(diag, after(sealed(bytes(crossed))))) == 2
    assert len(failed(diag, after(bytes(record)))) == 1  # its CRC is wrong
    for name in ("boots_sor1", "boots_sor2", "boots_launcher"):
        assert failed(diag | {name: diag[name] + 1}), name
    for name in ("crc_fails", "crc_checks", "retry_screens", "shelf_failures"):
        assert failed(diag | {name: diag[name] + 1}), name
    assert failed(diag | {"switches": 7, "crc_checks": 7})
    assert failed(diag, seed)  # nothing written
    other = _bup_image(
        [("OTHER", "X", bytes(64)), ("SOR_COLL_01", "SOR JAM", good_record)]
    )
    assert failed(diag, other)  # the foreign save is gone: check_bup's part

    # the command line's --flow bup-both is this check
    (tmp_path / "bkr-before.bkr").write_bytes(seed)
    monkeypatch.setattr(exec_gate, "read_diag", lambda _: diag)
    for image, code in ((good, 0), (after(sealed(bytes(crossed))), 1)):
        monkeypatch.setattr(exec_gate, "run_evidence", lambda _, i=image: (b"", i))
        assert exec_gate.main(["check", str(tmp_path), "--flow", "bup-both"]) == code
