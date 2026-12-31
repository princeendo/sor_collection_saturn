"""The span bench (M4.2b) on made-up lists. No cartridge."""

from __future__ import annotations

import json
import random
import re
import shutil
import struct
import subprocess
from pathlib import Path

import pytest

from tools.pack.sor3_budget import Span, span_list
from tools.saturn import spanbench

ROOT = Path(__file__).resolve().parents[2]
HALVE = "const uint32_t mid = (lo + hi) >> 1;"


def made_up() -> list[Span]:
    """Pages with 0 to 60 starts, spans that overlap, and one over three pages."""
    rng = random.Random(1)
    spans: list[Span] = [(0x4, 0x8), (0x20F00, 0x23010)]
    for page in range(1, 32):
        for _ in range(rng.randrange(60)):
            start = page << 12 | rng.randrange(0x1000)
            spans.append((start, start + rng.randrange(1, 200)))
    return span_list([spans])


def test_the_steps_are_those_of_sat_spak_lookup_range(tmp_path: Path) -> None:
    compiler = shutil.which("clang") or shutil.which("cc")
    if compiler is None:
        pytest.skip("C compiler not available")
    for path, halvings in (
        ("src/common/sat_spak.c", 2),  # lower_bound and lookup_range
        ("saturn/spanbench/search.c", 1),
    ):
        text = (ROOT / path).read_text()
        assert text.count(HALVE) == halvings
        name = Path(path).stem + "_steps.c"
        (tmp_path / name).write_text(text.replace(HALVE, f"STEP(); {HALVE}"))
    spans = made_up()
    index = b"".join(struct.pack(">4I", a, b - a, a, b - a) for a, b in spans)
    pairs = ",".join(f"{{{a},{b - a}}}" for a, b in spans)
    (tmp_path / "spans_test.h").write_text(
        f"enum {{ SPANS = {len(spans)} }};\n"
        f"static const uint32_t k_spans[SPANS][2] = {{{pairs}}};\n"
        f"static const uint8_t k_index[] = {{{','.join(map(str, index))}}};\n"
    )
    starts = [a for a, _ in spans]
    asked = [(a, b - a) for a, b in spans]
    asked += [(b - 1, 1) for _, b in spans] + [(b - 1, 2) for _, b in spans]
    asked += [(a, 1) for a in range(0, 0x24000, 37)]
    (tmp_path / "asked").write_text("".join(f"{a} {n}\n" for a, n in asked))
    exe = tmp_path / "search"
    subprocess.run(
        [
            compiler,
            *("-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", f"-I{tmp_path}"),
            *(f"-I{ROOT / 'src/common'}", f"-I{ROOT / 'saturn/spanbench'}"),
            str(ROOT / "tests/c/test_spanbench_search.c"),
            str(ROOT / "src/common/sat_crc32.c"),
            *("-o", str(exe)),
        ],
        check=True,
    )
    out = subprocess.run(
        [str(exe), str(tmp_path / "asked")], check=True, capture_output=True, text=True
    ).stdout.splitlines()
    assert len(out) == len(asked)
    for (address, length), line in zip(asked, out, strict=True):
        mine, kept, spak, offset = map(int, line.split())
        steps = len(spanbench.search(starts, address)[2])
        # The last start at or below it is the span that reaches furthest from it.
        there = any(a <= address and address + length <= b for a, b in spans)
        assert (mine, spak) == (steps, steps)
        assert offset == (address if there else -1)
        assert kept == (0 if there else steps)


def test_the_longest_searches_are_found_and_their_entries_named() -> None:
    # Page 1 has four starts and the one before them: 5 entries, 2 or 3 steps.
    starts = [0x10, 0x1000, 0x1100, 0x1200, 0x1300, 0x2000]
    halved = [spanbench.search(starts, a)[2] for a in starts]
    assert halved == [[0], [2, 1], [2, 4, 3], [2, 4, 3], [2, 4], [5]]
    most, targets = spanbench.longest(starts)
    assert most == 3
    assert targets == [(0x1100, 0, 5), (0x1200, 0, 5)]
    text = spanbench.header([(a, a + 4) for a in starts])
    assert f"&k_spans[0], {5 * 12 + 15}u" in text
    assert "TARGETS = 2, STEPS = 3" in text


def test_lines_of_the_list_and_of_the_code() -> None:
    # Entries 0 to 4 of 12 B: halved 2, 4, 3 at 24, 48, 36; found 3 takes 36 to 47.
    assert spanbench.lines_read([0x1000, 0x1100, 0x1200, 0x1300, 0x1400], 0x1300) == 3
    text = (
        "\n06004018 <_f>:\n 6004018:\t45 10       \tdt\tr5\n"
        " 600401a:\t00 0b       \trts\n 600401c:\t12 34 56 78 \t.long 0x12345678\n\n"
        "06004020 <_g>:\n 6004020:\t00 09       \tnop\n"
    )
    assert spanbench.code_lines(text, "_f") == (8, 1)
    assert spanbench.code_lines(text, "_g") == (2, 1)
    with pytest.raises(SystemExit):
        spanbench.code_lines(text, "_h")


def card() -> list[list[str]]:
    text = (ROOT / "docs/agent_execution_plan.md").read_text()
    rows = re.findall(r"^ +\| ((?:USA|Japan|Europe), `.*) \|$", text, re.M)
    return [[c.strip() for c in row.split("|")] for row in rows]


def test_the_table_at_the_limits_is_the_cards() -> None:
    budget = json.loads(spanbench.BUDGET.read_text())
    rows, good = spanbench.table(budget, 258, 50)
    assert good
    mine = [[c.strip() for c in r.strip("| ").split("|")] for r in rows[2:]]
    assert len(mine) == 6
    assert [[r[0], r[1], r[2], r[4], r[5]] for r in mine] == card()


@pytest.mark.parametrize(
    ("s", "line", "good"),
    [(258, 50, True), (258, 49, True), (259, 50, False), (259, 49, False)],
)
def test_a_miss_is_any_share_over_the_limits(s: int, line: int, good: bool) -> None:
    budget = json.loads(spanbench.BUDGET.read_text())
    assert spanbench.table(budget, s, line)[1] is good
    assert spanbench.main(["table", str(s), str(line)]) == (0 if good else 1)


def test_prices_are_rounded_to_whole_cycles() -> None:
    assert [spanbench.whole(x) for x in ("258.49", "258.5", "49")] == [258, 259, 49]


def test_the_real_layout_gives_the_cards_list(tmp_path: Path) -> None:
    """The layout is in git, so this needs no cartridge."""
    assert spanbench.main(["list", str(tmp_path / "spans.h")]) == 0
