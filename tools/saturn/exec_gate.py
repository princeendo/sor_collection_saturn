"""Unattended M0.2 gate runs of the collection test disc in muted Mednafen.

``run`` boots a ``saturn/disc/build_collection.sh`` image in a working copy
of the quiet profile (``docs/mednafen.md``: ``-sound 1 -sound.volume 0``),
optionally over a seeded Backup RAM image, and on exit keeps the last frame
(``report.png``), the save state Mednafen writes with ``-autosave 1`` and
the Backup RAM file (``sav/sor-collection.bkr``). The run evidence is the
``sat_diag_t`` block the executables keep in Low WRAM (``src/common/sat_diag.h``,
whose field list this module reads), and the Backup RAM directory.

    python -m tools.saturn.exec_gate run BUILD RAW LABEL --flow switch --cart none
    python -m tools.saturn.exec_gate check RUN_DIR --flow switch --cart none
    python -m tools.saturn.exec_gate diag RUN_DIR
    python -m tools.saturn.exec_gate bup FILE.bkr

``--flow`` names the expectations checked after the run (``FLOWS``); the
command exits 1 when any fails and prints every check either way.
``--no-record`` skips the ``-qtrecord`` capture (and so ``report.png``);
the checks read only the save state and the Backup RAM file.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import signal
import struct
import subprocess
import tempfile
import time
import wave
import zlib
from collections.abc import Callable, Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from tools.saturn.frame_records import read_state

REPO_ROOT = Path(__file__).resolve().parents[2]
DIAG_HEADER = REPO_ROOT / "src" / "common" / "sat_diag.h"
QUIET_HOME = REPO_ROOT / "local" / "mednafen" / "saturn-quiet"
MEDNAFEN = "/opt/homebrew/bin/mednafen"
DIAG_OFFSET = 0x0FE000  # SAT_LOW_DIAG_ADDR in Low WRAM (0x002FE000)
HANDOFF_OFFSET = 0x0FEF00
DIAG_MAGIC = 0x534A4447
PASS = 0x50415353
BKR_NAME = "sor-collection.bkr"
BLOCK = 64  # internal Backup RAM block size (checked against the BIOS's report)


def diag_fields() -> list[str]:
    text = DIAG_HEADER.read_text(encoding="utf-8")
    body = text.split("/* sat_diag fields begin */", 1)[1].split(
        "/* sat_diag fields end */", 1
    )[0]
    fields = re.findall(r"^\s*uint32_t\s+(\w+);", body, re.MULTILINE)
    if not fields:
        raise ValueError("no sat_diag_t fields found")
    return fields


# --- save state ------------------------------------------------------------


def low_wram(state: dict[str, dict[str, bytes]]) -> bytes:
    """Low WRAM (1 MiB) as the Saturn sees it, big-endian."""
    for section in state.values():
        for name, blob in section.items():
            if len(blob) == 0x100000 and name == "WorkRAML":
                return _saturn_order(blob)
    names = {
        s: [f"{v}:{len(b)}" for v, b in vs.items() if len(b) >= 0x10000]
        for s, vs in state.items()
    }
    raise ValueError(f"no Low WRAM variable in the state: {names}")


def _saturn_order(blob: bytes) -> bytes:
    """Mednafen keeps work RAM as host-order 16-bit words; find the order from
    the diag magic and return big-endian bytes."""
    be = blob[DIAG_OFFSET : DIAG_OFFSET + 4]
    if int.from_bytes(be, "big") == DIAG_MAGIC:
        return blob
    swapped = bytearray(blob)
    swapped[0::2], swapped[1::2] = blob[1::2], blob[0::2]
    return bytes(swapped)


def read_diag(wram: bytes) -> dict[str, int]:
    fields = diag_fields()
    raw = wram[DIAG_OFFSET : DIAG_OFFSET + 4 * len(fields)]
    return {
        name: int.from_bytes(raw[4 * i : 4 * i + 4], "big")
        for i, name in enumerate(fields)
    }


# --- Backup RAM ------------------------------------------------------------


@dataclass(frozen=True)
class BupFile:
    name: str
    language: int
    comment: str
    date: int
    size: int
    blocks: tuple[int, ...]  # head block first


def bup_files(image: bytes) -> list[BupFile]:
    """Files of a 32 KiB internal Backup RAM image (Mednafen's .bkr).

    Format (Lead, checked against the BIOS's own counts in M0.2): 64-byte
    blocks; a file's head block starts 0x80000000, then the name (11),
    language (1), comment (10), date (u32) and size (u32); then the u16
    numbers of its other blocks, ending 0x0000, and the data; each other
    block starts with four zero bytes.
    """
    if len(image) != 0x8000:
        raise ValueError(f"expected a 32 KiB image, got {len(image)} bytes")
    files = []
    for head in range(2, len(image) // BLOCK):
        blk = image[head * BLOCK : (head + 1) * BLOCK]
        if blk[:4] != b"\x80\x00\x00\x00":
            continue
        name = blk[4:15].split(b"\0", 1)[0].decode("latin-1")
        comment = blk[16:26].split(b"\0", 1)[0].decode("latin-1")
        date = int.from_bytes(blk[26:30], "big")
        size = int.from_bytes(blk[30:34], "big")
        stream = bytearray(blk[34:])
        others: list[int] = []
        used = 0  # listed blocks already appended to the stream
        at = 0
        while True:
            while at + 2 > len(stream):
                if used >= len(others):
                    raise ValueError(f"{name}: block list runs past its blocks")
                b = others[used]
                used += 1
                stream += image[b * BLOCK + 4 : (b + 1) * BLOCK]
            number = int.from_bytes(stream[at : at + 2], "big")
            at += 2
            if number == 0:
                break
            others.append(number)
            if len(others) > 512:
                raise ValueError(f"{name}: runaway block list")
        files.append(BupFile(name, blk[15], comment, date, size, (head, *others)))
    return files


def owned_bytes(image: bytes, f: BupFile) -> bytes:
    return b"".join(image[b * BLOCK : (b + 1) * BLOCK] for b in f.blocks)


def _data_spans(f: BupFile) -> list[tuple[int, int]]:
    """Image offsets of the file's data: after the head's fields and the block list."""
    spans = [(f.blocks[0] * BLOCK + 34, (f.blocks[0] + 1) * BLOCK)]
    spans += [(b * BLOCK + 4, (b + 1) * BLOCK) for b in f.blocks[1:]]
    skip, left, out = 2 * len(f.blocks), f.size, []  # one u16 per other block, then 0
    for a, e in spans:
        s = min(skip, e - a)
        a, skip = a + s, skip - s
        n = min(left, e - a)
        if n > 0:
            out.append((a, a + n))
            left -= n
    if left:
        raise ValueError(f"{f.name}: data runs past its blocks")
    return out


def file_data(image: bytes, f: BupFile) -> bytes:
    """The file's `size` data bytes."""
    return b"".join(image[a:e] for a, e in _data_spans(f))


def put_file_data(image: bytearray, f: BupFile, data: bytes) -> None:
    """Overwrite the file's data in place (same size)."""
    if len(data) != f.size:
        raise ValueError(f"{f.name}: {len(data)} bytes for a {f.size}-byte file")
    at = 0
    for a, e in _data_spans(f):
        image[a:e] = data[at : at + e - a]
        at += e - a


# --- running ---------------------------------------------------------------


def run(
    build: Path,
    raw: Path,
    label: str,
    seconds: int,
    cart: str,
    cem: str | None,
    seed_bkr: Path | None,
    frame_times: Sequence[float] = (),
    record: bool = True,
    wav: bool = False,
) -> Path:
    if frame_times and not record:
        raise ValueError("--frame-times needs the capture (drop --no-record)")
    cue = next((build / "satiator").glob("*.cue"))
    subprocess.run(
        ["shasum", "-a", "256", "-c", "SHA256SUMS"],
        cwd=build / "satiator",
        check=True,
        capture_output=True,
    )
    raw.mkdir(parents=True, exist_ok=True)
    run_dir = Path(tempfile.mkdtemp(prefix=f"{label}.", dir=raw))
    shutil.copy(QUIET_HOME / "mednafen.cfg", run_dir / "mednafen.cfg")
    (run_dir / "firmware").symlink_to(QUIET_HOME / "firmware")
    if seed_bkr is not None:
        (run_dir / "sav").mkdir()
        shutil.copy(seed_bkr, run_dir / "sav" / BKR_NAME)
        shutil.copy(seed_bkr, run_dir / "bkr-before.bkr")
    args = [MEDNAFEN]
    if cem:
        args += ["-ss.dbg_cem", cem]
    args += [
        "-ss.cart",
        cart,
        "-autosave",
        "1",
        "-filesys.fname_sav",
        "%f.%x",
        "-force_module",
        "ss",
        "-sound",
        "1",
        "-sound.volume",
        "0",
        "-ss.region_autodetect",
        "0",
        "-ss.region_default",
        "na",
        "-video.glvsync",
        "0",
        "-video.blit_timesync",
        "0",
    ]
    if record:
        args += ["-qtrecord", str(run_dir / "capture.mov")]
    if wav:
        # The SCSP's own rate: tools/saturn/audio_gate.py compares the capture
        # with the host decode of the same stream (M0.3).
        args += ["-sound.rate", "44100", "-soundrecord", str(run_dir / "capture.wav")]
    args.append(str(cue))
    (run_dir / "command.txt").write_text(" ".join(args) + "\n", encoding="utf-8")
    env = dict(os.environ, MEDNAFEN_HOME=str(run_dir))
    with open(run_dir / "mednafen.log", "wb") as log:
        proc = subprocess.Popen(args, env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            started = time.monotonic()
            time.sleep(seconds)
            # On a loaded machine the emulator falls behind real time: wait until the
            # recording holds SECONDS of its own time (16-bit stereo), 4 times at most.
            while (
                wav
                and proc.poll() is None
                and (run_dir / "capture.wav").stat().st_size < seconds * 44100 * 4
                and time.monotonic() - started < 4 * seconds
            ):
                time.sleep(1)
            proc.send_signal(signal.SIGINT)
            proc.wait(timeout=60)
        finally:
            proc.kill()  # no recording, or it ignored the interrupt; else it has ended
            proc.wait()
    if not record:
        return run_dir
    subprocess.run(
        [
            "ffmpeg",
            "-nostdin",
            "-loglevel",
            "error",
            "-sseof",
            "-1",
            "-i",
            str(run_dir / "capture.mov"),
            "-frames:v",
            "1",
            "-vf",
            "scale=704:480:flags=neighbor,setsar=1",
            str(run_dir / "report.png"),
        ],
        check=True,
    )
    for t in frame_times:
        subprocess.run(
            [
                "ffmpeg",
                "-nostdin",
                "-loglevel",
                "error",
                "-ss",
                f"{t}",
                "-i",
                str(run_dir / "capture.mov"),
                "-frames:v",
                "1",
                "-vf",
                "scale=704:480:flags=neighbor,setsar=1",
                str(run_dir / f"frame-{t}.png"),
            ],
            check=True,
        )
    (run_dir / "capture.mov").unlink()
    return run_dir


def run_evidence(run_dir: Path) -> tuple[bytes, bytes]:
    """Low WRAM at the end of the run, and the Backup RAM file."""
    states = sorted((run_dir / "mcs").glob("*"))
    if not states:
        raise FileNotFoundError(f"{run_dir}: no save state (was -autosave 1 honoured?)")
    bkr = (run_dir / "sav" / BKR_NAME).read_bytes()
    return low_wram(read_state(states[-1])), bkr


# --- expectations ----------------------------------------------------------

Check = tuple[str, bool, str]


def _common(d: dict[str, int]) -> list[Check]:
    return [
        ("diag block present", d["magic"] == DIAG_MAGIC, f"magic {d['magic']:08x}"),
        (
            "flow reached its end (script exhausted on the shelf)",
            d["verdict"] == PASS,
            f"verdict {d['verdict']:08x}, tick {d['script_tick']}",
        ),
        (
            "SNDON handshake 0x5351",
            1 <= d["sound_tries"] <= 4,
            f"tries {d['sound_tries']}",
        ),
        ("heap walker sees a 4 KiB probe allocation", d["heap_probe_ok"] == 1, ""),
        (
            "heap high-water <= 32 KiB",
            d["heap_high_water"] <= 32 * 1024,
            f"{d['heap_high_water']} B (used max {d['heap_used_max']} B)",
        ),
        (
            "__end <= 0x060F8000 at run time",
            0 < d["end_symbol_max"] <= 0x060F8000,
            f"0x{d['end_symbol_max']:08x}",
        ),
        (
            "BIOS Backup RAM entry at 0x06000358 is a ROM address",
            0 < d["bup_init_vector"] < 0x80000,
            f"0x{d['bup_init_vector']:08x}",
        ),
        (
            "BUP library within its 16 KiB area",
            0 < d["bup_lib_used"] <= 16 * 1024,
            f"{d['bup_lib_used']} B",
        ),
        (
            "BUP work within its 8 KiB area, guard untouched",
            d["bup_work_used"] <= 8 * 1024 and d["bup_guard_changed"] == 0,
            f"{d['bup_work_used']} B, guard {d['bup_guard_changed']}",
        ),
        (
            "game frame did not advance after staging began",
            0 < d["game_frame_at_stage"] == d["game_frame_at_jump"],
            f"{d['game_frame_at_stage']} / {d['game_frame_at_jump']}",
        ),
        (
            "save written before the switch is what the launcher loads",
            d["progress_save_rc"] == 0
            and d["progress_written"] != 0
            and d["bup_highest_stage"] == d["progress_written"],
            f"wrote {d['progress_written']} (rc {d['progress_save_rc']}), "
            f"loaded {d['bup_highest_stage']}",
        ),
    ]


def _own_image(d: dict[str, int]) -> Check:
    """M4.2a: SoR3 (a stub until M4.3) reads its own image back at each start."""
    return (
        "SoR3's image in High WRAM equals the disc's file at every start",
        d["self_sor3"] == d["boots_sor3"] > 0 and d["self_bad"] == 0,
        f"{d['self_bad']} bad, checks by stubs "
        f"{d['self_sor1']}/{d['self_sor2']}/{d['self_sor3']}, "
        f"last {d['self_bytes']} B crc32 {d['self_crc']:08x}",
    )


def check_switch(
    d: dict[str, int], cart: str, starts: tuple[int, int, int] = (1, 1, 1)
) -> list[Check]:
    want_mb = 4 if cart == "extram4" else 0
    return [
        *_common(d),
        (
            "three games launched and returned"
            + ("" if starts == (1, 1, 1) else f", {starts} times"),
            (
                d["boots_sor1"],
                d["boots_sor2"],
                d["boots_sor3"],
                d["boots_launcher"],
                d["switches"],
            )
            == (*starts, sum(starts) + 1, 2 * sum(starts)),
            f"sor {d['boots_sor1']}/{d['boots_sor2']}/{d['boots_sor3']}, "
            f"launcher {d['boots_launcher']}, switches {d['switches']}",
        ),
        # The records of M0.2 do not have these fields.
        *([_own_image(d)] if "self_sor3" in d else []),
        (
            "every switch CRC-checked, no failure or retry",
            (d["crc_fails"], d["retry_screens"], d["shelf_failures"]) == (0, 0, 0)
            and d["crc_checks"] == d["switches"],
            f"crc {d['crc_fails']}/{d['crc_checks']} over {d['switches']} switches, "
            f"retry {d['retry_screens']}",
        ),
        (
            "cartridge as configured",
            (d["cart_id"] == 0x5C and d["cart_rw_ok"] == 1)
            if want_mb == 4
            else d["cart_id"] not in (0x5A, 0x5C),
            f"id 0x{d['cart_id']:02x} rw {d['cart_rw_ok']}",
        ),
        (
            "SOR_COLL_01 saved and verified",
            d["bup_save_rc"] == 0 and d["bup_verify_rc"] == 0,
            f"save {d['bup_save_rc']} verify {d['bup_verify_rc']}",
        ),
        (
            "comment reads back as written (Lead: <= 10 characters)",
            d["bup_comment_ok"] == 1,
            "",
        ),
    ]


def check_switch_again(d: dict[str, int], cart: str) -> list[Check]:
    """gates/m42_again.pad: each game after each game, itself included."""
    return check_switch(d, cart, (3, 3, 4))


def check_fault(d: dict[str, int], cart: str, game: int = 2) -> list[Check]:
    del cart
    return [
        *_common(d),
        *([_own_image(d)] if game == 3 else []),
        (
            "launcher -> game failure stayed on the shelf",
            d["shelf_failures"] == 1,
            f"shelf failures {d['shelf_failures']}",
        ),
        (
            "injected failures all seen",
            (d["crc_injected"], d["crc_fails"], d["crc_checks"]) == (7, 7, 9),
            f"injected {d['crc_injected']}, failed {d['crc_fails']}, "
            f"checks {d['crc_checks']}",
        ),
        (
            "two retry screens, three rounds",
            (d["retry_screens"], d["stage_rounds"]) == (2, 3),
            f"retry {d['retry_screens']}, rounds {d['stage_rounds']}",
        ),
        (
            "launcher reached once the failures cleared",
            (d[f"boots_sor{game}"], d["boots_launcher"], d["switches"]) == (1, 2, 2),
            f"sor{game} {d[f'boots_sor{game}']}, launcher {d['boots_launcher']}, "
            f"switches {d['switches']}",
        ),
    ]


def check_bup(
    d: dict[str, int], before: bytes, after: bytes, full: bool, wram: bytes = b""
) -> list[Check]:
    """M0.2; on the 3D shelf (shelf_frames, gates/m12_shelf.pad) M1.2's too:
    `wram` is then Low WRAM at the end of the run."""
    shelf = d["shelf_frames"] > 0
    checks: list[Check] = [
        ("diag block present", d["magic"] == DIAG_MAGIC, ""),
        (
            "flow reached its end (no hang)",
            d["verdict"] == PASS,
            f"tick {d['script_tick']}",
        ),
        (
            "BIOS block size is the parser's",
            d["bup_block_size"] == BLOCK,
            f"{d['bup_block_size']}",
        ),
    ]
    old = {f.name: f for f in bup_files(before)}
    new = {f.name: f for f in bup_files(after)}
    foreign = sorted(set(old) - {"SOR_COLL_01"})
    checks.append(
        ("seed image holds a foreign save", bool(foreign), ", ".join(foreign))
    )
    for name, f in old.items():
        if name == "SOR_COLL_01":
            continue
        g = new.get(name)
        same = (
            g is not None
            and owned_bytes(before, f) == owned_bytes(after, g)
            and g.blocks == f.blocks
        )
        checks.append(
            (f"foreign save {name} unchanged", same, f"{len(f.blocks)} blocks")
        )
    extra = set(new) - set(old) - {"SOR_COLL_01"}
    checks.append(("no other file created", not extra, ", ".join(sorted(extra))))
    if full:
        checks += [
            (
                "full image: warned and ran unsaved",
                d["bup_warned"] == 1
                and "SOR_COLL_01" not in new
                and d["bup_fit_count"] == 0,
                f"warned {d['bup_warned']}, fit {d['bup_fit_count']}",
            ),
            (
                "full image: game still returned to the launcher",
                d["boots_launcher"] == 2,
                "",
            ),
            ("full image: byte-identical after the run", before == after, ""),
        ]
    else:
        checks += [
            (
                "SOR_COLL_01 written beside the foreign saves",
                "SOR_COLL_01" in new
                and d["bup_save_rc"] == 0
                and d["bup_verify_rc"] == 0,
                f"save {d['bup_save_rc']} verify {d['bup_verify_rc']}",
            ),
            (
                "record block count from the BIOS matches the image",
                "SOR_COLL_01" in new
                and d["bup_record_blocks"] == len(new["SOR_COLL_01"].blocks),
                f"BIOS {d['bup_record_blocks']}, image "
                f"{len(new['SOR_COLL_01'].blocks) if 'SOR_COLL_01' in new else '-'}",
            ),
            # The last asks for the stage number that the stub game writes, or a
            # native game that is played into a stage. From the 3D shelf the
            # native game only shows its title.
            *_common(d)[8 : 10 if shelf else 11],
        ]
    if shelf:
        checks += [
            _launched_once(d),
            _choices_arrived(d, wram, "shelf"),
        ]
        if not full:
            checks.append(_choices_saved(d, wram, after))
    return checks


# SOR_COLL_01 after gates/m33e_both.pad, the same on both carts (M3.3-emulator): both
# USA score tables as the cartridges start them, one stage each, the first settings, 3
# launches. A change of the record's layout or of a first setting changes it: look at
# the bytes, then set it again.
BOTH_RECORD_CRC = 0xDAEE4C0E


def check_both(d: dict[str, int], before: bytes, after: bytes) -> list[Check]:
    """gates/m33e_both.pad: SoR1 into Stage 1, SoR2 into Stage 1, SoR1 again, on a
    seeded image. The one record (sat_save_t, src/common/sat_bup.h) then holds each
    game's own stage, character and score table, and nothing for another edition."""
    mine = [f for f in bup_files(after) if f.name == "SOR_COLL_01"]
    record = file_data(after, mine[0]) if mine else bytes(1280)
    # What the pad plays, by edition: SoR1 USA (0) as the first character, SoR2 USA (2)
    # as the fourth, both in Stage 1.
    stages = [bytes(record[712 + 8 * e : 720 + 8 * e]) for e in range(8)]
    played = {0: bytes([1, 0, 0, 0, 0, 0, 0, 0]), 2: bytes([0, 0, 0, 1, 0, 0, 0, 0])}
    crc = int.from_bytes(record[-4:], "big")
    body = zlib.crc32(record[:-4])
    boots = (d["boots_sor1"], d["boots_sor2"], d["boots_launcher"], d["switches"])
    return [
        *check_bup(d, before, after, full=False),
        ("SoR1, SoR2, SoR1 started and left", boots == (2, 1, 4, 6), f"{boots}"),
        ("the record's CRC is right", body == crc, f"{crc:08x}"),
        (
            "every byte of it is as this script leaves it",
            body == BOTH_RECORD_CRC,
            f"{body:08x}, wanted {BOTH_RECORD_CRC:08x}",
        ),
        (
            "each game's stage is in its own place, and no other",
            stages == [played.get(e, bytes(8)) for e in range(8)],
            " ".join(s.hex() for s in stages),
        ),
        (
            "every switch CRC-checked, no failure or retry",
            (d["crc_fails"], d["retry_screens"], d["shelf_failures"]) == (0, 0, 0)
            and d["crc_checks"] == d["switches"],
            f"crc {d['crc_fails']}/{d['crc_checks']} over {d['switches']} switches",
        ),
    ]


def check_audio(
    d: dict[str, int],
    cart: str,
    build: Path | None = None,
    run_dir: Path | None = None,
    track: str = "S2_13.ADP",
    game: int = 2,
) -> list[Check]:
    """M0.3: the stream, its wraps, SFX, the mode toggle and the switch."""

    from tools.pack import adp, sfx_pak
    from tools.saturn import audio_gate

    stream = build / "cd" / "AUDIO" / track if build is not None else None
    oneshot = (
        stream is not None
        and stream.exists()
        and not adp.AdpHeader.unpack(stream.read_bytes()[: adp.HEADER_BYTES]).looping
    )
    want_mb = 4 if cart == "extram4" else 0
    pak_crc = None
    if build is not None and (build / "cd" / f"SOR{game}" / "SFX.PAK").exists():
        head, _ = sfx_pak.parse((build / "cd" / f"SOR{game}" / "SFX.PAK").read_bytes())
        pak_crc = head["data_crc"]
    checks: list[Check] = [
        *_common(d),
        (
            f"SOR{game} launched once and returned",
            (d[f"boots_sor{game}"], d["boots_launcher"], d["switches"]) == (1, 2, 2),
            f"sor{game} {d[f'boots_sor{game}']}, launcher {d['boots_launcher']}, "
            f"switches {d['switches']}",
        ),
        (
            "cartridge as configured",
            (d["cart_id"] == 0x5C and d["cart_rw_ok"] == 1)
            if want_mb == 4
            else d["cart_id"] not in (0x5A, 0x5C),
            f"id 0x{d['cart_id']:02x} rw {d['cart_rw_ok']}",
        ),
        (
            "game boot: full sound reset, 0x5351 handshake",
            1 <= d["audio_boot_tries"] <= 4,
            f"tries {d['audio_boot_tries']}",
        ),
        (
            "SFX bank in Sound RAM equals SFX.PAK after every Streamed load",
            d["audio_streamed_loads"] == 2
            and d["audio_bank_mismatch"] == 0
            and d["audio_bank_crc"] == d["audio_pak_crc"]
            and d["audio_bank_bytes"] > 0
            and (pak_crc is None or d["audio_pak_crc"] == pak_crc),
            f"loads {d['audio_streamed_loads']}, "
            f"mismatches {d['audio_bank_mismatch']}, bank "
            f"{d['audio_bank_crc']:08x}, pak {d['audio_pak_crc']:08x}"
            + (f", file {pak_crc:08x}" if pak_crc is not None else ""),
        ),
        (
            "stream started at boot and after the toggle",
            (d["audio_bgm_plays"], d["audio_bgm_fails"]) == (2, 0),
            f"plays {d['audio_bgm_plays']}, fails {d['audio_bgm_fails']}",
        ),
        (
            "loop-head loads left the FIFO's first 64 bytes "
            "(0x68000-0x6803F) unchanged",
            d["audio_guard_changed"] == 0,
            f"{d['audio_guard_changed']} bytes changed",
        ),
        (
            "no wrap: the song does not loop"
            if oneshot
            else "three wraps before the toggle, one after",
            d["audio_wraps_total"] == 0
            if oneshot
            else d["audio_wraps_before_toggle"] >= 3 and d["audio_wraps"] >= 1,
            f"before {d['audio_wraps_before_toggle']}, after {d['audio_wraps']}, "
            f"total {d['audio_wraps_total']}",
        ),
        (
            "no FIFO starve, no late ring write, no CD error",
            (d["audio_starves"], d["audio_late"], d["audio_cd_errors"]) == (0, 0, 0),
            f"starves {d['audio_starves']}, late {d['audio_late']}, "
            f"cd errors {d['audio_cd_errors']}, "
            f"least lead {d['audio_min_lead']} samples, "
            f"least FIFO {d['audio_fifo_min']} B",
        ),
        (
            "Streamed -> Synthesized -> Streamed with the handshake each time",
            d["audio_toggles"] == 2
            and d["audio_toggle_fails"] == 0
            and 1 <= d["audio_toggle_tries_max"] <= 4
            and d["audio_synth_entries"] == 1,
            f"toggles {d['audio_toggles']}, fails {d['audio_toggle_fails']}, tries max "
            f"{d['audio_toggle_tries_max']}, synth {d['audio_synth_entries']}",
        ),
        (
            "no SFX keyed over a song that does not loop"
            if oneshot
            else "SFX keyed (A left, B right)",
            d["audio_sfx_played"] <= 1 if oneshot else d["audio_sfx_played"] >= 4,
            f"{d['audio_sfx_played']}",
        ),
        (
            "switch time recorded, both directions",
            d["stage_vblanks_to_game"] > 0 and d["stage_vblanks_to_launcher"] > 0,
            f"to game {d['stage_vblanks_to_game']} VBlanks, "
            f"to launcher {d['stage_vblanks_to_launcher']}",
        ),
    ]
    wav = run_dir / "capture.wav" if run_dir is not None else None
    if wav is None or not wav.exists() or stream is None or not stream.exists():
        checks.append(
            ("capture seamless across the wraps", False, "no capture.wav or stream")
        )
        return checks
    # Every wrap the stream made in each play (S2_13: 3 and 1) is checked;
    # the SFX scan runs from each play's start to where it stops.
    wraps = [max(3, d["audio_wraps_before_toggle"]), max(1, d["audio_wraps"])]
    res = audio_gate.check(wav, stream, [0, 0] if oneshot else wraps)
    wav.with_name("audio.json").write_text(
        json.dumps(res, indent=1) + "\n", encoding="utf-8"
    )
    for i, play in enumerate(res["plays"]):
        for s in play["seams"]:
            detail = "; ".join(
                f"{ch[0].upper()} dtau "
                f"{s[ch]['tau_after'] - s[ch]['tau_before']:+.2f} step "
                f"{s[ch]['step_at_seam']}/{s[ch]['max_step_around']}"
                if isinstance(s[ch], dict)
                else s[ch]
                for ch in ("left", "right")
            )
            checks.append(
                (
                    f"play {i + 1} {s['kind']} {s['index']} seamless",
                    s["seamless"],
                    detail,
                )
            )
        checks.append(
            (
                f"play {i + 1} matches the host decode (fit window)",
                play["locked"]
                and max(play["left_resid_db"], play["right_resid_db"])
                < audio_gate.MATCH_DB,
                f"residual L {play['left_resid_db']:.1f} dB, "
                f"R {play['right_resid_db']:.1f} dB, "
                f"gain {play['left_gain']:.4f}, channels "
                f"{'together' if play['locked'] else 'apart or not found'}",
            )
        )
        if oneshot:
            checks.append(
                (
                    f"play {i + 1} keeps the host decode's time",
                    not play["slips"],
                    "100 ms blocks judged, of, seconds after the last: "
                    f"L {play['left_blocks']}, R {play['right_blocks']}; "
                    f"off at {play['slips'][:3]}",
                )
            )
            checks.append(
                (
                    f"play {i + 1} ends as the host decode does, then silence",
                    play["scan_complete"]
                    and not play["stops_early"]
                    and not play["sounds_on"],
                    "last sound, host and capture: "
                    + ", ".join(
                        f"{ch[0].upper()} {a}/{b}"
                        for ch, (a, b) in play["last_sound"].items()
                    ),
                )
            )
    events = [e for play in res["plays"] for e in play["events"]]
    sides = {k: sum(e["side"] == k for e in events) for k in ("left", "right", "both")}
    checks.append(
        (
            f"capture: {'' if oneshot else 'SFX heard left and right, '}"
            f"nothing {'but the SFX keyed' if oneshot else 'else'} differs "
            "from the host decode",
            (oneshot or min(sides["left"], sides["right"]) >= 2)
            and audio_gate.plays_match(res["plays"], d["audio_sfx_played"]),
            f"events left {sides['left']}, right {sides['right']}, "
            f"both {sides['both']} (keyed {d['audio_sfx_played']}); "
            "scanned to each play's end "
            f"{all(p['scan_complete'] for p in res['plays'])}; "
            "loudest other 100 ms block "
            f"{max(p['quiet_max_rms'] for p in res['plays']):.1f} RMS",
        )
    )
    return checks


def check_packs(
    d: dict[str, int], cart: str, build: Path | None = None, game: int = 2
) -> list[Check]:
    """M2.1b: the stub game loaded every pack into its §3.2 region."""
    from tools.pack import spak

    want_mb = 4 if cart == "extram4" else 0
    checks = [
        *_common(d)[:2],
        (
            "RAM cartridge as configured",
            (d["cart_id"] == 0x5C) == (want_mb == 4),
            f"cart id 0x{d['cart_id']:02x}",
        ),
        (
            "every pack in the list found, read and checked",
            0 < d["pak_expected"] == d["pak_loads"] == d["pak_ok"]
            and d["pak_missing"] == d["pak_over"] == d["pak_bad"] == 0,
            f"expected {d['pak_expected']}, loaded {d['pak_loads']}, "
            f"ok {d['pak_ok']}, missing {d['pak_missing']}, "
            f"over {d['pak_over']}, bad {d['pak_bad']}, "
            f"first bad {d['pak_first_bad']}",
        ),
        (
            "no region's 2 KiB guard changed",
            d["pak_guard_changed"] == 0,
            f"{d['pak_guard_changed']} B",
        ),
        (
            "game returned to the launcher after the check",
            d["boots_launcher"] == 2 and d[f"boots_sor{game}"] == 1,
            f"launcher {d['boots_launcher']}, sor{game} {d[f'boots_sor{game}']}",
        ),
    ]
    report_path = (
        "packs/pack-report.json" if game == 2 else "packs-sor1/pack-report-sor1.json"
    )
    if build is not None and not (build / report_path).exists():
        checks.append(("the build has its pack report", False, report_path))
    elif build is not None:
        report = json.loads((build / report_path).read_text())
        cd = build / "cd" / f"SOR{game}"
        entries = 0
        window = used = 0
        for e in report["load_list"]:
            blob = (cd / e["file"]).read_bytes()
            entries += len(spak.parse(blob).index)
            if e["region"] == "PAK_STAGE":
                used = (0 if e["first"] else used) + -(-len(blob) // 2048) * 2048
                window = max(window, used)
        sfx = cd / "SFX.PAK"
        if sfx.exists():
            from tools.pack import sfx_pak

            head, _ = sfx_pak.parse(sfx.read_bytes())
            checks.append(
                (
                    "SFX bank in Sound RAM equals SFX.PAK (CRC and size)",
                    d["audio_bank_mismatch"] == 0
                    and d["audio_bank_crc"] == head["data_crc"]
                    and d["audio_bank_bytes"] == head["data_bytes"],
                    f"bank {d['audio_bank_crc']:08x} / pak {head['data_crc']:08x}, "
                    f"{d['audio_bank_bytes']} / {head['data_bytes']} B",
                )
            )
        checks += [
            (
                "the list is the build's",
                d["pak_expected"] == len(report["load_list"]),
                f"{d['pak_expected']} / {len(report['load_list'])}",
            ),
            (
                "every entry looked up by address",
                d["pak_lookups"] == entries,
                f"{d['pak_lookups']} / {entries}",
            ),
            (
                "largest stage-region window as the packer measured",
                d["pak_window_max"] == window,
                f"{d['pak_window_max']} / {window} B",
            ),
        ]
    return checks


SHELF_FLOWS = ("shelf", "shelf-again", "shelf-fault", "shelf-europe")
SHELF_TICKS = 1500  # FRT/128 a frame (M1.2), of 3,507

# What gates/m12_shelf.pad chooses: Bare Knuckle II, Synthesized, Original, port 1
# Classic, port 2 with attack on A, jump B, special C, back attack L, no Mode.
SHELF_CHOICE = {
    "edition": 3,
    "audio_mode": 1,
    "sprite_mode": 1,
    "video_hz": 0,
    "pad_profile": [1, 2],
    "port_2_map": [1, 2, 0, 3, 4, 5, 7, 255],
    "start_stage": 0,
    "cursor": 1,
}

# What the card holds when nothing is chosen.
SHELF_DEFAULTS = {
    "audio_mode": 0,
    "sprite_mode": 0,
    "video_hz": 0,
    "pad_profile": [0, 0],
    "port_2_map": [0, 1, 2, 3, 4, 5, 6, 6],
    "start_stage": 0,
    "cursor": 1,
}


def handoff_choice(wram: bytes) -> dict[str, Any]:
    """The launch card's part of boot_handoff_t (src/common/boot_handoff.h)."""
    h = wram[HANDOFF_OFFSET : HANDOFF_OFFSET + 92]
    return {
        "edition": h[7],
        "audio_mode": h[8],
        "sprite_mode": h[9],
        "video_hz": h[10],
        "pad_profile": list(h[11:13]),
        "port_2_map": list(h[21:29]),
        "start_stage": h[29],
        "cursor": h[30],
    }


def saved_choice(record: bytes) -> dict[str, Any]:
    """The same from SOR_COLL_01 (sat_save_t, src/common/sat_bup.h)."""
    game = record[11]
    edition = record[12 + game]
    return {
        "edition": edition,
        "audio_mode": record[8],
        "sprite_mode": record[9],
        "video_hz": record[10] >> edition & 1,
        "pad_profile": list(record[15 + 2 * game : 17 + 2 * game]),
        "port_2_map": list(record[29 + 16 * game : 37 + 16 * game]),
        "start_stage": record[1260 + edition],
        "cursor": game,
    }


def _launched_once(d: dict[str, int]) -> Check:
    return (
        "SoR2 launched once and returned",
        (d["boots_sor2"], d["boots_launcher"], d["switches"]) == (1, 2, 2),
        f"sor2 {d['boots_sor2']}, launcher {d['boots_launcher']}, "
        f"switches {d['switches']}",
    )


def _choices_arrived(d: dict[str, int], wram: bytes, flow: str) -> Check:
    if flow == "shelf-europe":
        want = SHELF_DEFAULTS | {"edition": 7, "video_hz": 1}
    elif flow == "shelf-fault":
        want = SHELF_DEFAULTS | {"edition": 3}
    else:
        # On a disc without Bare Knuckle II the edition row stays at USA.
        want = SHELF_CHOICE | {"edition": 3 if d["shelf_playable"] & 1 << 3 else 2}
    choice = handoff_choice(wram)
    return (
        "the script's choices reached boot_handoff_t",
        choice == want,
        f"{choice}",
    )


def _choices_saved(d: dict[str, int], wram: bytes, bkr: bytes) -> Check:
    mine = [f for f in bup_files(bkr) if f.name == "SOR_COLL_01"]
    saved = saved_choice(file_data(bkr, mine[0])) if mine else None
    return (
        "SOR_COLL_01 holds what the game was given",
        d["bup_save_rc"] == 0
        and d["bup_verify_rc"] == 0
        and saved == handoff_choice(wram),
        "" if saved == handoff_choice(wram) else f"{saved}",
    )


def check_shelf(
    d: dict[str, int], cart: str, wram: bytes, bkr: bytes, flow: str
) -> list[Check]:
    """M1.2: the 3D shelf's frame time, its launch and what it hands over."""
    fault = flow == "shelf-fault"
    fails = 1 if fault else 0
    choice = handoff_choice(wram)
    checks = [
        *_common(d)[:9],
        (
            f"every shelf frame's work <= {SHELF_TICKS} FRT/128 ticks",
            d["shelf_frames"] > 200 and d["shelf_ticks_max"] <= SHELF_TICKS,
            f"most {d['shelf_ticks_max']} at tick {d['shelf_ticks_tick']}, "
            f"{d['shelf_frames']} frames",
        ),
        (
            "no frame late, no VDP1 list dropped, every plot in its frame",
            (d["shelf_late"], d["shelf_v1_dropped"]) == (0, 0)
            and 0 < d["shelf_v1_line_max"] < 263,
            f"late {d['shelf_late']}, dropped {d['shelf_v1_dropped']}, "
            f"plots end by line {d['shelf_v1_line_max']} of 263",
        ),
        _launched_once(d),
        (
            "the launched edition is one the disc marks playable",
            d["shelf_playable"] >> choice["edition"] & 1 == 1,
            f"edition {choice['edition']}, playable 0x{d['shelf_playable']:02x}",
        ),
        (
            "failed launches stayed on the shelf",
            (d["shelf_failures"], d["crc_fails"], d["crc_injected"]) == (fails,) * 3,
            f"{d['shelf_failures']}, crc {d['crc_fails']} of {d['crc_checks']}, "
            f"injected {d['crc_injected']}",
        ),
        (
            "cartridge as configured",
            (d["cart_id"] == 0x5C) == (cart == "extram4"),
            f"id 0x{d['cart_id']:02x}",
        ),
        _choices_saved(d, wram, bkr),
        _choices_arrived(d, wram, flow),
    ]
    if fault:
        song = tuple(d[f"menu_{k}"] for k in ("starts", "plays", "ends", "busy"))
        checks.append(
            (
                "the song came back after the failed launch and after the game",
                song == (3, 3, 2, 0),
                "{} starts, {} heard, {} ends, {} found it on".format(*song),
            )
        )
    if flow != "shelf-again":
        checks.append(
            (
                "covers changed with the edition",
                d["shelf_swaps"] >= (2 if flow == "shelf" else 1),
                f"{d['shelf_swaps']}",
            )
        )
    return checks


ROOM_SONGS = {"sor1": 17, "sor2": 26}


QUIET = 60  # of 32,768: a streamed song that is paused or starved stays below
MENU_MUSIC_OFF = 69  # sat_save_t.menu_music_off, src/common/sat_bup.h


def check_menu(d: dict[str, int], cart: str, bkr: bytes) -> list[Check]:
    """M1.3-polish: the shelf's song and the loading screen (gates/m13_menu.pad): Y
    twice, the Sound Room, SoR1, SoR2, then Y and SoR1 again with the song off."""
    mine = [f for f in bup_files(bkr) if f.name == "SOR_COLL_01"]
    off = file_data(bkr, mine[0])[MENU_MUSIC_OFF] if mine else None
    boots = (d["boots_sor1"], d["boots_sor2"], d["boots_launcher"], d["switches"])
    return [
        *_common(d)[:9],
        (
            f"every shelf frame's work <= {SHELF_TICKS} FRT/128 ticks, none late",
            d["shelf_frames"] > 200
            and d["shelf_ticks_max"] <= SHELF_TICKS
            and (d["shelf_late"], d["shelf_v1_dropped"]) == (0, 0),
            f"most {d['shelf_ticks_max']} at tick {d['shelf_ticks_tick']}, late "
            f"{d['shelf_late']}, dropped {d['shelf_v1_dropped']}, "
            f"{d['shelf_frames']} frames",
        ),
        (
            "the song is heard after the boot, Y, the Sound Room and each game",
            (d["menu_starts"], d["menu_plays"]) == (5, 5),
            f"{d['menu_starts']} starts, {d['menu_plays']} heard",
        ),
        (
            "it ended before the Sound Room and two launches, and the drive was free",
            (d["menu_ends"], d["menu_busy"]) == (3, 0),
            f"{d['menu_ends']} ends, {d['menu_busy']} found it on",
        ),
        (
            "no CD error or starvation",
            (d["menu_cd_errors"], d["menu_starves"]) == (0, 0),
            f"cd {d['menu_cd_errors']}, starved {d['menu_starves']}",
        ),
        (
            "Y turned it off for good: silent after the last game, and in the record",
            d["menu_toggles"] == 3 and off == 1,
            f"{d['menu_toggles']} presses, saved {off}",
        ),
        (
            "the Sound Room opened, played and closed",
            (d["room_opens"], d["room_leaves"], d["room_fails"]) == (1, 1, 0)
            and d["room_starts"] >= 1,
            f"{d['room_opens']}, {d['room_leaves']}, {d['room_starts']} songs",
        ),
        (
            "SoR1, SoR2, SoR1 started and left",
            boots == (2, 1, 4, 6)
            and (d["crc_fails"], d["shelf_failures"], d["retry_screens"]) == (0, 0, 0),
            f"{boots}",
        ),
        (
            "each game took the loading screen over",
            (d["loading_shown"], d["loading_kept"]) == (3, 3),
            f"{d['loading_shown']} shown, {d['loading_kept']} kept",
        ),
        (
            "cartridge as configured",
            (d["cart_id"] == 0x5C) == (cart == "extram4"),
            f"id 0x{d['cart_id']:02x}",
        ),
    ]


def sounding(wav: Path) -> tuple[list[tuple[float, float]], float]:
    """Seconds in which the recording sounds, gaps under a second closed; its length."""
    spans: list[tuple[float, float]] = []
    with wave.open(str(wav)) as f:
        step = f.getframerate() // 20
        size = step * f.getnchannels() * f.getsampwidth()
        n = 0
        while len(raw := f.readframes(step)) == size:
            loud = max(map(abs, struct.unpack(f"<{size // 2}h", raw))) > QUIET
            if loud and spans and n / 20 - spans[-1][1] < 1:
                spans[-1] = (spans[-1][0], (n + 1) / 20)
            elif loud:
                spans.append((n / 20, (n + 1) / 20))
            n += 1
    return spans, n / 20


def check_menu_dead(d: dict[str, int], wav: Path) -> list[Check]:
    """M1.3-polish: the disc brings nothing for a while under the shelf's song
    (gates/m13_menu_dead.pad): silence, no loop of the last samples, then the song."""
    spans, end = sounding(wav)
    # the BIOS, the song, the song again up to the recording's end
    good = (
        len(spans) == 3
        and spans[1][1] - spans[1][0] >= 5
        and spans[2][0] - spans[1][1] >= 3
        and end - spans[2][1] < 1
    )
    return [
        *_common(d)[:9],
        (
            f"every shelf frame's work <= {SHELF_TICKS} FRT/128 ticks, none late",
            d["shelf_frames"] > 200
            and d["shelf_ticks_max"] <= SHELF_TICKS
            and (d["shelf_late"], d["shelf_v1_dropped"]) == (0, 0),
            f"most {d['shelf_ticks_max']}, late {d['shelf_late']}, dropped "
            f"{d['shelf_v1_dropped']}, {d['shelf_frames']} frames",
        ),
        (
            "the song, 3 s or more of silence, and the song again to the end",
            good,
            f"it sounds in {[(round(a, 2), round(b, 2)) for a, b in spans]} of {end}",
        ),
    ]


def check_room(d: dict[str, int], cart: str) -> list[Check]:
    """M1.3-sound: the Sound Room (gates/m13_room.pad): every SoR2 song in both
    modes with samples over them, fast skipping, Y while a song starts, out and in
    again, then SoR2 launched from the shelf and back."""
    every = (1 << ROOM_SONGS["sor2"]) - 1
    return [
        *_room_frames(d, cart),
        (
            "every SoR2 song started Streamed, and is heard Synthesized",
            (d["room_heard_sor2"], d["room_heard_synth"]) == (every, every),
            f"0x{d['room_heard_sor2']:07x}, 0x{d['room_heard_synth']:07x}",
        ),
        ("samples played over them", d["room_samples"] >= 50, f"{d['room_samples']}"),
        (
            "left twice, and nothing left behind: SoR2 launched once and returned",
            (d["room_opens"], d["room_leaves"]) == (2, 2)
            and (d["boots_sor2"], d["boots_launcher"], d["switches"]) == (1, 2, 2)
            and (d["crc_fails"], d["shelf_failures"], d["retry_screens"]) == (0, 0, 0),
            f"opens {d['room_opens']}, leaves {d['room_leaves']}, sor2 "
            f"{d['boots_sor2']}, launcher {d['boots_launcher']}",
        ),
    ]


def check_room_long(d: dict[str, int], cart: str) -> list[Check]:
    """gates/m13_long.py: every SoR2 song Synthesized past its loop's end."""
    every = (1 << ROOM_SONGS["sor2"]) - 1
    return [
        *_room_frames(d, cart),
        (
            "every SoR2 song heard Synthesized",
            d["room_heard_synth"] == every,
            f"0x{d['room_heard_synth']:07x}",
        ),
        (
            "51 minutes of frames, a sample each second",
            d["room_frames"] >= 180000 and d["room_samples"] >= 3000,
            f"{d['room_frames']}, {d['room_samples']}",
        ),
    ]


def check_room_loop(d: dict[str, int], cart: str) -> list[Check]:
    """gates/m13_loop.pad: one song past its loop point, three times round, then
    Synthesized and back. tools/saturn/audio_gate.py checks the recording."""
    return [
        *_room_frames(d, cart),
        (
            "the loop counter advanced on each wrap",
            d["room_loops_max"] == 3,
            f"{d['room_loops_max']}",
        ),
    ]


def check_room_games(d: dict[str, int], cart: str) -> list[Check]:
    """gates/m13_games.pad: SoR1's sound beside SoR2's, on a disc with both."""
    every = (1 << ROOM_SONGS["sor1"]) - 1
    return [
        *_room_frames(d, cart),
        (
            "both games' songs listed, every SoR1 song started, and heard Synthesized",
            (d["room_songs"], d["room_heard_sor1"], d["room_heard_synth1"])
            == (sum(ROOM_SONGS.values()), every, every)
            and d["room_heard_sor2"] != 0 != d["room_heard_synth"],
            f"{d['room_songs']} listed, 0x{d['room_heard_sor1']:05x}, "
            f"0x{d['room_heard_synth1']:05x}",
        ),
        (
            "samples and effects of both",
            (d["room_samples"], d["room_effects"]) == (123, 204),
            f"{d['room_samples']}, {d['room_effects']}",
        ),
    ]


def _room_frames(d: dict[str, int], cart: str) -> list[Check]:
    return [
        *_common(d)[:9],
        (
            f"every room frame's work <= {SHELF_TICKS} FRT/128 ticks",
            d["room_frames"] > 200 and d["room_ticks_max"] <= SHELF_TICKS,
            f"most {d['room_ticks_max']} at tick {d['room_ticks_tick']}, "
            f"{d['room_frames']} frames",
        ),
        (
            "no frame late, no VDP1 list dropped, every plot in its frame",
            (d["room_late"], d["room_v1_dropped"]) == (0, 0)
            and 0 < d["room_v1_line_max"] < 263,
            f"late {d['room_late']}, dropped {d['room_v1_dropped']}, "
            f"plots end by line {d['room_v1_line_max']} of 263",
        ),
        (
            "every song asked for started",
            d["room_songs"] >= ROOM_SONGS["sor2"]
            and d["room_starts"] > 0
            and d["room_fails"] == 0,
            f"{d['room_starts']} heard, {d['room_fails']} failed, at most "
            f"{d['room_start_frames']} frames to start, {d['room_songs']} listed",
        ),
        (
            "every sound reset signed the handshake; SFX.PAK's CRC back in Sound RAM",
            d["room_switches"] >= 3
            and d["room_switch_fails"] == 0
            and d["room_bank_crc"] == d["room_pak_crc"] != 0,
            f"{d['room_switches']} resets, {d['room_switch_fails']} failed, "
            f"0x{d['room_bank_crc']:08x} of 0x{d['room_pak_crc']:08x}, the longest "
            f"{d['room_switch_vblanks']} VBlanks",
        ),
        (
            "no CD error, starvation, slip or driver fault",
            (d["room_cd_errors"], d["room_starves"], d["room_slips"], d["room_faults"])
            == (0, 0, 0, 0),
            f"cd {d['room_cd_errors']}, starved {d['room_starves']}, slips "
            f"{d['room_slips']}, faults {d['room_faults']}",
        ),
        (
            "both meters moved",
            min(d["room_level_max_l"], d["room_level_max_r"]) > 0
            and d["room_level_moves"] > 100,
            f"most {d['room_level_max_l']} and {d['room_level_max_r']} of 14, "
            f"{d['room_level_moves']} moves",
        ),
        (
            "cartridge as configured",
            (d["cart_id"] == 0x5C) == (cart == "extram4"),
            f"id 0x{d['cart_id']:02x}",
        ),
    ]


FLOWS: dict[str, Callable[..., list[Check]]] = {
    "switch": check_switch,
    "switch-again": check_switch_again,
    "fault": check_fault,
    "room": check_room,
    "room-loop": check_room_loop,
    "room-long": check_room_long,
    "room-games": check_room_games,
}


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="cmd", required=True)
    r = sub.add_parser("run")
    r.add_argument("build", type=Path)
    r.add_argument("raw", type=Path)
    r.add_argument("label")
    r.add_argument("--seconds", type=int, default=45)
    r.add_argument("--cart", choices=("none", "extram4"), default="none")
    r.add_argument("--cem", default="full")
    r.add_argument("--seed-bkr", type=Path)
    r.add_argument(
        "--frame-times",
        type=float,
        nargs="*",
        default=(),
        help="also keep frame-<t>.png at these capture seconds",
    )
    r.add_argument(
        "--no-record",
        action="store_true",
        help="no -qtrecord capture and no report.png",
    )
    r.add_argument(
        "--wav",
        action="store_true",
        help="also record the sound output (-soundrecord capture.wav, 44.1 kHz)",
    )
    r.add_argument(
        "--flow",
        choices=(
            "switch",
            "switch-again",
            "fault",
            "audio",
            "packs",
            "bup-foreign",
            "bup-full",
            "bup-both",
            *SHELF_FLOWS,
            *("room", "room-loop", "room-long", "room-games", "menu", "menu-dead"),
            "none",
        ),
        default="none",
    )
    r.add_argument("--track", default="S2_13.ADP")
    r.add_argument("--game", type=int, choices=(1, 2, 3), default=2)
    dg = sub.add_parser("diag")
    dg.add_argument("run_dir", type=Path)
    ck = sub.add_parser("check")
    ck.add_argument("run_dir", type=Path)
    ck.add_argument(
        "--flow",
        choices=(
            *("switch", "switch-again", "fault", "audio", "packs"),
            *("bup-foreign", "bup-full", "bup-both"),
            *SHELF_FLOWS,
            *("room", "room-loop", "room-long", "room-games", "menu", "menu-dead"),
        ),
        required=True,
    )
    ck.add_argument("--cart", choices=("none", "extram4"), default="none")
    ck.add_argument(
        "--build", type=Path, help="the build the run used (audio and packs flows)"
    )
    ck.add_argument("--track", default="S2_13.ADP")
    ck.add_argument("--game", type=int, choices=(1, 2, 3), default=2)
    bp = sub.add_parser("bup")
    bp.add_argument("bkr", type=Path)
    args = parser.parse_args(argv)

    if args.cmd in ("run", "check") and args.flow == "packs" and args.game == 3:
        parser.error("no pack check for SoR3: its stub loads no packs")
    if args.cmd == "bup":
        for f in bup_files(args.bkr.read_bytes()):
            print(
                f"{f.name:<12} lang {f.language} comment {f.comment!r:<14} "
                f"size {f.size:5d} blocks {len(f.blocks):3d} head {f.blocks[0]}"
            )
        return 0
    if args.cmd == "diag":
        d = read_diag(run_evidence(args.run_dir)[0])
        print(json.dumps(d, indent=1))
        return 0

    if args.cmd == "check":
        run_dir = args.run_dir
    else:
        run_dir = run(
            args.build,
            args.raw,
            args.label,
            args.seconds,
            args.cart,
            args.cem or None,
            args.seed_bkr,
            args.frame_times,
            not args.no_record,
            args.wav,
        )
        print(run_dir)
    wram, bkr = run_evidence(run_dir)
    d = read_diag(wram)
    (run_dir / "diag.json").write_text(json.dumps(d, indent=1) + "\n", encoding="utf-8")
    if args.flow == "none":
        print(json.dumps(d, indent=1))
        return 0
    if args.flow.startswith("bup-"):
        before = (run_dir / "bkr-before.bkr").read_bytes()
        if args.flow == "bup-both":
            checks = check_both(d, before, bkr)
        else:
            checks = check_bup(d, before, bkr, args.flow == "bup-full", wram)
    elif args.flow == "audio":
        checks = check_audio(d, args.cart, args.build, run_dir, args.track, args.game)
    elif args.flow == "menu":
        checks = check_menu(d, args.cart, bkr)
    elif args.flow == "menu-dead":
        checks = check_menu_dead(d, run_dir / "capture.wav")
    elif args.flow in SHELF_FLOWS:
        checks = check_shelf(d, args.cart, wram, bkr, args.flow)
    elif args.flow == "packs":
        checks = check_packs(d, args.cart, args.build, args.game)
    elif args.flow == "fault":
        checks = check_fault(d, args.cart, args.game)
    else:
        checks = FLOWS[args.flow](d, args.cart)
    ok = True
    lines = []
    for name, passed, detail in checks:
        ok &= passed
        lines.append(
            f"{'PASS' if passed else 'FAIL'}  {name}"
            f"{'  (' + detail + ')' if detail else ''}"
        )
    lines.append("GATE " + ("PASS" if ok else "FAIL"))
    (run_dir / "checks.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
