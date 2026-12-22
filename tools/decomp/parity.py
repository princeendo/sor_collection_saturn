"""Tick-aligned parity harness: per-tick state of the two references (M2.2a).

Master plan §5.2 item 4. Both references read the same two-port input
script (``tools/host_ref/mdrt/pad_script.h``):

- ``mdrt``: ``run_mdrt --lag-free --timing exact``, the original 68000 code
  with no natives and an unlimited per-frame budget, so one video frame is
  one logic tick and inputs are fed per tick. Its per-tick state is the
  FNV-1a 64 of the 64 KiB work RAM after the tick.
- ``gpgx``: ``tools/genesis/step_core.c`` on Genesis Plus GX at retail
  speed, per video frame (for picture and pad-to-picture checks; it lags
  where the game lags, so it is not used for tick-indexed equality with
  native code). Same hash after each frame.

Commands:

    parity.py build                       build both readers under --work
    parity.py ticks {mdrt|gpgx} SCRIPT OUT [--strip-p2]
    parity.py compare A B                 first tick where two state files differ,
                                          and how many from there do
    parity.py p2-join [--strip-p2]        the M2.2a gate check (below)

``p2-join``: ``tests/parity/scripts/sor2_p2_join.txt`` (player 2 presses
Start at tick 2161 and plays) against ``sor2_p2_idle.txt`` (player 2 idle):
in each reference the two must agree on every tick before 2161 and differ
from 2161 on. ``--strip-p2`` feeds player 1's buttons only, which is what
the references read before M2.2a (``step_core`` returned 0 for port 2,
``run_mdrt`` set port 1 only): the failure case, which the check must
reject.

    ./invenv.sh python -m tools.decomp.parity p2-join [--rom ROM] [--work DIR]
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from collections.abc import Sequence
from pathlib import Path
from typing import Any

REPO = Path(__file__).resolve().parents[2]
MDRT = REPO / "tools" / "host_ref" / "mdrt"
CORE = REPO / "local" / "retroarch" / "genesis" / "core-src"
SCRIPTS = REPO / "tests" / "parity" / "scripts"
ROM = REPO / "local" / "inputs" / "streets-of-rage-2-usa.md"
JOIN_TICK = 2161


def build(work: Path) -> tuple[Path, Path]:
    work.mkdir(parents=True, exist_ok=True)
    mdrt = work / "run_mdrt_ref"
    subprocess.run(
        [
            "clang",
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-O2",
            f"-I{MDRT}",
            *(
                str(MDRT / f)
                for f in (
                    "run_mdrt.c",
                    "m68k.c",
                    "md_bus.c",
                    "md_vdp.c",
                    "md_render.c",
                    "md_dac.c",
                )
            ),
            "-o",
            str(mdrt),
        ],
        check=True,
    )
    gpgx = work / "step_core"
    subprocess.run(
        [
            "clang",
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-O2",
            "-I",
            str(CORE / "libretro" / "libretro-common" / "include"),
            str(REPO / "tools" / "genesis" / "step_core.c"),
            str(CORE / "genesis_plus_gx_libretro.dylib"),
            "-o",
            str(gpgx),
        ],
        check=True,
    )
    return mdrt, gpgx


def strip_p2(script: Path, out: Path) -> Path:
    """The script with every span's player 2 buttons dropped."""
    spans = []
    for line in script.read_text().splitlines():
        for tok in line.split("#", 1)[0].split():
            spans.append(tok.split("/", 1)[0])
    out.write_text(" ".join(spans) + "\n")
    return out


