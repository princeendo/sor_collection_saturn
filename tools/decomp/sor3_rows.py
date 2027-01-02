"""What the parity runner needs to know of each row of SoR3's lift queue (M4.2d).

For each row the instructions of its own in every edition, which of the editions'
instructions are the same one, and where its computed jumps can lead. The replays of a
row must run each of these instructions and take each of these jumps in one edition at
least, and go both ways at each conditional branch. An instruction that is not alike
in all editions they must run in each edition where it is another one: with another
constant, another address of data or work RAM, a jump, call or branch to other code, or
other code right before or after it (where one edition has instructions that another one
leaves out). ``numbers`` has each of Japan's and Europe's instructions that holds
another number or address than the USA's, as it would be with the USA's: some replay
must end otherwise with that, or a C with the USA's number would pass. So what the C
forgot of one edition shows as a replay that fails or that is missing, not as nothing.

Needs what ``sor3_m42.sh`` leaves (the manifests and traces, 4 to 10 minutes) and writes
one file beside them that all authors share:

    ./invenv.sh python -m tools.decomp.sor3_rows RUN_DIR local/sor3-lift/rows.json
"""

from __future__ import annotations

import argparse
import ast
import hashlib
import json
import sys
from collections import defaultdict
from collections.abc import Container, Iterable, Mapping, Sequence
from pathlib import Path
from typing import Any

from tools.decomp.editions import Alignment, Program
from tools.decomp.m68k_decode import KIND_BRANCH, KIND_PLAIN, Insn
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


def digest(paths: Iterable[Path], *more: str) -> str:
    """The key of what is made from these files: another one, and it is made anew."""
    h = hashlib.sha256("\0".join(more).encode())
    for p in sorted(paths):
        h.update(p.read_bytes())
    return h.hexdigest()[:16]


def imported(module: str) -> set[Path]:
    """The project's files that this module runs: its own and all that it imports."""
    files: set[Path] = set()
    todo = [module]
    while todo:
        path = REPO / f"{todo.pop().replace('.', '/')}.py"
        if path in files or not path.is_file():
            continue
        files.add(path)
        for node in ast.walk(ast.parse(path.read_text())):
            if isinstance(node, ast.ImportFrom) and node.module:
                todo += [node.module, *(f"{node.module}.{a.name}" for a in node.names)]
            elif isinstance(node, ast.Import):
                todo += [a.name for a in node.names]
    return files


def rows_key() -> str:
    return digest([QUEUE, *imported("tools.decomp.sor3_rows")])


def read_rows(path: Path) -> dict[str, Any]:
    key = path.with_suffix(".key")
    if not key.exists() or key.read_text() != rows_key():
        raise SystemExit(f"{path} is of another queue or version: run sor3_rows again")
    rows: dict[str, Any] = json.loads(path.read_text())
    return rows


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


MARKS = ("other number", "goes elsewhere", "other code beside it")


def alike(
    p: Program, called: Mapping[int, str], own: Sequence[int], i: int
) -> tuple[str, str, str]:
    """What of the i-th instruction of a routine the C must have right for this edition,
    as MARKS: its numbers, where it goes and what stands before and after it. Code goes
    by its name in the USA's, not by its address."""
    t = p.tokens[own[i]]
    beside = [called[pc] for pc in (*own[max(0, i - 1) : i], *own[i + 1 : i + 2])]
    return (
        repr((t.constants, [r for r in t.refs if r[0] != "code"])),
        repr([called.get(x, x) for kind, x in t.refs if kind == "code"]),
        repr(beside),
    )


# edition -> pc -> the instruction's name and what alike() says of it
Cells = dict[str, dict[str, tuple[str, tuple[str, str, str]]]]


