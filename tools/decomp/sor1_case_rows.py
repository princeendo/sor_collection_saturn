"""Has-case rows for *SoR1*'s table jumps, each checked against the ROM and the C.

The original jumps through tables of words; the C switches on the table's
index. ``verify_coverage`` check (e) reports each such target that no
``case`` names by address. For each of those this script

1. reads the table in the ROM at the jump's site (the tables that the
   dispatcher's callers pass in an address register included) and finds the
   slots that hold the target;
2. finds the switch on that index in the C of the routine that names the
   table (its tagged function and the static functions that one calls);
3. takes what the C does for the slot's index and confirms it as one of

   - ``call``: it calls the function whose tag is the target, or the one that
     the target only jumps to;
   - ``inline``: it holds the code. The numbers and routine calls of the arm
     are compared with those of the original's code at every target of the
     table: the slot's own target must match best, by ``MARGIN``, and no
     other arm may match that target as well;
   - ``nothing``: the target is an RTS and the arm is empty;
   - ``common``: the target is code that the other slots also run, and the
     arm runs only what the other arms also run;
   - ``rest``: every other target of the table is confirmed, and the arm has
     70 % of this one's numbers and calls.

``mismatch`` is an arm that calls another slot's routine and not its own, and
``unlike`` one whose code is more like another slot's. Either is a defect or a
form that the script cannot follow. ``hand`` is not settled. ``open`` is a
target not lifted yet, or a table that only code not yet lifted names, and
``no table`` a target that no table read here holds.

Read each ``mismatch``, ``unlike`` and ``hand``. When the C is right, add a
has-case row to the ledger with the jump and the table in ``how_reached`` as in
this script's rows and ``evidence`` that begins with ``read by hand``: the
target then counts as ``read``. A ``mismatch`` does only when the evidence also
holds what the script says of it (``calls $XXXXXX``). The exit code is 1 while
one of the three that nobody has read is left.

Only confirmed targets get a row. With ``--ledger`` the script also checks
every target again whose row names its jump and table, drops its own rows that
no longer hold and keeps all others.
shortcut: a later change to an arm read by hand shows only as a ``mismatch``;
note what was read (a hash of the arm) if such arms are ever edited.

Usage: sor1_case_rows.py MANIFEST ROM GATE_OUTPUT [--source DIR] [--ledger TSV]
"""

from __future__ import annotations

import argparse
import json
import math
import re
from collections import Counter, defaultdict
from collections.abc import Iterable, Iterator, Mapping, Sequence
from pathlib import Path
from typing import Any, NamedTuple

from tools.decomp.batches import routine_insns
from tools.decomp.m68k_decode import Insn, decode
from tools.decomp.sor2_m22b import owners
from tools.decomp.verify_coverage import TAG, blank_c, c_functions

MARGIN = 0.1  # by how much the best match must lead the next one
LEAST = 0.25  # the lowest match (0 to 1) that counts
MAX_SLOTS = 160
GOOD = ("call", "inline", "nothing", "common", "rest")
OTHER = 0x1000000  # an index offset in another object than the routine's own
FAILURE = re.compile(
    r"jump \$(\w{6}) target \$(\w{6}): no case in (.*) and no has-case"
)


# -- the original ---------------------------------------------------------
class Table(NamedTuple):
    """A jump table: the jump, the table, the code that names it, what a
    slot's number is multiplied by and added to in the index the code reads,
    where that index is read (an offset in the object, an address, or None:
    not known) and the slots' targets (None: a zero word)."""

    site: int
    base: int
    reader: int
    step: int
    first: int
    where: int | None
    targets: tuple[int | None, ...]


def u16(rom: bytes, a: int) -> int:
    return int.from_bytes(rom[a : a + 2], "big")


def s16(v: int) -> int:
    return v - 0x10000 if v & 0x8000 else v


def s8(v: int) -> int:
    return s16(v & 0xFF | (0xFF00 if v & 0x80 else 0))


def path_to(rom: bytes, pc: int, site: int) -> list[Insn] | None:
    """The instructions from pc to the jump at site: straight on, along jumps
    and into a call when the callee gets there."""
    out: list[Insn] = []
    for _ in range(24):
        i = decode(rom, pc)
        if i is None:
            return None
        out.append(i)
        if pc == site:
            return out
        if i.kind == "call" and i.target is not None and len(out) < 20:
            inner = path_to(rom, i.target, site) if i.target != pc else None
            if inner is not None and len(inner) < 12:
                return out + inner
        if i.kind == "jump" and i.target is not None:
            pc = i.target
        elif i.falls_through:
            pc += i.length
        else:
            return None
    return None


