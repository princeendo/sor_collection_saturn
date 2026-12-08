"""Coverage checks against a routine manifest (M2.2a, master plan §5.2).

``static``: accounts for every entry in ``<game>_manifest.json`` (the
M2.2c-coverage rule, D-119/D-120). A C file in ``src/<game>/game/`` names
the entries it implements with tags in comments:

    /* @routine $00B4CC */     a lifted routine
    /* @inside $00B4E2 */      an entry lifted inside a tagged routine
    /* @stub $001A4E vblank */ a routine replaced by Saturn hardware code

Each entry falls in the first bucket that holds it:

- ``lifted``: an ``@routine`` or ``@inside`` tag;
- ``stub``: an ``@stub`` tag;
- ``sound``: at or above ``--sound-base`` (*SoR2*: the 68000 sound
  driver at ``$040000``), deferred to M2.3-audio;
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

Prints the count in each bucket (they sum to the manifest's entries),
tags naming no manifest entry, and ``@routine`` tags in more than one
place. Exits 1 on any open entry or duplicate ``@routine`` tag, or on
any sound entry without ``--defer-sound``, unless ``--allow-unported``.

``dynamic``: every program counter the host reference executed (``run_mdrt
--pc-cover`` or ``--pc-first`` files) must be an instruction start in the
manifest, because a miss shows the static enumeration lost an indirect
target. Prints executed and missed counts, the routines that ran and those
found only statically (entry never executed), by how they were found;
exits 1 on any miss.

    ./invenv.sh python -m tools.decomp.verify_coverage static MANIFEST [--src DIR]
        [--targets FILE] [--triage TSV] [--sound-base HEX] [--defer-sound]
    ./invenv.sh python -m tools.decomp.verify_coverage dynamic MANIFEST COVER... [--json OUT]
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from collections.abc import Iterable, Mapping, Sequence
from pathlib import Path
from typing import Any

from tools.decomp.batches import routine_insns
from tools.decomp.sor2_m22b import dispatch_targets, inner_entries, read_targets

REPO = Path(__file__).resolve().parents[2]
TAG = re.compile(r"@(routine|inside|stub)\s+\$?([0-9A-Fa-f]{1,6})\b")
# Never-run triage classes recorded instead of lifted (research/m2.2c-never-ran-triage.md).
RECORDED = {"a": "not code", "b": "unreachable", "c": "Japan only"}
BUCKETS = ("lifted", "stub", "sound", "inner", *RECORDED.values(), "open")
# Per-game defaults: the sound driver's first address and the never-run triage.
SOUND_BASES = {"sor2": 0x040000}
TRIAGES = {"sor2": REPO / "research" / "m2.2c-never-ran-triage.tsv"}


def load(path: Path) -> dict:
    return json.loads(path.read_text())


def instruction_starts(manifest: dict) -> dict[int, str]:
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


def scan_tags(dirs: Sequence[Path]) -> dict[int, list[tuple[str, str]]]:
    """Address -> every (kind, file) that tags it."""
    tags: dict[int, list[tuple[str, str]]] = {}
    for d in dirs:
        if not d.exists():
            continue
        for f in sorted(d.rglob("*.[ch]")):
            for m in TAG.finditer(f.read_text(errors="replace")):
                tags.setdefault(int(m.group(2), 16), []).append((m.group(1), str(f)))
    return tags


def read_triage(path: Path) -> dict[int, str]:
    """Entry -> class (a-f) from a never-run triage TSV (columns entry, class, ...)."""
    out: dict[int, str] = {}
    for line in path.read_text().splitlines()[1:]:
        f = line.split("\t")
        if len(f) >= 2 and f[0].strip():
            out[int(f[0].strip().lstrip("$"), 16)] = f[1].strip()
    return out


def classify(manifest: dict[str, Any], tags: Mapping[int, Sequence[tuple[str, str]]], inner: set[int],
             triage: Mapping[int, str], sound_base: int | None) -> dict[int, str]:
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
        elif sound_base is not None and e >= sound_base:
            out[e] = "sound"
    credited = set(out)
    candidates = {e for e in entries if e not in out and e in inner
                  and triage.get(e) not in ("e", "f")}
    grew = True
    while grew:
        grew = False
        for e in sorted(candidates - credited):
            if (holders.get(e, set()) - {e}) & credited:
                out[e] = "inner"
                credited.add(e)
                grew = True
    for e in entries:
        if e not in out:
            out[e] = RECORDED.get(triage.get(e, ""), "open")
    return out


def static(args: argparse.Namespace) -> int:
    m = load(args.manifest)
    tags = scan_tags(args.src)
    pairs = [p for t in args.targets for p in read_targets(t)]
    inner = inner_entries(m["routines"], dispatch_targets(m["routines"], pairs))
    triage = read_triage(args.triage) if args.triage is not None else {}
    buckets = classify(m, tags, inner, triage, args.sound_base)
    counts = Counter(buckets.values())
    total = len(buckets)
    pct = 100.0 * (total - counts["open"] - counts["sound"]) / total if total else 0.0
    print(f"{m['game']}: {total} entries; " + ", ".join(f"{b} {counts[b]}" for b in BUCKETS)
          + f" ({pct:.1f}% accounted for; {len(args.targets)} targets files, "
          f"{len(triage)} triaged)")
    stray = sorted(t for t in tags if t not in buckets)
    if stray:
        print(f"tags naming no manifest entry ({len(stray)}): "
              + ", ".join(f"${t:06X}" for t in stray[:20]) + (" ..." if len(stray) > 20 else ""))
    dup = {t: fs for t, ts in tags.items() if len(fs := [f for k, f in ts if k == "routine"]) > 1}
    for t, fs in sorted(dup.items()):
        print(f"@routine ${t:06X} in more than one place: {', '.join(fs)}")
    opens = sorted(e for e, b in buckets.items() if b == "open")
    if opens:
        print(f"open ({len(opens)}): " + " ".join(
            f"${e:06X}" + (f"({triage[e]})" if e in triage else "") for e in opens))
    if counts["sound"]:
        print(f"sound ({counts['sound']}): deferred to M2.3-audio"
              + ("" if args.defer_sound else " (fails without --defer-sound)"))
    bad = bool(opens) or bool(dup) or (counts["sound"] > 0 and not args.defer_sound)
    return 0 if not bad or args.allow_unported else 1


def dynamic(args: argparse.Namespace) -> int:
    m = load(args.manifest)
    starts = instruction_starts(m)
    pcs = read_cover(args.cover)
    missing = sorted(pc for pc in pcs if pc not in starts)
    ran = {r["start"] for r in m["routines"] if int(r["start"], 16) in pcs}  # its entry ran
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
    print(f"{len(pcs):,} executed instruction starts; {len(missing)} not in the manifest"
          + (f" ({len(runs)} runs: " + ", ".join(f"${a:06X}-${b:06X}" for a, b, _ in runs[:10]) + ")"
             if missing else ""))
    print(f"{len(ran)} of {len(how)} routines ran ({dict(sorted(ran_how.items()))}); "
          f"static only: {dict(sorted(static_only.items()))}")
    if args.json is not None:
        args.json.write_text(json.dumps({
            "executed": len(pcs),
            "missing": len(missing),
            "missing_runs": [[f"{a:06X}", f"{b:06X}", n] for a, b, n in runs],
            "routines": len(how),
            "routines_ran": len(ran),
            "ran_by_how": dict(sorted(ran_how.items())),
            "static_only_by_how": dict(sorted(static_only.items())),
            "ran": sorted(ran),
        }, indent=1) + "\n")
    return 0 if not missing else 1


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    st = sub.add_parser("static")
    st.add_argument("manifest", type=Path)
    st.add_argument("--src", type=Path, action="append", default=None)
    st.add_argument("--allow-unported", action="store_true")
    st.add_argument("--targets", type=Path, action="append", default=None,
                    help="a route's indirect jump targets (default: *.targets next to the manifest)")
    st.add_argument("--triage", type=Path, help="never-run triage TSV (default per game)")
    st.add_argument("--sound-base", type=lambda v: int(v.lstrip("$"), 16), default=None,
                    help="first sound driver address, hex (default per game)")
    st.add_argument("--defer-sound", action="store_true",
                    help="sound driver entries do not fail the check (M2.3-audio owns them)")
    dy = sub.add_parser("dynamic")
    dy.add_argument("manifest", type=Path)
    dy.add_argument("cover", type=Path, nargs="+")
    dy.add_argument("--json", type=Path)
    args = ap.parse_args(argv)
    if args.cmd == "static":
        game = load(args.manifest)["game"]
        if args.src is None:
            args.src = [REPO / "src" / game / "game"]
        if args.targets is None:
            args.targets = sorted(args.manifest.parent.glob("*.targets"))
        if args.triage is None and game in TRIAGES and TRIAGES[game].is_file():
            args.triage = TRIAGES[game]
        if args.sound_base is None:
            args.sound_base = SOUND_BASES.get(game)
        return static(args)
    return dynamic(args)


if __name__ == "__main__":
    sys.exit(main())
