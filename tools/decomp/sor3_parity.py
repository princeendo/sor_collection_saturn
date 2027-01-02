"""Check lifted rows of SoR3's queue against the original in all editions (M4.2d).

    ./invenv.sh python -m tools.decomp.sor3_parity --batch 1

checks every row of the queue's batch 1; ``--rows 01C8F6 JP001FAE`` some rows only. For
a row, ``tests/parity/sor3/ROW.c`` holds the adapter (``tests/parity/sor3_spec.h``) and,
in its first comment, one directive a line; docs/m4.2-lifting-guide.md says when to use
which:

    @returns D0.w A1 Z        what callers read after the return
    @unread D3 why            a caller seems to read it and does not use it
    @try [from ROW] VALUES    more replays with chosen values, from this row's captures
                              or from another's (for a row that no route ran)
    @unreached PLACES why     what no replay can run: 01C90C, 01C900-01C910,
                              01C8FE>01C906
    @alike PLACES why         an instruction whose other number in one edition can
                              show in nothing that the C is held to
    @mutant OLD => NEW        a change of the row's C that some replay must reject
    @fixed PLACES why         an instruction whose bytes of work RAM the run must not
                              change: a value there goes with something else
    @dead FFF490 FFF493 why   work RAM that nothing reads
    @waits N                  frame waits to run through (8)
    @leaves A6                it ends with JMP (A6)
    @interrupt                an interrupt handler
    @stuck                    a device can stop answering: a wait for it times out
    @pad6                     a pad can answer like one with six buttons
    @unreplayable why         captures that the interpreter cannot replay
    @faults 015D88 why        after this instruction (the USA's address, which the
                              other editions' is found by) the original can run off
                              into no code; the C must stop there (SOR3_STOP_FAULT),
                              and a replay must show it
    @without jp why           an edition that has no state to replay

A row passes if in each of its editions every replay agrees, if the replays ran every
instruction of its own, went both ways at every conditional branch and took every target
of its computed jumps that the manifest or a route knows (``sor3_rows.py``), if each of
Japan's and Europe's numbers made a difference in some replay, and if a replay rejects
each mutant.

Everything it makes lies in local/sor3-lift/: ``packs`` and ``rows.json`` once for all,
``caps/bNNN`` (the captures of a batch: delete them when it is done) and ``build``.
"""

from __future__ import annotations

import argparse
import fcntl
import inspect
import json
import os
import re
import resource
import shutil
import subprocess
import sys
import time
from collections.abc import Iterable, Iterator, Mapping, Sequence
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from tools.decomp.sor3_m42 import INPUTS, REPO, ROMS, ROUTES
from tools.decomp.sor3_rows import digest, queue_rows, read_rows, want
from tools.pack import pack_sor3

HOME = REPO / "local" / "sor3-lift"
GAME = REPO / "src" / "sor3" / "game"
SPECS = REPO / "tests" / "parity" / "sor3"
ROUTE_DIR = REPO / "research" / "m4.1c-routes"
MDRT = REPO / "tools" / "host_ref" / "mdrt"
KEPT = 4  # random captures of an entry on a route, beside its first calls
LIMIT = 300  # seconds for one run
JOBS = max(1, (os.cpu_count() or 4) - 2)
INCLUDES = (GAME, REPO / "src" / "common", REPO / "tests" / "parity", MDRT)
CFLAGS = ["-std=c11", "-g", "-O1", "-Wall", "-Wextra", "-Werror"]
CFLAGS += ["-DSOR3_CHECKED", "-DSOR3_LATE_READS", "-DSOR_GAME_ID=3"]
CFLAGS += ["-DSOR3_PACKS_MAX=400u", "-DSOR3_SPANS_MAX=20000u"]
SANITIZE = ["-fsanitize=address,undefined", "-fno-sanitize-recover=undefined"]
PLACE = r"(?:JP|EU)?[0-9A-F]{6}"
# A value of a @try (set_parse() in sor3_parity.c): one number, one range or "?".
HEX = r"[0-9A-Fa-f]+"
VALUE = re.compile(
    rf"x\d+|(?:[DA][0-7](?:\+{HEX})?|[Ff][Ff]{HEX})\.[bwl]"
    rf"(?:!={HEX}|\+?=(?:\?|{HEX}(?:\.\.{HEX}(?:/{HEX})?)?))"
)
TRIES = 64  # lines of @try that the run takes


