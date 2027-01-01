"""Bytes of each of SoR3's files in a build by sor3_size.sh, and per 68000
instruction of the queue's rows that the file has tags of (M4.2).

    ./invenv.sh python -m tools.saturn.sor3_size FOLDER
    ./invenv.sh python -m tools.saturn.sor3_size --roots    # what the link must ask for

LTO merges all files, so a symbol of the program goes to the file whose assembly has its
label; one that was inlined away is part of the symbol that has it. A tagged routine
that has no symbol is named. If no routine with a symbol leads to it, it is not in the
program, its instructions would count for nothing, and the run ends with 1.
"""

import re
import subprocess
import sys
from collections import Counter
from collections.abc import Iterable, Mapping
from pathlib import Path

from tools.decomp.sor3_m42 import REPO
from tools.decomp.sor3_rows import queue_rows

GAME = REPO / "src" / "sor3" / "game"
NM = "/opt/tool-chains/sh2eb-elf/bin/sh2eb-elf-nm"
CLONE = re.compile(r"(\.(lto_priv|constprop|isra|part|cold)(\.\d+)?|\.\d+)+$")


def tagged(source: str) -> set[str]:
    """The functions that have a @routine tag."""
    return set(re.findall(r"@routine (?:(?!\*/).)*\*/\n[^\n(]*?(\w+)\(", source, re.S))


def definitions(source: str) -> dict[str, tuple[bool, str]]:
    """Each function and table of a file: whether it is static, and its text."""
    code = re.sub(r"/\*.*?\*/|//[^\n]*|^#[^\n]*", "", source, flags=re.S | re.M)
    out, depth, start = {}, 0, 0
    for m in re.finditer(r"[{};]", code):
        depth += {"{": 1, "}": -1}.get(m[0], 0)
        text = code[start : m.end()]
        head = text.partition("{")[0]
        if depth or (m[0] == "}" and "=" in head) or (m[0] == "}" and "(" not in head):
            continue  # inside, or a table or a type, which ends with its semicolon
        name = re.search(r"(\w+)\s*(?:\(|\[|=)", head.replace("(*const ", ""))
        if name and "{" in text:
            out[name[1]] = (head.split()[0] == "static", text)
        start = m.end()
    return out


def uses(sources: Mapping[str, str]) -> dict[str, set[str]]:
    """What each function and table names, by name; a static one is called FILE:NAME."""
    files = {f: definitions(s) for f, s in sources.items()}
    called = {
        f: {n: f"{f}:{n}" if static else n for n, (static, _) in d.items()}
        for f, d in files.items()
    }
    shared = {n: n for d in called.values() for n, c in d.items() if c == n}
    return {
        called[f][name]: {
            here[w]
            for w in re.findall(r"\w+", text)
            if w in (here := shared | called[f])
        }
        for f, d in files.items()
        for name, (_, text) in d.items()
    }


def led_to(used: Mapping[str, set[str]], start: Iterable[str]) -> set[str]:
    """`start` and all that it uses, and what that uses."""
    todo = [n for n in start if n in used]
    seen = set(todo)
    while todo:
        new = used[todo.pop()] - seen
        seen |= new
        todo += new
    return seen


def roots(sources: Mapping[str, str]) -> list[str]:
    """Tagged routines from which the tagged ones are all reached: first those that no
    other one leads to, then one of each circle that is left."""
    used = uses(sources)
    names = sorted(tagged("".join(sources.values())))
    to = {n: led_to(used, [n]) for n in names}
    led = {n for m in names for n in to[m] if n != m}
    out, have = [], set[str]()
    for n in (*(n for n in names if n not in led), *(n for n in names if n in led)):
        if n not in have:
            out.append(n)
            have |= to[n] | {n}
    return out


def main() -> int:
    sources = {p.stem: p.read_text() for p in sorted(GAME.glob("*.c"))}
    if sys.argv[1] == "--roots":
        print("\n".join(roots(sources)))
        return 0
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
    lost = sorted(tagged("".join(sources.values())) - linked)
    print(
        f"tagged, and no symbol of the link ({len(lost)}): {' '.join(lost) or 'none'}"
    )
    if gone := sorted(set(lost) - led_to(uses(sources), linked)):
        print(f"NOT IN THE PROGRAM, so the bytes above are too few: {' '.join(gone)}")
    return 1 if gone else 0


if __name__ == "__main__":
    sys.exit(main())
