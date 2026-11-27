"""The C results-file writer against the Python reader (EXP-0035, Task 12b).

tests/c/test_card_bench.c formats synthetic files with saturn/card/card_bench.c,
the code the BENCH_CARD=1 benchmark runs; this test parses them with
tools/saturn/card_result.parse and checks every frame and bucket comes back.
"""

from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

from tools.saturn.card_result import MAX_FILE_BYTES, SKIPPED, parse

REPO_ROOT = Path(__file__).resolve().parents[2]
CAP = 0x10000 - 4

SCREEN = [
    "",
    "  SOR1 ROUTE BENCHMARK  2580 FRAMES",
    "  FRT /128 TICKS (BUDGET 3507/FRAME)",
    "",
    "  FRAMES  STEP/F   MAX  CONV/F VIDEO/F OVER  VB",
    "   360    1234  2345    456    789    1  361",
    "  C0 1 2 3 4 20D29C91 OK",
    "  WRAM 20D29C91 DONE",
    "  ALL OK",
]


def frame(f: int) -> tuple[int, int, int, int]:
    convert = SKIPPED if f % 7 == 0 else (f * 13) % 3000
    return (f, (f * 37) % 4000 + 100, convert, 1 + f % 3)


BUCKETS = {0x06004000 + (b << 6): b * 11 + 1 for b in range(64) if b % 3 == 0}


@pytest.fixture(scope="module")
def outputs(tmp_path_factory: pytest.TempPathFactory) -> Path:
    compiler = shutil.which("clang") or shutil.which("cc")
    if compiler is None:
        pytest.skip("C compiler not available")
    out = tmp_path_factory.mktemp("card_bench")
    exe = out / "test_card_bench"
    cmd = [
        compiler,
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-O2",
        str(REPO_ROOT / "tests/c/test_card_bench.c"),
        str(REPO_ROOT / "saturn/card/card_bench.c"),
        str(REPO_ROOT / "saturn/card/card_text.c"),
        "-o",
        str(exe),
    ]
    built = subprocess.run(cmd, capture_output=True, text=True, check=False)
    assert built.returncode == 0, built.stderr
    ran = subprocess.run(
        [str(exe), str(out)], capture_output=True, text=True, check=False
    )
    assert ran.returncode == 0, ran.stdout + ran.stderr
    return out


def test_full_file_round_trips(outputs: Path) -> None:
    data = (outputs / "full.txt").read_bytes()
    assert len(data) <= CAP
    result = parse(data)
    assert result.image == "SOR1-T2"
    assert result.flags == "PORT_BENCH,BENCH_CARD"
    assert result.report == SCREEN
    assert not result.truncated
    assert result.frames == [frame(f) for f in range(1, 2581)]
    assert result.histogram == BUCKETS
    assert data.startswith(b"SORB1 SOR1-T2 PORT_BENCH,BENCH_CARD\n\n  SOR1 ROUTE")
    assert b"\x1b" not in data


def test_small_buffer_is_truncated_and_sealed(outputs: Path) -> None:
    data = (outputs / "small.txt").read_bytes()
    assert len(data) <= 4096
    result = parse(data)
    assert result.truncated
    assert result.report == SCREEN
    count = len(result.frames)
    assert 100 < count < 2580
    assert result.frames == [frame(f) for f in range(1, count + 1)]
    assert result.histogram == {}
    assert data.endswith(b"\n", 0, len(data) - 13)
    assert data[: len(data) - 13].endswith(b"\nTRUNCATED\n")


def test_overflowing_64k_buffer_is_truncated(outputs: Path) -> None:
    data = (outputs / "over.txt").read_bytes()
    assert CAP - 64 < len(data) <= CAP < MAX_FILE_BYTES
    result = parse(data)
    assert result.truncated
    count = len(result.frames)
    assert result.frames == [frame(f) for f in range(1, count + 1)]
    assert result.histogram == {}


def test_histogram_cut_keeps_whole_lines(outputs: Path) -> None:
    result = parse((outputs / "hist_cut.txt").read_bytes())
    assert result.truncated
    assert result.frames == [frame(f) for f in range(1, 31)]
    assert 0 < len(result.histogram) < len(BUCKETS)
    for address, count in result.histogram.items():
        assert BUCKETS[address] == count


def test_empty_route(outputs: Path) -> None:
    result = parse((outputs / "empty.txt").read_bytes())
    assert result.frames == []
    assert result.histogram == {}
    assert not result.truncated
    assert result.report == SCREEN