@dataclass
class Spec:
    returns: list[str] = field(default_factory=list)
    unread: list[str] = field(default_factory=list)
    tries: list[tuple[str, str]] = field(default_factory=list)  # row or "", values
    unreached: list[str] = field(default_factory=list)
    alike: list[str] = field(default_factory=list)
    fixed: list[str] = field(default_factory=list)
    mutants: list[tuple[str, str]] = field(default_factory=list)
    dead: list[tuple[str, str]] = field(default_factory=list)
    without: list[str] = field(default_factory=list)
    faults: str = ""
    options: list[str] = field(default_factory=list)


def read_spec(text: str) -> Spec:
    """The directives of a spec's first comment. One that is not known, or that has no
    reason where it needs one, is an error: it would check nothing."""
    out = Spec()
    comment = text[: text.index("*/")]
    for line in re.findall(r"^[ */]*(@.*?)\s*$", comment, re.M):
        name, _, rest = line.partition(" ")
        words = rest.split()
        ok = bool(words)
        if name == "@returns":
            out.returns += words
        elif name == "@unread" and len(words) > 1:
            out.unread.append(words[0])
            ok = not re.fullmatch(r"(?:[AD][0-7](?:\.[bwl])?|[CVZNX]),?", words[1])
        elif name == "@try":
            row = words[1] if words[:1] == ["from"] and len(words) > 2 else ""
            values = words[2 if row else 0 :]
            out.tries.append((row, " ".join(values)))
            ok = bool(values) and all(VALUE.fullmatch(v) for v in values)
            if len(out.tries) > TRIES:
                raise SystemExit(f"more than {TRIES} lines of @try")
        elif name in ("@unreached", "@alike", "@fixed") and len(words) > 1:
            found = re.match(rf"({PLACE}(?:[->]{PLACE})?)\s+\S", rest)
            ok = found is not None
            getattr(out, name[1:]).extend([found[1]] if found else [])
        elif name == "@mutant" and (m := re.fullmatch(r"(.+?) =>(?: (.*))?", rest)):
            out.mutants.append((m[1], m[2] or ""))
        elif name == "@dead" and len(words) > 2:
            out.dead.append((words[0], words[1]))
        elif name == "@without" and len(words) > 1 and words[0] in ROMS:
            out.without.append(words[0])
        elif name == "@faults" and len(words) > 1 and re.fullmatch(PLACE, words[0]):
            out.faults = words[0]
        elif name in ("@waits", "@leaves"):
            out.options += [f"--{name[1:]}", words[0]] if words else []
        elif name in ("@interrupt", "@stuck", "@pad6") or (
            name == "@unreplayable" and words
        ):
            out.options.append(f"--{name[1:]}")
            ok = True
        else:
            ok = False
        if not ok:
            raise SystemExit(f"not a directive, no reason given, or no value: {line}")
    if not out.mutants:
        raise SystemExit("a spec needs a @mutant")
    return out


def waived(name: str, unreached: Iterable[str]) -> bool:
    for w in unreached:
        low, dash, high = w.partition("-")
        place = name.split(">", maxsplit=1)[0]
        if name == w or (dash and len(low) == len(place) and low <= place <= high):
            return True
    return False