def lea(rom: bytes, i: Insn) -> tuple[int, int] | None:
    """(address register, address) of LEA d16(PC),An and LEA abs,An."""
    if i.op & 0xF1FF == 0x41FA:
        return i.op >> 9 & 7, i.pc + 2 + s16(u16(rom, i.pc + 2))
    if i.op & 0xF1FF == 0x41F9:
        return i.op >> 9 & 7, int.from_bytes(rom[i.pc + 2 : i.pc + 6], "big") & 0xFFFFFF
    return None


def read_table(
    rom: bytes, head: Sequence[Insn], path: Sequence[Insn], stops: set[int]
) -> Table | None:
    """The table that the code of path (it ends with the jump) reads. head:
    the instructions before path."""
    jump = path[-1]
    read = next(
        (
            k
            for k in range(len(path) - 2, -1, -1)
            if path[k].op & 0xF1F8 in (0x3030, 0xD0F0)  # MOVE.W, ADDA.W d8(An,Xn)
            or path[k].op & 0xF1FF == 0x303B
        ),
        None,
    )
    if read is None:
        return None
    r = path[read]
    d8 = s8(u16(rom, r.pc + 2))
    dn = r.op >> 9 & 7
    named = path[0].pc
    if r.op & 0xF1FF == 0x303B:
        base = r.pc + 2 + d8
        named = r.pc
    else:
        got = lea(rom, path[0])
        if got is None or got[0] != r.op & 7:
            return None
        base = got[1] + d8
    index = u16(rom, r.pc + 2) >> 12
    before = [*head, *path[:read]]
    doubled, source = False, None
    for i in reversed(before[-8:]):
        if i.op == 0xD040 | index << 9 | index:
            doubled = True
        elif i.op >> 12 in (1, 3) and i.op >> 6 & 7 == 0 and i.op >> 9 & 7 == index:
            if i.op & 0x38 == 0x28:
                source = u16(rom, i.pc + 2) + (0 if i.op & 7 == 0 else OTHER)
            elif i.op & 0x3F == 0x38:
                source = 0xFF0000 | u16(rom, i.pc + 2)
            elif i.op & 0x3F == 0x10:
                source = 0
            break
    after = path[read + 1 :]
    if jump.pc_index_base is not None:
        origin, signed = jump.pc_index_base, True
    elif any(
        i.op & 0xF1F8 == 0x2040 and i.op & 7 == dn for i in after
    ):  # MOVEA.L Dn,An
        origin, signed = 0, False
        if any(i.op == 0x4840 | dn for i in before[-6:]):  # MOVEQ #1; SWAP
            origin = 0x10000
    else:
        origin, signed = base - d8, True
    bank = any(i.op == 0x08C0 | dn for i in before)  # $90 and up: next 64 KiB
    targets: list[int | None] = []
    end = base + 2 * MAX_SLOTS
    first = 0
    a = base
    if d8 == -2 and r.op & 0xF1FF != 0x303B:  # an index from 1
        a, first = base + 2, 1
    if jump.pc <= base < jump.pc + jump.length:  # an index from 1
        while a < jump.pc + jump.length:
            a, first = a + 2, first + 1
    start = a
    while a < end and (a not in stops or a == start):
        w = u16(rom, a)
        t = origin + (s16(w) if signed else w)
        if bank and a - start >= 0x120:
            t += 0x10000
        if w == 0:
            targets.append(None)
        else:
            fits = not t & 1 and decode(rom, t) is not None
            if not fits and a != start and not bank:
                break
            targets.append(t if fits else None)
            if fits and t > a:
                end = min(end, t)
        a += 2
    step = 1 if doubled else 2
    return Table(jump.pc, start, named, step, first * step, source, tuple(targets))


def find_tables(rom: bytes, starts: set[int], sites: Iterable[int]) -> list[Table]:
    """Every table that code at starts passes to one of the jumps."""
    sites = set(sites)
    names = {
        pc: got for pc in starts if (i := decode(rom, pc)) and (got := lea(rom, i))
    }
    stops = {a for _, a in names.values()}
    found: dict[tuple[int, int, int], Table] = {}
    for site in sorted(sites):
        jump = decode(rom, site)
        if jump is None:
            continue
        heads = [p for p in range(site - 8, site, 2) if p in starts]
        if jump.pc_index_base is None:
            heads = sorted({*heads, *names})
        for pc in heads:
            path = path_to(rom, pc, site)
            if path is None:
                continue
            head: list[Insn] = []
            back = pc
            while len(head) < 6:
                back = next(
                    (p for p in range(back - 2, back - 12, -2) if p in starts), -1
                )
                i = decode(rom, back) if back >= 0 else None
                if i is None or not i.falls_through:
                    break
                head.insert(0, i)
            t = read_table(rom, head, path, stops)
            if t:
                found[t.site, t.base, t.reader] = t
    return list(found.values())


