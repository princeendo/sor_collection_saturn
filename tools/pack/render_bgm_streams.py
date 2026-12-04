"""Render BGM tracks from the user's ROM to `.ADP` streams (master plan §4.1).

For each track in `tools/pack/bgm_tables.json`:

1. The host reference (`tools/host_ref/mdrt/run_mdrt.c`, built with
   `-DMDRT_SOUND_LOG`) runs the table's route, which pauses the game (the
   pause silences the music and the game requests no sound), and injects the
   track's sound request (`--snd-inject`). The register log then holds that
   track alone.
2. The loop is found in the log: per frame, the YM2612/PSG writes with their
   in-frame master-clock offsets are hashed; the loop is the shortest period P
   after which every frame repeats to the end of the run, from the earliest
   frame S on. The DAC writes are checked against the same period.
3. `tools/audio/render_stream.cpp` renders the log with ymfm at the stream
   rate, with the master clocks per output sample chosen so that P is a whole
   number of output samples (a rate within a fraction of a ppm of 32 kHz).
4. The `.ADP` body is the intro and one loop; the loop head is cut from the
   second iteration. The two iterations are compared at the rejoin point;
   when they differ by more than the ADPCM error there, the head's last
   CROSSFADE samples fade into the first iteration, so the rejoin is
   continuous.

    python -m tools.pack.render_bgm_streams survey FIRST LAST [--frames N]
    python -m tools.pack.render_bgm_streams render OUT_DIR [--track S2_00 ...]

`render` writes OUT_DIR/AUDIO/<name>.ADP and OUT_DIR/AUDIO/<name>.json, and
OUT_DIR/bgm-report.json. Inputs and outputs are untracked (local/, build/).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import struct
import subprocess
import sys
from collections.abc import Sequence
from pathlib import Path

from tools.pack import adp

REPO = Path(__file__).resolve().parents[2]
TABLES = REPO / "tools" / "pack" / "bgm_tables.json"
FRAME_MCLK = 262 * 3420
MCLK_HZ = 53693175
WINDOW = 60  # frames hashed together to find candidate periods
MIN_PERIOD = 300  # frames (5 s)
CROSSFADE = 512  # samples
SPLICE_WINDOW = 64
ONESHOT_TAIL = 2.0  # seconds rendered after a jingle's last key-on (release)


def tools_dir(work: Path) -> Path:
    """Build run_sound and render_stream into work/bin if missing."""
    out = work / "bin"
    out.mkdir(parents=True, exist_ok=True)
    run_sound = out / "run_sound"
    if not run_sound.exists():
        mdrt = REPO / "tools" / "host_ref" / "mdrt"
        subprocess.run(["clang", "-std=c11", "-O2", f"-I{mdrt}", "-DMDRT_SOUND_LOG",
                        *(str(mdrt / f) for f in ("run_mdrt.c", "m68k.c", "md_bus.c", "md_vdp.c",
                                                  "md_render.c", "md_dac.c")),
                        "-o", str(run_sound)], check=True)
    render = out / "render_stream"
    if not render.exists():
        ymfm = REPO / "local" / "vendor-src" / "ymfm" / "src"
        if not ymfm.is_dir():
            raise FileNotFoundError(f"{ymfm}: ymfm sources (docs/references.md, EXP-0028)")
        subprocess.run(["clang", "-x", "c", "-std=c11", "-O2", "-c", str(REPO / "src/audio/sn76489.c"),
                        "-o", str(out / "sn76489.o")], check=True)
        subprocess.run(["clang++", "-std=c++17", "-O2", f"-I{ymfm}", f"-I{REPO / 'src/audio'}",
                        str(REPO / "tools/audio/render_stream.cpp"),
                        *(str(ymfm / f) for f in ("ymfm_opn.cpp", "ymfm_adpcm.cpp", "ymfm_ssg.cpp")),
                        str(out / "sn76489.o"), "-o", str(render)], check=True)
    return out


def sound_log(bin_dir: Path, game: dict, request: int, frames: int, work: Path) -> Path:
    log = work / f"req{request:04x}.snd"
    run = work / f"run{request:04x}"
    route = game["route"].split() + [f"{frames}:-"]
    shutil.rmtree(run, ignore_errors=True)  # run_mdrt makes a new run directory
    subprocess.run([str(bin_dir / "run_sound"), "--snd-inject", str(game["inject_frame"]), "1", "1",
                    "--snd-base", hex(request), "--sound-log", str(log), "--no-ppm", game["region"],
                    str(REPO / "local" / "inputs" / game["rom"]), str(run), *route],
                   check=True, capture_output=True)
    shutil.rmtree(run, ignore_errors=True)
    return log


def read_log(path: Path) -> list[tuple[int, int, int]]:
    out = []
    with open(path, encoding="ascii") as f:
        for line in f:
            m, p, v = line.split()
            out.append((int(m), int(p), int(v, 16)))
    return out


def find_loop(events: list[tuple[int, int, int]], first_frame: int) -> dict:
    """Shortest period P (frames) and earliest start S with every frame
    from S repeating P frames later, to the end of the log."""
    last_frame = events[-1][0] // FRAME_MCLK
    n = last_frame - first_frame + 1
    fm = [[] for _ in range(n)]
    dac = [[] for _ in range(n)]
    for m, p, v in events:
        f = m // FRAME_MCLK - first_frame
        if 0 <= f < n:
            (fm if p < 5 else dac)[f].append((p, v, m - (f + first_frame) * FRAME_MCLK))
    keys = [hash(tuple(x)) for x in fm]
    # The run's last frame may be cut short: leave it out.
    keys = keys[:-1]
    n = len(keys)
    end_window = tuple(keys[n - WINDOW:n])
    best = None
    for start in range(n - WINDOW - MIN_PERIOD, -1, -1):
        if tuple(keys[start:start + WINDOW]) != end_window:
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
    dac_off = sum(1 for f in range(s, n - period) if dac_keys[f] != dac_keys[f + period])
    return {"period_frames": period, "start_frame": s, "verified_frames": n - period - s,
            "dac_frames_differing": dac_off, "frames_logged": n}


def survey(first: int, last: int, frames: int, work: Path) -> list[dict]:
    game = json.loads(TABLES.read_text())["sor2"]
    bin_dir = tools_dir(work)
    out = []
    for req in range(first, last + 1):
        log = sound_log(bin_dir, game, req, frames, work)
        events = read_log(log)
        f0 = first_music_frame(events, game["inject_frame"])
        row = {"request": f"0x{req:04x}", "events": len(events)}
        try:
            loop = find_loop(events, f0) if f0 is not None else None
            if loop:
                row.update(loop, seconds=round(loop["period_frames"] * FRAME_MCLK / MCLK_HZ, 2),
                           intro_s=round(loop["start_frame"] * FRAME_MCLK / MCLK_HZ, 2))
        except ValueError as exc:
            row["error"] = str(exc)
        log.unlink()
        print(json.dumps(row), flush=True)
        out.append(row)
    return out


def first_music_frame(events: list[tuple[int, int, int]], inject_frame: int) -> int | None:
    for m, _, _ in events:
        if m >= (inject_frame - 1) * FRAME_MCLK:
            return m // FRAME_MCLK
    return None


def render_pcm(bin_dir: Path, log: Path, first_mclk: int, samples: int, num: int, den: int,
               out: Path) -> tuple[list[int], list[int], dict]:
    res = subprocess.run([str(bin_dir / "render_stream"), str(log), str(first_mclk), str(samples),
                          str(num), str(den), str(out)], check=True, capture_output=True, text=True)
    stats = {k: int(v) for k, v in (line.split() for line in res.stdout.split("\n") if line)}
    raw = out.read_bytes()
    pcm = struct.unpack(f">{len(raw) // 2}h", raw)
    return list(pcm[0::2]), list(pcm[1::2]), stats


def last_sounding_frame(events: list[tuple[int, int, int]]) -> int:
    """The last frame with a YM2612 key-on (register $28, an operator bit
    set) or a PSG volume latch other than off."""
    last = 0
    addr = 0
    for m, p, v in events:
        if p == 0:
            addr = v
        elif p == 1 and addr == 0x28 and v & 0xF0:
            last = m // FRAME_MCLK
        elif p == 4 and v & 0x90 == 0x90 and v & 0x0F != 0x0F:
            last = m // FRAME_MCLK
    return last


def render_oneshot(track: dict, game: dict, out_dir: Path, work: Path, bin_dir: Path,
                   log: Path, events: list[tuple[int, int, int]], f0: int) -> dict:
    """A jingle (loop_flag 0): from its first frame to ONESHOT_TAIL seconds
    after its last key-on, at exactly adp.RATE."""
    end = last_sounding_frame(events)
    if end <= f0:
        raise ValueError(f"{track['name']}: no key-on after the request")
    samples = round(((end - f0) * FRAME_MCLK / MCLK_HZ + ONESHOT_TAIL) * adp.RATE)
    left, right, stats = render_pcm(bin_dir, log, f0 * FRAME_MCLK, samples, MCLK_HZ, adp.RATE,
                                    work / f"{track['name']}.raw")
    blob, hdr = adp.build(left, right, adp.RATE, None)
    audio = out_dir / "AUDIO"
    audio.mkdir(parents=True, exist_ok=True)
    (audio / f"{track['name']}.ADP").write_bytes(blob)
    log.unlink()
    (work / f"{track['name']}.raw").unlink(missing_ok=True)
    report = {
        "name": track["name"], "request": track["request"], "rom": game["rom"],
        "rom_sha256": hashlib.sha256((REPO / "local" / "inputs" / game["rom"]).read_bytes()).hexdigest(),
        "first_frame": f0, "last_key_on_frame": end, "oneshot": True, "samples": samples,
        "seconds": round(samples / adp.RATE, 3), "render": stats,
        "adp_bytes": len(blob), "adp_sha256": hashlib.sha256(blob).hexdigest(),
    }
    (audio / f"{track['name']}.json").write_text(json.dumps(report, indent=1) + "\n")
    return report


def render_track(track: dict, game: dict, out_dir: Path, work: Path) -> dict:
    bin_dir = tools_dir(work)
    req = int(track["request"], 16)
    log = sound_log(bin_dir, game, req, track["frames"], work)
    events = read_log(log)
    f0 = first_music_frame(events, game["inject_frame"])
    if f0 is None:
        raise ValueError(f"{track['name']}: request {track['request']} played nothing")
    if track.get("oneshot"):
        return render_oneshot(track, game, out_dir, work, bin_dir, log, events, f0)
    loop = find_loop(events, f0)
    if "period_frames" in track and loop["period_frames"] != track["period_frames"]:
        raise ValueError(f"{track['name']}: loop of {loop['period_frames']} frames, the survey's "
                         f"{track['period_frames']}")
    period_mclk = loop["period_frames"] * FRAME_MCLK
    loop_len = round(period_mclk * adp.RATE / MCLK_HZ)
    num, den = period_mclk, loop_len  # master clocks per output sample
    start_mclk = loop["start_frame"] * FRAME_MCLK
    loop_start = -(-start_mclk * den // num)  # first whole sample at or after S
    loop_end = loop_start + loop_len
    head_bytes = adp.loop_head_bytes(loop_start)
    total = loop_end + head_bytes + SPLICE_WINDOW
    left, right, stats = render_pcm(bin_dir, log, f0 * FRAME_MCLK, total, num, den,
                                    work / f"{track['name']}.raw")
    rejoin = loop_start + head_bytes
    splice = max(max(abs(ch[rejoin + k] - ch[rejoin + loop_len + k]) for ch in (left, right))
                 for k in range(-SPLICE_WINDOW // 2, SPLICE_WINDOW // 2))
    head_l = left[loop_end:loop_end + head_bytes]
    head_r = right[loop_end:loop_end + head_bytes]
    blob, hdr = adp.build(left[:loop_end], right[:loop_end], adp.RATE, (loop_start, loop_end),
                          (head_l, head_r))
    # The ADPCM error near the rejoin: the noise floor the splice is held to.
    dl, dr = adp.decode_stereo(adp.parse(blob)[2], adp.ChannelState(), adp.ChannelState())
    floor = max(max(abs(dl[i] - left[i]), abs(dr[i] - right[i]))
                for i in range(rejoin - 1600, min(rejoin + 1600, loop_end)))
    crossfade = splice > floor
    if crossfade:
        for j in range(head_bytes - CROSSFADE, head_bytes):
            w = (j - (head_bytes - CROSSFADE) + 1) / CROSSFADE
            head_l[j] = round((1 - w) * left[loop_end + j] + w * left[loop_start + j])
            head_r[j] = round((1 - w) * right[loop_end + j] + w * right[loop_start + j])
        blob, hdr = adp.build(left[:loop_end], right[:loop_end], adp.RATE, (loop_start, loop_end),
                              (head_l, head_r))
    audio = out_dir / "AUDIO"
    audio.mkdir(parents=True, exist_ok=True)
    path = audio / f"{track['name']}.ADP"
    path.write_bytes(blob)
    log.unlink()
    (work / f"{track['name']}.raw").unlink(missing_ok=True)
    report = {
        "name": track["name"], "request": track["request"], "rom": game["rom"],
        "rom_sha256": hashlib.sha256((REPO / "local" / "inputs" / game["rom"]).read_bytes()).hexdigest(),
        "first_frame": f0, **loop,
        "loop_start": loop_start, "loop_end": loop_end, "loop_samples": loop_len,
        "loop_seconds": round(loop_len / adp.RATE, 3), "loop_head_bytes": head_bytes,
        "rejoin_sector": hdr.rejoin_sector, "mclk_per_sample": [num, den],
        "rate_hz": round(den / num * MCLK_HZ, 4), "render": stats,
        "splice_max_diff": splice, "adpcm_error_near_rejoin": floor, "crossfade": crossfade,
        "adp_bytes": len(blob), "adp_sha256": hashlib.sha256(blob).hexdigest(),
    }
    (audio / f"{track['name']}.json").write_text(json.dumps(report, indent=1) + "\n")
    return report


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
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
    args = ap.parse_args(argv)
    args.work.mkdir(parents=True, exist_ok=True)
    if args.cmd == "survey":
        survey(args.first, args.last, args.frames, args.work)
        return 0
    table = json.loads(TABLES.read_text())["sor2"]
    reports = []
    for track in table["tracks"]:
        if args.track and track["name"] not in args.track:
            continue
        rep = render_track(track, table, args.out_dir, args.work)
        print(json.dumps({k: rep[k] for k in ("name", "loop_start", "loop_end", "loop_seconds", "seconds",
                                              "splice_max_diff", "crossfade", "adp_sha256") if k in rep}))
        reports.append(rep)
    (args.out_dir / "bgm-report.json").write_text(json.dumps(reports, indent=1) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