def missing(
    row: Mapping[str, Any], ran: Mapping[str, set[str]], unreached: Iterable[str]
) -> tuple[list[str], list[str]]:
    """What the replays of a row had to run and did not, and the waivers that nothing
    needs. ``ran``: by edition, the places that replays which passed ran."""
    here = {f"{ed}:{place}" for ed, places in ran.items() for place in places}
    left = {n for n, places in want(row, list(ran)).items() if here.isdisjoint(places)}
    bare = {n: n.split(" ")[0] for n in left}
    unreached = list(unreached)
    idle = [w for w in unreached if not any(waived(b, [w]) for b in bare.values())]
    return sorted(n for n, b in bare.items() if not waived(b, unreached)), idle


def fault_at(row: Mapping[str, Any], ed: str, place: str) -> list[str]:
    """The option for a fault at PLACE: where that instruction lies in this edition.
    None if the edition leaves it out."""
    if not any(
        n.split(" ")[0] == place for c in row["insns"].values() for n in c.values()
    ):
        raise SystemExit(f"@faults {place}: no instruction of the row")
    here = row["insns"][ed].items()
    return [
        x
        for pc, n in here
        if n.split(" ")[0] == place
        for x in ("--faults", f"{int(pc):X}")
    ]


def numbers(
    row: Mapping[str, Any], ed: str, places: Iterable[str]
) -> tuple[list[str], set[str]]:
    """The options for this edition's own numbers, and those of the waivers that one of
    them needs."""
    out, used = [], set()
    for pc, usas in row["numbers"].get(ed, {}).items():
        name = row["insns"][ed][f"{int(pc, 16)}"].split(" ")[0]
        if by := {w for w in places if waived(name, [w])}:
            used |= by
        else:
            out += ["--number", pc, usas]
    return out, used


def fixed(
    facts: Mapping[str, Mapping[str, Any]], ed: str, places: Iterable[str]
) -> dict[str, set[str]]:
    """Where the instructions of each @fixed lie in this edition: any row's, for a call
    can read them."""
    return {
        w: {
            f"{int(pc):06X}"
            for f in facts.values()
            for pc, name in f["insns"].get(ed, {}).items()
            if waived(name.split(" ")[0], [w])
        }
        for w in places
    }


def idle_fixed(
    facts: Mapping[str, Mapping[str, Any]],
    ran: Mapping[str, set[str]],
    places: Iterable[str],
) -> list[str]:
    """The @fixed that kept no byte from being changed in any edition."""
    left = set(places)
    for ed, here in ran.items():
        for w, pcs in fixed(facts, ed, places).items():
            if any(f"fixed:{pc}" in here for pc in pcs):
                left.discard(w)
    return sorted(left)


def body(source: str, row: str) -> tuple[int, int]:
    """Where the row's function lies in its file: from its tag to the next routine's."""
    tag = f"@routine {'JP ' if row.startswith('JP') else ''}${row.removeprefix('JP')}"
    start = source.find(tag)
    if start < 0:
        raise SystemExit(f"{row}: no {tag} in its file")
    end = source.find("/* @routine", start)
    return start, len(source) if end < 0 else end


def mutate(source: str, row: str, old: str, new: str) -> str:
    """OLD must be there once in the row's function, or else (a helper) in the file."""
    start, end = body(source, row)
    if old not in source[start:end]:
        start, end = 0, len(source)
    if source.count(old, start, end) != 1:
        raise SystemExit(
            f"{row}: {source.count(old, start, end)} places for the mutant: {old}"
        )
    return source[:start] + source[start:end].replace(old, new) + source[end:]


def cartridge_literals(source: str, data: Iterable[int]) -> list[str]:
    """Numbers in C that are an address of cartridge data which the file's rows name,
    but for the lines that give such an address its name."""
    named = {x for x in data if x & (x + 1) and x & (x - 1)}  # no masks
    out = []
    code = re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n"), source, flags=re.S)
    code = re.sub(r"SOR3_(?:ADDR|ADDR_ALL|VALUE)\([^;]*;", "", code)
    for number in re.findall(r"\b0[xX]([0-9A-Fa-f]{4,8})[uUlL]*\b", code):
        if int(number, 16) in named:
            out.append(number)
    return out


