"""Synthetic tests of the M2.1b SoR2 packer pieces (no cartridge needed)."""

from __future__ import annotations

import struct
import zlib
from pathlib import Path

import pytest

from tools.pack import pack_sor2, sfx_pak, sor2_dac, sor2_layout, sor2_lz, spak


def lz_stream(*blocks: bytes) -> bytes:
    """Blocks of opcodes, each with its length word, then the flag bytes."""
    out = bytearray()
    for i, ops in enumerate(blocks):
        out += struct.pack("<H", 2 + len(ops)) + ops
        out.append(1 if i + 1 < len(blocks) else 0)
    return bytes(out)


def test_lz_literal_run_copy_and_continuation() -> None:
    ops = bytes([0x03]) + b"ABC" + bytes([0x41]) + b"x" + bytes([0x80, 0x08, 0x62])
    rom = b"\xee" * 5 + lz_stream(ops)
    out, packed = sor2_lz.unpack(rom, 5)
    assert out == b"ABCxxxxx" + b"ABCx" + b"xx"
    assert packed == len(rom) - 5


def test_lz_long_forms_and_blocks() -> None:
    lit = bytes([0x20, 0x02]) + bytes(
        range(2, 2 + 0x02)
    )  # long literal: (0 << 8 | 2) bytes
    run = bytes([0x50, 0x01]) + b"z"  # long run: ((0x50 & 0x2F) << 8 | 1) + 4 = 5
    out, _ = sor2_lz.unpack(lz_stream(lit, run), 0)
    assert out == bytes([2, 3]) + b"zzzzz"


def test_lz_copy_before_start_is_an_error() -> None:
    with pytest.raises(sor2_lz.LzError):
        sor2_lz.unpack(lz_stream(bytes([0x80, 0x01])), 0)


def test_lz_continuation_stops_at_block_end() -> None:
    # The flag byte after the block looks like a continuation (%011xxxxx)
    # but ends the block.
    ops = bytes([0x01]) + b"q" + bytes([0x80, 0x01])
    stream = (
        struct.pack("<H", 2 + len(ops))
        + ops
        + b"\x61"
        + struct.pack("<H", 4)
        + b"\x01Z"
        + b"\x00"
    )
    out, packed = sor2_lz.unpack(stream, 0)
    assert out == b"qqqqqZ"
    assert packed == len(stream)


def test_dac_nibbles_repeats_and_periods() -> None:
    table = bytes([3, 0x10]) + bytes(14)
    play = sor2_dac.Play(0x81, None, 0x100, 17, 2, table + b"\x10")
    w = sor2_dac.writes(play)
    assert [v for v, _ in w] == [0x90, 0xA0, 0xB0, 0xC0]
    d = 13 * 2
    assert [t for _, t in w] == [
        0,
        (218 + d) * 15,
        (218 + 219 + 2 * d) * 15,
        (218 + 2 * 219 + 3 * d) * 15,
    ]


def test_dac_lookup_local_and_stop() -> None:
    zram = bytearray(0x2000)
    # LD IY,$0040 ; CP $05 at $0030: the table at $0040.
    zram[0x30:0x36] = bytes([0xFD, 0x21, 0x40, 0x00, 0xFE, 0x05])
    zram[0x40:0x45] = struct.pack("<HHB", 0x0100, 20, 4)
    zram[0x100:0x114] = bytes([1] * 20)
    p = sor2_dac.lookup(bytes(zram), b"", 0x81)
    assert p is not None and p.rom is None and p.length == 20 and p.delay == 4
    assert sor2_dac.lookup(bytes(zram), b"", 0x82) is None  # zero-length entry: stop