def words(rom: bytes, i: Insn) -> set[int]:
    """The numbers in an instruction: its extension words and quick data."""
    out = {u16(rom, i.pc + k) for k in range(2, i.length, 2)}
    if i.kind in ("branch", "jump", "call"):
        return set() if i.target is not None else out
    if i.op >> 12 == 7:
        out.add(i.op & 0xFF | (0xFF00 if i.op & 0x80 else 0))
    if i.op >> 12 == 5 and i.op & 0xC0 != 0xC0:
        out.add(i.op >> 9 & 7 or 8)
    return out - {0}


Tokens = frozenset[tuple[str, int]]


def code_tokens(
    rom: bytes,
    start: int,
    routines: set[int],
    nested: Mapping[int, set[int]],
    deep: int = 2,
) -> Tokens:
    """The numbers and calls of the code at start, followed along its branches
    and through the tables it names (nested: code address -> targets), and into
    an untagged callee, as the C may hold that inline."""
    out: set[tuple[str, int]] = set()
    seen: set[int] = set()
    todo = [start]
    while todo and len(seen) < 400:
        pc = todo.pop()
        if pc in seen:
            continue
        seen.add(pc)
        i = decode(rom, pc)
        if i is None:
            continue
        out |= {("n", w) for w in words(rom, i)}
        todo += [t for t in nested.get(pc, ()) if t not in routines]
        out |= {("call", t) for t in nested.get(pc, ()) if t in routines}
        t = i.target
        tagged = t in routines and t != start
        if t is not None and tagged:
            out.add(("call", t))
        if t is None or (tagged and i.kind != "branch"):
            pass
        elif i.kind == "call":
            if deep:
                out |= code_tokens(rom, t, routines, nested, deep - 1)
        else:
            todo.append(t)
        if i.falls_through:
            todo.append(pc + i.length)
    return frozenset(out)


def runs_into(rom: bytes, start: int, end: int) -> bool:
    """Whether the code at start gets to end by itself (calls stepped over)."""
    seen: set[int] = set()
    todo = [start]
    while todo and len(seen) < 400:
        pc = todo.pop()
        i = decode(rom, pc)
        if pc in seen or i is None:
            continue
        seen.add(pc)
        if i.target is not None and i.kind != "call":
            todo.append(i.target)
        if i.falls_through:
            todo.append(pc + i.length)
    return end in seen


def only_jumps_to(rom: bytes, t: int) -> int:
    """Where the code at t ends up when it is only a jump."""
    for _ in range(4):
        i = decode(rom, t)
        if i is None or i.kind != "jump" or i.target is None:
            break
        t = i.target
    return t


# -- the C ----------------------------------------------------------------
class Function(NamedTuple):
    name: str
    file: str
    params: tuple[str, ...]
    body: str
    tags: frozenset[int]
    inline: bool  # static, or only code inside a routine: arms look into it


NUMBER = r"0[xX][0-9A-Fa-f]+|\d+"
LABEL = re.compile(r"(?:case\s+([^:?]+?)|(default))\s*:")
WORD = re.compile(r"[A-Za-z_]\w*")
DECLARED = re.compile(r"^(?:const\s+)?(?:u?int\d+_t|bool)\s+(.*)$", re.S)


def close_of(text: str, at: int) -> int:
    """The index of the bracket that closes the one at ``at``."""
    pair = {"{": "}", "(": ")"}[text[at]]
    depth = 0
    for i in range(at, len(text)):
        depth += (text[i] == text[at]) - (text[i] == pair)
        if depth == 0:
            return i
    return len(text)


def skip(text: str, at: int) -> int:
    while at < len(text) and text[at].isspace():
        at += 1
    return at


def split_top(text: str, sep: str) -> list[str]:
    """``text`` split at each ``sep`` outside brackets."""
    out, depth, begun, i = [], 0, 0, 0
    while i < len(text):
        depth += (text[i] in "({[") - (text[i] in ")}]")
        if depth == 0 and text.startswith(sep, i):
            out.append(text[begun:i])
            i += len(sep)
            begun = i
            continue
        i += 1
    return [*out, text[begun:]]


