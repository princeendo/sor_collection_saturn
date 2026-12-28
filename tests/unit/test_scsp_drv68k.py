"""The Streamed-mode sound CPU program (tools/audio/scsp_drv68k.py).

The program runs on the host 68000 core (tools/host_ref/mdrt/m68k.c,
host-only) under tests/c/scsp_drv68k_run.c, which models timer A and the
two ring slots. The slots' output must equal the reference decoder's
playback of the same stream, sample for sample, across loop wraps.
"""

from __future__ import annotations

import math
import random
import shutil
import struct
import subprocess
from pathlib import Path

import pytest

from tools.audio import scsp_drv68k as drv
from tools.audio.scsp_seq68k import assemble
from tools.pack import adp

REPO = Path(__file__).resolve().parents[2]


def ram_image(
    head: bytes, hdr: adp.AdpHeader | None, tick_step: int = drv.TICK_STEP_32K
) -> bytes:
    ram = bytearray(0x80000)
    _, labels = assemble(drv.PROGRAM, drv.ORIGIN)
    vectors = [drv.STACK, drv.ORIGIN] + [labels["halt"]] * 254
    for i, v in enumerate(vectors):
        ram[4 * i : 4 * i + 4] = v.to_bytes(4, "big")
    prog = drv.program()
    ram[drv.ORIGIN : drv.ORIGIN + len(prog)] = prog
    ram[drv.TABLE : drv.TABLE + drv.TABLE_BYTES] = drv.table()
    ram[drv.LOOP_HEAD : drv.LOOP_HEAD + len(head)] = head
    mb = drv.MAILBOX
    struct.pack_into(">I", ram, mb + drv.MB_TICK_STEP, tick_step)
    if hdr is not None:
        rejoin = hdr.loop_start + hdr.loop_head_bytes
        struct.pack_into(
            ">III",
            ram,
            mb + drv.MB_LOOP_END,
            hdr.loop_end,
            hdr.loop_head_bytes,
            hdr.loop_end - rejoin,
        )
        struct.pack_into(">H", ram, mb + drv.MB_LOOP_FLAG, 1)
        struct.pack_into(
            ">hHhHhHhH", ram, mb + drv.MB_STATE0, *hdr.loop_state[0], *hdr.loop_state[1]
        )
    return bytes(ram)


@pytest.fixture(scope="module")
def runner(tmp_path_factory: pytest.TempPathFactory) -> Path:
    cc = shutil.which("clang") or shutil.which("cc")
    if cc is None:
        pytest.skip("C compiler not available")
    exe = tmp_path_factory.mktemp("drv") / "scsp_drv68k_run"
    subprocess.run(
        [
            cc,
            "-std=c11",
            "-O2",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-I{REPO / 'tools/host_ref/mdrt'}",
            str(REPO / "tests/c/scsp_drv68k_run.c"),
            str(REPO / "tools/host_ref/mdrt/m68k.c"),
            "-o",
            str(exe),
        ],
        check=True,
    )
    return exe


def synthetic_loop(
    loop_start: int, loop_len: int
) -> tuple[list[int], list[int], list[int], list[int]]:
    """A periodic stereo signal (exact period loop_len) after an intro."""
    rnd = random.Random(7)
    noise = [rnd.randint(-3000, 3000) for _ in range(loop_len)]

    def sample(n: int, ch: int) -> int:
        if n < loop_start:
            return int(6000 * math.sin(n * 0.01 * (ch + 1)))
        k = (n - loop_start) % loop_len
        v = 20000 * math.sin(2 * math.pi * 7 * k / loop_len + ch) + noise[k] * (
            1 - 2 * ch
        )
        return max(-32768, min(32767, int(v)))

    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    left = [sample(n, 0) for n in range(end)]
    right = [sample(n, 1) for n in range(end)]
    head_l = [sample(n, 0) for n in range(end, end + hb)]
    head_r = [sample(n, 1) for n in range(end, end + hb)]
    return left, right, head_l, head_r


def test_program_fits_and_include_is_current() -> None:
    assert drv.ORIGIN + len(drv.program()) <= drv.STACK - 0x80
    assert (REPO / "src/common/scsp_drv68k.inc").read_text() == drv.c_include()


def test_table_matches_reference_decoder() -> None:
    t = drv.table()
    for i in (0, 17, 88):
        for n in range(16):
            diff, nxt = struct.unpack_from(">hH", t, i * 64 + n * 4)
            assert diff == adp.DIFF[i][n] and nxt == adp.NEXT[i][n] * 64


