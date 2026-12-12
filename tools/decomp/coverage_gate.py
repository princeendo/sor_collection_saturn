"""Validate the complete M2.2c evidence set before running static acceptance."""

import argparse
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
# Independent of directory contents. Keep in sync with sor2_m22c.sh.
ROUTES = [
    "2p-ab-brawl",
    "nohold",
    "join",
    "2p-ms-air",
    "1p-brawl",
    "1p-air",
    "1p-grapple",
    "duel",
    "continue-gameover",
    "options",
    "attract-idle",
    "duel-stage-02",
    "duel-stage-04",
    "duel-stage-06",
    "duel-stage-0c-p2-ko",
    "duel-stage-0e",
    "duel-p2-ko",
    "duel-p2-ko-match",
    "forward-special-max",
    "forward-special-blaze",
    "forward-special-skate",
    "1p-kind2c-jump-hold",
    "1p-kind32-idle-vault",
    "2p-stage2-walk-out",
]
LEDGERS = {
    "--triage": "m2.2c-never-ran-triage.tsv",
    "--sites": "m2.2c-outside-slice-sites.tsv",
    "--tags-allow": "m2.2c-tags-outside-manifest.tsv",
}
MANIFEST = "sor2_manifest.json"


def inventory(scope: Path, root: Path = ROOT) -> str:
    targets = {f"{name}.targets" for name in ROUTES}
    actual = {p.name for p in scope.glob("*.targets")}
    if actual != targets:
        raise ValueError(
            f"Missing {sorted(targets - actual)}, extra {sorted(actual - targets)}"
        )
    paths = [scope / MANIFEST, *(scope / k for k in sorted(targets))]
    paths.extend(root / "research" / name for name in LEDGERS.values())
    lines = []
    for path in paths:
        # Git may convert tracked ledgers to CRLF on Windows.
        data = path.read_bytes().replace(b"\r\n", b"\n")
        rows = data.decode("utf-8").strip().splitlines()
        if path.name == MANIFEST:
            obj = json.loads(data)
            if not isinstance(obj, dict) or obj.get("game") != "sor2":
                raise ValueError("Expected sor2 manifest")
            routines = obj.get("routines")
            if not isinstance(routines, list) or len(routines) != 2300:
                raise ValueError("Expected 2300 routines for this baseline")
            starts = {
                int(row["start"], 16)
                for row in routines
                if isinstance(row, dict) and isinstance(row.get("start"), str)
            }
            if len(starts) != 2300:
                raise ValueError("Invalid or duplicate routine starts")
        elif path.suffix == ".targets":
            if not rows or any(
                not re.fullmatch(r"[0-9a-fA-F]{6} [0-9a-fA-F]{6} [1-9][0-9]*", r)
                for r in rows
            ):
                raise ValueError(f"{path}: invalid target data")
        else:
            records = [r for r in rows if r.strip() and not r.startswith("#")]
            if len(records) < 2 or any("\t" not in r for r in records):
                raise ValueError(f"{path}: incomplete ledger")
        lines.append(f"{hashlib.sha256(data).hexdigest()}  {path.name}\n")
    return "".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scope", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--draft", type=Path)
    mode.add_argument("--approved", type=Path)
    args = parser.parse_args()
    scope = args.scope.resolve()
    try:
        current = inventory(scope)
        if args.draft:
            with args.draft.open("x", encoding="utf-8", newline="\n") as output:
                output.write(current)
            print("Draft only. Review independently before acceptance.")
            return 0
        if args.approved.read_text(encoding="utf-8") != current:
            raise ValueError("Evidence differs from approved inventory")
        cmd = [
            sys.executable,
            "-X",
            "utf8",
            "-m",
            "tools.decomp.verify_coverage",
            "static",
            str(scope / MANIFEST),
        ]
        for name in ROUTES:
            cmd.extend(["--targets", str(scope / f"{name}.targets")])
        for option, ledger in LEDGERS.items():
            cmd.extend([option, str(ROOT / "research" / ledger)])
        result = subprocess.run(cmd, cwd=ROOT)
        if current != inventory(scope):
            raise ValueError("Inputs changed during verification")
        return result.returncode
    except (OSError, ValueError) as exc:
        print(exc, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
