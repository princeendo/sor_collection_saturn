"""Compare two instrumented Saturn runs under the same test conditions."""

import argparse
import json
import struct
import sys
from pathlib import Path
from typing import Any

from tools.project_check import digest
from tools.saturn.frame_records import read_state
from tools.saturn.sor2_slice_probe import LATE_LIST, find_probe

COUNTERS = (
    "v1_dropped",
    "v1_overruns",
    "late",
    "late_display_on",
    "audio_starves",
    "audio_cd_errors",
    "res_misses",
    "res_failures",
    "heap_high_water",
)
ZERO = ("audio_starves", "audio_cd_errors", "res_misses", "res_failures")
SETTINGS = (
    "route_sha256",
    "ticks",
    "frames",
    "cart",
    "audio",
    "display",
    "edition",
    "profile",
)


def metrics(fields: dict[str, int], ticks: int) -> dict[str, int | None]:
    if fields["version"] < 8 or fields["stop_why"]:
        raise ValueError("Unsupported or faulted probe")
    if ticks <= 0 or fields["route_ticks"] != ticks:
        raise ValueError("Incomplete or mismatched route")
    values: dict[str, int | None] = {name: fields[name] for name in COUNTERS}
    if fields["late_display_on"] > fields["late"]:
        raise ValueError("Lit commits exceed total late commits")
    drops = fields["v1_dropped"]
    listed = [fields[f"drop_list{i}"] for i in range(min(drops, LATE_LIST))]
    streak = longest = 0
    previous = -1
    for frame in listed:
        if frame <= previous or frame > fields["frames"]:
            raise ValueError("Inconsistent dropped frame list")
        streak = streak + 1 if frame == previous + 1 else 1
        longest = max(longest, streak)
        previous = frame
    # The probe stores only the first 64 drops. Do not present a lower
    # bound as the longest hold across the entire run.
    values["longest_hold"] = longest if drops <= LATE_LIST else None
    return values


def validate(record: dict[str, Any]) -> None:
    for name in (*SETTINGS, "image_sha256", "state_sha256"):
        value = record[name]
        if name in {"ticks", "frames"}:
            if type(value) is not int or value <= 0:
                raise ValueError(f"Invalid {name}")
        elif not isinstance(value, str) or not value.strip():
            raise ValueError(f"Missing {name}")
        elif name.endswith("_sha256") and (
            len(value) != 64 or any(c not in "0123456789abcdef" for c in value)
        ):
            raise ValueError(f"Invalid {name}")
    for key, choices in (
        ("cart", ("none", "extram4")),
        ("display", ("smooth", "original")),
        ("audio", ("streamed", "synthesized")),
    ):
        if record[key] not in choices:
            raise ValueError(f"Unknown {key}")
    counters = record["metrics"]
    for key in (*COUNTERS, "longest_hold"):
        value = counters[key]
        if key == "longest_hold" and counters["v1_dropped"] > LATE_LIST:
            if value is not None:
                raise ValueError("Longest hold unknown for truncated list")
        elif type(value) is not int or value < 0:
            raise ValueError(f"Invalid {key}")

    if counters["late_display_on"] > counters["late"]:
        raise ValueError("Inconsistent late counts")
    drops = counters["v1_dropped"]
    if drops > record["frames"]:
        raise ValueError("More drops than frames")
    longest = counters["longest_hold"]
    if longest is not None and (longest > drops or bool(longest) != bool(drops)):
        raise ValueError("Inconsistent hold length")


def compare(before: dict[str, Any], after: dict[str, Any]) -> list[str]:
    validate(before)
    validate(after)
    mismatches = [key for key in SETTINGS if before[key] != after[key]]
    if mismatches:
        raise ValueError("Different conditions: " + ", ".join(mismatches))
    issues = []
    for key in (*COUNTERS, "longest_hold"):
        old, new = before["metrics"][key], after["metrics"][key]
        if new is None or old is None:
            print(f"{key}: unavailable (truncated drop list)")
            continue
        print(f"{key}: {old} -> {new} ({new - old:+d})")
        if (
            new > old
            or (key in ZERO and new)
            or (key == "heap_high_water" and new > 32768)
        ):
            issues.append(key)
    return issues


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    save = sub.add_parser("record")
    for key in ("state", "image", "route", "output"):
        save.add_argument(key, type=Path)
    save.add_argument("--ticks", type=int, required=True)
    save.add_argument("--cart", choices=("none", "extram4"), required=True)
    save.add_argument("--display", choices=("smooth", "original"), required=True)
    save.add_argument("--audio", choices=("streamed", "synthesized"), required=True)
    save.add_argument("--edition", required=True)
    save.add_argument("--profile", required=True, help="Emulator build and settings")
    diff = sub.add_parser("compare")
    diff.add_argument("baseline", type=Path)
    diff.add_argument("candidate", type=Path)
    args = parser.parse_args()
    try:
        if args.action == "record":
            if any(p.stat().st_size == 0 for p in (args.image, args.route)):
                raise ValueError("Empty image or route")
            try:
                fields = find_probe(read_state(args.state)).fields
            except SystemExit as exc:
                raise ValueError(str(exc)) from exc
            record = {
                "frames": fields["frames"],
                "route_sha256": digest(args.route),
                "state_sha256": digest(args.state),
                "image_sha256": digest(args.image),
                "metrics": metrics(fields, args.ticks),
                **{
                    key: getattr(args, key)
                    for key in SETTINGS
                    if key not in {"route_sha256", "frames"}
                },
            }
            validate(record)
            with args.output.open("x", encoding="utf-8") as out:
                out.write(json.dumps(record, indent=2, sort_keys=True) + "\n")
            print("Recorded only. Compare against a reviewed baseline.")
            return 0
        issues = compare(
            json.loads(args.baseline.read_text(encoding="utf-8")),
            json.loads(args.candidate.read_text(encoding="utf-8")),
        )
        if issues:
            print("Repeat and investigate:", ", ".join(issues), file=sys.stderr)
            return 1
        return 0
    except (
        ValueError,
        KeyError,
        TypeError,
        OSError,
        struct.error,
        EOFError,
        IndexError,
    ) as exc:
        print(f"Invalid evidence: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