def ticks(
    ref: str, script: Path, out: Path, work: Path, rom: Path, strip: bool = False
) -> list[str]:
    """Run one reference over a script; write and return its per-tick hashes."""
    mdrt, gpgx = work / "run_mdrt_ref", work / "step_core"
    if strip:
        script = strip_p2(script, work / f"{script.stem}.p1only.txt")
    run_dir = work / f"run-{ref}-{out.stem}"
    if run_dir.exists():
        subprocess.run(["rm", "-rf", str(run_dir)], check=True)
    raw = work / f"{out.stem}.{ref}.raw"
    if ref == "mdrt":
        cmd = [
            str(mdrt),
            "--no-ppm",
            "--lag-free",
            "--timing",
            "exact",
            "--frame-hash",
            str(raw),
            "--script",
            str(script),
            "ntsc-u",
            str(rom),
            str(run_dir),
        ]
        col = 3
        env = None
    else:
        cmd = [
            str(gpgx),
            "--wram-hash",
            str(raw),
            "--script",
            str(script),
            "ntsc-u",
            str(rom),
            str(run_dir),
        ]
        col = 1
        env = dict(os.environ, DYLD_LIBRARY_PATH=str(CORE))
    proc = subprocess.run(cmd, capture_output=True, text=True, env=env)
    subprocess.run(["rm", "-rf", str(run_dir)], check=True)
    if proc.returncode != 0:
        raise RuntimeError(f"{ref} failed: {proc.stderr.strip()}")
    hashes = [line.split()[col] for line in raw.read_text().splitlines()]
    raw.unlink()
    out.write_text("".join(f"{i + 1} {h}\n" for i, h in enumerate(hashes)))
    return hashes


def first_difference(a: Sequence[str], b: Sequence[str]) -> int | None:
    for i, (x, y) in enumerate(zip(a, b, strict=False)):
        if x != y:
            return i + 1
    return None if len(a) == len(b) else min(len(a), len(b)) + 1


def p2_join(work: Path, rom: Path, strip: bool) -> dict[str, Any]:
    result: dict[str, Any] = {
        "join_tick": JOIN_TICK,
        "strip_p2": strip,
        "references": {},
    }
    ok = True
    for ref in ("mdrt", "gpgx"):
        join = ticks(
            ref,
            SCRIPTS / "sor2_p2_join.txt",
            work / f"join-{ref}.ticks",
            work,
            rom,
            strip,
        )
        idle = ticks(
            ref,
            SCRIPTS / "sor2_p2_idle.txt",
            work / f"idle-{ref}.ticks",
            work,
            rom,
            strip,
        )
        first = first_difference(join, idle)
        differing = sum(1 for x, y in zip(join, idle, strict=False) if x != y)
        after = len(join) - JOIN_TICK + 1
        passed = first == JOIN_TICK and differing == after
        ok &= passed
        result["references"][ref] = {
            "ticks": len(join),
            "first_difference": first,
            "differing_ticks": differing,
            "ticks_from_join": after,
            "pass": passed,
        }
        print(
            f"{ref}: {len(join)} ticks; first difference at tick {first}; "
            f"{differing} of {after} ticks from the join differ: "
            f"{'PASS' if passed else 'FAIL'}"
        )
    result["pass"] = ok
    print("P2-JOIN " + ("PASS" if ok else "FAIL"))
    return result


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("--work", type=Path, default=REPO / "build" / "parity-work")
    ap.add_argument("--rom", type=Path, default=ROM)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("build")
    t = sub.add_parser("ticks")
    t.add_argument("ref", choices=("mdrt", "gpgx"))
    t.add_argument("script", type=Path)
    t.add_argument("out", type=Path)
    t.add_argument("--strip-p2", action="store_true")
    c = sub.add_parser("compare")
    c.add_argument("a", type=Path)
    c.add_argument("b", type=Path)
    j = sub.add_parser("p2-join")
    j.add_argument("--strip-p2", action="store_true")
    j.add_argument("--json", type=Path)
    args = ap.parse_args(argv)
    if args.cmd == "compare":
        a = [line.split()[1] for line in args.a.read_text().splitlines()]
        b = [line.split()[1] for line in args.b.read_text().splitlines()]
        first = first_difference(a, b)
        if first is None:
            print("identical")
        else:
            same = sum(x == y for x, y in zip(a[first:], b[first:], strict=False))
            rest = max(len(a), len(b)) - first + 1
            print(
                f"first difference at tick {first}; {rest - same} of the {rest} ticks "
                "from there differ"
            )
        return 0 if first is None else 1
    build(args.work)
    if args.cmd == "build":
        return 0
    if args.cmd == "ticks":
        ticks(args.ref, args.script, args.out, args.work, args.rom, args.strip_p2)
        return 0
    result = p2_join(args.work, args.rom, args.strip_p2)
    if args.json is not None:
        args.json.write_text(json.dumps(result, indent=1) + "\n")
    return 0 if result["pass"] else 1


if __name__ == "__main__":
    sys.exit(main())