class Source:
    """The game's C: its functions, their tags and the numbers they use."""

    def __init__(self, folder: Path) -> None:
        self.functions: list[Function] = []
        self.numbers: dict[str, dict[str, int]] = {}
        for path in sorted(folder.glob("*.[ch]")):
            text = path.read_text()
            code = blank_c(text)
            self.numbers[path.name] = {
                m[1]: int(m[2], 0)
                for m in re.finditer(rf"\b([A-Z][A-Z0-9_]+)\s*=\s*({NUMBER})\b", code)
            }
            last = 0
            for name, start, end in c_functions(code):
                found = [m.group(1, 3) for m in TAG.finditer(text, last, start)]
                tags = frozenset(int(a, 16) for _, a in found)
                inline = all(kind == "inside" for kind, _ in found)
                head = code[last:start]
                m = re.search(rf"\b{name}\s*\(", head)
                inside = head[m.end() : head.rindex(")")] if m else ""
                params = tuple(
                    m[1] if (m := re.search(r"\(\*(\w+)\)", p)) else WORD.findall(p)[-1]
                    for p in inside.split(",")
                    if WORD.search(p)
                )
                self.functions.append(
                    Function(
                        name,
                        path.name,
                        params,
                        code[start + 1 : end],
                        tags,
                        inline or "static" in head,
                    )
                )
                last = end + 1
        self.named = {f.name: f for f in self.functions if f.tags}
        self.local = {(f.file, f.name): f for f in self.functions}
        self.shared = {  # not the memory accessors: their masks are no game numbers
            f.name: f
            for f in self.functions
            if f.file.endswith(".h") and f.file != "sor1_game.h"
        }

    def callee(self, file: str, name: str) -> Function | None:
        found = self.local.get((file, name))
        return found or self.shared.get(name) or self.named.get(name)

    def closure(self, tags: set[int]) -> list[Function]:
        """The functions tagged with one of tags and the untagged ones they call."""
        todo = [f for f in self.functions if f.tags & tags]
        out: list[Function] = []
        while todo:
            f = todo.pop()
            if f in out:
                continue
            out.append(f)
            for name in dict.fromkeys(re.findall(r"\b(\w+)\s*\(", f.body)):
                g = self.callee(f.file, name)
                if g and g.inline:
                    todo.append(g)
        return out


