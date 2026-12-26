"""Read-only project checks. Run with ./invenv.sh python -m tools.project_check."""

import argparse
import hashlib
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PIN = ROOT / "research/m23-kit.sha256"
BASE = "SOR2-M23"
VARIANTS = [BASE + suffix for suffix in ("", "-JP", "-SYN", "-ORIG", "-SWITCH")]
DOCUMENTS = {"README.txt", "M2.3-hardware-checklist.pdf"}


def digest(path: Path) -> str:
    with path.open("rb") as handle:
        return hashlib.file_digest(handle, "sha256").hexdigest()


def manifest(path: Path) -> dict[str, str]:
    rows = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        match = re.fullmatch(r"([0-9a-f]{64})  (.+)", line)
        if not match or match[2] in rows:
            raise ValueError(f"{path}: malformed or duplicate row")
        rows[match[2]] = match[1]
    return rows


def kit(folder: Path, partial: bool = False, pin: Path = PIN) -> list[str]:
    expected = manifest(pin)
    images = {
        f"{variant}/sor-collection.{ext}"
        for variant in VARIANTS
        for ext in ("bin", "cue")
    }
    if expected.keys() != images | DOCUMENTS:
        raise ValueError("Invalid pinned inventory")
    requested = (
        sorted(k for k in images if k.startswith(BASE + "/"))
        if partial
        else sorted(expected)
    )
    print(f"{platform.node()} | M2.3 source 4adc5a13 | {folder.resolve()}")
    print("PARTIAL base only" if partial else "FULL " + ", ".join(VARIANTS))
    errors = []
    # Read paths only from the pinned inventory, never from removable media.
    if not partial:
        try:
            if manifest(folder / "SHA256SUMS") != expected:
                errors.append("SHA256SUMS differs from the pinned inventory")
        except (OSError, ValueError) as exc:
            errors.append(str(exc))
    passed = 0
    for name in requested:
        path = folder / name
        try:
            if not path.resolve().is_relative_to(folder.resolve()):
                errors.append(f"{name}: outside kit")
            elif digest(path) != expected[name]:
                errors.append(f"{name}: hash mismatch")
            elif name.endswith(".cue") and (
                path.read_text(encoding="ascii").splitlines()[:1]
                != ['FILE "sor-collection.bin" BINARY']
                or not path.with_suffix(".bin").is_file()
            ):
                errors.append(f"{name}: invalid or missing BIN reference")
            else:
                passed += 1
        except OSError as exc:
            errors.append(str(exc))
    print(f"{passed}/{len(requested)} payload files verified")
    return errors


# Of a clean build: __end and the file, each with its size when it was accepted.
FOOTPRINTS = {
    "SOR1": (0x060F8000, 0x060F8000, 353894, 353894),
    "SOR2": (0x060F8000, 0x060F6850, 353894, 332000),
}


def footprint(path: Path) -> list[str]:
    text = path.read_text(encoding="ascii")
    errors = []
    for game, (end_limit, end_base, size_limit, size_base) in FOOTPRINTS.items():
        row = rf"^{game} __end=(0x[0-9a-fA-F]+) bin=(\d+)\s*$"
        rows = re.findall(row, text, re.MULTILINE)
        if len(rows) != 1:
            raise ValueError(f"Expected one {game} footprint row")
        end, size = int(rows[0][0], 16), int(rows[0][1])
        if end < 0x06004000 or size <= 0:
            raise ValueError(f"Invalid {game} footprint")
        for label, actual, limit, baseline in (
            (f"{game} end address", end, end_limit, end_base),
            (f"{game} binary", size, size_limit, size_base),
        ):
            free, more = limit - actual, actual - baseline
            print(f"{label}: {free} bytes free, {more:+d} B vs base")
            if actual > limit:
                errors.append(f"{label} exceeds clean build limit")
    return errors


def probe_compiler(exe: str) -> list[str]:
    """Exercise compile, link and execution separately from version discovery."""
    errors = []
    with tempfile.TemporaryDirectory(prefix="sor-host-") as tmp:
        for label, flags in (
            ("C11", []),
            (
                "ASan+UBSan",
                ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"],
            ),
        ):
            target = Path(tmp) / ("probe.exe" if sys.platform == "win32" else "probe")
            cmd = [
                exe,
                "-std=c11",
                "-Wall",
                "-Wextra",
                "-Werror",
                *flags,
                "-x",
                "c",
                "-",
                "-o",
                str(target),
            ]
            try:
                result = subprocess.run(
                    cmd,
                    input="#include <stdio.h>\nint main(void){return 0;}\n",
                    capture_output=True,
                    text=True,
                    timeout=30,
                )
                stage = "compile/link"
                if result.returncode == 0:
                    stage = "execution"
                    result = subprocess.run(
                        [str(target)], capture_output=True, text=True, timeout=15
                    )
                if result.returncode:
                    detail = result.stderr.strip().splitlines()
                    errors.append(
                        f"{label} {stage} failed ({result.returncode}): "
                        + (detail[0] if detail else "no diagnostics")
                    )
                else:
                    print(f"{label} compile, link and execution passed")
            except (OSError, subprocess.TimeoutExpired) as exc:
                errors.append(f"{label}: {exc}")
    return errors


