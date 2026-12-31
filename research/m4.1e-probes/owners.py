"""Bytes of C for a 68000 instruction (research/m4.1e-sor3-budget.md, section 6).

    ./invenv.sh python research/m4.1e-probes/owners.py FOLDER [GAME ...]

FOLDER is one that saturn/disc/build_collection.sh made; GAME is sor1, sor2 or sor3 (the
first two if none is given). Needs Docker, for sh2eb-elf-nm, and the cartridges.

Bytes: LTO merges all files, so each symbol of the program is matched by its name to
the file whose assembly (-save-temps) has the label or, if the compiler had inlined it
there, whose C defines it. A name of several files goes to the owner of the symbol
before it, if that is one of them. Bytes without a symbol (alignment, constants) go with
the symbol before.

Instructions, by one rule for the three games: what a walk from an entry reaches whose
tag is in src/GAME, and of that only what belongs to such an entry, not to a routine
that the walk runs on into. An instruction belongs to the nearest routine at or before
it: one that is called, a vector, named to the graph (SoR3's stages) or tagged.
"""

import re
import subprocess
import sys
from bisect import bisect_right
from collections import Counter, defaultdict
from collections.abc import Mapping
from pathlib import Path

from tools.decomp.callgraph import Graph, Routine
from tools.decomp.sor3_m42 import EXTRA

ROOT = Path(__file__).resolve().parents[2]
START = 0x06004000
NM = "/opt/tool-chains/sh2eb-elf/bin/sh2eb-elf-nm"
CLONE = re.compile(r"(\.(lto_priv|constprop|isra|part|cold)(\.\d+)?|\.\d+)+$")
LABEL = re.compile(r"^_([\w.$]+):", re.M)
DEFINED = re.compile(r"^(?:[\w \t*]*[ \t*])?(\w+)(?:\(|\[[^\n]*=)", re.M)
TAG = re.compile(r"@(?:routine|inside) \$([0-9A-Fa-f]{6})")
# The cartridge and its sound driver's code.
GAMES = {
    "sor1": ("world.gen", range(0x70000, 0x80000)),
    "sor2": ("2-usa.md", range(0x40000, 0x43000)),
    "sor3": ("3-usa.md", range(0x1A8000, 0x1AA000)),
}


def lifted(routines: Mapping[int, Routine], tags: set[int]) -> set[int]:
    known = {at for at, r in routines.items() if r.how in ("call", "vector", "extra")}
    starts = sorted(known | tags)
    walk = {pc for at in routines.keys() & tags for pc in routines[at].insns}
    return {pc for pc in walk if starts[bisect_right(starts, pc) - 1] in tags}


def instructions(game: str) -> tuple[int, int]:
    """Of the game and of its sound driver, as far as they are lifted."""
    cartridge, driver = GAMES[game]
    rom = next((ROOT / "local/inputs").glob(f"streets-of-rage-{cartridge}"))
    graph = Graph(rom.read_bytes(), game)
    graph.build([int(at, 16) for at in EXTRA["us"]] if game == "sor3" else [])
    text = "".join(p.read_text() for p in (ROOT / "src" / game).glob("**/*.c"))
    code = lifted(graph.routines, {int(at, 16) for at in TAG.findall(text)})
    sound = sum(pc in driver for pc in code)
    return len(code) - sound, sound


def owners(build: Path, game: str) -> tuple[int, Counter[str]]:
    source = {
        path.stem: str(path.parent.relative_to(ROOT))
        for path in [*ROOT.glob("saturn/**/*.[cS]"), *ROOT.glob("src/**/*.[cS]")]
    }
    objects = build / "obj" / game
    named: dict[str, set[str]] = defaultdict(set)
    inlined: dict[str, set[str]] = defaultdict(set)
    files = {
        path.stem.split("@")[-1].replace("nolto-", ""): path
        for path in objects.glob("*.s")
    }
    for stem, path in files.items():
        for name in LABEL.findall(path.read_text(errors="replace")):
            named[CLONE.sub("", name)].add(source.get(stem, stem))
    for path in ROOT.glob("src/**/*.c"):
        if path.stem in files:
            for name in DEFINED.findall(path.read_text()):
                inlined[name].add(source[path.stem])
    elf = f"/w/obj/{game}/{game.upper()}.elf"
    script = (ROOT / "saturn/disc/build_collection.sh").read_text()
    image = re.findall(r"ijacquez/yaul@sha256:\w+", script)[0]
    command = ["docker", "run", "--rm", "-v", f"{build}:/w", image, NM, "-S", "-n", elf]
    listing = subprocess.run(command, capture_output=True, text=True, check=True).stdout

    end = START + (build / "cd" / f"{game.upper()}.BIN").stat().st_size
    out: Counter[str] = Counter()
    at, last = START, "start"
    for line in listing.splitlines():
        fields = line.split()
        if len(fields) != 4 or not START <= int(fields[0], 16) < end:
            continue
        address, length = int(fields[0], 16), int(fields[1], 16)
        name = CLONE.sub("", fields[3].removeprefix("_"))
        out[last] += max(address - at, 0)
        who = named.get(name) or inlined.get(name) or {"libyaul, libgcc"}
        last = last if last in who else min(who) if len(who) == 1 else "several"
        out[last] += max(address + length - max(address, at), 0)
        at = max(at, address + length)
    out[last] += end - at
    return end - START, out


def main() -> None:
    build = Path(sys.argv[1]).resolve()
    for game in sys.argv[2:] or ("sor1", "sor2"):
        size, out = owners(build, game)
        assert sum(out.values()) == size
        rest = size
        for part, many in zip(("game", "sound"), instructions(game), strict=True):
            own = out[f"src/{game}/{part}"]
            rest -= own
            rate = f"{own / many:.3f}" if many else "-"
            print(f"{game} {part}: {own} B, {many} instructions, {rate} B each")
        print(f"{game}: {size} B, rest {rest}")
        print("".join(f"{n:8} {who}\n" for who, n in out.most_common()))


if __name__ == "__main__":
    main()