class Arm:
    """What a function does when the index has one value: its body with each
    ``if`` and ``switch`` that the value settles reduced to the side taken
    (static functions included), as a set of numbers and routine calls."""

    def __init__(
        self,
        src: Source,
        f: Function,
        index: int | str,
        value: int,
        within: Mapping[int, int],
    ) -> None:
        self.src, self.index = src, index
        self.known = dict(within) | ({index: value} if isinstance(index, int) else {})
        self.tokens: set[tuple[str, int]] = set()
        self.calls: dict[int, str] = {}  # tag -> function, for the tagged ones
        self.did: list[str] = []  # the statements taken
        self.active: list[str] = []
        self.passed: dict[str, str] = {}  # parameter -> the function it holds
        self.run(f, {index: value} if isinstance(index, str) else {})

    def run(self, f: Function, names: dict[str, int]) -> None:
        self.active.append(f.name)
        kept = getattr(self, "f", None), getattr(self, "names", None)
        self.f, self.names = f, names
        self.block(f.body)
        self.f, self.names = kept  # type: ignore[assignment]
        self.active.pop()

    # numbers
    def number(self, text: str) -> int | None:
        """The value of an expression, or None when it is not settled."""
        text = text.strip()
        for sep, stop in (("||", True), ("&&", False)):
            parts = split_top(text, sep)
            if len(parts) > 1:
                got = [self.number(p) for p in parts]
                if any(g is not None and bool(g) is stop for g in got):
                    return int(stop)
                return None if None in got else int(not stop)
        if text.startswith("(") and close_of(text, 0) == len(text) - 1:
            return self.number(text[1:-1])
        text = re.sub(r"\((?:u?int\d+_t|bool)\)", "", text)
        text = re.sub(r"\bsor1_r(?:8|16)\((\w+)(?: \+ (\w+))?\)", self.memory, text)
        known = self.src.numbers[self.f.file]
        text = re.sub(
            WORD,
            lambda m: str(self.names.get(m[0], known.get(m[0], m[0]))),
            re.sub(rf"\b({NUMBER})[uU]\b", r"\1", text),
        )
        if not re.fullmatch(rf"(?:{NUMBER}|<<|>>|[<>=!]=|[-+*&|~<>()\s])+", text):
            return None
        try:  # the match above lets only digits and operators through
            return int(eval(text, {"__builtins__": {}}))
        except (SyntaxError, TypeError, ValueError):
            return None

    def literal(self, text: str) -> int | None:
        if m := re.fullmatch(rf"({NUMBER})[uU]?", text):
            return int(m[1], 0)
        return self.src.numbers[self.f.file].get(text)

    def memory(self, m: re.Match[str]) -> str:
        """A read of the index (or of what it is within) as its value."""
        if m[2] is None and (at := self.literal(m[1])) is not None:
            key: int | None = at
        else:
            key = self.literal(m[2] or "0")
            if key is not None and m[1] != (self.f.params or ("",))[0]:
                key += OTHER
        return str(self.known[key]) if key in self.known else m[0]

    # statements: each returns "" (goes on), "break" or "return"
    def block(self, text: str) -> str:
        i = skip(text, 0)
        while i < len(text):
            i, end = self.statement(text, i, True)
            if end:
                return end
            i = skip(text, i)
        return ""

    def statement(self, text: str, i: int, live: bool) -> tuple[int, str]:
        """Take (or, when not live, only step over) the statement at i."""
        while m := LABEL.match(text, i):
            i = skip(text, m.end())
        if i >= len(text):
            return i, ""
        if text[i] == "{":
            j = close_of(text, i)
            return j + 1, self.block(text[i + 1 : j]) if live else ""
        m = re.compile(r"(if|switch|for|while|do)\b\s*").match(text, i)
        if m and m[1] == "do":
            i, _ = self.statement(text, m.end(), live)
            return text.index(";", i) + 1, ""
        if m:
            j = close_of(text, m.end())
            cond, i = text[m.end() + 1 : j], skip(text, j + 1)
            if m[1] == "switch":
                j = close_of(text, i)
                return j + 1, self.switch(cond, text[i + 1 : j]) if live else ""
            if m[1] != "if":
                if live:
                    self.take(cond)
                return self.statement(text, i, live)[0], ""
            got = self.number(cond) if live else None
            if live and got is None:
                self.take(cond)
            i, yes = self.statement(text, i, live and got != 0)
            no = ""
            if e := re.compile(r"\s*else\b\s*").match(text, i):
                i, no = self.statement(text, e.end(), live and not got)
            if got is None:
                return i, yes if yes == no else ""
            return i, yes if got else no
        j, depth = i, 0
        while j < len(text) and (text[j] != ";" or depth):
            depth += (text[j] in "({[") - (text[j] in ")}]")
            j += 1
        if live:
            self.did.append(f"{self.f.name}: {text[i:j].strip()}")
            return j + 1, self.simple(text[i:j].strip())
        return j + 1, ""

    def simple(self, text: str) -> str:
        if text in ("break", "continue"):
            return "break"
        self.take(text)
        if re.match(r"return\b", text):
            return "return"
        if m := DECLARED.match(text):
            for one in split_top(m[1], ","):
                name, eq, value = one.partition("=")
                self.bind(name.strip(), self.number(value) if eq else None)
        elif m := re.match(r"(\w+)\s*(?:[-+*&|^]|<<|>>)?=(?!=)", text):
            self.bind(m[1], None)
        return ""

    def bind(self, name: str, value: int | None) -> None:
        if name == self.index:
            return
        self.names.pop(name, None)
        if value is not None:
            self.names[name] = value

    def switch(self, on: str, text: str) -> str:
        got = self.number(on)
        if got is None:
            self.take(on)
        i, taken, ended = skip(text, 0), got is None, ""
        starts: list[tuple[int, list[int | None]]] = []
        while i < len(text):  # each statement, with the labels before it
            at, labels = i, []
            while m := LABEL.match(text, i):
                labels.append(None if m[2] else self.number(m[1]))
                i = skip(text, m.end())
            starts.append((at, labels))
            i = skip(text, self.statement(text, i, False)[0]) if i < len(text) else i
        named = {v for _, labels in starts for v in labels}
        for at, labels in starts:
            if got is None:
                self.statement(text, at, True)
                continue
            taken = taken or got in labels or (got not in named and None in labels)
            if taken:
                _, ended = self.statement(text, at, True)
                if ended:
                    return "" if ended == "break" else ended
        return ""

    def take(self, text: str) -> None:
        """Note the numbers and calls of an expression."""
        parts = split_top(text, "?")
        if (
            len(parts) == 2
            and (got := self.number(parts[0].split("=")[-1])) is not None
        ):
            sides = split_top(parts[1], ":")
            if len(sides) == 2:
                text = parts[0] + " " + sides[0 if got else 1]
        known = self.src.numbers[self.f.file]
        values = [int(n, 0) for n in re.findall(rf"\b({NUMBER})[uU]?\b", text)]
        values += [known[w] for w in set(WORD.findall(text)) if w in known]
        for v in values:
            self.tokens |= {("n", v & 0xFFFF), ("n", v >> 16 & 0xFFFF)} - {("n", 0)}
            if 0x80 <= v < 0x100:
                self.tokens.add(("n", v | 0xFF00))
        for m in re.finditer(r"\b(\w+)\s*\(", text):
            f = self.src.callee(self.f.file, self.passed.get(m[1], m[1]))
            if f is None:
                continue
            if f.tags:
                self.calls |= dict.fromkeys(f.tags, f.name)
                self.tokens |= {("call", t) for t in f.tags}
            if f.inline and f.name not in self.active:
                args = split_top(text[m.end() : close_of(text, m.end() - 1)], ",")
                given = [self.number(a) for a in args]
                self.passed |= {
                    p: a.strip()
                    for p, a in zip(f.params, args, strict=False)
                    if a.strip() in self.src.named
                }
                names = {
                    p: g for p, g in zip(f.params, given, strict=False) if g is not None
                }
                self.run(f, names)


