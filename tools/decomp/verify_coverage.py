"""Coverage checks against a routine manifest (M2.2a, master plan §5.2).

``static``: every routine in ``<game>_manifest.json`` must map to a C
function in ``src/<game>/game/`` or to an explicit hardware-replaced stub.
A C file names the routines it implements with tags in comments:

    /* @routine $00B4CC */     a lifted routine
    /* @stub $001A4E vblank */ a routine replaced by Saturn hardware code

Prints the count of routines, ported, stubbed and unported; exits 1 when
any routine is unported (the M2.2c gate), unless ``--allow-unported``.

``dynamic``: every program counter the host reference executed (``run_mdrt
--pc-cover`` or ``--pc-first`` files) must be an instruction start in the
manifest, because a miss shows the static enumeration lost an indirect
target. Prints executed and missed counts, the routines that ran and those
found only statically (entry never executed), by how they were found;
exits 1 on any miss.

    ./invenv.sh python -m tools.decomp.verify_coverage static MANIFEST [--src DIR]
    ./invenv.sh python -m tools.decomp.verify_coverage dynamic MANIFEST COVER... [--json OUT]
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from collections.abc import Iterable, Sequence
from pathlib import Path

TAG = re.compile(r"@(routine|stub)\s+\$?([0-9A-Fa-f]{1,6})\b")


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


def scan_tags(dirs: Sequence[Path]) -> dict[int, tuple[str, str]]:
    tags: dict[int, tuple[str, str]] = {}
    for d in dirs:
        if not d.exists():
            continue
        for f in sorted(d.rglob("*.[ch]")):
            for m in TAG.finditer(f.read_text(errors="replace")):
                tags[int(m.group(2), 16)] = (m.group(1), str(f))
    return tags


def static(args: argparse.Namespace) -> int:
    m = load(args.manifest)
    tags = scan_tags(args.src)
    starts = {int(r["start"], 16) for r in m["routines"]}
    ported = sum(1 for s in starts if tags.get(s, ("",))[0] == "routine")
    stubbed = sum(1 for s in starts if tags.get(s, ("",))[0] == "stub")
    unported = len(starts) - ported - stubbed
    stray = sorted(t for t in tags if t not in starts)
    pct = 100.0 * (ported + stubbed) / len(starts) if starts else 0.0
    print(f"{m['game']}: {len(starts)} routines; {ported} ported, {stubbed} stubbed, "
          f"{unported} unported ({pct:.1f}% covered)")
    if stray:
        print(f"tags naming no manifest routine: {', '.join(f'${t:06X}' for t in stray[:20])}")
    return 0 if unported == 0 or args.allow_unported else 1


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
    dy = sub.add_parser("dynamic")
    dy.add_argument("manifest", type=Path)
    dy.add_argument("cover", type=Path, nargs="+")
    dy.add_argument("--json", type=Path)
    args = ap.parse_args(argv)
    if args.cmd == "static":
        if args.src is None:
            game = load(args.manifest)["game"]
            args.src = [Path(__file__).resolve().parents[2] / "src" / game / "game"]
        return static(args)
    return dynamic(args)


if __name__ == "__main__":
    sys.exit(main())