def test_spak_round_trip_lookup_and_crc() -> None:
    blob = spak.build(
        spak.KIND_CORE,
        0,
        [
            spak.Entry(0x200, 4, b"WXYZ"),
            spak.Entry(0x100, 3, b"abc"),
            spak.Entry(0x300, 9, b"unpacked-longer"),
        ],
    )
    pak = spak.parse(blob)
    assert [a for a, *_ in pak.index] == [0x100, 0x200, 0x300]
    assert pak.lookup(0x100) == b"abc"
    assert pak.lookup(0x101) == b"bc"  # raw: inside the entry
    assert pak.lookup(0x300) == b"unpacked-longer"
    assert pak.lookup(0x301) is None  # packed data has no inner addresses
    assert pak.lookup(0x0FF) is None and pak.lookup(0x204) is None
    for _, _, off, _ in pak.index:
        assert off % 4 == 0
    bad = bytearray(blob)
    bad[-1] ^= 1
    with pytest.raises(ValueError):
        spak.parse(bytes(bad))


def test_spak_data_alignment_knob() -> None:
    small = spak.build(spak.KIND_PLAYER, 0, [spak.Entry(0, 2, b"ab")])
    sector = spak.build(spak.KIND_PLAYER, 0, [spak.Entry(0, 2, b"ab")], data_align=2048)
    assert spak.parse(small).data_offset == 48
    assert spak.parse(sector).data_offset == 2048
    assert len(sector) - len(small) == 2048 - 48


def test_spak_duplicate_address_rejected() -> None:
    with pytest.raises(ValueError):
        spak.build(spak.KIND_CORE, 0, [spak.Entry(1, 1, b"a"), spak.Entry(1, 1, b"b")])


def test_merge_joins_close_ranges() -> None:
    assert sor2_layout.merge([(0, 10), (20, 5), (100, 4), (2, 3)], gap=16) == [
        (0, 25),
        (100, 4),
    ]
    assert sor2_layout.merge([(0, 10), (27, 1)], gap=16) == [(0, 10), (27, 1)]


def test_sfx_pak_shares_identical_pcm() -> None:
    pcm = bytes(range(100))
    blob = sfx_pak.build(
        [
            sfx_pak.Sfx(pcm, 8000),
            sfx_pak.Sfx(pcm, 16000),
            sfx_pak.Sfx(b"\x01\x02", 8000),
        ]
    )
    head, entries = sfx_pak.parse(blob)
    assert entries[0]["offset"] == entries[1]["offset"] == 0
    assert entries[0]["pitch"] != entries[1]["pitch"]
    assert head["data_bytes"] == 102


def test_address_map_follows_a_shift() -> None:
    import random

    rnd = random.Random(1).randbytes(8192)
    us = rnd
    jp = (
        rnd[:4096] + b"\x00" * 40 + rnd[4096:]
    )  # everything after 4 KiB moved 40 bytes on
    ranges, info = pack_sor2.map_ranges(us, jp, [(100, 50), (6000, 64)])
    assert ranges == [(100, 50), (6040, 64)]
    assert info["bytes_differing"] == 0


def test_sectors() -> None:
    assert (
        pack_sor2.sectors(1) == 2048
        and pack_sor2.sectors(2048) == 2048
        and pack_sor2.sectors(0) == 0
    )
    assert zlib.crc32(b"") == 0


def _spak_driver(tmp_path: Path) -> Path:
    import shutil
    import subprocess

    clang = shutil.which("clang")
    if clang is None:
        pytest.skip("clang not available")
    repo = Path(__file__).resolve().parents[2]
    exe = tmp_path / "test_sat_spak"
    subprocess.run(
        [
            clang,
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-O2",
            "-fsanitize=address,undefined",
            "-fno-sanitize-recover=all",
            f"-I{repo / 'src' / 'common'}",
            str(repo / "tests" / "c" / "test_sat_spak.c"),
            str(repo / "src" / "common" / "sat_spak.c"),
            str(repo / "src" / "common" / "sat_crc32.c"),
            "-o",
            str(exe),
        ],
        check=True,
    )
    return exe