# -- the check ------------------------------------------------------------
class Verdict(NamedTuple):
    kind: str  # as in the docstring above
    table: Table
    slot: int
    where: Function | None
    why: str
    within: tuple[tuple[int, int], ...] = ()  # the outer index and its value

    @property
    def value(self) -> int:
        return self.slot * self.table.step + self.table.first


def likeness(weight: Mapping[tuple[str, int], float], a: Tokens, b: Tokens) -> float:
    total = sum(weight.get(t, 0.0) for t in a) + sum(weight.get(t, 0.0) for t in b)
    return 2 * sum(weight.get(t, 0.0) for t in a & b) / total if total else 0.0


def check_table(
    rom: bytes,
    table: Table,
    f: Function,
    index: int | str,
    src: Source,
    code: Mapping[int, Tokens],
    within: Mapping[int, int],
) -> list[Verdict]:
    """Each slot of the table against what f does for the slot's index."""
    slots = [(k, t) for k, t in enumerate(table.targets) if t is not None]
    arms = {
        k: Arm(src, f, index, k * table.step + table.first, within) for k, _ in slots
    }
    if len({tuple(a.did) for a in arms.values()}) < 2:
        return []
    count = Counter(tok for c in code.values() for tok in c)
    weight = {k: math.log(len(code) / n) for k, n in count.items() if n < len(code)}
    shared = frozenset.intersection(*(frozenset(a.tokens) for a in arms.values()))
    did = {k: frozenset(a.tokens) - shared for k, a in arms.items()}
    score = {(k, x): likeness(weight, did[k], c) for k in arms for x, c in code.items()}
    ends = {x: only_jumps_to(rom, x) for x in code}
    always = set.intersection(*(set(a.did) for a in arms.values()))
    out = []
    for k, t in slots:
        called = {a: n for a, n in arms[k].calls.items() if ("call", a) in did[k]}
        others = [
            x
            for x in code
            if x != t and ends[x] != ends[t] and {x, ends[x]} & called.keys()
        ]
        if any(f"sor1_outside_slice(0x{t:06X}u)" in d for d in arms[k].did):
            out.append(Verdict("open", table, k, f, "the target is not lifted"))
            continue
        others = [x for x in others if not code[t] & {("call", x), ("call", ends[x])}]
        best = score[k, t]
        rival = max((score[k, x] for x in code if x != t), default=0.0)
        next_arm = max((score[j, t] for j, x in slots if x != t), default=0.0)
        if hit := {t, ends[t]} & called.keys():
            if others:
                why = "also calls " + ", ".join(f"${x:06X}" for x in others)
                out.append(Verdict("hand", table, k, f, why))
                continue
            a = hit.pop()
            via = "" if a == t else f", where ${t:06X} jumps"
            out.append(
                Verdict("call", table, k, f, f"calls {called[a]} (${a:06X}{via})")
            )
            continue
        rest = [d for d in arms[k].did if d not in always]
        idle = not any(re.search(r"\(|=", d) for d in rest)
        if rom[ends[t] : ends[t] + 2] == b"\x4e\x75" and idle:
            out.append(Verdict("nothing", table, k, f, "neither does anything"))
            continue
        if (
            not rest
            and all(runs_into(rom, x, t) for x in code)
            and all(
                len(a.did) > len(arms[k].did)
                for j, a in arms.items()
                if table.targets[j] != t
            )
        ):
            why = "only the code that the other states also run"
            out.append(Verdict("common", table, k, f, why))
            continue
        figures = f"{best:.2f}, next target {rival:.2f}, next arm {next_arm:.2f}"
        kind = "hand"
        if others:
            kind = "mismatch"
            figures = "calls " + ", ".join(f"${x:06X}" for x in others)
        elif best >= LEAST and best - max(rival, next_arm) >= MARGIN:
            kind = "inline"
        elif rival >= LEAST and rival - best >= MARGIN:
            kind = "unlike"
            like = max(code, key=lambda x: score[k, x])
            figures = f"like ${like:06X}: " + figures
        out.append(Verdict(kind, table, k, f, figures))
    left = {v.table.targets[v.slot] for v in out if v.kind not in GOOD}
    if len(left) == 1 and len(code) > 1 and all(v.kind != "mismatch" for v in out):
        for n, v in enumerate(out):
            own = v.table.targets[v.slot]
            if own not in left or own is None or v.kind in GOOD:
                continue
            both = len(code[own] & arms[v.slot].tokens)
            if both and both >= 0.7 * len(code[own]):
                why = (
                    f"every other target has its arm; {both} of its "
                    f"{len(code[own])} numbers and calls"
                )
                out[n] = v._replace(kind="rest", why=why)
    return out


