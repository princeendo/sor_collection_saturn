"""Coverage checks against a routine manifest (M2.2a, master plan §5.2).

``static``: accounts for every entry in ``<game>_manifest.json`` (the
M2.2c-coverage rule, D-119/D-120). A C file in ``src/<game>/game/`` (and
``src/<game>/sound/``, the native sound driver, M2.3-audio) names
the entries it implements with tags, each at the start of a comment's line or
after another tag:

    /* @routine $00B4CC */     a lifted routine
    /* @inside $00B4E2 */      an entry lifted inside a tagged routine
    /* @stub $001A4E vblank */ a routine replaced by Saturn hardware code

Each entry falls in the first bucket that holds it:

- ``lifted``: an ``@routine`` or ``@inside`` tag;
- ``stub``: an ``@stub`` tag;
- ``sound``: (untagged) at or above ``--sound-base`` (*SoR2*: the 68000 sound
  driver at ``$040000``), deferred to M2.3-audio (SoR1: M3.3-audio);
- ``inner``: only a point inside other code (``sor2_m22b.inner_entries``,
  given the indirect jump targets of the routes' ``.targets`` files: by
  default every ``*.targets`` file next to the manifest) whose holding
  code is lifted, stubbed or a counted inner entry;
- ``not code``, ``unreachable``, ``Japan only``: classes a, b and c of
  the never-run triage TSV (``--triage``; *SoR2* default
  ``research/m2.2c-never-ran-triage.tsv``): recorded, not lifted;
- ``open``: none of these. Each open entry is listed by name, with its
  triage class when the TSV has one (e: reachable gameplay; f: reached
  only from another listed entry). A class e or f entry is open until
  lifted, even when it is inner.

*SoR3* (M4.2) has three editions, and a manifest is judged in its own addresses:

    /* @routine JP $010BCA */  as above, an address of Japan's cartridge

A ``$`` tag is the USA's and Europe's, which have one program. In Japan's manifest it
also counts for the partner (``--map``, by default the lift queue) when both have the
same code (classes ``same``, ``moved``, ``tables``). Where Japan's code differs
(``constants``, ``changed``) the C needs a ``JP`` tag beside the other, so the count is
not complete before Japan's way is written. The same holds for the entries of the map's
column ``joined``: further ways into that row's routine. Triage rows of Japan begin with
``JP $``.

Prints the count in each bucket (they sum to the manifest's entries),
tags naming no manifest entry, and ``@routine`` tags in more than one
place. Exits 1 on any open entry or duplicate ``@routine`` tag, or on
any sound entry without ``--defer-sound``, unless ``--allow-unported``.

Gameplay ownership (V12; *SoR2* defaults, skipped for a game with neither
file). Each failure is listed and exits 1, whatever ``--allow-unported``:

- (b) a tag naming no manifest entry that the tags allowlist
  (``--tags-allow``, a TSV of address and reason; *SoR2*
  ``research/m2.2c-tags-outside-manifest.tsv``, *SoR1*
  ``research/m3.2b-tags-outside-manifest.tsv``) does not list with a
  reason, or an allowlist row whose address is no longer such a tag;
- (c) a ``<game>_outside_slice(`` call in ``src/<game>/game/*.c`` with no
  row in the sites ledger (``--sites``; *SoR2*
  ``research/m2.2c-outside-slice-sites.tsv``), or a ledger row whose call
  no longer exists. A call is keyed by file, enclosing function and the
  argument's text (spaces squeezed; ``#2`` and on for a repeat in one
  function), not by line. A row whose call is ``-`` is evidence for a
  dispatcher with no such call (an ``if`` on an index): its function
  must still exist in its file;
- (d) a ledger row with a class outside ``SITE_CLASSES`` (``to-lift``
  is a reachable target with no case: it fails until lifted), with no
  evidence, or stale: not ``has-case`` while its target has a case arm
  in the row's file, or while its target carries an ``@routine``/
  ``@inside`` tag that the evidence does not name the file of (a target
  lifted as other code but unreachable through this table says where);
- (e) a target of the routes' ``*.targets`` whose jump site lies in a
  routine with an ``@routine`` tag (its dispatcher), with none of: a
  ``case 0x…u`` arm or an ``== 0x…u`` test of it in a dispatcher file,
  an ``@routine``/``@inside`` tag of it in a dispatcher file (the arm is
  lifted there), or a ``has-case`` ledger row for it in a dispatcher file
  (a switch on an index rather than on the address), or in another file
  when the row's ``how_reached`` says ``jump $`` and the site: the callers
  of a shared jump each hold their own switch. With ``--rom``, a
  ``JSR`` or ``JMP (d16,PC)`` is left out: it has one fixed target; and so is
  the VBlank handler, which an interrupt puts right after a jump in the trace.

``dynamic``: every program counter the host reference executed (``run_mdrt
--pc-cover`` or ``--pc-first`` files) must be an instruction start in the
manifest, because a miss shows the static enumeration lost an indirect
target. Prints executed and missed counts, the routines that ran and those
found only statically (entry never executed), by how they were found;
exits 1 on any miss.

    ./invenv.sh python -m tools.decomp.verify_coverage static MANIFEST [--src DIR]
        [--targets FILE] [--triage TSV] [--sound-base HEX] [--defer-sound]
        [--sites TSV] [--tags-allow TSV] [--rom ROM] [--japan] [--map TSV]
    ./invenv.sh python -m tools.decomp.verify_coverage dynamic MANIFEST COVER... \
        [--json OUT]
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from collections import Counter
from collections.abc import Iterable, Mapping, Sequence
from pathlib import Path
from typing import Any, NamedTuple

from tools.decomp.batches import routine_insns
from tools.decomp.sor2_m22b import dispatch_targets, inner_entries, owners, read_targets

REPO = Path(__file__).resolve().parents[2]
FIXED_JUMPS = (b"\x4e\xba", b"\x4e\xfa")  # JSR, JMP (d16,PC): no table
TAG = re.compile(r"@(routine|inside|stub) (JP )?\$([0-9A-Fa-f]{6})\b")
BAD_TAG = re.compile(
    r"@(?:routine|inside|stub)(?! (?:JP )?\$[0-9A-Fa-f]{6}\b)\s+"
    r"(?:(?:(?i:JP)\s*)?\$(?!X)\w*|(?i:JP\s+)?[0-9A-Fa-f]+\b)"
)
# Never-run triage classes recorded instead of lifted
# (research/m2.2c-never-ran-triage.md).
RECORDED = {"a": "not code", "b": "unreachable", "c": "Japan only"}
BUCKETS = ("lifted", "stub", "sound", "inner", *RECORDED.values(), "open")
# Per-game defaults: the sound driver's first address and the never-run triage.
SOUND_BASES = {"sor1": 0x072000, "sor2": 0x040000, "sor3": 0x1A8000}
SOUND_TASKS = {"sor1": "M3.3-audio", "sor2": "M2.3-audio", "sor3": "M4.3-emulator"}
TRIAGES = {
    "sor1": REPO / "research" / "m3.2a-never-ran-triage.tsv",
    "sor2": REPO / "research" / "m2.2c-never-ran-triage.tsv",
    "sor3": REPO / "research" / "m4.2-never-ran-triage.tsv",
}
# The map from a game's Japanese program to the USA's (columns entry, jp, class), and
# the SHA-256 of the Japanese cartridge. In the classes of SHARED (editions.py) the
# partner's C is Japan's too; in the others Japan's differs and needs its own tag.
MAPS = {"sor3": REPO / "research" / "m4.2-lift-queue.tsv"}
JAPANESE = {"70d40c55c40a1db40be7e5845aaa60a39b123362b8c48a21cec7ebe6f6d1cd60"}
SHARED = ("same", "moved", "tables")
# Per-game defaults: the outside_slice sites ledger and the allowlist of
# tags that name no manifest entry.
SITES = {
    "sor1": REPO / "research" / "m3.2b-outside-slice-sites.tsv",
    "sor2": REPO / "research" / "m2.2c-outside-slice-sites.tsv",
}
TAGS_ALLOW = {
    "sor1": REPO / "research" / "m3.2b-tags-outside-manifest.tsv",
    "sor2": REPO / "research" / "m2.2c-tags-outside-manifest.tsv",
}
# Ledger classes that pass; any other (to-lift: a reachable target with
# no case) fails the check.
SITE_CLASSES = ("has-case", "unreachable", "japan-only", "oob-guard", "deferred-sound")
SITE_COLUMNS = (
    "file",
    "function",
    "call",
    "target",
    "how_reached",
    "class",
    "evidence",
)
LIFTED_KINDS = ("routine", "inside")


def load(path: Path) -> dict[str, Any]:
    data: dict[str, Any] = json.loads(path.read_text())
    return data


def instruction_starts(manifest: dict[str, Any]) -> dict[int, str]:
    """Every instruction start -> the start of the first routine holding it."""
    starts: dict[int, str] = {}
    for r in manifest["routines"]:
        for a, _, lens in r["ranges"]:
            pc = int(a, 16)
            for d in lens:
                starts.setdefault(pc, r["start"])
                pc += 2 * int(d)
    return starts


def read_cover(paths: Iterable[Path]) -> dict[int, int]:
    """PC -> first frame (0 when the file has no frame: --pc-cover)."""
    pcs: dict[int, int] = {}
    for path in paths:
        for line in path.read_text().splitlines():
            f = line.split()
            if not f:
                continue
            pc, frame = int(f[0], 16), int(f[1]) if len(f) > 1 else 0
            if path.name.endswith(".cover"):
                frame = 0
            pcs[pc] = min(pcs.get(pc, frame), frame) if pc in pcs else frame
    return pcs


def scan_tags(
    dirs: Sequence[Path], japan: bool = False
) -> dict[int, list[tuple[str, str]]]:
    """Address -> every (kind, file) that tags it; with ``japan`` the ``JP $`` tags. A
    tag begins a line of a comment: one in a string or in a sentence lifts nothing."""
    tags: dict[int, list[tuple[str, str]]] = {}
    for d in dirs:
        if not d.exists():
            continue
        for f in sorted(d.rglob("*.[ch]")):
            lines = [
                line.lstrip("/* \t")
                for c in C_TOKEN.findall(f.read_text(errors="replace"))
                if c.startswith("/")
                for line in c.splitlines()
            ]
            for line in lines:
                if bad := BAD_TAG.search(line):
                    raise SystemExit(f"{f}: malformed tag: {bad.group(0)}")
                at = 0
                while m := TAG.match(line, at):  # further tags follow the first
                    at = len(line) - len(line[m.end() :].lstrip(",; "))
                    if bool(m.group(2)) == japan:
                        tags.setdefault(int(m.group(3), 16), []).append(
                            (m.group(1), str(f))
                        )
    return tags


def read_triage(path: Path, japan: bool = False) -> dict[int, str]:
    """Entry -> class (a-f) from a never-run triage TSV (columns entry, class, ...);
    with ``japan`` the entries written ``JP $......``."""
    out: dict[int, str] = {}
    for line in path.read_text().splitlines()[1:]:
        f = line.split("\t")
        entry = f[0].strip()
        if len(f) >= 2 and entry and entry.startswith("JP ") == japan:
            out[int(entry.removeprefix("JP ").lstrip("$"), 16)] = f[1].strip()
    return out


def carried(
    rows: Iterable[Mapping[str, str]],
    usa: Mapping[int, Sequence[tuple[str, str]]],
    own: Mapping[int, Sequence[tuple[str, str]]],
) -> tuple[dict[int, list[tuple[str, str]]], dict[int, int]]:
    """Japan's tags: its own, and at a shared routine's address in Japan the USA's.
    Second: Japan's address -> the USA's, where that is tagged but Japan's code
    differs and has no tag."""
    tags = {e: list(ts) for e, ts in own.items()}
    differ: dict[int, int] = {}
    for r in rows:
        x = hex_target(r["entry"])
        if x is None or x not in usa:
            continue
        joined = r.get("joined", "-").split(", ")  # Japan's further ways into it
        names = [r["jp"], *(j.removeprefix("JP ") for j in joined if j[:2] == "JP")]
        for y in filter(None, map(hex_target, names)):
            if y in own:
                continue
            if r["class"] in SHARED:
                tags[y] = list(usa[x])
            else:
                differ[y] = x
    return tags, differ


C_TOKEN = re.compile(
    r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S
)


def blank_c(text: str) -> str:
    """``text`` with comments and string and character literals replaced
    by spaces (newlines kept), so offsets and lines still match."""
    return C_TOKEN.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)


def c_functions(code: str) -> list[tuple[str, int, int]]:
    """(name, body start, body end) of each function defined in ``code``
    (already ``blank_c``): a top-level brace whose header (the text since
    the last top-level ``;`` or ``}``, preprocessor lines dropped) has a
    parenthesis and no ``=`` before it."""
    out: list[tuple[str, int, int]] = []
    depth, head, open_at, name = 0, 0, 0, ""
    for i, ch in enumerate(code):
        if ch == "{":
            if depth == 0:
                lines = code[head:i].splitlines()
                header = "\n".join(
                    ln for ln in lines if not ln.lstrip().startswith("#")
                )
                m = re.search(r"(\w+)\s*\(", header)
                name = m.group(1) if m and "=" not in header[: m.start()] else ""
                open_at = i
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                if name:
                    out.append((name, open_at, i))
                head = i + 1
        elif ch == ";" and depth == 0:
            head = i + 1
    return out


class Site(NamedTuple):
    """An outside_slice call: file name, enclosing function, argument text
    (``#n`` added for the n-th same call in one function) and its line."""

    file: str
    function: str
    call: str
    line: int


def outside_slice_sites(dirs: Sequence[Path], game: str) -> list[Site]:
    """Every ``<game>_outside_slice(`` call in the ``.c`` files of ``dirs``."""
    call = re.compile(rf"\b{re.escape(game)}_outside_slice\s*\(")
    out: list[Site] = []
    for d in dirs:
        if not d.exists():
            continue
        for f in sorted(d.rglob("*.c")):
            code = blank_c(f.read_text(errors="replace"))
            funcs = c_functions(code)
            seen: Counter[tuple[str, str]] = Counter()
            for m in call.finditer(code):
                depth, j = 1, m.end()
                while j < len(code) and depth:
                    depth += {"(": 1, ")": -1}.get(code[j], 0)
                    j += 1
                arg = " ".join(code[m.end() : j - 1].split())
                fn = next((n for n, a, b in funcs if a < m.start() < b), "")
                if not fn:
                    continue  # a declaration, not a call
                seen[(fn, arg)] += 1
                n = seen[(fn, arg)]
                line = code.count("\n", 0, m.start()) + 1
                out.append(Site(f.name, fn, arg if n == 1 else f"{arg}#{n}", line))
    return out


def read_tsv(path: Path) -> list[dict[str, str]]:
    """Rows of a TSV with a header line, as dicts; blank and ``#`` lines
    skipped."""
    text = path.read_text().splitlines()
    lines = [ln for ln in text if ln.strip() and not ln.startswith("#")]
    if not lines:
        return []
    head = lines[0].split("\t")
    return [
        dict(zip(head, (c.strip() for c in ln.split("\t")), strict=False))
        for ln in lines[1:]
    ]


def hex_target(text: str) -> int | None:
    """A ledger target ``$XXXXXX`` (up to 6 digits) as a number, else None."""
    m = re.fullmatch(r"\$?([0-9A-Fa-f]{1,6})", text.strip())
    return int(m.group(1), 16) if m else None


def check_tags(stray: Sequence[int], allow: Path) -> list[str]:
    """(b): each stray tag needs an allowlist row with a reason; each row
    a stray tag."""
    rows = {}
    bad: list[str] = []
    for r in read_tsv(allow):
        a = hex_target(r.get("address", ""))
        if a is None:
            bad.append(f"tags allowlist: bad address {r.get('address', '')!r}")
            continue
        rows[a] = r.get("reason", "")
    for t in stray:
        if t not in rows:
            bad.append(
                f"stray tag ${t:06X}: names no manifest entry "
                f"and is not in {allow.name}"
            )
        elif not rows[t]:
            bad.append(f"stray tag ${t:06X}: no reason in {allow.name}")
    for a in sorted(set(rows) - set(stray)):
        bad.append(
            f"tags allowlist ${a:06X}: no longer a tag outside the manifest "
            "(drop the row)"
        )
    return bad


def check_sites(
    sites: Sequence[Site],
    ledger: Sequence[dict[str, str]],
    tags: Mapping[int, Sequence[tuple[str, str]]],
    files: Mapping[str, str],
) -> list[str]:
    """(c) and (d): calls against ledger rows, and each row's class and
    evidence. ``files``: each source file's name -> its ``blank_c`` text.
    A row that is not has-case is stale when its target now has a case
    in the row's file, or is lifted while the evidence names none of the
    files whose tag lifts it (a target lifted as another state's code but
    unreachable through this table says where it is)."""
    bad: list[str] = []
    keys = {(s.file, s.function, s.call) for s in sites}
    rowed = {
        (r.get("file", ""), r.get("function", ""), r.get("call", "")) for r in ledger
    }
    for s in sites:
        if (s.file, s.function, s.call) not in rowed:
            bad.append(
                f"outside_slice call with no ledger row: {s.file}:{s.line} "
                f"in {s.function}({s.call})"
            )
    for file, fn, arg in sorted(rowed - keys):
        if arg == "-":  # a dispatcher with no outside_slice call: it must exist
            if file in files and any(n == fn for n, _, _ in c_functions(files[file])):
                continue
            bad.append(f"ledger row for a function that no longer exists: {file} {fn}")
            continue
        bad.append(
            f"ledger row for a call that no longer exists: {file} in {fn}({arg})"
        )
    for r in ledger:
        file, cls = r.get("file", ""), r.get("class", "")
        where = (
            f"{file} {r.get('function', '')}({r.get('call', '')}) "
            f"target {r.get('target', '')}"
        )
        if cls == "to-lift":
            bad.append(f"to-lift (reachable, no case): {where}")
        elif cls not in SITE_CLASSES:
            allowed = ", ".join(SITE_CLASSES)
            bad.append(f"ledger class {cls!r} not one of {allowed}: {where}")
        if not r.get("evidence", ""):
            bad.append(f"ledger row with no evidence: {where}")
        t = hex_target(r.get("target", ""))
        if t is None or cls == "has-case":
            continue
        homes = sorted({Path(f).name for k, f in tags.get(t, ()) if k in LIFTED_KINDS})
        if homes and not any(h in r.get("evidence", "") for h in homes):
            bad.append(
                f"stale ledger row: target ${t:06X} is lifted ({', '.join(homes)}) "
                f"but the row is {cls} and its evidence names no such file: {where}"
            )
        if file in files and case_arm(t).search(files[file]):
            bad.append(
                f"stale ledger row: target ${t:06X} has a case in {file} "
                f"but the row is {cls}: {where}"
            )
    return bad


def case_arm(t: int) -> re.Pattern[str]:
    """A ``case 0x…u:`` arm or an ``== 0x…u`` test of address ``t``."""
    lit = rf"0[xX]0*{t:X}[uU]?\b"
    return re.compile(rf"\bcase\s+{lit}\s*:|==\s*{lit}|{lit}\s*==", re.I)


def check_dispatch(
    routines: Sequence[dict[str, Any]],
    pairs: Iterable[tuple[int, int]],
    tags: Mapping[int, Sequence[tuple[str, str]]],
    ledger: Sequence[dict[str, str]],
) -> list[str]:
    """(e): each route target of a lifted dispatcher's jump has a case."""
    own = owners(routines)
    by_site: dict[int, set[int]] = {}
    for t, s in pairs:
        by_site.setdefault(s, set()).add(t)
    cased: set[tuple[str | int, int]] = set()  # (file or jump site, target)
    for r in ledger:
        a = hex_target(r.get("target", ""))
        if r.get("class") == "has-case" and a is not None:
            cased.add((r.get("file", ""), a))
            for site in re.findall(r"jump \$([0-9A-F]{6})", r.get("how_reached", "")):
                cased.add((int(site, 16), a))
    texts: dict[str, str] = {}
    bad: list[str] = []
    for site in sorted(by_site):
        holders = own.get(site, set())
        files = sorted(
            {f for h in holders for k, f in tags.get(h, ()) if k == "routine"}
        )
        if not files:
            continue  # the dispatcher is not lifted
        for f in files:
            if f not in texts:
                texts[f] = blank_c(Path(f).read_text(errors="replace"))
        for t in sorted(by_site[site]):
            arm = case_arm(t)
            if any(arm.search(texts[f]) for f in files):
                continue
            if any(k in LIFTED_KINDS and f in files for k, f in tags.get(t, ())):
                continue
            if (site, t) in cased or any((Path(f).name, t) in cased for f in files):
                continue
            names = ", ".join(Path(f).name for f in files)
            bad.append(
                f"jump ${site:06X} target ${t:06X}: no case in {names} "
                "and no has-case ledger row"
            )
    return bad


def classify(
    manifest: dict[str, Any],
    tags: Mapping[int, Sequence[tuple[str, str]]],
    inner: set[int],
    triage: Mapping[int, str],
    sound_base: int | None,
) -> dict[int, str]:
    """Each manifest entry -> its bucket (``BUCKETS``): the first that holds it.

    An inner entry counts only when another entry whose code holds it is
    lifted, stubbed or itself a counted inner entry. A triage class e or f
    entry (reachable gameplay) stays open until it is lifted, even when
    it is inner: the code around it does not run it."""
    entries = [int(r["start"], 16) for r in manifest["routines"]]
    holders: dict[int, set[int]] = {}
    for r in manifest["routines"]:
        start = int(r["start"], 16)
        for pc in routine_insns(r):
            holders.setdefault(pc, set()).add(start)
    out: dict[int, str] = {}
    for e in entries:
        kinds = {k for k, _ in tags.get(e, ())}
        if kinds & {"routine", "inside"}:
            out[e] = "lifted"
        elif "stub" in kinds:
            out[e] = "stub"
    credited = set(out)
    candidates = {
        e
        for e in entries
        if e not in out and e in inner and triage.get(e) not in ("e", "f")
    }
    grew = True
    while grew:
        grew = False
        for e in sorted(candidates - credited):
            if (holders.get(e, set()) - {e}) & credited:
                out[e] = "inner"
                credited.add(e)
                grew = True
    for e in entries:
        if e in out:
            continue
        if sound_base is not None and e >= sound_base and triage.get(e, "s") == "s":
            # after the inner rule: a lifted driver routine credits its inner entries
            out[e] = "sound"
        else:
            out[e] = RECORDED.get(triage.get(e, ""), "open")
    return out


def static(args: argparse.Namespace) -> int:
    m = load(args.manifest)
    tags = own = scan_tags(args.src, args.japan)
    differ: dict[int, int] = {}
    if args.japan:
        rows = read_tsv(args.map) if args.map is not None else []
        tags, differ = carried(rows, scan_tags(args.src), own)
    pairs = [p for t in args.targets for p in read_targets(t)]
    inner = inner_entries(m["routines"], dispatch_targets(m["routines"], pairs))
    triage = read_triage(args.triage, args.japan) if args.triage is not None else {}
    buckets = classify(m, tags, inner, triage, args.sound_base)
    counts = Counter(buckets.values())
    total = len(buckets)
    pct = 100.0 * (total - counts["open"] - counts["sound"]) / total if total else 0.0
    print(
        f"{m['game']}{' (Japan)' if args.japan else ''}: {total} entries; "
        + ", ".join(f"{b} {counts[b]}" for b in BUCKETS)
        + f" ({pct:.1f}% accounted for; {len(args.targets)} targets files, "
        f"{len(triage)} triaged)"
    )
    stray = sorted(t for t in tags if t not in buckets)
    if stray:
        print(
            f"tags naming no manifest entry ({len(stray)}): "
            + ", ".join(f"${t:06X}" for t in stray[:20])
            + (" ..." if len(stray) > 20 else "")
        )
    dup = {
        t: fs
        for t, ts in own.items()
        if len(fs := [f for k, f in ts if k == "routine"]) > 1
    }
    for t, fs in sorted(dup.items()):
        print(f"@routine ${t:06X} in more than one place: {', '.join(fs)}")
    opens = sorted(e for e, b in buckets.items() if b == "open")
    if opens:
        print(
            f"open ({len(opens)}): "
            + " ".join(
                f"${e:06X}" + (f"({triage[e]})" if e in triage else "") for e in opens
            )
        )
    if waiting := sorted(e for e in opens if e in differ):
        print(
            f"of these, no JP tag though the USA's is lifted ({len(waiting)}; "
            "Japan's code differs): "
            + " ".join(f"JP ${e:06X}(${differ[e]:06X})" for e in waiting)
        )
    if counts["sound"]:
        print(
            f"sound ({counts['sound']}): deferred to "
            f"{SOUND_TASKS.get(m['game'], 'M2.3-audio')}"
            + ("" if args.defer_sound else " (fails without --defer-sound)")
        )
    bad = bool(opens) or bool(dup) or (counts["sound"] > 0 and not args.defer_sound)
    owned: list[str] = []  # V12 gameplay ownership: fails whatever --allow-unported
    if args.tags_allow is not None:
        owned += check_tags(stray, args.tags_allow)
    if args.sites is not None:
        ledger = read_tsv(args.sites)
        sites = outside_slice_sites(args.src, m["game"])
        files = {
            f.name: blank_c(f.read_text(errors="replace"))
            for d in args.src
            if d.exists()
            for f in sorted(d.rglob("*.c"))
        }
        owned += check_sites(sites, ledger, tags, files)
        jumps = pairs
        if args.rom is not None:
            rom = args.rom.read_bytes()
            if hashlib.sha256(rom).hexdigest() != m["rom_sha256"]:
                raise SystemExit(f"{args.rom} is not the manifest's cartridge")
            # The trace takes the next address as a jump's target, which is the
            # VBlank handler's ($78) when that interrupt comes first.
            vblank = int.from_bytes(rom[0x78:0x7C])
            jumps = [
                (t, s)
                for t, s in jumps
                if rom[s : s + 2] not in FIXED_JUMPS and t != vblank
            ]
        owned += check_dispatch(m["routines"], jumps, tags, ledger)
        n = Counter(r.get("class", "") for r in ledger)
        print(
            f"outside_slice: {len(sites)} calls, {len(ledger)} ledger rows ("
            + ", ".join(f"{c} {k}" for c, k in sorted(n.items()))
            + ")"
        )
    for reason in owned:
        print(f"FAIL {reason}")
    if owned:
        print(f"gameplay ownership: {len(owned)} failures")
    return 1 if owned else 0 if not bad or args.allow_unported else 1


def dynamic(args: argparse.Namespace) -> int:
    m = load(args.manifest)
    starts = instruction_starts(m)
    pcs = read_cover(args.cover)
    missing = sorted(pc for pc in pcs if pc not in starts)
    ran = {
        r["start"] for r in m["routines"] if int(r["start"], 16) in pcs
    }  # its entry ran
    how = {r["start"]: r["how"] for r in m["routines"]}
    ran_how = Counter(how[s] for s in ran)
    static_only = Counter(how[s] for s in how if s not in ran)
    runs: list[list[int]] = []
    for pc in missing:
        if runs and pc - runs[-1][1] <= 16:
            runs[-1][1] = pc
            runs[-1][2] += 1
        else:
            runs.append([pc, pc, 1])
    print(
        f"{len(pcs):,} executed instruction starts; {len(missing)} not in the manifest"
        + (
            f" ({len(runs)} runs: "
            + ", ".join(f"${a:06X}-${b:06X}" for a, b, _ in runs[:10])
            + ")"
            if missing
            else ""
        )
    )
    print(
        f"{len(ran)} of {len(how)} routines ran ({dict(sorted(ran_how.items()))}); "
        f"static only: {dict(sorted(static_only.items()))}"
    )
    if args.json is not None:
        args.json.write_text(
            json.dumps(
                {
                    "executed": len(pcs),
                    "missing": len(missing),
                    "missing_runs": [[f"{a:06X}", f"{b:06X}", n] for a, b, n in runs],
                    "routines": len(how),
                    "routines_ran": len(ran),
                    "ran_by_how": dict(sorted(ran_how.items())),
                    "static_only_by_how": dict(sorted(static_only.items())),
                    "ran": sorted(ran),
                },
                indent=1,
            )
            + "\n"
        )
    return 0 if not missing else 1


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    sub = ap.add_subparsers(dest="cmd", required=True)
    st = sub.add_parser("static")
    st.add_argument("manifest", type=Path)
    st.add_argument("--src", type=Path, action="append", default=None)
    st.add_argument("--allow-unported", action="store_true")
    st.add_argument(
        "--targets",
        type=Path,
        action="append",
        default=None,
        help="a route's indirect jump targets "
        "(default: *.targets next to the manifest)",
    )
    st.add_argument(
        "--triage", type=Path, help="never-run triage TSV (default per game)"
    )
    st.add_argument(
        "--sound-base",
        type=lambda v: int(v.lstrip("$"), 16),
        default=None,
        help="first sound driver address, hex (default per game)",
    )
    st.add_argument(
        "--defer-sound",
        action="store_true",
        help="sound driver entries do not fail the check (M2.3-/M3.3-audio)",
    )
    st.add_argument(
        "--sites",
        type=Path,
        default=None,
        help="outside_slice sites ledger TSV (default per game)",
    )
    st.add_argument(
        "--tags-allow",
        type=Path,
        default=None,
        help="allowlist TSV of tags naming no manifest entry (default per game)",
    )
    st.add_argument(
        "--rom",
        type=Path,
        default=None,
        help="the manifest's cartridge: leaves (d16,PC) jumps out of check (e)",
    )
    st.add_argument(
        "--japan",
        action="store_true",
        help="judge the JP $ tags (default for a Japanese cartridge's manifest)",
    )
    st.add_argument(
        "--map",
        type=Path,
        default=None,
        help="TSV that pairs Japan's routines with the USA's (default per game)",
    )
    dy = sub.add_parser("dynamic")
    dy.add_argument("manifest", type=Path)
    dy.add_argument("cover", type=Path, nargs="+")
    dy.add_argument("--json", type=Path)
    args = ap.parse_args(argv)
    if args.cmd == "static":
        manifest = load(args.manifest)
        game = manifest["game"]
        args.japan |= manifest.get("rom_sha256") in JAPANESE
        if args.map is None and game in MAPS and MAPS[game].is_file():
            args.map = MAPS[game]
        if args.src is None:
            args.src = [
                d
                for d in (REPO / "src" / game / "game", REPO / "src" / game / "sound")
                if d.is_dir()
            ]
        if args.targets is None:
            args.targets = sorted(args.manifest.parent.glob("*.targets"))
        if args.triage is None and game in TRIAGES and TRIAGES[game].is_file():
            args.triage = TRIAGES[game]
        if args.sound_base is None:
            args.sound_base = SOUND_BASES.get(game)
        if args.sites is None and game in SITES and SITES[game].is_file():
            args.sites = SITES[game]
        allow = TAGS_ALLOW.get(game)
        if args.tags_allow is None and allow is not None and allow.is_file():
            args.tags_allow = allow
        return static(args)
    return dynamic(args)


if __name__ == "__main__":
    sys.exit(main())
