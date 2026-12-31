"""Whose bytes are in SOR1.BIN and SOR2.BIN (research/m4.1e-sor3-budget.md, section 6).

usage: owners.py FOLDER, one that saturn/disc/build_collection.sh made. Needs Docker,
for sh2eb-elf-nm. LTO merges all files, so each symbol of the program is matched by its
name to the file whose assembly (-save-temps) has the label or, if the compiler had
inlined it there, whose C defines it. A name of several files goes to the owner of the
symbol before it, if that is one of them. Bytes without a symbol (alignment, constants)
go with the symbol before.
"""

import re
import subprocess
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
START = 0x06004000
NM = "/opt/tool-chains/sh2eb-elf/bin/sh2eb-elf-nm"
CLONE = re.compile(r"(\.(lto_priv|constprop|isra|part|cold)(\.\d+)?|\.\d+)+$")
LABEL = re.compile(r"^_([\w.$]+):", re.M)
DEFINED = re.compile(r"^(?:[\w \t*]*[ \t*])?(\w+)(?:\(|\[[^\n]*=)", re.M)
INSTRUCTIONS = {"sor1": 26_185, "sor2": 30_381}  # M4.1b; SoR1's has its sound driver
UNCALLED = 1_268  # of SoR2's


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
    for game, many in INSTRUCTIONS.items():
        size, out = owners(build, game)
        assert sum(out.values()) == size
        own = out[f"src/{game}/game"]
        driver = out[f"src/{game}/sound"]
        if game == "sor1":
            own += driver  # 68000 code there, the Z80's in SoR2
            driver = 0
        print(f"{game}: {size} B, game {own}, Z80 driver {driver}, rest", end=" ")
        print(f"{size - own - driver}; {own / many:.3f} B an instruction", end="")
        if game == "sor2":
            print(f", {own / (many - UNCALLED):.3f} without what nothing calls", end="")
        print("".join(f"\n{n:8} {who}" for who, n in out.most_common()))


if __name__ == "__main__":
    main()
