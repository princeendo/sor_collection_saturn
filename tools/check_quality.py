"""Report new Ruff and mypy diagnostics while the existing backlog is retired."""

import argparse
import hashlib
import json
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASELINE = ROOT / "research/quality-baseline.txt"


def report(tool: str, output: str, root: Path) -> dict[str, list[str]]:
    """Group findings independently of line numbers, retaining multiplicity."""
    groups: dict[str, list[str]] = {}
    sources: dict[Path, list[str]] = {}
    for item in output.splitlines():
        row = json.loads(item)
        if tool == "mypy":
            if row["severity"] == "note":
                continue
            path = root / row["file"]
            number = row["line"]
        else:
            path = root / row["filename"]
            number = row["location"]["row"]
        name = path.relative_to(root).as_posix()
        if path not in sources:
            sources[path] = path.read_text(encoding="utf-8").splitlines()
        lines = sources[path]
        if not 1 <= number <= len(lines):
            raise ValueError(f"{tool}: unexpected location {name}:{number}")
        code, message = row["code"], row["message"]
        # Changes to the failing expression or diagnosis require fresh review.
        detail = lines[number - 1].strip() + "\n" + message
        token = hashlib.sha256(detail.encode()).hexdigest()[:24]
        key = f"{tool} {name} {code} {token}"
        groups.setdefault(key, []).append(f"{name}:{number}: {code} {message}")
    return groups


def scan() -> dict[str, list[str]]:
    groups = {}
    for tool, cmd in (
        ("ruff", ["ruff", "check", ".", "--output-format=json-lines"]),
        ("mypy", ["mypy", "--output=json"]),
    ):
        proc = subprocess.run(cmd, cwd=ROOT, capture_output=True, encoding="utf-8")
        if proc.stderr:
            print(proc.stderr, file=sys.stderr)
        if proc.returncode not in (0, 1):
            raise ValueError(f"{tool} failed with status {proc.returncode}")
        found = report(tool, proc.stdout, ROOT)
        if bool(found) != bool(proc.returncode):
            raise ValueError(f"{tool} findings disagree with exit status")
        print(f"{tool}: {sum(map(len, found.values()))} open")
        groups.update(found)
    return groups


def compare(groups: dict[str, list[str]], baseline: str) -> list[str]:
    allowed = Counter(baseline.splitlines())
    return [
        message for key in sorted(groups) for message in groups[key][allowed[key] :]
    ]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--draft", type=Path, help="Write a new inventory for review")
    args = parser.parse_args()
    try:
        if subprocess.run(["ruff", "format", "--check", "."], cwd=ROOT).returncode:
            return 1
        groups = scan()
        if args.draft:
            with args.draft.open("x", encoding="utf-8", newline="\n") as handle:
                for key, entries in sorted(groups.items()):
                    handle.write((key + "\n") * len(entries))
            print("Draft inventory only. Review changes before adoption.")
            return 0
        new = compare(groups, BASELINE.read_text(encoding="utf-8"))
        for entry in new:
            print(entry)
        print(f"{len(new)} new diagnostics. Release requires zero open.")
        return int(bool(new))
    except (ValueError, OSError, KeyError, TypeError) as exc:
        print(f"Quality scan failed: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