@pytest.mark.parametrize("tick_step", [drv.TICK_STEP_32K, drv.TICK_STEP_44K])
def test_slots_play_the_reference_across_three_wraps(
    runner: Path, tmp_path: Path, tick_step: int
) -> None:
    loop_start, loop_len = 5_123, 41_000
    left, right, hl, hr = synthetic_loop(loop_start, loop_len)
    blob, hdr = adp.build(
        left, right, 44100, (loop_start, loop_start + loop_len), (hl, hr)
    )
    _, head, body = adp.parse(blob)
    (tmp_path / "ram.bin").write_bytes(ram_image(head, hdr, tick_step))
    (tmp_path / "body.bin").write_bytes(body)
    want_l, want_r = adp.playback(blob, wraps=3)
    samples = len(want_l) + 3000
    rejoin = hdr.loop_start + hdr.loop_head_bytes
    res = subprocess.run(
        [
            str(runner),
            "play",
            str(tmp_path / "ram.bin"),
            str(tmp_path / "body.bin"),
            str(hdr.loop_end),
            str(rejoin),
            str(samples),
            "2048",
            str(tmp_path / "out.pcm"),
            str(tick_step // 256),
        ],
        capture_output=True,
        text=True,
        check=True,
    )
    stats = dict(line.split() for line in res.stdout.split("\n") if line)
    assert int(stats["late"]) == 0 and int(stats["starves"]) == 0
    assert int(stats["stray_writes"]) == 0
    assert int(stats["guard_misses"]) == 0
    assert int(stats["wraps"]) >= 3 and int(stats["rejoins"]) >= 3
    out = (tmp_path / "out.pcm").read_bytes()
    got = struct.unpack(f">{len(out) // 2}h", out)
    got_l, got_r = got[0::2], got[1::2]
    lead = next(i for i, v in enumerate(got_l) if v != 0)
    start = lead - next(i for i, v in enumerate(want_l) if v != 0)
    assert 0 < start < 1400, start
    assert list(got_l[start : start + len(want_l)]) == want_l
    assert list(got_r[start : start + len(want_r)]) == want_r


def _play(
    runner: Path, tmp_path: Path, extra: list[int]
) -> tuple[dict[str, str], list[int], list[int], list[int], list[int]]:
    loop_start, loop_len = 5_123, 41_000
    left, right, hl, hr = synthetic_loop(loop_start, loop_len)
    blob, hdr = adp.build(
        left, right, 44100, (loop_start, loop_start + loop_len), (hl, hr)
    )
    _, head, body = adp.parse(blob)
    (tmp_path / "ram.bin").write_bytes(ram_image(head, hdr, drv.TICK_STEP_44K))
    (tmp_path / "body.bin").write_bytes(body)
    want_l, want_r = adp.playback(blob, wraps=1)
    rejoin = hdr.loop_start + hdr.loop_head_bytes
    res = subprocess.run(
        [
            str(runner),
            "play",
            str(tmp_path / "ram.bin"),
            str(tmp_path / "body.bin"),
            str(hdr.loop_end),
            str(rejoin),
            "60000",
            "2048",
            str(tmp_path / "out.pcm"),
            str(drv.TICK_STEP_44K // 256),
            *map(str, extra),
        ],
        capture_output=True,
        text=True,
        check=True,
    )
    stats = dict(line.split() for line in res.stdout.split("\n") if line)
    out = (tmp_path / "out.pcm").read_bytes()
    got = struct.unpack(f">{len(out) // 2}h", out)
    return stats, list(got[0::2]), list(got[1::2]), want_l, want_r


def test_pause_resumes_where_it_stopped(runner: Path, tmp_path: Path) -> None:
    """$0000/$0002: slots off at the pause; after resume, 512 samples of
    silence, then the stream from the slots' position at the pause (up to
    one timer step, 256 samples, before what was last heard)."""
    pause_at = 20_000
    stats, got_l, got_r, want_l, want_r = _play(
        runner, tmp_path, [pause_at, 2_000_000, 0]
    )
    assert (
        int(stats["keys"]) == 2
        and int(stats["late"]) == 0
        and int(stats["stray_writes"]) == 0
    )
    start = next(i for i, v in enumerate(got_l) if v != 0) - next(
        i for i, v in enumerate(want_l) if v != 0
    )
    heard = pause_at - start  # stream samples out before the pause (at least)
    assert (
        got_l[start:pause_at] == want_l[:heard]
        and got_r[start:pause_at] == want_r[:heard]
    )
    # what was out when the slots went off (the runner checks between steps)
    cut = next(
        i
        for i in range(pause_at, len(got_l))
        if got_l[i : i + 512] == [0] * 512 and got_r[i : i + 512] == [0] * 512
    )
    tail_l, tail_r = (
        got_l[cut + 512 : cut + 512 + 20_000],
        got_r[cut + 512 : cut + 512 + 20_000],
    )
    stream_cut = cut - start
    j = next(
        j
        for j in range(stream_cut - 300, stream_cut + 1)
        if want_l[j : j + 2_000] == tail_l[:2_000]
    )
    assert stream_cut - j <= 256, (stream_cut, j)
    assert (
        tail_l == want_l[j : j + len(tail_l)] and tail_r == want_r[j : j + len(tail_r)]
    )


def test_stop_silences_both_channels_together(runner: Path, tmp_path: Path) -> None:
    """The stop clears left and right at the same ring index: both go
    silent within one sample of each other (INV-003's 580-sample offset)."""
    stop_at = 20_000
    stats, got_l, got_r, _, _ = _play(runner, tmp_path, [0, 0, stop_at])
    assert int(stats["stray_writes"]) == 0

    def silent_from(ch: list[int]) -> int:
        i = len(ch)
        while i > stop_at and ch[i - 1] == 0:
            i -= 1
        return i

    assert len(got_l) - silent_from(got_l) > 30_000  # silent to the end
    assert abs(silent_from(got_l) - silent_from(got_r)) <= 1
    # Clearing the rings takes over two timer steps. The program counts them:
    # its play position stays within a step of the slots'. A stop that lost
    # them put the start of a later song behind the slots, unheard.
    assert 0 <= int(stats["behind"]) <= 256 + 8


def test_starved_is_silent_and_goes_on_where_it_was(
    runner: Path, tmp_path: Path
) -> None:
    """No bytes for a while (the disc): what was decoded plays out, then
    silence and not the ring round and round, then the very next sample."""
    gap_at, gap = 6_000, 30_000  # the FIFO still holds some 13,000 then
    stats, got_l, got_r, want_l, want_r = _play(
        runner, tmp_path, [0, 0, 0, gap_at, gap]
    )
    assert int(stats["starves"]) == 1 and int(stats["late"]) == 0
    assert int(stats["stray_writes"]) == 0 and int(stats["guard_misses"]) == 0
    start = next(i for i, v in enumerate(got_l) if v != 0) - next(
        i for i, v in enumerate(want_l) if v != 0
    )
    cut = next(i for i in range(start + 100, len(got_l)) if not any(got_l[i : i + 200]))
    back = next(i for i in range(cut, len(got_l)) if got_l[i] or got_r[i])
    assert not any(got_r[cut + 1 : back]) and 10_000 < back - cut < gap
    # The data came between two feeds of 735 samples; the lead of silence is 1,152.
    assert back < gap_at + gap + 735 + 1_152 + 256
    for got, want in ((got_l, want_l), (got_r, want_r)):
        assert got[start:cut] == want[: cut - start]
        tail = got[back : back + 20_000]
        assert tail == want[cut - start : cut - start + len(tail)]


def test_decode_cost_on_the_host_core(runner: Path, tmp_path: Path) -> None:
    rnd = random.Random(3)
    ram = bytearray(ram_image(b"", None, drv.TICK_STEP_44K))
    ram[drv.FIFO : drv.FIFO + drv.FIFO_BYTES] = bytes(
        rnd.randrange(256) for _ in range(drv.FIFO_BYTES)
    )
    (tmp_path / "ram.bin").write_bytes(ram)
    res = subprocess.run(
        [str(runner), "bench", str(tmp_path / "ram.bin"), "131072"],
        capture_output=True,
        text=True,
        check=True,
    )
    stats = dict(line.split() for line in res.stdout.split("\n") if line)
    per = float(stats["cycles_per_stereo_sample"])
    print(f"host 68000 core: {per:.2f} cycles per stereo sample")
    # Nominal 68000 timing without wait states (the mdrt core); 256 cycles is
    # one 44.1 kHz sample. Mednafen measured 274 for the first version (M0.3).
    assert 120 <= per <= 200
    assert int(stats["stray_writes"]) == 0