class Judge:
    """The tables against the C that lifts the code that names them."""

    def __init__(
        self,
        rom: bytes,
        tables: Sequence[Table],
        src: Source,
        own: Mapping[int, set[int]],
    ) -> None:
        self.rom, self.tables, self.src, self.own = rom, tables, src, own
        self.routines = {t for f in src.functions for t in f.tags}
        self.nested: dict[int, set[int]] = defaultdict(set)
        for table in tables:
            self.nested[table.reader] |= {t for t in table.targets if t is not None}

    def outer(self, table: Table) -> list[tuple[Table, int, int]]:
        """The slots of other tables whose code gets to the one that names this."""
        return [
            (t, k, target)
            for t in self.tables
            if t.where is not None and t.where != table.where and t.where < OTHER
            for k, target in enumerate(t.targets)
            if target is not None and runs_into(self.rom, target, table.reader)
        ]

    def places(self, table: Table) -> Iterator[tuple[list[Function], dict[int, int]]]:
        """Where the table's switch may be, the best place first: in the arm of
        an outer table's slot, or in the routine that begins nearest before
        the code that names the table."""
        for t, k, _ in self.outer(table) if table.where is not None else []:
            tops = [
                f for f in self.src.functions if f.tags & self.own.get(t.reader, set())
            ]
            yield tops, {t.where or 0: k * t.step + t.first}
        holders = self.own.get(table.reader, set())
        for h in sorted(
            holders, key=lambda h: (h > table.reader, abs(table.reader - h))
        ):
            yield self.src.closure({h}), {}
        near = {t for t in self.routines if self.own.get(t, set()) & holders}
        yield self.src.closure(near), {}

    def table(self, table: Table) -> list[Verdict]:
        """The verdicts by the function that agrees best with the table; a
        function that does not agree with half of it confirms nothing."""
        targets = {t for t in table.targets if t is not None}
        code = {
            t: code_tokens(self.rom, t, self.routines, self.nested) for t in targets
        }
        best: list[Verdict] = []
        rank = (-1000, 0, False)
        holders = self.own.get(table.reader, set())
        for functions, within in self.places(table):
            for f in functions:
                names = set(re.findall(r"\bswitch \((\w+)\)", f.body))
                names |= set(re.findall(r"\b([a-z]\w*) [=<>!]=? ", f.body))
                keys: list[int | str] = (
                    [*names] if table.where is None else [table.where]
                )
                for key in sorted(keys, key=str):
                    got = check_table(self.rom, table, f, key, self.src, code, within)
                    good = sum(v.kind in GOOD for v in got)
                    bad = sum(v.kind in ("mismatch", "unlike") for v in got)
                    now = (good - bad, good, "switch (" in f.body)
                    if got and now > rank:
                        rank = now
                        best = [v._replace(within=tuple(within.items())) for v in got]
            if best and rank[1] >= 0.5 * len(best):
                return best
        if not any(f.tags & holders for f in self.src.functions):
            return self.all_as(
                table, "open", "the code that names the table is not lifted"
            )
        if not best:
            return self.all_as(table, "hand", "no switch found")
        return [v if v.kind == "mismatch" else v._replace(kind="hand") for v in best]

    def all_as(self, table: Table, kind: str, why: str) -> list[Verdict]:
        return [
            Verdict(kind, table, k, None, why)
            for k, t in enumerate(table.targets)
            if t is not None
        ]


