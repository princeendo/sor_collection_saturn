"""Bytes of each of SoR3's files in a build by tools/saturn/sor3_size.sh, and per 68000
instruction of the queue's rows that the file has tags of (M4.2).

    ./invenv.sh python -m tools.saturn.sor3_size FOLDER

LTO merges all files, so a symbol of the program goes to the file whose assembly has its
label; one that was inlined away is part of the symbol that has it. A tagged routine that
has no symbol is named: a lifted caller must have it inlined.
"""

import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

from tools.decomp.sor3_m42 import REPO
from tools.decomp.sor3_rows import queue_rows

GAME = REPO / "src" / "sor3" / "game"
NM = "/opt/tool-chains/sh2eb-elf/bin/sh2eb-elf-nm"
CLONE = re.compile(r"(\.(lto_priv|constprop|isra|part|cold)(\.\d+)?|\.\d+)+$")


def tagged(source: str) -> set[str]:
    """The functions that have a @routine tag."""
    return set(re.findall(r"@routine (?:(?!\*/).)*\*/\n[^\n(]*?(\w+)\(", source, re.S))


def main() -> None:
    folder = Path(sys.argv[1]).resolve()
    owner: dict[str, str] = {}
    for path in (folder / "obj" / "sor3").glob("*.s"):
        stem = path.stem.split("@")[-1]
        if (GAME / f"{stem}.c").exists():
            text = path.read_text(errors="replace")
            for name in re.findall(r"^_([\w.$]+):", text, re.M):
                owner.setdefault(CLONE.sub("", name), stem)
    script = (REPO / "saturn/disc/build_collection.sh").read_text()
    image = re.findall(r"ijacquez/yaul@sha256:\w+", script)[0]
    command = [
        "docker",
        "run",
        "--rm",
        "-v",
        f"{folder}:/w",
        image,
        NM,
        "-S",
        "/w/obj/sor3/SOR3.elf",
    ]
    listing = subprocess.run(command, capture_output=True, text=True, check=True).stdout
    size: Counter[str] = Counter()
    linked = set()
    for line in listing.splitlines():
        fields = line.split()
        if len(fields) == 4 and fields[2] in "tTrRdD":
            symbol = CLONE.sub("", fields[3].removeprefix("_"))
            linked.add(symbol)
            name = owner.get(symbol)
            if name is not None:
                size[name] += int(fields[1], 16)
    queue = queue_rows()
    for stem, many in sorted(size.items()):
        tags = re.findall(
            r"@(?:routine|inside) (JP )?\$(\w{6})", (GAME / f"{stem}.c").read_text()
        )
        rows = [queue[n] for jp, at in tags if (n := jp.strip() + at) in queue]
        insns = sum(int(r["insns"]) + int(r["jp_new"]) for r in rows)
        rate = f"{insns:5} instructions, {many / insns:.2f} B each" if insns else ""
        print(f"{many:6} B  {stem:24} {rate}")
    lost = sorted(tagged("".join(p.read_text() for p in GAME.glob("*.c"))) - linked)
    print(
        f"tagged, and no symbol of the link ({len(lost)}): {' '.join(lost) or 'none'}"
    )


if __name__ == "__main__":
    main()
