"""Prepare a Saturn benchmark of a coverage-bot route (EXP-0062).

Writes OUT_DIR/route.inc (spans, window ends, and BENCH_HOLD_LIFE when the
route was played with the life held) and OUT_DIR/check.inc from a host run of
the translated code with the default native-aware profile, as the Saturn
image will run it. Windows end at the boot (frame 1,860) and at each stage
section change in the bot's progress.log, at most eight (the report's rows);
the last window ends with the route.

Usage: invenv.sh python -m tools.saturn.sor2_route_prep BOT_DIR OUT_DIR [--no-hold-life]
       invenv.sh python -m tools.saturn.sor2_route_prep ROUTE_FILE OUT_DIR \
           --ends E1,E2,...
Long routes (whole-game bot routes, EXP-0067): the window table is 32-bit,
the host's work RAM trace goes through a pipe into the check writer instead
of a file, and --every sets the frames between checks (default 10; 60 keeps
a 170,000-frame route's table at 11 KiB).
The second form takes a saved route (bot_dir/route.txt or a copy such as
research/experiments/EXP-0062/route-brawl.txt) and the window ends
explicitly, for routes whose progress.log was not kept (EXP-0064).
Then build with BENCH_ROUTE_INC=OUT_DIR/route.inc BENCH_CHECK_INC=OUT_DIR/check.inc.
"""

import argparse
import os
import subprocess
import tempfile
from pathlib import Path

from tools.host_ref.mdrt.route_load import spans_to_c

ROM = "local/inputs/streets-of-rage-2-usa.md"
PROFILE = "tools/host_ref/m68k/profiles/sor2_aot_profile_natives.txt"
SOURCES = [
    "tools/host_ref/mdrt/run_mdrt.c",
    "tools/host_ref/mdrt/m68k.c",
    "tools/host_ref/mdrt/md_bus.c",
    "tools/host_ref/mdrt/md_vdp.c",
    "tools/host_ref/mdrt/md_render.c",
    "tools/host_ref/mdrt/md_dac.c",
]
BOOT_END = 1860
MAX_WINDOWS = 8


