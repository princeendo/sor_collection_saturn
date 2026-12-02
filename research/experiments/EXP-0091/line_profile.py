"""EXP-0091: the sampling profiler's buckets by source line and inlined function.

A BENCH_SAMPLE=1 image built with DEBUG_INFO=1 keeps line tables in its ELF.
Each 64-byte bucket of samples (tools/saturn/sample_profile.py) is credited
to the source line and innermost inlined function at its middle, through the
SDK's sh2eb-elf-addr2line (run in the SDK container).

    python research/experiments/EXP-0091/line_profile.py STATE ELF [--top 40]
"""
import argparse
import subprocess
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, ".")
from tools.saturn.frame_records import read_state  # noqa: E402
from tools.saturn.sample_profile import BASE, SHIFT, histogram  # noqa: E402

SDK = ("docker.io/ijacquez/yaul@sha256:"
       "68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104")
ADDR2LINE = "/opt/tool-chains/sh2eb-elf/bin/sh2eb-elf-addr2line"


def lines_for(elf: Path, addresses: list[int]) -> list[tuple[str, str]]:
    """(innermost function, file:line) for each address."""
    out = subprocess.run(
        ["docker", "run", "--rm", "-i", "--platform=linux/amd64", "--network=none",
         "-v", f"{Path.cwd()}:/w", "-w", "/w", SDK, ADDR2LINE, "-f", "-e", str(elf)],
        input="".join(f"0x{a:x}\n" for a in addresses), capture_output=True, text=True,
        check=True).stdout.splitlines()
    pairs = []
    for k in range(0, len(out), 2):
        func, where = out[k], out[k + 1]
        where = where.split(" (")[0]
        pairs.append((func, "/".join(where.split("/")[-2:])))
    return pairs


def main(argv=None) -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("state", type=Path)
    ap.add_argument("elf", type=Path)
    ap.add_argument("--top", type=int, default=40)
    args = ap.parse_args(argv)
    buckets, other, wait = histogram(read_state(args.state)["MAIN"]["WorkRAML"])
    hot = [(BASE + (i << SHIFT) + (1 << (SHIFT - 1)), c) for i, c in enumerate(buckets) if c]
    total = sum(buckets)
    names = lines_for(args.elf, [a for a, _ in hot])
    by_line: Counter = Counter()
    by_func: Counter = Counter()
    for (addr, count), (func, where) in zip(hot, names):
        by_line[f"{where}  {func}"] += count
        by_func[func] += count
    print(f"{total} busy samples in High WRAM; {other} elsewhere; {wait} waiting")
    print("by innermost function:")
    for name, count in by_func.most_common(args.top):
        print(f"{count:9d} {100 * count / total:6.2f}%  {name}")
    print("by line:")
    for name, count in by_line.most_common(args.top):
        print(f"{count:9d} {100 * count / total:6.2f}%  {name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