MARK = "checked by tools/decomp/sor1_case_rows.py: "
NAMED = re.compile(
    r"\t\$(\w{6})\tindex switch at the jump \$(\w{6}): table \$(\w{6})"
    r".*\t(read by hand.*)?"
)


def row(verdicts: Sequence[Verdict]) -> str:
    """The ledger row of one table's slots for one target."""
    v = verdicts[0]
    assert v.where is not None
    slots = ", ".join(f"{x.slot} (index {x.value:#x})" for x in verdicts)
    within = "".join(f" in the arm of {n:#x} at +${at:X}" for at, n in v.within)
    how = (
        f"index switch at the jump ${v.table.site:06X}: "
        f"table ${v.table.base:06X}, slot {slots}"
    )
    evidence = (
        f"{MARK}the arm of that index in {v.where.name}{within}: {v.kind}, {v.why}"
    )
    target = f"${v.table.targets[v.slot]:06X}"
    return "\t".join(
        (v.where.file, v.where.name, "-", target, how, "has-case", evidence)
    )


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    ap.add_argument("manifest", type=Path)
    ap.add_argument("rom", type=Path)
    ap.add_argument("gate", type=Path, help="the output of verify_coverage static")
    ap.add_argument("--source", type=Path, default=Path("src/sor1/game"))
    ap.add_argument(
        "--ledger", type=Path, help="the sites TSV: replace this script's rows in it"
    )
    args = ap.parse_args(argv)
    rom = args.rom.read_bytes()
    routines: list[dict[str, Any]] = json.loads(args.manifest.read_text())["routines"]
    want = {
        (int(m[1], 16), int(m[2], 16)) for m in FAILURE.finditer(args.gate.read_text())
    }
    ledger = args.ledger.read_text().splitlines() if args.ledger else []
    named = [m for line in ledger if (m := NAMED.search(line))]
    want |= {(int(m[2], 16), int(m[1], 16)) for m in named}
    read = {(int(m[2], 16), int(m[3], 16), int(m[1], 16)): m[4] for m in named if m[4]}
    starts = {pc for r in routines for pc in routine_insns(r)}
    tables = find_tables(rom, starts, {site for site, _ in want})
    judge = Judge(rom, tables, Source(args.source), owners(routines))
    by_pair: dict[tuple[int, int], list[Verdict]] = defaultdict(list)
    for table in tables:
        if not any((table.site, t) in want for t in table.targets if t is not None):
            continue
        for v in judge.table(table):
            t = table.targets[v.slot]
            if t is None or (table.site, t) not in want:
                continue
            by_hand = read.get((table.site, table.base, t))
            if by_hand and (v.kind != "mismatch" or v.why in by_hand):
                v = v._replace(kind="read")
            by_pair[table.site, t].append(v)
    tally: Counter[str] = Counter()
    rows: list[str] = []
    for site, t in sorted(want):
        got = by_pair[site, t]
        kinds = {v.kind for v in got}
        worst = next(
            (k for k in ("mismatch", "unlike", "hand", "open") if k in kinds), ""
        )
        kind = worst or ("read" if kinds == {"read"} else "confirmed")
        kind = kind if got else "no table"
        tally[kind] += 1
        if kind in ("confirmed", "read"):
            groups: dict[tuple[int, str], list[Verdict]] = defaultdict(list)
            for v in (v for v in got if v.kind != "read"):
                groups[v.table.base, v.where.name if v.where else ""].append(v)
            rows += [row(g) for g in groups.values()]
            continue
        print(f"{kind}\t${site:06X}\t${t:06X}")
        for v in got:
            where = f"{v.where.file} {v.where.name}" if v.where else "-"
            print(
                f"\t{v.kind}: table ${v.table.base:06X} slot {v.slot} "
                f"index {v.value:#x}, {where}: {v.why}"
            )
    if args.ledger:
        kept = [line for line in ledger if MARK not in line]
        args.ledger.write_text("\n".join([*kept, *rows]) + "\n")
    print(", ".join(f"{n} {k}" for k, n in sorted(tally.items())))
    return int(any(tally[k] for k in ("mismatch", "unlike", "hand")))


if __name__ == "__main__":
    raise SystemExit(main())
