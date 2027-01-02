"""SoR3's list of spans, streams and late reads (M4.2d), and the code table that its
unpackers leave in work RAM (M4.2e), on a made-up cartridge."""

from __future__ import annotations

import json
import shutil
import subprocess
from pathlib import Path

import pytest

from tools.pack import pack_sor3, spak
from tools.pack.sor3_budget import Span, span_list

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT / "src/sor3/game"
KEEP = "if (count != 0u && end <= reached) continue;"


def build(tmp_path: Path, late: bool, packs: str | None = None) -> Path:
    compiler = shutil.which("clang") or shutil.which("cc")
    if compiler is None:
        pytest.skip("C compiler not available")
    code = tmp_path / "sor3_packs.c"
    code.write_text(packs or (GAME / "sor3_packs.c").read_text())
    exe = tmp_path / f"data-{late}-{packs is None}"
    subprocess.run(
        [
            compiler,
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-O1",
            f"-I{GAME}",
            f"-I{ROOT / 'src/common'}",
            *(["-DSOR3_LATE_READS"] if late else []),
            str(ROOT / "tests/c/test_sor3_data.c"),
            str(code),
            str(GAME / "sor3_data.c"),
            str(GAME / "sor3_late.c"),
            str(GAME / "sor3_sys_b001.c"),
            str(ROOT / "src/common/sat_spak.c"),
            str(ROOT / "src/common/sat_crc32.c"),
            "-o",
            str(exe),
        ],
        check=True,
    )
    return exe


def made_up(size: int) -> bytes:
    return bytes((a * 7 ^ a >> 8 ^ a >> 16) & 0xFF for a in range(size))


def test_the_open_packs_make_one_list(tmp_path: Path) -> None:
    layout = json.loads(pack_sor3.LAYOUT.read_text())
    rom = made_up(0x300000)
    good = build(tmp_path, False)
    wrong = (GAME / "sor3_packs.c").read_text()
    assert wrong.count(KEEP) == 1
    sorted_only = build(tmp_path, False, wrong.replace(KEEP, "(void)reached;"))
    # The enemy's art that a list sorted by start and end loses behind a player's spans
    # (the budget, section 6), and the longest list.
    for name, place, players, art in (
        ("us", 0x1020, ("Shiva",), (0x16DFD2, 0x16F332)),
        ("us", 0x1730, ("Shiva",), (0x16DFD2, 0x16F332)),
        ("jp", 0x1010, ("Ash",), (0x189AAE, 0x18A60E)),
        ("jp", 0x1470, ("Axel", "Blaze"), None),
    ):
        parts = pack_sor3.contents(layout, name)
        kinds = {
            k.lower(): int(v, 16)
            for k, v in layout["editions"][name]["players"].items()
        }
        ids = [0, pack_sor3.SONGS, *(0x100 | kinds[p.lower()] for p in players)]
        ids += [place | p for p in (0, 2) if place | p in parts]
        files, spans = [], []
        for i in ids:
            here = parts[i]
            entries = [spak.Entry(a, b - a, rom[a:b]) for a, b in here.spans]
            file = tmp_path / f"{name}-{i:04X}"
            file.write_bytes(spak.build(here.kind, 0, entries))
            files.append(str(file))
            spans.append(here.spans)
        whole = span_list(spans)
        assert len(whole) <= 1002
        every: list[Span] = [s for part in spans for s in part]
        asked = [(a, b - a) for a, b in every] + [(b - 1, 1) for _, b in every]
        asked += [(b - 1, 2) for _, b in whole]
        there = [any(a <= x and x + n <= b for a, b in whole) for x, n in asked]
        text = "".join(f"{x} {n}\n" for x, n in asked)

        def answers(exe: Path, text: str, files: list[str] = files) -> list[str]:
            return subprocess.run(
                [str(exe), "list", *files],
                input=text,
                text=True,
                capture_output=True,
                check=True,
            ).stdout.split()

        assert answers(good, text) == ["same" if t else "stop" for t in there]
        assert all(there[: 2 * len(every)])
        if art:
            piece = "".join(f"{x} 2\n" for x in range(art[0], art[1] - 1))
            assert set(answers(good, piece)) == {"same"}
            assert "stop" in answers(sorted_only, piece)


def test_late_reads(tmp_path: Path) -> None:
    streams = {0x2010: bytes(range(256)) * 20, 0x2100: b"abc" * 9, 0x9001: b"z" * 2500}
    index, last = b"", b""
    for a, data in streams.items():
        index += a.to_bytes(3, "big") + len(last).to_bytes(3, "big")
        last += len(data).to_bytes(4, "big") + bytes(4) + data
    file = tmp_path / "ALL.PAK"
    file.write_bytes(made_up(0x300000) + index.ljust(4096, b"\xff") + last)
    exe = build(tmp_path, True)
    done = subprocess.run([str(exe), "late", str(file)], capture_output=True, text=True)
    assert (done.returncode, done.stdout) == (0, "")


def test_the_unpackers_leave_the_code_table(tmp_path: Path) -> None:
    # No tile. Codes of 1, 3, 6 and 8 bits, two pixels, and words that no code begins;
    # before them rows that only set a pixel, for the longest table that is allowed. Its
    # last two bytes lie behind the 4 KiB from 0x2000, which the late run has read.
    table = bytes.fromhex("8F 01 00  83 73 04  16 2A  28 FB FF")
    table = table.rjust(pack_sor3.TABLE_MAX, b"\x80")
    stream = b"\x00\x00" + table
    at = 0x3000 - len(stream) + 2
    rom = bytearray(made_up(0x300000))
    rom[at : at + len(stream)] = stream
    want = [0x5A5A] * 256
    want[0x00:0x80] = [0x010F] * 0x80
    want[0x80:0xA0] = [0x0373] * 0x20
    want[0xA8:0xAC] = [0x0613] * 4
    want[0xFB] = 0x0823

    here = pack_sor3.Contents(spak.KIND_STAGE, [("nem", at)], [])
    pak, whole = tmp_path / "pak", tmp_path / "whole"
    pak.write_bytes(pack_sor3.pack(bytes(rom), 0, here))
    index = (at.to_bytes(3, "big") + bytes(3)).ljust(4096, b"\xff")
    whole.write_bytes(rom + index + bytes(8))
    for late, file in ((False, pak), (True, whole)):
        exe = build(tmp_path, late)
        for how in ("ram", "vdp", "queue"):
            done = subprocess.run(
                [str(exe), "codes", how, str(at), str(file)],
                capture_output=True,
                check=True,
            )
            got = [int.from_bytes(done.stdout[i : i + 2]) for i in range(0, 512, 2)]
            assert got == want, (late, how)