def inside(source: str, row: str) -> list[str]:
    """The rows that are only code inside this one (@inside tags of its function)."""
    start, end = body(source, row)
    found = re.findall(r"@inside (JP )?\$([0-9A-F]{6})", source[start:end])
    return [f"{jp.strip()}{at}" for jp, at in found]


def with_inner(
    row: Mapping[str, Any], inner: Iterable[Mapping[str, Any]]
) -> dict[str, Any]:
    """The facts of a row and of the rows inside it, as one."""
    out = {**row, "insns": {}, "jumps": {}, "ways": {}, "numbers": {}}
    parts = [row, *inner]
    for ed in row["at"]:
        out["insns"][ed] = {
            pc: name for p in parts for pc, name in p["insns"].get(ed, {}).items()
        }
        out["numbers"][ed] = {
            pc: new for p in parts for pc, new in p["numbers"].get(ed, {}).items()
        }
        for key in ("jumps", "ways"):
            out[key][ed] = [j for p in parts for j in p[key].get(ed, ())]
    return out


# -- running things ----------------------------------------------------------
def run(command: Sequence[str | Path], **more: Any) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(c) for c in command], capture_output=True, text=True, **more
    )


def must(command: Sequence[str | Path]) -> None:
    done = run(command, cwd=REPO)
    if done.returncode:
        raise SystemExit(f"{' '.join(map(str, command))}\n{done.stdout}{done.stderr}")


class Build:
    """Objects and programs in local/sor3-lift/build, by what they are made from."""

    def __init__(self, home: Path) -> None:
        self.dir = home / "build"
        self.dir.mkdir(parents=True, exist_ok=True)
        parity = REPO / "tests" / "parity"
        headers = [*GAME.glob("*.h"), *(REPO / "src/common").glob("*.h")]
        headers += [parity / "sor3_spec.h", *MDRT.glob("*.h")]
        self.headers = digest(headers, *CFLAGS, *SANITIZE)

    def object(self, source: Path, text: str | None = None, extra: str = "") -> Path:
        flags = [*CFLAGS, *SANITIZE, *(f"-I{i}" for i in INCLUDES), *extra.split()]
        content = source.read_text() if text is None else text
        also = [MDRT / "replay_run.c"] if source.name == "sor3_parity.c" else []
        name = digest(also, self.headers, str(source), content, extra)
        out = self.dir / f"{source.stem}-{name}.o"
        if not out.exists():
            part = out.with_suffix(f".{os.getpid()}.{id(content)}.o")
            copy = part.with_suffix(".c")
            copy.write_text(content)
            must(["clang", *flags, "-c", copy, "-o", part])
            copy.unlink()
            part.rename(out)
        return out

    def program(self, objects: Sequence[Path]) -> Path:
        out = self.dir / f"parity-{digest((), *(o.name for o in objects))}"
        if not out.exists():
            part = out.with_suffix(f".{os.getpid()}")
            must(["clang", *SANITIZE, *objects, "-o", part])
            part.rename(out)
        return out


@contextmanager
def locked(folder: Path) -> Iterator[None]:
    """One run at a time fills the folder; the next one waits, and finds it filled.
    The lock is a file beside it, for the folder itself can be deleted. A recorder
    (play) has it too, so that one that outlives a killed run still keeps others out."""
    folder.parent.mkdir(parents=True, exist_ok=True)
    with folder.with_name(f"{folder.name}.lock").open("w") as f:
        os.set_inheritable(f.fileno(), True)
        try:
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            print(f"waiting for another run that fills {folder}", flush=True)
            fcntl.flock(f, fcntl.LOCK_EX)
        yield


