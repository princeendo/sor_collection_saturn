"""What the parity runner needs to know of each row of SoR3's lift queue (M4.2d).

For each row the instructions of its own in every edition, which of the editions'
instructions are the same one, and where its computed jumps can lead. The replays of a
row must run each of these instructions and take each of these jumps in one edition at
least; an instruction whose numbers differ (a constant, or an address of data or work
RAM) in each edition with other numbers. So a constant or an address of one edition that
the C forgot shows as a replay that fails, not as nothing.

Needs what ``sor3_m42.sh`` leaves (the manifests and traces, 4 to 10 minutes) and writes
one file beside them that all authors share:

    ./invenv.sh python -m tools.decomp.sor3_rows RUN_DIR local/sor3-lift/rows.json
"""

from __future__ import annotations

import argparse
import json
import sys
from collections import defaultdict
from collections.abc import Mapping, Sequence
from pathlib import Path
from typing import Any

from tools.decomp.editions import Alignment, Program
from tools.decomp.sor3_m42 import (
    PAST_END,
    READ_JUMPS,
    REPO,
    ROMS,
    SOUND_BASE,
    Edition,
    edition,
    joined,
    reduced,
    words_to,
)

QUEUE = REPO / "research" / "m4.2-lift-queue.tsv"


def queue_rows(path: Path = QUEUE) -> dict[str, dict[str, str]]:
    """The queue by name of row: ``0011B8``, or ``JP001FAE`` for Japan's own. A second
    entry that is one routine with the row (column ``joined``) has a name too."""
    head, *lines = path.read_text().splitlines()
    names = head.split("\t")
    out = {}
    for line in lines:
        row = dict(zip(names, line.split("\t"), strict=True))
        for entry in (row["entry"], row["joined"]):
            if entry != "-":
                out[entry.replace(" ", "").replace("$", "")] = row
    return out


def numbers(p: Program, pc: int) -> tuple[Any, ...]:
    """What of an instruction the C must have right for this edition: all but where
    code lies."""
    t = p.tokens[pc]
    return t.constants, tuple(r for r in t.refs if r[0] != "code")


def leads(ed: Edition) -> dict[int, set[int]]:
    """Computed jump or call -> every target that a table or a route gives it."""
    out: dict[int, set[int]] = defaultdict(set)
    for t in ed.manifest["tables"]:
        for site in t["sites"]:
            insn = ed.graph.decode(int(site, 16))
            if insn is not None and insn.kind in ("jump", "call"):
                out[int(site, 16)] |= {int(e, 16) for e in t["entries"]}
    for site in PAST_END[ed.name]:
        out[site] &= words_to(ed.graph.data, ed.graph.code, site + 2)
    for to, site in [*ed.jumps, *READ_JUMPS[ed.name]]:
        out[site].add(to)
    return out


def table(us: Edition, jp: Edition, eu: Edition) -> dict[str, dict[str, Any]]:
    both = joined(us, jp)
    eu.joined = us.joined
    programs = {"us": both.a, "jp": both.b, "eu": reduced(eu)}
    europe = Alignment(programs["us"], programs["eu"])
    # Each instruction by the name of the USA's, if the other edition's is the same one.
    names = {"us": {pc: f"{pc:06X}" for pc in both.a.owner}}
    for ed, al in (("jp", both), ("eu", europe)):
        back = {y: x for x, y in al.code.items()}
        names[ed] = {
            pc: f"{back[pc]:06X}" if pc in back else f"{ed.upper()}{pc:06X}"
            for pc in programs[ed].owner
        }
    partner = {
        "us": {x: x for x in both.a.starts},
        "jp": both.pairs,
        "eu": europe.pairs,
    }
    to = {"us": leads(us), "jp": leads(jp), "eu": leads(eu)}
    out: dict[str, dict[str, Any]] = {}
    for name, row in queue_rows().items():
        if row["entry"].replace(" ", "").replace("$", "") != name:
            # A second entry: its instructions are the row's.
            eds = ("jp",) if name.startswith("JP") else ("us", "eu")
            at = {ed: int(name.removeprefix("JP"), 16) for ed in eds}
            none: dict[str, Any] = {ed: {} for ed in eds}
            out[name] = {
                "at": at,
                "file": row["file"],
                "insns": none,
                "jumps": {ed: [] for ed in eds},
                "data": [],
            }
            continue
        at = (
            {"jp": int(name[2:], 16)}
            if name.startswith("JP")
            else {
                ed: partner[ed][int(name, 16)]
                for ed in ROMS
                if int(name, 16) in partner[ed]
            }
        )
        here: dict[str, Any] = {"at": at, "file": row["file"], "insns": {}, "jumps": {}}
        for ed, start in at.items():
            p, called = programs[ed], names[ed]
            here["insns"][ed] = {
                f"{pc}": [called[pc], repr(numbers(p, pc))] for pc in p.own[start]
            }
            here["jumps"][ed] = [
                [pc, t, called[pc], called.get(t, f"{ed.upper()}{t:06X}")]
                for pc in p.own[start]
                for t in sorted(to[ed].get(pc, ()))
                if t < SOUND_BASE
            ]
        # Numbers that are the same everywhere need not be told apart.
        same: dict[str, set[str]] = defaultdict(set)
        for cells in here["insns"].values():
            for called_, text in cells.values():
                same[called_].add(text)
        for ed, cells in here["insns"].items():
            here["insns"][ed] = {
                pc: c + (f" {sorted(same[c]).index(t)}" if len(same[c]) > 1 else "")
                for pc, (c, t) in cells.items()
            }
        here["data"] = sorted(
            {
                x
                for ed, start in at.items()
                for pc in programs[ed].own[start]
                for kind, x in programs[ed].tokens[pc].refs
                if kind in ("data", "imm32") and 0x200 <= x < len(programs[ed].rom)
            }
        )
        out[name] = here
    return out


def want(row: Mapping[str, Any], editions: Sequence[str]) -> dict[str, list[str]]:
    """What the replays must run: name -> the places that stand for it, ``ed:pc`` for an
    instruction and ``ed:site>target`` for a jump. One place of each is enough."""
    out: dict[str, list[str]] = defaultdict(list)
    for ed in editions:
        for pc, name in row["insns"].get(ed, {}).items():
            out[name].append(f"{ed}:{int(pc):06X}")
        for site, to, name, end in row["jumps"].get(ed, ()):
            out[f"{name}>{end}"].append(f"{ed}:{site:06X}>{to:06X}")
    return dict(out)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("run_dir", type=Path)
    ap.add_argument("out", type=Path)
    args = ap.parse_args(argv)
    us, jp, eu = (edition(name, args.run_dir) for name in ROMS)
    rows = table(us, jp, eu)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(rows))
    print(
        f"{len(rows)} rows, "
        f"{sum(len(want(r, tuple(ROMS))) for r in rows.values())} things to run"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
