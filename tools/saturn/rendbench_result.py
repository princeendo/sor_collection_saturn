"""Results of a RENDBENCH run (saturn/rendbench/main.c, M2.2b).

python -m tools.saturn.rendbench_result results STATE
    the bench's figures from Mednafen's save state (-autosave 1):
    per checkpoint the flags, the free-running timer ticks (8 SH-2
    cycles each, cache purged first) and the renderer's counts
python -m tools.saturn.rendbench_result pictures FRAMES_DIR HOST_DIR OUT_DIR NAME...
    FRAMES_DIR holds the capture's frames in order (PPM, 320 x 240, the
    picture at 0,8, as ffmpeg's scale=330:240,crop=320:240:5:0 gives
    them). The bench shows each checkpoint between black frames: the
    k-th run of non-black frames is checkpoint k,
    compared with HOST_DIR/host-NAME.ppm (5-bit levels, picture_compare).
    The k-th run's picture is its most frequent frame (the held one);
    --skip runs (default 2, the BIOS screens) come before the first.
    Writes OUT_DIR/saturn-NAME.png and, for a frame that differs,
    OUT_DIR/diff-NAME.png; prints the mismatches.
"""

from __future__ import annotations

import argparse
import struct
import sys
from collections.abc import Sequence
from pathlib import Path

from tools.saturn.frame_records import read_state
from tools.saturn.picture_compare import compare, diff_image
from tools.saturn.ppm_tools import read_ppm, write_png

MAGIC = b"RNDBENCH"
HEADER_WORDS = 8
CP_FIELDS = (
    "frame",
    "flags",
    "replay_ticks",
    "build_ticks",
    "decoder_ticks",
    "commit_ticks",
    "cost",
    "tiles",
    "tiles_v1",
    "map_cells",
    "colors",
    "sprite_cmds",
    "queued_bytes",
    "direct_bytes",
    "event_bytes",
    "v1_waits",
    "unsupported",
    "map_rebuilds",
)
FLAGS = ("port", "prev", "chain", "replay", "timer", "decoder")
CYCLES_PER_TICK = 8
FRAME_CYCLES = 3507 * 128


def find_results(state: dict[str, dict[str, bytes]]) -> list[dict[str, int]]:
    """The g_out block, in any section, big-endian or 16-bit swapped."""
    swapped_magic = bytes(MAGIC[i ^ 1] for i in range(len(MAGIC)))
    for variables in state.values():
        for blob in variables.values():
            for magic, swap in ((MAGIC, False), (swapped_magic, True)):
                at = blob.find(magic)
                while at >= 0:
                    size = 4 * (HEADER_WORDS + 12 * len(CP_FIELDS))
                    raw = blob[at : at + size]
                    if swap:
                        raw = bytes(raw[i ^ 1] for i in range(len(raw)))
                    if len(raw) == size:
                        words = struct.unpack(f">{len(raw) // 4}I", raw)
                        # The magic also sits in the code's literal pool: the
                        # block is the one with version 1 and at most 12.
                        if words[2] == 1 and words[3] <= 12:
                            return block(words)
                    at = blob.find(magic, at + 1)
    raise SystemExit("no RNDBENCH block in the state")


def block(words: tuple[int, ...]) -> list[dict[str, int]]:
    count = words[3]
    done = words[4]
    cps = []
    for k in range(count):
        vals = words[
            HEADER_WORDS + k * len(CP_FIELDS) : HEADER_WORDS + (k + 1) * len(CP_FIELDS)
        ]
        cps.append(dict(zip(CP_FIELDS, vals, strict=True)))
    if done != 0x444F4E45:
        print("warning: the bench had not finished", file=sys.stderr)
    if words[5]:
        print(f"mutant {words[5]}")
    return cps


def results(path: Path) -> int:
    cps = find_results(read_state(path))
    print(
        "frame  flags       replay  build  decoder  commit"
        "  (SH-2 cycles, cold)  renderer %frame  "
        "tiles v1 map_cells rebuilds cmds queued_B direct_B cost"
    )
    for c in cps:
        flags = ",".join(n for i, n in enumerate(FLAGS) if c["flags"] >> i & 1)
        rep, bld, dec, com = (
            c[k] * CYCLES_PER_TICK
            for k in ("replay_ticks", "build_ticks", "decoder_ticks", "commit_ticks")
        )
        renderer = rep - dec + bld + com
        print(
            f"{c['frame']:5d}  {flags:<33s} {rep:7d} {bld:6d} {dec:7d} {com:6d}"
            f"  renderer {renderer:7d} {100.0 * renderer / FRAME_CYCLES:5.2f}%"
            f"  {c['tiles']:4d} {c['tiles_v1']:4d} {c['map_cells']:5d}"
            f" {c['map_rebuilds']:2d} {c['sprite_cmds']:4d}"
            f" {c['queued_bytes']:6d} {c['direct_bytes']:6d} {c['cost']:6d}"
            f"{'  UNSUPPORTED' if c['unsupported'] else ''}"
        )
    return 0


def is_black(img: tuple[int, int, bytes]) -> bool:
    return max(img[2]) < 16


def pictures(
    frames_dir: Path, host_dir: Path, out_dir: Path, names: Sequence[str], skip: int
) -> int:
    frames = sorted(frames_dir.glob("*.ppm"))
    runs: list[Path] = []
    run: dict[bytes, list[Path]] = {}

    def close() -> None:
        # The held picture: the run's most frequent frame. The first and
        # last frames of a run can be half-changed (VDP1 shows a list one
        # frame after the VDP2 registers it goes with change).
        if run:
            runs.append(max(run.values(), key=len)[-1])
            run.clear()

    for f in frames:
        img = read_ppm(f)
        if is_black(img):
            close()
        else:
            run.setdefault(img[2], []).append(f)
    close()
    # The BIOS's two screens (SEGA SATURN, then the licence) come first.
    runs = runs[skip:]
    out_dir.mkdir(parents=True, exist_ok=True)
    status = 0
    if len(runs) < len(names):
        print(f"only {len(runs)} pictures for {len(names)} checkpoints")
        status = 1
    for name, frame in zip(names, runs, strict=False):
        host = read_ppm(host_dir / f"host-{name}.ppm")
        sat = read_ppm(frame)
        n = compare(host, sat, (0, 8))
        w, h, rgb = sat
        write_png(out_dir / f"saturn-{name}.png", w, h, rgb)
        if n != 0:
            write_png(
                out_dir / f"diff-{name}.png",
                host[0],
                host[1],
                diff_image(host, sat, (0, 8)),
            )
        print(f"{name}: mismatched {n} of {host[0] * host[1]} ({frame.name})")
    return status


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    sub = parser.add_subparsers(dest="cmd", required=True)
    r = sub.add_parser("results")
    r.add_argument("state", type=Path)
    p = sub.add_parser("pictures")
    p.add_argument("frames", type=Path)
    p.add_argument("host", type=Path)
    p.add_argument("out", type=Path)
    p.add_argument(
        "--skip", type=int, default=2, help="runs before the bench's (the BIOS screens)"
    )
    p.add_argument("names", nargs="+")
    args = parser.parse_args(argv)
    if args.cmd == "results":
        return results(args.state)
    return pictures(args.frames, args.host, args.out, args.names, args.skip)


if __name__ == "__main__":
    sys.exit(main())