def capture_tool(home: Path) -> tuple[Path, str]:
    sources = [REPO / "tools/decomp/sor3_capture.c", MDRT / "m68k.c", MDRT / "md_bus.c"]
    sources += [MDRT / f for f in ("md_vdp.c", "md_render.c", "md_dac.c")]
    made = inspect.getsource(capture_tool)
    key = digest([*sources, MDRT / "run_mdrt.c", *MDRT.glob("*.h")], made)
    tool = home / "build" / f"capture-{key}"
    if not tool.exists():
        tool.parent.mkdir(parents=True, exist_ok=True)
        flags = "-std=c11 -O2 -Wall -Wextra -Werror -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN"
        part = tool.with_suffix(f".{os.getpid()}")
        must(["clang", *flags.split(), f"-I{MDRT}", *sources, "-o", part])
        part.rename(tool)
    how = [inspect.getsource(f) for f in (play, find_first_calls, record)]
    roms = [f for rom in ROMS.values() for f in INPUTS.glob(rom)]
    return tool, digest([*ROUTE_DIR.glob("*.txt"), *roms], key, *how)


def play(route: str, command: Sequence[str | Path], pictures: Path) -> None:
    """Run a recorded route under a program that takes run_mdrt's arguments last."""
    script = ROUTE_DIR / f"{route}.txt"
    text = script.read_text()
    options = re.search(r"^# options: (.*)$", text, re.M)
    end = re.search(r"^# end: (\d+) frames", text, re.M)
    assert options and end
    *flags, region = options[1].split()
    shutil.rmtree(pictures, ignore_errors=True)  # of a run that was killed
    done = run(
        [
            *command,
            "--no-ppm",
            "--script",
            script,
            *flags,
            region,
            INPUTS / ROMS[route[:2]],
            pictures,
        ],
        cwd=REPO,
        close_fds=False,
    )
    shutil.rmtree(pictures, ignore_errors=True)
    if done.returncode or not re.search(rf"{end[1]} frames.*faulted=0", done.stdout):
        raise SystemExit(f"{route}: {done.stdout[-600:]}{done.stderr[-600:]}")


def first_calls(home: Path, facts: Mapping[str, Any]) -> Path:
    """Once for all batches: home/first/ROUTE, in which call of a row each of its
    instructions first ran."""
    out = home / "first"
    tool, key = capture_tool(home)
    maps = {
        ed: "".join(
            f"{int(pc):X} {r['at'][ed]:X}\n"
            for r in facts.values()
            for pc in r["insns"].get(ed, {})
        )
        for ed in ROMS
    }
    key = digest((), key, *maps.values())
    with locked(out):
        if not (out / "key").exists() or (out / "key").read_text() != key:
            find_first_calls(out, tool, maps)
            (out / "key").write_text(key)
    return out


def find_first_calls(out: Path, tool: Path, maps: Mapping[str, str]) -> None:
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    for ed, text in maps.items():
        (out / f"{ed}.map").write_text(text)
    with ThreadPoolExecutor(JOBS) as pool:
        list(
            pool.map(
                lambda r: play(
                    r,
                    [tool, "first", out / f"{r[:2]}.map", out / r],
                    out / f"{r}.pictures",
                ),
                ROUTES,
            )
        )


def capture(
    home: Path, name: str, entries: Mapping[str, set[int]], facts: Mapping[str, Any]
) -> Path:
    """The captures of a batch, from every route: home/caps/NAME/ROUTE/ENTRY.caps.
    An entry asked for later is recorded alone: no sample depends on the rest."""
    out = home / "caps" / name
    first = first_calls(home, facts)
    with locked(out):
        record(out, first, home, entries)
        if lost := lost_captures(out, first, entries):
            raise SystemExit(f"captures lost, delete {out}: {', '.join(lost[:12])}")
    return out