def test_saturn_spak_reader_matches_python(tmp_path: Path) -> None:
    import subprocess

    exe = _spak_driver(tmp_path)
    entries = [
        spak.Entry(0x1000 + 0x40 * i, 8 + i, bytes([i]) * (8 + i)) for i in range(40)
    ]
    entries.append(spak.Entry(0x8000, 5, b"packed-to-longer"))
    blob = spak.build(spak.KIND_STAGE, 0, entries)
    path = tmp_path / "t.pak"
    path.write_bytes(blob)
    addrs = [
        0,
        0xFFF,
        0x1000,
        0x1003,
        0x1008,
        0x1040,
        0x1049,
        0x1A00,
        0x8000,
        0x8001,
        0x9000,
    ]
    out = subprocess.run(
        [str(exe), str(path)],
        input="".join(f"{a:X}\n" for a in addrs),
        capture_output=True,
        text=True,
        check=True,
    ).stdout.split("\n")
    assert out[0] == "open 0"
    pak = spak.parse(blob)
    for a, line in zip(addrs, out[1:], strict=False):
        _, off, size = line.split()
        want = pak.lookup(a)
        if want is None:
            assert off == "-1", hex(a)
        else:
            assert pak.data[int(off) : int(off) + int(size)] == want, hex(a)
    bad = bytearray(blob)
    bad[-1] ^= 0xFF
    path.write_bytes(bytes(bad))
    res = subprocess.run(
        [str(exe), str(path)], input="", capture_output=True, text=True, check=True
    )
    assert res.stdout.split("\n")[0] == "open 2"  # SAT_SPAK_BAD_DATA


def _keyon(frame: int, ch: int, fnum: int) -> list[tuple[int, int, int]]:
    from tools.pack.render_bgm_streams import FRAME_MCLK

    m = frame * FRAME_MCLK + 1000
    return [
        (m, 0, 0xA4 + ch),
        (m, 1, 0x22),
        (m, 0, 0xA0 + ch),
        (m, 1, fnum),
        (m, 0, 0x28),
        (m, 1, 0xF0 | ch),
    ]


