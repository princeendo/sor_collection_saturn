"""What the M4.1b probes share: the three programs, their alignments and the runs."""

from __future__ import annotations

import os
import subprocess
from array import array
from collections.abc import Iterable
from concurrent.futures import ThreadPoolExecutor
from functools import cache
from pathlib import Path

from tools.decomp.editions import Alignment, Program

ROOT = Path(__file__).resolve().parents[2]
ROMS = {
    "usa": ("ntsc-u", ROOT / "local/inputs/streets-of-rage-3-usa.md"),
    "jp": ("ntsc-j", ROOT / "local/inputs/bare-knuckle-3-japan.md"),
    "eu": ("ntsc-u", ROOT / "local/inputs/streets-of-rage-3-europe.md"),
}
PLAY = ROOT / "research/experiments/EXP-0070/play-sor3.txt"
ATTRACT = "60000:-"
ROM_MAX = 0x400000


def out() -> Path:
    """The folder that build.sh filled; runs are kept there and not repeated."""
    return Path(os.environ["OUT"])


@cache
def program(name: str) -> Program:
    return Program(name, ROMS[name][1].read_bytes(), "sor3")


@cache
def aligned(a: str, b: str) -> Alignment:
    return Alignment(program(a), program(b))


# The loop that sums the cartridge at power-on reads every byte.
CHECKSUM = 0x000374
SOUND = range(0x1A8000, 0x1D0000)  # the driver, its songs and the Z80's program
REGIONS = (0x200, 0x4D400, 0x50000, 0x114BC0, 0x131800, 0x18E3BE, 0x1A8000, 0x1D0000)
REGIONS += (0x200000, 0x230000, 0x2F8D00, 0x300000)

# The kind of pad and the flag for each player, only in the USA and Europe.
PAD = {0xFFFF24, 0xFFFF2A, 0xFFFF32, 0xFFFF33, 0xFFFF34, 0xFFFF35}
PAD_READER = (0x000DDE, 0x000F46)  # its parts that name none of these


def second_controls(al: Alignment) -> tuple[int, set[int]]:
    """The USA routines that name the kind of pad, how many; and the instructions
    without a partner in Japan in these and in the rest of the pad reader."""
    a = al.a
    named = {a.owner[pc] for pc in a.owner for _, x in a.tokens[pc].refs if x in PAD}
    partner = {p for x, y in al.pairs.items() for p, _ in al.matches(x, y)}
    here = {pc for s in named.union(PAD_READER) for pc in a.own[s]}
    return len(named), here - partner


class Used:
    """What one run of ``used.c`` recorded."""

    def __init__(self, path: Path) -> None:
        raw = path.read_bytes()
        self.modes, self.reader = array("Q"), array("I")
        self.modes.frombytes(raw[: 8 * ROM_MAX])
        self.reader.frombytes(raw[8 * ROM_MAX : 12 * ROM_MAX])
        self.dma = raw[12 * ROM_MAX :]
        self.ran = {pc for pc, modes in enumerate(self.modes) if modes}


Job = tuple[str, str, str, bool, str]  # edition, name, script, life held, pokes


def run(jobs: Iterable[Job]) -> dict[str, Used | None]:
    """Each job's record, by "edition-name"; None when the 68000 faulted."""

    def one(job: Job) -> tuple[str, Path | None]:
        edition, name, script, held, pokes = job
        key = f"{edition}-{name}"
        used, log = out() / f"{key}.used", out() / f"{key}.log"
        if not (used.exists() and log.exists() and "faulted=" in log.read_text()):
            region, rom = ROMS[edition]
            command = [str(out() / "used"), "--no-ppm", "--timing", "exact"]
            folder = out() / f"{key}.run{os.getpid()}"
            done = subprocess.run(
                [*command, region, str(rom), str(folder), *script.split()],
                env=os.environ
                | {"USED_OUT": str(used), "USED_POKE": pokes}
                | ({"USED_PAL": "1"} if edition == "eu" else {})
                | ({"USED_LIFE": "1"} if held else {}),
                capture_output=True,
                text=True,
                check=False,
            )
            log.write_text(done.stdout + done.stderr)
        return key, used if "faulted=0" in log.read_text() else None

    with ThreadPoolExecutor(3) as pool:
        paths = dict(pool.map(one, jobs))
    return {k: Used(p) if p and p.exists() else None for k, p in paths.items()}


def two_runs(edition: str) -> list[Used]:
    """60,000 frames of the attract mode, and 49,500 of simple play, life held."""
    found = run(
        [
            (edition, "attract", ATTRACT, False, ""),
            (edition, "play", PLAY.read_text(), True, ""),
        ]
    )
    assert None not in found.values(), found
    return [u for u in found.values() if u is not None]