def doctor() -> list[str]:
    print(platform.system(), platform.machine(), sys.version, sys.executable)
    errors = []
    for name in ("uv", "ruff", "mypy", "pytest", "clang"):
        exe = shutil.which(name)
        if not exe:
            errors.append(f"{name} missing from PATH")
            continue
        result = subprocess.run([exe, "--version"], capture_output=True, text=True)
        print(exe, (result.stdout or result.stderr).splitlines()[:1])
        if result.returncode:
            errors.append(f"{name} version check failed")
        elif name == "clang":
            errors.extend(probe_compiler(exe))
    for name in ("sh2eb-elf-gcc", "xorriso", "mednafen"):
        print("Optional Saturn tool", name, shutil.which(name) or "absent from PATH")
    return errors


def board(path: Path) -> list[str]:
    text = path.read_text(encoding="utf-8")
    if "## Completed Foundation" not in text:
        return ["Missing foundation table"]
    active = text.split("## Completed Foundation", 1)[1].split("## Post-v1", 1)[0]
    states: dict[str, str] = {}
    edges: dict[str, list[str]] = {}
    errors = []
    for line in active.splitlines():
        if not line.startswith("| `"):
            continue
        fields = [item.strip() for item in line.strip("|").split("|")]
        ids = re.findall(r"`([A-Za-z0-9.-]+)`", fields[0])
        if len(fields) < 3 or not ids:
            errors.append(f"Malformed task: {fields[0]}")
            continue
        status = fields[1].replace("**", "")
        deps = re.findall(r"`([A-Za-z0-9.-]+)`", fields[2]) if len(fields) > 3 else []
        for key in ids:
            if key in states:
                errors.append(f"Duplicate ID: {key}")
            states[key] = status
            edges[key] = deps
        for link in re.findall(r"\]\(([^)#]+)", line):
            if "://" not in link and not (path.parent / link).is_file():
                errors.append(f"{ids[0]}: missing {link}")

    seen: set[str] = set()

    def visit(key: str, stack: tuple[str, ...]) -> None:
        if key in stack:
            errors.append("Cycle: " + " -> ".join((*stack, key)))
            return
        if key in seen:
            return
        seen.add(key)
        waiting = []
        for dep in edges[key]:
            if dep not in states:
                errors.append(f"{key}: unknown prerequisite {dep}")
                continue
            if not states[dep].startswith("Done"):
                waiting.append(dep)
            visit(dep, (*stack, key))
        if waiting and states[key].startswith(("Done", "Ready", "In progress")):
            errors.append(f"{key}: waiting on {waiting}")
        if not waiting and states[key].startswith("Blocked (roll-up)"):
            errors.append(f"{key}: stale roll-up")

    for key in states:
        visit(key, ())
    if not states:
        errors.append("Empty task board")
    print(
        f"{len(states)} tasks | Ready:",
        ", ".join(k for k, v in states.items() if v.startswith("Ready")),
    )
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    commands.add_parser("doctor")
    commands.add_parser("board")
    check = commands.add_parser("kit")
    check.add_argument("source", type=Path)
    check.add_argument("--destination", type=Path)
    check.add_argument("--base-only", action="store_true")
    commands.add_parser("footprint").add_argument("path", type=Path)
    args = parser.parse_args()
    try:
        if args.action == "doctor":
            errors = doctor()
        elif args.action == "board":
            errors = board(ROOT / "TASKS.md")
        elif args.action == "footprint":
            errors = footprint(args.path)
        else:
            errors = kit(args.source, args.base_only)
            if args.destination:
                if args.destination.resolve() == args.source.resolve():
                    errors.append("Destination must differ from source")
                else:
                    errors.extend(kit(args.destination, args.base_only))
    except (ValueError, OSError) as exc:
        errors = [str(exc)]
    for message in errors:
        print(message, file=sys.stderr)
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main())
