"""Render BGM tracks from the user's ROM to `.ADP` streams (master plan §4.1).

For each track in `tools/pack/bgm_tables.json`:

1. The host reference (`tools/host_ref/mdrt/run_mdrt.c`, built with
   `-DMDRT_SOUND_LOG`) runs the table's route to a point where the
   game plays and requests no sound (SoR2: Stage 1 paused; SoR1: a menu), and
   injects the track's sound request (`--snd-inject`). The register log then
   holds that track alone. SoR3's Z80 makes the FM writes, so its log comes from
   `tools/audio/sor3_sound_log.c`, which runs the driver without the game
   (`driver_alone`), with the request half a
   frame before the tick; a write's place in its frame does not repeat there.
   A track's `before` (S3_0B, S3_15) is what the game asks for ahead of it, as
   FRAMES:REQUEST: a song that sounds with what that leaves in the chip or the driver.
2. The loop is found in the log: per frame, the YM2612/PSG writes with their
   in-frame master-clock offsets are hashed; the loop is the shortest period P
   after which every frame repeats to the end of the run, from the earliest
   frame S on. The DAC writes are checked against the same period. A track
   marked `loop: musical` repeats by its notes instead (`find_musical_loop`),
   and a one-shot has no loop (`render_oneshot`).
3. `tools/audio/render_stream.cpp` renders the log with ymfm at the stream
   rate, with the master clocks per output sample chosen so that P is a whole
   number of output samples (a rate within a fraction of a ppm of 32 kHz).
4. The `.ADP` body is the intro and one loop; the loop head is cut from the
   second iteration. The two iterations are compared at the rejoin point;
   when they differ by more than the ADPCM error there, the head's last
   CROSSFADE samples fade into the first iteration, so the rejoin is
   continuous. A loop whose passes differ in sound is
   refused.

    python -m tools.pack.render_bgm_streams [--game G] survey FIRST LAST [--frames N]
    python -m tools.pack.render_bgm_streams [--game G] render OUT_DIR [--track X ...]
    python -m tools.pack.render_bgm_streams [--game G] check OUT_DIR [--track X ...]

G is sor1, sor2 (the default) or sor3. `render` writes OUT_DIR/AUDIO/<name>.ADP,
OUT_DIR/AUDIO/<name>.json and OUT_DIR/bgm-report.json. Inputs and outputs are
untracked (local/, build/).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
from array import array
from collections.abc import Sequence
from itertools import pairwise
from pathlib import Path
from typing import Any

from tools.pack import adp

REPO = Path(__file__).resolve().parents[2]
TABLES = REPO / "tools" / "pack" / "bgm_tables.json"
FRAME_MCLK = 262 * 3420
MCLK_HZ = 53693175
WINDOW = 60  # frames hashed together to find candidate periods
MIN_PERIOD = 300  # frames (5 s)
CROSSFADE = 512  # samples
SPLICE_WINDOW = 64
MUSICAL_WINDOW = 16  # notes matched at the run's end to find candidate periods
ONESHOT_TAIL = 2.0  # least seconds kept after a one-shot's last key-on (release)
ONESHOT_FADE = 0.1  # seconds from the level a one-shot ends on to zero
ONESHOT_SILENCE = 15.0  # the log must run this long past it, ending silent


def build_tool(exe: Path, sources: Sequence[Path], *command: str) -> None:
    """Run ``command`` for ``exe`` unless its ``.sources`` file has the SHA-256 of
    ``sources`` and the command. Several checkouts share the default --work."""
    digest = hashlib.sha256(json.dumps(command).encode())
    for source in sorted(sources):
        digest.update(hashlib.sha256(source.read_bytes()).digest())
    stamp = exe.with_name(exe.name + ".sources")
    if exe.exists() and stamp.exists() and stamp.read_text() == digest.hexdigest():
        return
    stamp.unlink(missing_ok=True)  # a build that fails leaves none
    subprocess.run([*command, "-o", str(exe)], check=True)
    stamp.write_text(digest.hexdigest())


def tools_dir(work: Path) -> Path:
    """Build run_sound, sor3_sound_log and render_stream into work/bin, each if
    missing or built from other sources."""
    out = work / "bin"
    out.mkdir(parents=True, exist_ok=True)
    mdrt = REPO / "tools" / "host_ref" / "mdrt"
    ymfm = REPO / "local" / "vendor-src" / "ymfm" / "src"
    if not ymfm.is_dir():
        raise FileNotFoundError(f"{ymfm}: ymfm sources (docs/references.md, EXP-0028)")
    core = [*mdrt.glob("*.[ch]")]
    c = ("clang", "-std=c11", "-O2", f"-I{mdrt}")
    names = ("run_mdrt", "m68k", "md_bus", "md_vdp", "md_render", "md_dac")
    build_tool(
        out / "run_sound",
        core,
        *(*c, "-DMDRT_SOUND_LOG", *(str(mdrt / f"{n}.c") for n in names)),
    )
    log = REPO / "tools/audio/sor3_sound_log.c"
    build_tool(out / "sor3_sound_log", [log, *core], *c, str(log), str(mdrt / "m68k.c"))
    psg = REPO / "src/audio/sn76489.c"
    psg_o = out / "sn76489.o"
    # Compile as C with the same driver that links the renderer. On macOS
    # clang and clang++ on PATH can select different deployment targets.
    cxx = "clang++"
    build_tool(
        psg_o,
        [psg, psg.with_suffix(".h")],
        cxx,
        "-x",
        "c",
        "-std=c11",
        "-O2",
        "-c",
        str(psg),
    )
    render = REPO / "tools/audio/render_stream.cpp"
    chips = (str(ymfm / f"ymfm_{n}.cpp") for n in ("opn", "adpcm", "ssg"))
    build_tool(
        out / "render_stream",
        [render, psg, psg.with_suffix(".h"), *ymfm.iterdir()],
        *(cxx, "-std=c++17", "-O2", f"-I{ymfm}", f"-I{psg.parent}"),
        *(str(render), *chips, str(psg_o)),
    )
    return out


def game_table(name: str, inputs: Path = REPO / "local" / "inputs") -> dict[str, Any]:
    """The game's table, with the first cartridge that is there: ``other_roms``
    have the same driver, songs and samples as ``rom``."""
    game: dict[str, Any] = json.loads(TABLES.read_text())[name]
    for rom in (game["rom"], *game.get("other_roms", ())):
        if (inputs / rom).is_file():
            return game | {"rom": rom}
    raise FileNotFoundError(f"{name}: no cartridge to render from in {inputs}")


def sound_log(
    bin_dir: Path,
    game: dict[str, Any],
    request: int,
    frames: int,
    work: Path,
    before: Sequence[tuple[int, str]] = (),
) -> Path:
    log = work / f"req{request:04x}.snd"
    if game.get("driver_alone"):
        subprocess.run(
            [
                str(bin_dir / "sor3_sound_log"),
                str(REPO / "local" / "inputs" / game["rom"]),
                str(game["inject_frame"] + frames),
                str(log),
                *(f"{game['inject_frame'] - n}:{asked}" for n, asked in before),
                f"{game['inject_frame']}:{request:x}",
            ],
            check=True,
            capture_output=True,
        )
        return log
    run = work / f"run{request:04x}"
    route = [*game["route"].split(), f"{frames}:-"]
    shutil.rmtree(run, ignore_errors=True)  # run_mdrt makes a new run directory
    subprocess.run(
        [
            str(bin_dir / "run_sound"),
            "--snd-inject",
            str(game["inject_frame"]),
            "1",
            "1",
            "--snd-base",
            hex(request),
            "--sound-log",
            str(log),
            "--no-ppm",
            game["region"],
            str(REPO / "local" / "inputs" / game["rom"]),
            str(run),
            *route,
        ],
        check=True,
        capture_output=True,
    )
    shutil.rmtree(run, ignore_errors=True)
    return log


def read_log(path: Path) -> list[tuple[int, int, int]]:
    out = []
    with open(path, encoding="ascii") as f:
        for line in f:
            m, p, v = line.split()
            out.append((int(m), int(p), int(v, 16)))
    return out


def find_loop(
    events: list[tuple[int, int, int]], first_frame: int, timed: bool = True
) -> dict[str, Any]:
    """Shortest period P (frames) and earliest start S with every frame
    from S repeating P frames later, to the end of the log. Not ``timed``: the
    same writes in the same order, but at any time. (SoR3's Z80 copies a tick's
    FM writes between its samples' steps, so that a write may come earlier or
    later in the next pass, even across a frame's end: they count to the frame
    in which their copy began, port 7.)"""
    last_frame = events[-1][0] // FRAME_MCLK
    n = last_frame - first_frame + 1
    fm: list[list[tuple[int, int, int]]] = [[] for _ in range(n)]
    dac: list[list[tuple[int, int, int]]] = [[] for _ in range(n)]
    block = None
    for m, p, v in events:
        f = m // FRAME_MCLK - first_frame
        if p == 7:
            block = f
            continue
        if block is not None and p not in (4, 5):
            f = block
        if 0 <= f < n:
            at = m - (f + first_frame) * FRAME_MCLK if timed else 0
            (dac if p == 5 else fm)[f].append((p, v, at))
    keys = [hash(tuple(x)) for x in fm]
    # The run's last frame may be cut short: leave it out.
    keys = keys[:-1]
    n = len(keys)
    end_window = tuple(keys[n - WINDOW : n])
    best = None
    for start in range(n - WINDOW - MIN_PERIOD, -1, -1):
        if tuple(keys[start : start + WINDOW]) != end_window:
            continue
        period = n - WINDOW - start
        # Earliest S with keys[f] == keys[f + period] for f >= S.
        s = n - period
        while s > 0 and keys[s - 1] == keys[s - 1 + period]:
            s -= 1
        if n - period - s >= period:  # at least one whole period verified
            best = (period, s)
            break  # largest `start` first: the shortest period
    if best is None:
        raise ValueError("no loop found: run longer (--frames)")
    period, s = best
    dac_keys = [hash(tuple(x)) for x in dac][:n]
    dac_off = sum(
        1 for f in range(s, n - period) if dac_keys[f] != dac_keys[f + period]
    )
    return {
        "period_frames": period,
        "start_frame": s,
        "verified_frames": n - period - s,
        "dac_frames_differing": dac_off,
        "frames_logged": n,
    }


def note_ons(
    events: list[tuple[int, int, int]],
) -> list[tuple[int, tuple[Any, ...]]]:
    """(frame, note) of every YM2612 key-on (the key byte and the channel's
    frequency registers at that moment), PSG volume latch other than off, and
    sample started (port 6, logged for SoR3 alone)."""
    addr = [0, 0]
    freq: dict[tuple[int, int], int] = {}
    out: list[tuple[int, tuple[Any, ...]]] = []
    for m, p, v in events:
        f = m // FRAME_MCLK
        if p in (0, 2):
            addr[p // 2] = v
        elif p in (1, 3):
            part, a = p // 2, addr[p // 2]
            if 0xA0 <= a <= 0xA6:
                freq[(part, a)] = v
            if part == 0 and a == 0x28 and v & 0xF0:
                prt, ch = (1 if v & 4 else 0), v & 3
                out.append(
                    (
                        f,
                        (
                            "fm",
                            v,
                            freq.get((prt, 0xA4 + ch)),
                            freq.get((prt, 0xA0 + ch)),
                        ),
                    )
                )
        elif p == 4 and v & 0x90 == 0x90 and v & 0x0F != 0x0F:
            out.append((f, ("psg", v)))
        elif p == 6:
            out.append((f, ("sample", v)))
    return out


def find_musical_loop(
    events: list[tuple[int, int, int]],
    first_frame: int,
    window: int = MUSICAL_WINDOW,
    slack: int = 0,
) -> dict[str, Any]:
    """The musical loop (master plan §4.1, M2.1b): the note-on sequence
    (``note_ons``) repeats with period T notes from note S to the end of the
    run, the earliest S of any T and then the smallest T (a short figure that
    repeats only late in the run is not the song's loop). The loop runs from
    the frame of note S for the frames to note S + T. ``iteration_frames``
    lists every whole iteration in the run: equal values mean the notes land
    on the same frames each time, and only per-frame effects (modulation,
    envelopes) differ, as they do across the seam. The loop starts at the
    first iteration as long as the one after it, so the seam drifts by 0
    frames when the run has such a pair. Notes match with their frequency
    registers: a track that retunes a channel each pass (`$0117`) loops only
    when the pitch comes round, so its run must hold two such periods. A note may
    be ``slack`` frames early or late: SoR3's Z80 copies a tick's writes for up to
    a frame, so that a note may fall on either side of a frame's end."""
    notes = [(f, k) for f, k in note_ons(events) if f >= first_frame]
    keys = [hash(k) for _, k in notes]
    n = len(keys)
    if n < 2 * window:
        raise ValueError("too few notes for a musical loop")
    tail = keys[n - window :]
    best = None
    seen: set[int] = set()
    for start in range(n - window - 1, -1, -1):
        if keys[start : start + window] != tail:
            continue
        t = n - window - start
        if t in seen:
            continue
        seen.add(t)
        s = n - t
        while s > 0 and keys[s - 1] == keys[s - 1 + t]:
            s -= 1
        if n - t - s < t:
            continue
        if best is None or s < best[1] or (s == best[1] and t < best[0]):
            best = (t, s)
    if best is None:
        raise ValueError("no musical loop found: run longer (--frames)")
    t, s = best
    starts = [notes[s + k * t][0] for k in range((n - s - 1) // t + 1)]
    iters = [b - a for a, b in pairwise(starts)]
    if len(iters) < 2:
        raise ValueError("fewer than two whole iterations: run longer (--frames)")
    first = next((i for i in range(len(iters) - 1) if iters[i] == iters[i + 1]), None)
    if first is None:
        raise ValueError(
            "no two consecutive iterations of equal length: run longer (--frames)"
        )
    period = iters[first]
    # §4.1: the notes land on the same frames each pass. Every note from the
    # loop's first pass on must sound exactly one period after its match in
    # the pass before; pass lengths alone would miss a note moved inside a pass.
    off_frame = sum(
        1
        for i in range(s + first * t, n - t)
        if abs(notes[i + t][0] - notes[i][0] - period) > slack
    )
    if off_frame:
        raise ValueError(
            f"{off_frame} notes not one period ({period} frames) after their match "
            "in the pass before"
        )
    return {
        "rule": "musical",
        "period_frames": period,
        "start_frame": starts[first] - first_frame,
        "period_notes": t,
        "iteration_frames": iters,
        "first_iteration": first,
        "seam_drift_frames": abs(iters[first + 1] - period),
        "notes_off_frame": off_frame,
        "notes_checked": n - t - (s + first * t),
        "verified_frames": starts[-1] - starts[0],
    }


def survey(
    first: int, last: int, frames: int, work: Path, name: str = "sor2"
) -> list[dict[str, Any]]:
    game = game_table(name)
    bin_dir = tools_dir(work)
    out = []
    for req in range(first, last + 1):
        log = sound_log(bin_dir, game, req, frames, work)
        events = read_log(log)
        f0 = first_music_frame(events, game)
        row: dict[str, Any] = {"request": f"0x{req:04x}", "events": len(events)}
        timed = not game.get("driver_alone")
        try:
            loop = find_loop(events, f0, timed) if f0 is not None else None
            if loop:
                row.update(
                    loop,
                    seconds=round(loop["period_frames"] * FRAME_MCLK / MCLK_HZ, 2),
                    intro_s=round(loop["start_frame"] * FRAME_MCLK / MCLK_HZ, 2),
                )
                if loop["start_frame"] > loop["frames_logged"] / 2:
                    row["doubt"] = "repeats only late: maybe a short figure, run longer"
        except ValueError as exc:
            row["error"] = str(exc)
        try:
            slack = int(not timed)
            mus = find_musical_loop(events, f0, slack=slack) if f0 is not None else None
            if mus:
                row["musical"] = {
                    k: mus[k]
                    for k in (
                        "period_frames",
                        "start_frame",
                        "period_notes",
                        "seam_drift_frames",
                    )
                }
                row["musical"]["seconds"] = round(
                    mus["period_frames"] * FRAME_MCLK / MCLK_HZ, 2
                )
        except ValueError as exc:
            row["musical_error"] = str(exc)
        log.unlink()
        print(json.dumps(row), flush=True)
        out.append(row)
    return out


def first_music_frame(
    events: list[tuple[int, int, int]], game: dict[str, Any]
) -> int | None:
    # SoR3's log has the request half a frame before its tick: begin at the tick.
    inject_frame = game["inject_frame"] + bool(game.get("driver_alone"))
    for m, _, _ in events:
        if m >= (inject_frame - 1) * FRAME_MCLK:
            return m // FRAME_MCLK
    return None


# Synthesized mode (ym_scsp) plays the music about 4.7 dB louder than the
# plain ymfm render (median of 19 10 s blocks, 2P route, 2026-12-09); the
# streams are raised to match, so a mode switch keeps the level. The loudest
# of the 43 finished streams (S1_87; next S2_0E, 26,400) then peaks about
# 26,700 at the SCSP output (its measured gain is 0.844), 0.3 dB under
# Mednafen's 27,648 clip.
STREAM_GAIN_DB = 4.7

# What ymfm's YM2612 puts out at rest (its DAC ladder's offset). The console's
# output is AC-coupled, so it is taken away: kept, each song would start with
# a step from the Saturn's zero.
CHIP_REST = 504


def render_pcm(
    bin_dir: Path,
    log: Path,
    first_mclk: int,
    samples: int,
    num: int,
    den: int,
    out: Path,
) -> tuple[array[int], array[int], dict[str, int]]:
    """The render as two 16-bit arrays (2 bytes a sample: `$0117`'s two
    18.7-minute passes would take about 10 GB as Python int lists)."""
    res = subprocess.run(
        [
            str(bin_dir / "render_stream"),
            str(log),
            str(first_mclk),
            str(samples),
            str(num),
            str(den),
            str(out),
        ],
        check=True,
        capture_output=True,
        text=True,
    )
    stats = {
        k: int(v) for k, v in (line.split() for line in res.stdout.split("\n") if line)
    }
    pcm = array("h")
    pcm.frombytes(out.read_bytes())
    if sys.byteorder == "little":
        pcm.byteswap()  # render_stream writes big-endian
    g = 10 ** (STREAM_GAIN_DB / 20)
    clipped = 0
    for i, v in enumerate(pcm):  # in place: no 50 M-entry int list
        w = round((v - CHIP_REST) * g)
        if not -32768 <= w <= 32767:
            clipped += 1
            w = 32767 if w > 0 else -32768
        pcm[i] = w
    stats["gain_clipped"] = clipped
    return pcm[0::2], pcm[1::2], stats


def last_sounding_frame(events: list[tuple[int, int, int]]) -> int:
    """The last frame with a YM2612 key-on (register $28, an operator bit
    set) or a PSG volume latch other than off."""
    last = 0
    addr = 0
    for m, p, v in events:
        if p == 0:
            addr = v
        elif (p == 1 and addr == 0x28 and v & 0xF0) or (
            p == 4 and v & 0x90 == 0x90 and v & 0x0F != 0x0F
        ):
            last = m // FRAME_MCLK
    return last


def sounding_samples(pcm: Sequence[int]) -> int:
    """How many samples come before the final constant level."""
    n = len(pcm)
    while n and abs(pcm[n - 1] - pcm[-1]) <= 1:
        n -= 1
    return n


def fade_to_zero(pcm: Sequence[int]) -> array[int]:
    """`pcm`, then a line from its last level to zero. The YM2612 DAC holds its last
    value after a song; the Saturn writes zeros, which would click."""
    n = round(ONESHOT_FADE * adp.RATE)
    fade = (round(pcm[-1] * (n - i) / n) for i in range(1, n + 1))
    return array("h", [*pcm, *fade])


def render_oneshot(
    track: dict[str, Any],
    game: dict[str, Any],
    out_dir: Path,
    work: Path,
    bin_dir: Path,
    log: Path,
    events: list[tuple[int, int, int]],
    f0: int,
) -> dict[str, Any]:
    """A one-shot (loop_flag 0): from its first frame until it is silent, and at
    least ONESHOT_TAIL seconds after its last key-on, then ONESHOT_FADE to zero,
    at exactly adp.RATE."""
    end = last_sounding_frame(events)
    if end <= f0:
        raise ValueError(f"{track['name']}: no key-on after the request")
    logged = (f0 + track["frames"] - end) * FRAME_MCLK / MCLK_HZ
    if logged < ONESHOT_SILENCE:
        raise ValueError(
            f"{track['name']}: a key-on {logged:.1f} s before the log ends: "
            "raise frames, or it loops"
        )
    played = (end - f0) * FRAME_MCLK / MCLK_HZ
    samples = round((played + ONESHOT_SILENCE) * adp.RATE)
    left, right, stats = render_pcm(
        bin_dir,
        log,
        f0 * FRAME_MCLK,
        samples,
        MCLK_HZ,
        adp.RATE,
        work / f"{track['name']}.raw",
    )
    sounding = max(sounding_samples(left), sounding_samples(right))
    if samples - sounding < adp.RATE:
        raise ValueError(f"{track['name']}: still sounding at the end of the render")
    samples = max(sounding, round((played + ONESHOT_TAIL) * adp.RATE))
    left, right = fade_to_zero(left[:samples]), fade_to_zero(right[:samples])
    samples = len(left)
    blob, _hdr = adp.build(left, right, adp.RATE, None)
    audio = out_dir / "AUDIO"
    audio.mkdir(parents=True, exist_ok=True)
    (audio / f"{track['name']}.ADP").write_bytes(blob)
    log.unlink()
    (work / f"{track['name']}.raw").unlink(missing_ok=True)
    report = {
        "name": track["name"],
        "request": track["request"],
        "rom": game["rom"],
        "rom_sha256": hashlib.sha256(
            (REPO / "local" / "inputs" / game["rom"]).read_bytes()
        ).hexdigest(),
        "first_frame": f0,
        "last_key_on_frame": end,
        "oneshot": True,
        "samples": samples,
        "seconds": round(samples / adp.RATE, 3),
        "render": stats,
        "adp_bytes": len(blob),
        "adp_sha256": hashlib.sha256(blob).hexdigest(),
    }
    (audio / f"{track['name']}.json").write_text(json.dumps(report, indent=1) + "\n")
    return report


BANDS_HZ = (
    150.0,
    600.0,
    2500.0,
)  # bass, low-mid, mid, high (tools/audio/band_levels.py)
BAND_FLOOR_DB = 50.0  # band blocks quieter than this (dB re 1 LSB^2) are left out
# A musical loop's second pass may differ from its first by at most this
# median band difference, and by at most half what different music scores
# (the control). Set at M2.1b review from the measured figures: exact loops
# 0.11-0.13 dB, musical loops 0.04-0.17, controls 0.28-4.72. Band energy does
# not hear pitch within a band: this cannot catch a channel retuned per pass.
# Compared with the figure as reported, to 0.01 dB. SoR1's S1_84 (0.20; control
# 1.12) is the largest passed; a level change under about 1 dB is not heard.
PASS_MEDIAN_MAX_DB = 0.25


def band_blocks(
    left: Sequence[int], right: Sequence[int], start: int, length: int
) -> list[list[float]]:
    """Per 100 ms block of [start, start + length), the energy (dB re 1 LSB^2)
    of the mono mix in four bands split by two-pole low-passes: insensitive
    to oscillator phase, which differs between passes of the same music."""
    import math

    rate = adp.RATE
    coefs = [1.0 - math.exp(-2.0 * math.pi * c / rate) for c in BANDS_HZ]
    state = [[0.0, 0.0] for _ in coefs]
    block = rate // 10
    out: list[list[float]] = []
    acc = [0.0] * 4
    for i in range(start, start + length):
        x = (left[i] + right[i]) * 0.5
        lows = []
        for k, a in enumerate(coefs):
            st = state[k]
            st[0] += a * (x - st[0])
            st[1] += a * (st[0] - st[1])
            lows.append(st[1])
        bands = (lows[0], lows[1] - lows[0], lows[2] - lows[1], x - lows[2])
        for k in range(4):
            acc[k] += bands[k] * bands[k]
        if (i - start + 1) % block == 0:
            out.append([10.0 * math.log10(e / block + 1.0) for e in acc])
            acc = [0.0] * 4
    return out


def pass_difference(
    left: Sequence[int], right: Sequence[int], start: int, length: int
) -> dict[str, Any]:
    """How far the loop's second pass differs from its first in the render,
    band by band in 100 ms blocks (``band_blocks``): the median and the
    largest absolute dB difference over band blocks louder than
    BAND_FLOOR_DB in either pass. ``control`` is the same against the first
    pass shifted by half a loop: what different music scores."""
    first = band_blocks(left, right, start, length)
    second = band_blocks(left, right, start + length, length)

    def score(a: list[list[float]], b: list[list[float]]) -> dict[str, Any]:
        diffs = sorted(
            abs(x - y)
            for ra, rb in zip(a, b, strict=False)
            for x, y in zip(ra, rb, strict=False)
            if max(x, y) > BAND_FLOOR_DB
        )
        if not diffs:
            return {"median_db": 0.0, "max_db": 0.0, "band_blocks": 0}
        return {
            "median_db": round(diffs[len(diffs) // 2], 2),
            "max_db": round(diffs[-1], 1),
            "p99_db": round(diffs[min(len(diffs) - 1, int(0.99 * len(diffs)))], 1),
            "band_blocks": len(diffs),
        }

    half = len(first) // 2
    return {
        **score(first, second),
        "control": score(first, first[half:] + first[:half]),
    }


# The largest difference of an exact loop's two passes: at most 9.4 dB (S3_05) in the
# 45 of the three games; 64.2 where a pass had lost its first notes (2026-12-26).
PASS_MAX_DB = 12.0


def check_pass_difference(name: str, diff: dict[str, Any]) -> None:
    """Fail a musical loop whose second pass differs from its first by more
    than PASS_MEDIAN_MAX_DB median, or by more than half the control."""
    limit = min(PASS_MEDIAN_MAX_DB, diff["control"]["median_db"] / 2)
    if diff["median_db"] > limit:
        raise ValueError(
            f"{name}: musical passes differ by {diff['median_db']} dB median, over "
            f"{limit:.2f} dB (PASS_MEDIAN_MAX_DB, or half the control's "
            f"{diff['control']['median_db']} dB)"
        )


def render_track(
    track: dict[str, Any], game: dict[str, Any], out_dir: Path, work: Path
) -> dict[str, Any]:
    bin_dir = tools_dir(work)
    req = int(track["request"], 16)
    pairs = (x.split(":") for x in track.get("before", "").split())
    before = [(int(n), asked) for n, asked in pairs]
    if before:  # the song comes that much later in the log
        lead = max(n for n, _ in before)
        game = game | {"inject_frame": game["inject_frame"] + lead}
    log = sound_log(bin_dir, game, req, track["frames"], work, before)
    events = read_log(log)
    f0 = first_music_frame(events, game)
    if f0 is None:
        raise ValueError(f"{track['name']}: request {track['request']} played nothing")
    if track.get("oneshot"):
        return render_oneshot(track, game, out_dir, work, bin_dir, log, events, f0)
    if track.get("loop") == "musical":
        loop = find_musical_loop(events, f0, slack=int(bool(game.get("driver_alone"))))
    else:
        loop = find_loop(events, f0, not game.get("driver_alone"))
    if "period_frames" in track and loop["period_frames"] != track["period_frames"]:
        raise ValueError(
            f"{track['name']}: loop of {loop['period_frames']} frames, the survey's "
            f"{track['period_frames']}"
        )
    # The same loop, begun later: S3_12's and S3_19's seams fell just after notes.
    loop["start_frame"] += track.get("start_later", 0)
    period_mclk = loop["period_frames"] * FRAME_MCLK
    loop_len = round(period_mclk * adp.RATE / MCLK_HZ)
    num, den = period_mclk, loop_len  # master clocks per output sample
    start_mclk = loop["start_frame"] * FRAME_MCLK
    loop_start = -(-start_mclk * den // num)  # first whole sample at or after S
    loop_end = loop_start + loop_len
    head_bytes = adp.loop_head_bytes(loop_start)
    total = loop_end + max(loop_len, head_bytes + SPLICE_WINDOW)  # two passes
    left, right, stats = render_pcm(
        bin_dir,
        log,
        f0 * FRAME_MCLK,
        total,
        num,
        den,
        work / f"{track['name']}.raw",
    )
    diff = loop["pass_difference"] = pass_difference(left, right, loop_start, loop_len)
    if loop.get("rule") == "musical":
        check_pass_difference(track["name"], diff)
    elif diff["max_db"] > PASS_MAX_DB:
        # The writes repeat but the sound does not: notes on what the chip held before.
        raise ValueError(
            f"{track['name']}: the loop's passes differ by {diff['max_db']} dB, over "
            f"{PASS_MAX_DB} dB (PASS_MAX_DB)"
        )
    rejoin = loop_start + head_bytes
    splice = max(
        max(abs(ch[rejoin + k] - ch[rejoin + loop_len + k]) for ch in (left, right))
        for k in range(-SPLICE_WINDOW // 2, SPLICE_WINDOW // 2)
    )
    head_l = left[loop_end : loop_end + head_bytes]
    head_r = right[loop_end : loop_end + head_bytes]
    blob, hdr = adp.build(
        left[:loop_end],
        right[:loop_end],
        adp.RATE,
        (loop_start, loop_end),
        (head_l, head_r),
    )
    # The ADPCM error near the rejoin: the noise floor the splice is held to.
    dl, dr = adp.decode_stereo(
        adp.parse(blob)[2], adp.ChannelState(), adp.ChannelState()
    )
    floor = max(
        max(abs(dl[i] - left[i]), abs(dr[i] - right[i]))
        for i in range(rejoin - 1600, min(rejoin + 1600, loop_end))
    )
    crossfade = splice > floor
    if crossfade:
        for j in range(head_bytes - CROSSFADE, head_bytes):
            w = (j - (head_bytes - CROSSFADE) + 1) / CROSSFADE
            head_l[j] = round((1 - w) * left[loop_end + j] + w * left[loop_start + j])
            head_r[j] = round((1 - w) * right[loop_end + j] + w * right[loop_start + j])
        blob, hdr = adp.build(
            left[:loop_end],
            right[:loop_end],
            adp.RATE,
            (loop_start, loop_end),
            (head_l, head_r),
        )
    audio = out_dir / "AUDIO"
    audio.mkdir(parents=True, exist_ok=True)
    path = audio / f"{track['name']}.ADP"
    path.write_bytes(blob)
    log.unlink()
    (work / f"{track['name']}.raw").unlink(missing_ok=True)
    report = {
        "name": track["name"],
        "request": track["request"],
        "rom": game["rom"],
        "rom_sha256": hashlib.sha256(
            (REPO / "local" / "inputs" / game["rom"]).read_bytes()
        ).hexdigest(),
        "first_frame": f0,
        **loop,
        "loop_start": loop_start,
        "loop_end": loop_end,
        "loop_samples": loop_len,
        "loop_seconds": round(loop_len / adp.RATE, 3),
        "loop_head_bytes": head_bytes,
        "rejoin_sector": hdr.rejoin_sector,
        "mclk_per_sample": [num, den],
        "rate_hz": round(den / num * MCLK_HZ, 4),
        "render": stats,
        "splice_max_diff": splice,
        "adpcm_error_near_rejoin": floor,
        "crossfade": crossfade,
        "adp_bytes": len(blob),
        "adp_sha256": hashlib.sha256(blob).hexdigest(),
    }
    (audio / f"{track['name']}.json").write_text(json.dumps(report, indent=1) + "\n")
    return report


def check_streams(
    out_dir: Path, names: Sequence[str] | None = None, game: str = "sor2"
) -> list[str]:
    """Every music request in the table (or the tracks ``names``) has
    OUT_DIR/AUDIO/<name>.ADP, which parses (CRCs and the §4.1 layout
    checks), loops unless the track is a one-shot, and has the table's
    ``adp_sha256`` (every track has one: a cut or swapped song also parses)
    and that of the render's own report when it sits beside it.
    Returns the problems found (none: the set is complete)."""
    problems = []
    tracks = json.loads(TABLES.read_text())[game]["tracks"]
    if names:
        unknown = sorted(set(names) - {t["name"] for t in tracks})
        problems += [f"{n}: not in {TABLES.name}" for n in unknown]
        tracks = [t for t in tracks if t["name"] in names]
    for track in tracks:
        path = out_dir / "AUDIO" / f"{track['name']}.ADP"
        if not path.is_file():
            problems.append(f"{track['name']} ({track['request']}): no {path.name}")
            continue
        blob = path.read_bytes()
        try:
            hdr, _, _ = adp.parse(blob)
        except ValueError as exc:
            problems.append(f"{track['name']}: {exc}")
            continue
        if hdr.looping == bool(track.get("oneshot")):
            problems.append(
                f"{track['name']}: looping {hdr.looping}, "
                f"table oneshot {bool(track.get('oneshot'))}"
            )
        digest = hashlib.sha256(blob).hexdigest()
        if track.get("adp_sha256", digest) != digest:
            problems.append(f"{track['name']}: not the stream {TABLES.name} names")
        report = path.with_suffix(".json")
        if report.is_file():
            want = json.loads(report.read_text()).get("adp_sha256")
            if want != digest:
                problems.append(f"{track['name']}: SHA-256 differs from {report.name}")
    return problems


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--game", choices=("sor1", "sor2", "sor3"), default="sor2")
    sub = ap.add_subparsers(dest="cmd", required=True)
    sv = sub.add_parser("survey")
    sv.add_argument("first", type=lambda s: int(s, 0))
    sv.add_argument("last", type=lambda s: int(s, 0))
    sv.add_argument("--frames", type=int, default=16000)
    sv.add_argument("--work", type=Path, default=REPO / "local" / "m03" / "bgm-work")
    rd = sub.add_parser("render")
    rd.add_argument("out_dir", type=Path)
    rd.add_argument("--track", nargs="*")
    rd.add_argument("--work", type=Path, default=REPO / "local" / "m03" / "bgm-work")
    ck = sub.add_parser("check")
    ck.add_argument("out_dir", type=Path)
    ck.add_argument(
        "--track", nargs="*", help="check only these tracks (the M2.2b slice's)"
    )
    args = ap.parse_args(argv)
    if args.cmd == "check":
        problems = check_streams(args.out_dir, args.track, args.game)
        for line in problems:
            print(line, file=sys.stderr)
        tracks = (
            len(args.track)
            if args.track
            else len(json.loads(TABLES.read_text())[args.game]["tracks"])
        )
        print(
            f"streams: {tracks} music requests, {len(problems)} problems: "
            + ("FAIL" if problems else "PASS")
        )
        return 1 if problems else 0
    args.work.mkdir(parents=True, exist_ok=True)
    if args.cmd == "survey":
        survey(args.first, args.last, args.frames, args.work, args.game)
        return 0
    table = game_table(args.game)
    reports = []
    for track in table["tracks"]:
        if args.track and track["name"] not in args.track:
            continue
        rep = render_track(track, table, args.out_dir, args.work)
        print(
            json.dumps(
                {
                    k: rep[k]
                    for k in (
                        "name",
                        "loop_start",
                        "loop_end",
                        "loop_seconds",
                        "seconds",
                        "splice_max_diff",
                        "crossfade",
                        "adp_sha256",
                    )
                    if k in rep
                }
            )
        )
        reports.append(rep)
    (args.out_dir / "bgm-report.json").write_text(json.dumps(reports, indent=1) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