def windows(log: Path, total: int) -> list[int]:
    ends: list[int] = [BOOT_END]
    last: tuple[str, str] | None = None
    for line in log.read_text().splitlines():
        fields = line.split()
        if "section" not in fields:
            continue
        frame = int(fields[0])
        key = (fields[fields.index("stage") + 1], fields[fields.index("section") + 1])
        if last is not None and key != last and frame - 60 > ends[-1]:
            ends.append(frame - 60)  # the chunk that crossed ends the window
        last = key
    ends = [e for e in ends if e < total] + [total]
    while len(ends) > MAX_WINDOWS:  # merge the two shortest neighbours
        sizes = [b - a for a, b in zip([0, *ends[:-1]], ends, strict=True)]
        i = min(range(1, len(ends) - 1), key=lambda k: sizes[k] + sizes[k + 1])
        del ends[i]
    return ends


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("bot_dir")
    parser.add_argument("out_dir")
    parser.add_argument("--no-hold-life", action="store_true")
    parser.add_argument(
        "--ends", help="comma-separated window ends instead of progress.log"
    )
    parser.add_argument(
        "--every", type=int, default=10, help="frames between work RAM checks"
    )
    options = parser.parse_args()
    bot, out = Path(options.bot_dir), Path(options.out_dir)
    route = bot / "route.txt" if bot.is_dir() else bot
    spans = route.read_text().split()
    total = sum(int(s.partition(":")[0]) for s in spans)
    if options.ends:
        ends = [int(e) for e in options.ends.split(",")]
        if (
            len(ends) > MAX_WINDOWS
            or ends[-1] != total
            or any(b <= a for a, b in zip([0, *ends[:-1]], ends, strict=True))
        ):
            raise SystemExit(
                f"--ends must rise to the route's {total} frames "
                f"in at most {MAX_WINDOWS} windows"
            )
    elif bot.is_dir():
        ends = windows(bot / "progress.log", total)
    else:
        raise SystemExit("a route file needs --ends")
    out.mkdir(parents=True)
    hold = not options.no_hold_life
    entries = "\n".join(f"    {spans_to_c(s)}" for s in spans)
    (out / "route.inc").write_text(
        ("#define BENCH_HOLD_LIFE 1\n" if hold else "")
        + "static const bench_span_t k_route[] = {\n"
        + entries
        + "\n};\n"
        + "static const uint32_t k_window_end[] = { "
        + ", ".join(map(str, ends))
        + " };\n"
    )
    natives = subprocess.run(
        [
            "./invenv.sh",
            "python",
            "-m",
            "tools.host_ref.m68k.native_list",
            "tools/host_ref/sor2_lifted_seed/sor2/sor2_natives.c",
        ],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    (out / "natives.txt").write_text(natives)
    subprocess.run(
        [
            "./invenv.sh",
            "python",
            "-m",
            "tools.host_ref.m68k.aot_recomp",
            ROM,
            str(out / "aot.c"),
            "--max-insns",
            "9000",
            "--profile",
            PROFILE,
            "--timing",
            "transfer",
            "--natives",
            str(out / "natives.txt"),
        ],
        check=True,
        capture_output=True,
    )
    points = subprocess.run(
        [
            "./invenv.sh",
            "python",
            "-m",
            "tools.host_ref.m68k.test_points",
            ROM,
            "--profile",
            PROFILE,
        ],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    (out / "points.c").write_text(points)
    subprocess.run(
        [
            "clang",
            "-std=c11",
            "-O2",
            "-Itools/host_ref/mdrt",
            "-DMDRT_ENABLE_AOT",
            "-DMDRT_TEST_POINTS",
            "-DMDRT_NATIVE_SOR2",
            "-DNAT_CHECK_ALIGN",
            "-DMDRT_PROFILE",
            *SOURCES,
            *sorted(
                str(p) for p in Path("tools/host_ref/sor2_lifted_seed/sor2").glob("*.c")
            ),
            str(out / "aot.c"),
            str(out / "points.c"),
            "-o",
            str(out / "host"),
        ],
        check=True,
    )
    pipe_dir = tempfile.mkdtemp(prefix="trace-", dir=out)
    fifo = os.path.join(pipe_dir, "host.wram")
    mkfifo = getattr(os, "mkfifo", None)
    if mkfifo is None:
        raise SystemExit("os.mkfifo is not available on this platform")
    mkfifo(fifo)
    run = [
        str(out / "host"),
        "--natives",
        "sor2",
        "--timing",
        "transfer",
        "--no-ppm",
        "--frame-stats",
        str(out / "host.stats"),
        "--wram-trace",
        fifo,
        "--wram-final",
        str(out / "host.final"),
    ]
    if hold:
        run.append("--hold-life")
    with open(out / "check.inc", "w") as check_out:
        checker = subprocess.Popen(
            [
                "./invenv.sh",
                "python",
                "-m",
                "tools.saturn.bench_check",
                fifo,
                "--every",
                str(options.every),
            ],
            stdout=check_out,
        )
        result = subprocess.run(
            [*run, "ntsc-u", ROM, str(out / "run"), *spans],
            check=True,
            capture_output=True,
            text=True,
        )
        if checker.wait() != 0:
            raise SystemExit("bench_check failed")
    (out / "host.out").write_text(result.stdout)
    # The image's digest of the final work RAM (main.c bench_hash, FNV-1a),
    # which BENCH_FRAMES=1 records end with (frame_records.py prints it).
    digest = 2166136261
    for byte in (out / "host.final").read_bytes():
        digest = ((digest ^ byte) * 16777619) & 0xFFFFFFFF
    (out / "host.digest").write_text(f"{digest:08X}\n")
    (out / "host.final").unlink()
    os.unlink(fifo)
    os.rmdir(pipe_dir)
    for name in ("aot.c", "points.c", "host"):
        (out / name).unlink()
    (out / "run").rmdir()
    print("windows", ends)
    print(result.stdout.splitlines()[0])


if __name__ == "__main__":
    main()
