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
SOURCES = ("sat_crc32.c", "sat_pad.c", "sor_fiber.c", "sor_fiber_host.c")


def _compile_and_run(tmp_path: Path, arch: str | None, sanitize: bool) -> None:
    compiler = shutil.which("clang")
    if compiler is None:
        pytest.skip("clang not available")
    exe = tmp_path / f"test_sat_common_{arch or 'native'}"
    cmd = [compiler, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", "-DSAT_PAD_HOST",
           f"-I{COMMON}", str(REPO_ROOT / "tests" / "c" / "test_sat_common.c"),
           *(str(COMMON / s) for s in SOURCES), "-o", str(exe)]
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
    lines = pad_script.parse("# boot\n60:-\n2:A\n30:SM/S  # soft return, P2 start\n5:UL/BC\n")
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
# (master plan §3.2); a literal for any of them fails M0.2.
HIGH_WRAM = re.compile(r"0x(?:0|2)60([0-9A-Fa-f]{5})(?:UL|ul|U|u|L)?\b")
ALLOWED_HIGH_WRAM = range(0x00000, 0x04001)  # 0x06000000 .. 0x06004000


def test_src_names_no_high_wram_region_address() -> None:
    offenders = []
    for path in sorted((REPO_ROOT / "src").rglob("*")):
        if path.suffix not in {".c", ".h", ".S", ".inc", ".x"}:
            continue
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            for match in HIGH_WRAM.finditer(line):
                if int(match.group(1), 16) not in ALLOWED_HIGH_WRAM:
                    offenders.append(f"{path.relative_to(REPO_ROOT)}:{number}: {match.group(0)}")
    assert not offenders, "High WRAM region addresses in src/:\n" + "\n".join(offenders)
