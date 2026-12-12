"""Host checks for libsor_saturn (M0.2): the C suite on each host ABI the
fiber twin supports, the input-script compiler, and the footprint rule."""

from __future__ import annotations

import re
import shutil
import subprocess
import zlib
from pathlib import Path

import pytest

from tools.saturn import pad_script

REPO_ROOT = Path(__file__).resolve().parents[2]
COMMON = REPO_ROOT / "src" / "common"
SOURCES = (
    "sat_crc32.c",
    "sat_pad.c",
    "sat_pak_table.c",
    "sat_save.c",
    "sor_fiber.c",
    "sor_fiber_host.c",
)


def _compile_and_run(tmp_path: Path, arch: str | None, sanitize: bool) -> None:
    compiler = shutil.which("clang")
    if compiler is None:
        pytest.skip("clang not available")
    exe = tmp_path / f"test_sat_common_{arch or 'native'}"
    cmd = [
        compiler,
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-O2",
        "-DSAT_PAD_HOST",
        f"-I{COMMON}",
        str(REPO_ROOT / "tests" / "c" / "test_sat_common.c"),
        *(str(COMMON / s) for s in SOURCES),
        "-o",
        str(exe),
    ]
    if arch:
        cmd[1:1] = ["-arch", arch]
    if sanitize:
        cmd[1:1] = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"]
    res = subprocess.run(cmd, capture_output=True, text=True, check=False)
    if arch and res.returncode != 0 and "unknown target" in res.stderr:
        pytest.skip(f"cannot target {arch}")
    assert res.returncode == 0, res.stderr
    run = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
    if arch and run.returncode != 0 and "Bad CPU type" in run.stderr:
        pytest.skip(f"cannot run {arch} binaries here")
    assert run.returncode == 0, run.stdout + run.stderr
    assert "sat_common OK" in run.stdout


def test_c_suite_native(tmp_path: Path) -> None:
    _compile_and_run(tmp_path, None, sanitize=False)


def test_c_suite_native_sanitized(tmp_path: Path) -> None:
    # ASan tolerates the stack switch for this suite (one fiber, no unwinding).
    _compile_and_run(tmp_path, None, sanitize=True)


@pytest.mark.parametrize("arch", ["arm64", "x86_64"])
def test_c_suite_each_host_abi(tmp_path: Path, arch: str) -> None:
    if shutil.which("sw_vers") is None:
        pytest.skip("multi-arch builds are checked on macOS")
    _compile_and_run(tmp_path, arch, sanitize=False)


def test_crc32_matches_zlib_reference() -> None:
    # The C suite checks these vectors; zlib confirms them on the host side.
    assert zlib.crc32(b"123456789") == 0xCBF43926
    assert zlib.crc32(b"The quick brown fox jumps over the lazy dog") == 0x414FA339


def test_pad_script_parses_two_ports_and_comments() -> None:
    lines = pad_script.parse(
        "# boot\n60:-\n2:A\n30:SM/S  # soft return, P2 start\n5:UL/BC\n"
    )
    assert lines == [
        pad_script.Line(60, "", ""),
        pad_script.Line(2, "A", ""),
        pad_script.Line(30, "SM", "S"),
        pad_script.Line(5, "UL", "BC"),
    ]
    assert pad_script.total_ticks(lines) == 97
    assert pad_script.saturn_mask("SM") == 0x0800 | 0x0008 | 0x0080
    assert pad_script.saturn_mask("UDLR") == 0xF000


def test_pad_script_accepts_step_core_spans() -> None:
    # A line with no '/' leaves P2 idle (tools/genesis/step_core.c spans).
    assert pad_script.parse("120:SABC\n") == [pad_script.Line(120, "SABC", "")]


@pytest.mark.parametrize("bad", ["0:A", "x:A", "5", "5:Q", "5:AA", "5:A/", "5:"])
def test_pad_script_rejects_malformed_lines(bad: str) -> None:
    with pytest.raises(ValueError):
        pad_script.parse(bad)