def lost_captures(out: Path, first: Path, entries: Mapping[str, set[int]]) -> list[str]:
    """What a route called and has no capture of. Without this the USA's would serve
    for Europe's, and nobody would know."""
    return [
        f"{route} {at:06X}"
        for route in ROUTES
        for at in sorted(
            {int(x.split()[0], 16) for x in (first / route).read_text().splitlines()}
            & entries[route[:2]]
        )
        if not (out / route / f"{at:06X}.caps").exists()
    ]


def record(out: Path, first: Path, home: Path, entries: Mapping[str, set[int]]) -> None:
    tool, key = capture_tool(home)
    key = digest([first / "key"], key, str(KEPT))
    done = json.loads((out / "done").read_text()) if (out / "done").exists() else {}
    if done.get("key") != key:
        shutil.rmtree(out, ignore_errors=True)
        done = {"key": key, **{ed: [] for ed in ROMS}}
    todo = {ed: sorted(at - set(done[ed])) for ed, at in entries.items()}

    routes = [r for r in ROUTES if todo[r[:2]]]
    seen: set[tuple[str, str, str]] = set()  # edition, entry, caller
    for route in routes:
        ed = route[:2]
        calls: dict[int, set[int]] = {at: set() for at in todo[ed]}
        for line in (first / route).read_text().splitlines():
            entry, call, *caller = line.split()
            if int(entry, 16) not in calls or (ed, entry, *caller) in seen:
                continue
            seen |= {(ed, entry, c) for c in caller}
            calls[int(entry, 16)].add(int(call))
        (out / route).mkdir(parents=True, exist_ok=True)
        (out / route / "calls").write_text(
            "".join(
                " ".join([f"{at:X}", *map(str, sorted(c))]) + "\n"
                for at, c in calls.items()
            )
        )

    def one(route: str) -> None:
        to = out / route
        play(route, [tool, "keep", to / "calls", str(KEPT), to], to / "pictures")

    with ThreadPoolExecutor(JOBS) as pool:
        list(pool.map(one, routes))
    if any(todo.values()):
        done |= {ed: sorted({*done[ed], *at}) for ed, at in todo.items()}
        (out / "done").write_text(json.dumps(done))


def packs(home: Path) -> Path:
    out = home / "packs"
    made_by = (REPO / "tools/pack").glob("*.py")
    key = digest([*made_by, REPO / "tools/pack/sor3_layout.json"])
    with locked(out):
        if not (out / "key").exists() or (out / "key").read_text() != key:
            shutil.rmtree(out, ignore_errors=True)
            if pack_sor3.main([str(out)]):
                raise SystemExit("the packs")
            (out / "key").write_text(key)
    return out / "SOR3"


# -- a batch -----------------------------------------------------------------
@dataclass
class Row:
    name: str
    at: dict[str, int]
    spec: Spec
    facts: dict[str, Any]
    source: Path