def told_apart(cells: Cells) -> tuple[dict[str, Any], dict[str, Any]]:
    """An instruction's name in each edition, with a number behind it if it is not alike
    in all of them; and by which of MARKS."""
    same: dict[str, set[tuple[str, str, str]]] = defaultdict(set)
    for here in cells.values():
        for name, how in here.values():
            same[name].add(how)
    names: dict[str, Any] = {}
    marks: dict[str, Any] = {}
    for ed, here in cells.items():
        names[ed] = {
            pc: name
            + (f" {sorted(same[name]).index(how)}" if len(same[name]) > 1 else "")
            for pc, (name, how) in here.items()
        }
        marks[ed] = {
            pc: ", ".join(
                m for k, m in enumerate(MARKS) if len({t[k] for t in same[name]}) > 1
            )
            for pc, (name, _) in here.items()
            if len(same[name]) > 1
        }
    return names, marks


def branches(p: Program, pc: int) -> list[int]:
    """Where a conditional branch can go: both ways."""
    insn = p.graph.decode(pc)
    if insn is None or insn.kind != KIND_BRANCH or insn.target is None:
        return []
    return sorted({insn.target, pc + insn.length})


def with_usas(
    us: bytes, theirs: bytes, a: Insn, b: Insn, code: Container[int] = ()
) -> str:
    """Instruction b with the numbers and absolute addresses of the USA's a, in
    hexadecimal; nothing if that changes nothing, or if it is no number: where a branch,
    a jump or an address relative to the instruction goes, or an address of `code`."""
    own = theirs[b.pc : b.pc + b.length]
    if a.length != b.length or b.kind != KIND_PLAIN:
        return ""
    new = bytearray(us[a.pc : a.pc + a.length])
    for kind, at, size, address in b.operands:
        if kind in ("pcrel", "pcidx") or (kind != "index" and address in code):
            new[at : at + size] = own[at : at + size]
    return "" if new == own else new.hex()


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
                "ways": {ed: [] for ed in eds},
                "marks": none,
                "numbers": none,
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
        here: dict[str, Any] = {"at": at, "file": row["file"], "jumps": {}, "ways": {}}
        cells: Cells = {}
        for ed, start in at.items():
            p, called = programs[ed], names[ed]
            cells[ed] = {
                f"{pc}": (called[pc], alike(p, called, p.own[start], i))
                for i, pc in enumerate(p.own[start])
            }
            ends = {
                "jumps": {pc: sorted(to[ed].get(pc, ())) for pc in p.own[start]},
                "ways": {pc: branches(p, pc) for pc in p.own[start]},
            }
            for key, by in ends.items():
                here[key][ed] = [
                    [pc, t, called[pc], called.get(t, f"{ed.upper()}{t:06X}")]
                    for pc, targets in by.items()
                    for t in targets
                    if t < SOUND_BASE
                ]
        here["insns"], here["marks"] = told_apart(cells)
        here["numbers"] = {
            ed: {
                f"{pc:06X}": new
                for pc in programs[ed].own[start]
                if len(names[ed][pc]) == 6  # it is the USA's too
                and (a := both.a.graph.decode(int(names[ed][pc], 16)))
                and (b := programs[ed].graph.decode(pc))
                and (new := with_usas(both.a.rom, programs[ed].rom, a, b, names[ed]))
            }
            for ed, start in at.items()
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
    instruction, ``ed:site>target`` for a jump or a way of a branch. One place of each
    is enough."""
    out: dict[str, list[str]] = defaultdict(list)
    for ed in editions:
        for pc, name in row["insns"].get(ed, {}).items():
            out[name].append(f"{ed}:{int(pc):06X}")
        for site, to, name, end in (
            *row["jumps"].get(ed, ()),
            *row["ways"].get(ed, ()),
        ):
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
    part = args.out.with_suffix(".part")
    part.write_text(json.dumps(rows))
    part.rename(args.out)
    args.out.with_suffix(".key").write_text(rows_key())
    print(
        f"{len(rows)} rows, "
        f"{sum(len(want(r, tuple(ROMS))) for r in rows.values())} things to run"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