def test_pad_script_emits_c_and_splits_long_lines() -> None:
    text = pad_script.emit_c(pad_script.parse("70000:-/A\n"), "t.pad")
    assert "{ 65535u, { 0x0000u, 0x0400u } }" in text
    assert "{ 4465u, { 0x0000u, 0x0400u } }" in text


# High WRAM addresses `src/` may name: the BIOS area below the program and
# the program's own load address (exec_switch, IP). g_wram, g_core_pak, the
# fiber stack and the scratch area are .bss arrays placed by the linker
# (master plan §3.2); a literal for any of them fails M0.2. Any spelling
# counts (0x060E0000, 0x60E0000, 0x260E0000), and so does a High WRAM base
# used in arithmetic (`0x06000000 + off`), whatever its offset.
HEX_LITERAL = re.compile(r"\b0[xX]([0-9A-Fa-f]+)(?:UL|ul|U|u|L)?\b(\s*[+|])?")
HIGH_WRAM_BASES = (0x06000000, 0x26000000)  # cached, cache-through
ALLOWED_HIGH_WRAM = range(0x00000, 0x04001)  # 0x06000000 .. 0x06004000


def high_wram_offenders(line: str) -> list[str]:
    found = []
    for match in HEX_LITERAL.finditer(line):
        value = int(match.group(1), 16)
        if value & 0xFFF00000 not in HIGH_WRAM_BASES:
            continue
        if match.group(2) or value & 0x000FFFFF not in ALLOWED_HIGH_WRAM:
            found.append(match.group(0).strip())
    return found


@pytest.mark.parametrize(
    "line,bad",
    [
        ("#define G (0x060E0000u)", True),
        ("x = 0x60E0000;", True),
        ("p = 0x260905C0UL;", True),
        ("p = (void *)(0x06000000 + off);", True),
        ("v = 0x06000358;", False),
        ("load = 0x06004000;", False),
        ("crc = 0xEDB88320u;", False),
        ("a = 0x002FEF00;", False),
    ],
)
def test_high_wram_scan_catches_every_spelling(line: str, bad: bool) -> None:
    assert bool(high_wram_offenders(line)) is bad


def test_src_names_no_high_wram_region_address() -> None:
    offenders = []
    for path in sorted((REPO_ROOT / "src").rglob("*")):
        if path.suffix not in {".c", ".h", ".S", ".inc", ".x"}:
            continue
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            for literal in high_wram_offenders(line):
                offenders.append(f"{path.relative_to(REPO_ROOT)}:{number}: {literal}")
    assert not offenders, "High WRAM region addresses in src/:\n" + "\n".join(offenders)


def test_pad_script_compact_route_decodes_to_the_same_ticks() -> None:
    import re

    lines = pad_script.parse("600:-\n3:A/B\n2:-\n300:-/S\n1:A/B\n")
    text = pad_script.emit_compact(lines, "t.pad", "k_r")
    pads_body = text.split("k_r_pads[][2] = {", 1)[1].split("};", 1)[0]
    pads = [
        (int(a, 16), int(b, 16))
        for a, b in re.findall(r"0x([0-9A-F]{4})u, 0x([0-9A-F]{4})u", pads_body)
    ]
    spans_body = text.split("k_r[][2] = {", 1)[1].split("};", 1)[0]
    spans = [
        (int(t), int(k)) for t, k in re.findall(r"\{ (\d+)u, (\d+)u \}", spans_body)
    ]
    assert len(pads) == 3  # idle, A/B, -/S once each
    assert all(1 <= t <= 255 for t, _ in spans)
    got = [pads[k] for t, k in spans for _ in range(t)]
    want = [
        (pad_script.saturn_mask(line.p1), pad_script.saturn_mask(line.p2))
        for line in lines
        for _ in range(line.ticks)
    ]
    assert got == want