class Batch:
    def __init__(self, home: Path, rows: Sequence[Row], name: str, late: bool) -> None:
        self.home, self.rows, self.late = home, rows, late
        self.packs = packs(home)
        self.build = Build(home)
        queue, facts = queue_rows(), read_rows(home / "rows.json")
        entries: dict[str, set[int]] = {ed: set() for ed in ROMS}
        for r in rows:
            for other in {r.name, *(x for x, _ in r.spec.tries if x)}:
                if other not in queue:
                    raise SystemExit(f"{r.name}: @try from {other}: no such row")
                for ed, at in facts[other]["at"].items():
                    entries[ed].add(at)
        self.facts = facts
        self.caps = capture(home, name, entries, facts)
        common = [REPO / "src/common" / f for f in ("sat_spak.c", "sat_crc32.c")]
        sources = [
            *sorted(GAME.glob("*.c")),
            *common,
            REPO / "tests/parity/sor3_parity.c",
        ]
        sources += [MDRT / "m68k.c"]
        with ThreadPoolExecutor(JOBS) as pool:
            made = pool.map(self.build.object, sources)
            self.objects = dict(zip(sources, made, strict=True))
            made = pool.map(
                lambda r: self.build.object(
                    SPECS / f"{r.name}.c", None, "-Wno-unused-parameter"
                ),
                rows,
            )
            self.specs = list(made)
        self.program = self.build.program([*self.objects.values(), *self.specs])

    def files(self, ed: str, at: int) -> list[Path]:
        """The captures of an entry. The USA's serve Europe too (same RAM)."""
        routes = [r for r in ROUTES if r.startswith(ed)]
        found = [self.caps / r / f"{at:06X}.caps" for r in routes]
        found = [f for f in found if f.exists()]
        return self.files("us", at) if ed == "eu" and not found else found

    def replay(self, row: Row, ed: str, program: Path) -> tuple[bool, str, set[str]]:
        at = row.at[ed]
        s = row.spec
        ran = self.home / "build" / f"ran-{os.getpid()}-{row.name}-{ed}-{program.name}"
        options = [*s.options, *(fault_at(row.facts, ed, s.faults) if s.faults else ())]
        options += numbers(row.facts, ed, s.alike)[0]
        for pcs in fixed(self.facts, ed, s.fixed).values():
            options += [x for pc in sorted(pcs) for x in ("--fixed", pc)]
        for one, regs in (("--returns", s.returns), ("--unread", s.unread)):
            options += [one, ",".join(regs)] if regs else []
        for low, high in s.dead:
            options += ["--dead", low, high]
        for other, values in s.tries:
            if other and ed not in self.facts[other]["at"]:
                continue
            files = self.files(ed, self.facts[other]["at"][ed]) if other else []
            options += ["--try", ",".join(map(str, files)) or "-", values]
        options += ["--late"] if self.late else []
        one_ = pack_sor3.EDITIONS[ed]
        command: list[str | Path] = [
            program,
            row.name,
            f"{at:X}",
            INPUTS / ROMS[ed],
            self.packs / one_.file,
            self.packs / one_.whole,
            ran,
            *self.files(ed, at),
            *options,
        ]

        def limit() -> None:
            resource.setrlimit(resource.RLIMIT_CPU, (LIMIT, LIMIT))

        done = run(command, cwd=REPO, preexec_fn=limit)
        places = set(ran.read_text().split()) if ran.exists() else set()
        ran.unlink(missing_ok=True)
        text = done.stdout + "\n".join(done.stderr.splitlines()[:12])
        return done.returncode == 0, text, places

    def check(self, row: Row) -> tuple[bool, str]:
        out, good, ran = [], True, {}
        for ed in row.at:
            if ed in row.spec.without:
                continue
            ok, text, places = self.replay(row, ed, self.program)
            ran[ed] = places
            good &= ok
            out.append(f"{ed} {text.strip()}")
        left, idle = missing(row.facts, ran, row.spec.unreached)
        if self.late:  # no changed work RAM, so less runs; the plain run asks for it
            left = []
        used = {w for ed in ran for w in numbers(row.facts, ed, row.spec.alike)[1]}
        if unused := sorted(set(row.spec.alike) - used):
            good = False
            out.append(f"  @alike, and no other number there: {', '.join(unused)}")
        if not self.late and (kept := idle_fixed(self.facts, ran, row.spec.fixed)):
            good = False
            out.append(
                f"  @fixed, and nothing there to leave as it is: {', '.join(kept)}"
            )
        if left and good:
            shown = ", ".join(left[:12]) + (
                f" and {len(left) - 12} more" * (len(left) > 12)
            )
            out.append(
                f"  {len(left)} of {len(want(row.facts, list(ran)))} "
                f"instructions and jumps not run: {shown}"
            )
        if idle and good:
            out.append(
                f"  @unreached, but it ran or is not the row's: {', '.join(idle)}"
            )
        return good and not left and not idle, "\n".join(out)

    def reject(self, row: Row, mutant: tuple[str, str]) -> bool:
        text = mutate(row.source.read_text(), row.name, *mutant)
        # A mutant may leave a name unused. Two rows can share a function and a mutant:
        # with the row's name each has an object of its own, and deletes only that.
        changed = self.build.object(row.source, text, f"-Wno-error -DROW_{row.name}")
        objects = [changed if s == row.source else o for s, o in self.objects.items()]
        program = self.build.program([*objects, self.specs[self.rows.index(row)]])
        editions = [ed for ed in row.at if ed not in row.spec.without]
        said_no = any(not self.replay(row, ed, program)[0] for ed in editions)
        program.unlink()
        changed.unlink()
        return said_no


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("--batch", type=int, help="every row of this batch of the queue")
    ap.add_argument("--file", help="only the batch's rows that go into this file")
    ap.add_argument("--rows", nargs="+", default=[])
    ap.add_argument("--no-mutants", action="store_true")
    ap.add_argument(
        "--late", action="store_true", help="no pack open: all data by the late reads"
    )
    args = ap.parse_args(argv)
    queue = queue_rows()
    names = [
        n
        for n, r in queue.items()
        if (args.batch is not None and r["batch"] == str(args.batch))
        and args.file in (None, r["file"])
    ] + args.rows
    if not names or not set(names) <= queue.keys():
        raise SystemExit(f"rows of the queue: {names}")
    facts = read_rows(HOME / "rows.json")
    rows, bad = [], 0
    owner: dict[str, str] = {}  # a row that is code inside another: which
    for n in names:
        source = GAME / queue[n]["file"]
        if (SPECS / f"{n}.c").exists() and source.exists():
            owner |= dict.fromkeys(inside(source.read_text(), n), n)
    for n in names:
        if n in owner:
            print(f"{n}: inside {owner[n]}")
            continue
        spec = SPECS / f"{n}.c"
        source = GAME / queue[n]["file"]
        if not spec.exists() or not source.exists():
            print(f"{n}: no {spec if not spec.exists() else source}")
            bad += 1
            continue
        try:
            whole = with_inner(facts[n], [facts[i] for i, o in owner.items() if o == n])
            rows.append(Row(n, whole["at"], read_spec(spec.read_text()), whole, source))
            for mutant in rows[-1].spec.mutants:
                mutate(source.read_text(), n, *mutant)
        except SystemExit as e:
            raise SystemExit(f"{n}: {e}") from e
    for source in {r.source for r in rows}:
        data = [
            x for f in facts.values() if f["file"] == source.name for x in f["data"]
        ]
        if found := cartridge_literals(source.read_text(), data):
            print(f"{source.name}: cartridge addresses without a name: {found}")
            bad += 1
    name = (
        f"b{args.batch if args.batch is not None else int(queue[names[0]]['batch']):03}"
    )
    start = time.monotonic()
    batch = Batch(HOME, rows, name, args.late)
    print(f"captures and programs: {time.monotonic() - start:.0f} s", flush=True)
    start = time.monotonic()
    replays = 0
    with ThreadPoolExecutor(JOBS) as pool:
        for row, (good, text) in zip(rows, pool.map(batch.check, rows), strict=True):
            bad += not good
            print(f"{'pass' if good else 'FAIL'} {row.name}\n{text}")
            replays += sum(int(n) for n in re.findall(r"(\d+) replays", text))
        print(f"{len(rows)} rows, {replays} replays: {time.monotonic() - start:.0f} s")
        if not args.no_mutants and not args.late:
            start = time.monotonic()
            todo = [(r, m) for r in rows for m in r.spec.mutants]
            for (row, m), no in zip(
                todo, pool.map(lambda t: batch.reject(*t), todo), strict=True
            ):
                if not no:
                    bad += 1
                    print(f"FAIL {row.name}: no replay rejects {m[0]} => {m[1]}")
            print(f"{len(todo)} mutants: {time.monotonic() - start:.0f} s")
    print("sor3_parity: " + (f"{bad} FAILED" if bad else "all passed"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