def _song(
    passes: int, first_short: bool = False, nudge: bool = False, retune: int = 0
) -> list[tuple[int, int, int]]:
    """Two intro notes, then a 3-note figure every 12 frames, with a per-frame
    write cycling every 7 passes (an LFO phase) so frames repeat exactly only
    after 84 frames."""
    from tools.pack.render_bgm_streams import FRAME_MCLK

    ev: list[tuple[int, int, int]] = []
    ev += _keyon(0, 0, 0x10) + _keyon(3, 1, 0x11)
    start = 6
    for k in range(passes):
        base = start + 12 * k - (1 if first_short and k == 0 else 0)
        for j, (ch, fn) in enumerate(((0, 0x40), (1, 0x50), (2, 0x60))):
            # nudge: the middle note one frame late in every other pass; pass
            # starts (and so pass lengths) stay the same.
            late = 1 if nudge and j == 1 and k % 2 else 0
            # retune: channel 2's pitch steps each pass and comes round
            # after `retune` passes (as `$0117`'s does after 25).
            fn += (k % retune) * 4 if retune and ch == 2 else 0
            ev += _keyon(base + 1 + 3 * j + late, ch, fn)
    for f in range(start + 12 * passes + 1):
        ev.append((f * FRAME_MCLK + 50, 0, 0x22))
        ev.append((f * FRAME_MCLK + 50, 1, (f // 12) % 7))
    return sorted(ev, key=lambda e: e[0])


def test_musical_loop_finds_the_figure_not_the_long_exact_period() -> None:
    from tools.pack import render_bgm_streams as R

    loop = R.find_musical_loop(_song(40), 0, window=4)
    assert loop["period_frames"] == 12 and loop["period_notes"] == 3
    assert loop["start_frame"] == 7 and loop["seam_drift_frames"] == 0


def test_musical_loop_starts_where_passes_are_steady() -> None:
    from tools.pack import render_bgm_streams as R

    loop = R.find_musical_loop(_song(40, first_short=True), 0, window=4)
    assert loop["iteration_frames"][0] == 13 and loop["first_iteration"] == 1
    assert loop["period_frames"] == 12 and loop["seam_drift_frames"] == 0


def test_band_difference_ignores_phase_but_sees_other_music() -> None:
    import math

    from tools.pack import render_bgm_streams as R

    rate = 32000
    n = rate  # one second a pass
    tone = [
        int(8000 * math.sin(2 * math.pi * 440 * i / rate + (0 if i < n else 1.3)))
        for i in range(2 * n)
    ]
    same = R.pass_difference(tone, tone, 0, n)
    assert same["median_db"] < 0.5
    other = tone[:n] + [
        int(8000 * math.sin(2 * math.pi * 3000 * i / rate)) for i in range(n)
    ]
    diff = R.pass_difference(other, other, 0, n)
    assert diff["median_db"] > 10


def test_musical_loop_refuses_a_note_off_its_frame() -> None:
    import pytest

    from tools.pack import render_bgm_streams as R

    with pytest.raises(ValueError, match="notes not one period"):
        R.find_musical_loop(_song(40, nudge=True), 0, window=4)
    loop = R.find_musical_loop(_song(40), 0, window=4)
    assert loop["notes_off_frame"] == 0 and loop["notes_checked"] > 3 * 30


def test_pass_difference_check_fails_a_loose_pass() -> None:
    import pytest

    from tools.pack import render_bgm_streams as R

    R.check_pass_difference("ok", {"median_db": 0.17, "control": {"median_db": 2.2}})
    with pytest.raises(ValueError, match=r"over 0\.25"):
        R.check_pass_difference(
            "loose", {"median_db": 0.3, "control": {"median_db": 2.2}}
        )
    with pytest.raises(ValueError, match="half the control"):
        R.check_pass_difference(
            "near", {"median_db": 0.2, "control": {"median_db": 0.3}}
        )


def test_stream_check_names_missing_and_bad_streams(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    import json

    from tools.pack import adp
    from tools.pack import render_bgm_streams as R

    table = {
        "sor2": {
            "tracks": [
                {"name": "S2_01", "request": "0x0101"},
                {"name": "S2_02", "request": "0x0102"},
                {"name": "S2_19", "request": "0x0119", "oneshot": True},
            ]
        }
    }
    (tmp_path / "t.json").write_text(json.dumps(table))
    monkeypatch.setattr(R, "TABLES", tmp_path / "t.json")
    audio = tmp_path / "out" / "AUDIO"
    audio.mkdir(parents=True)
    n = 40000
    pcm = [(i * 37) % 2000 - 1000 for i in range(n)]
    start = 3000
    hb = adp.loop_head_bytes(start)
    blob, _ = adp.build(
        pcm,
        pcm,
        adp.RATE,
        (start, n),
        (pcm[start : start + hb], pcm[start : start + hb]),
    )
    (audio / "S2_01.ADP").write_bytes(blob)
    (audio / "S2_19.ADP").write_bytes(blob)  # loops, but the table says one-shot
    problems = R.check_streams(tmp_path / "out")
    assert any(p.startswith("S2_02") and "no S2_02.ADP" in p for p in problems)
    assert any(p.startswith("S2_19") and "oneshot" in p for p in problems)
    assert not any(p.startswith("S2_01") for p in problems)
    bad = bytearray(blob)
    bad[adp.BODY_OFFSET + 100] ^= 1  # in the body (the file ends in sector padding)
    (audio / "S2_01.ADP").write_bytes(bytes(bad))
    assert any(p.startswith("S2_01") for p in R.check_streams(tmp_path / "out"))


def test_musical_loop_waits_for_a_retuned_channel_to_come_round() -> None:
    from tools.pack import render_bgm_streams as R

    loop = R.find_musical_loop(_song(40, retune=5), 0, window=4)
    assert loop["period_frames"] == 5 * 12 and loop["period_notes"] == 15
    assert loop["notes_off_frame"] == 0 and loop["seam_drift_frames"] == 0
