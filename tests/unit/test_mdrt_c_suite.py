"""Host C11 unit-test and portability checks for the clean-room Mega Drive runtime."""

from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

REPO_ROOT = Path(__file__).resolve().parents[2]
MDRT_DIR = REPO_ROOT / "src" / "mdrt"
NATIVE_DIR = REPO_ROOT / "src" / "native"
FORBIDDEN_PORTABILITY_TOKENS = ("stdio.h", "malloc", "calloc", "realloc", "free")


def _find_c_compiler() -> str | None:
    return shutil.which("clang") or shutil.which("cc")


def test_mdrt_sources_avoid_stdio_and_heap_allocation() -> None:
    files = sorted(MDRT_DIR.glob("*.[ch]")) + sorted(NATIVE_DIR.rglob("*.[ch]"))
    assert files
    for path in files:
        text = path.read_text(encoding="utf-8")
        for token in FORBIDDEN_PORTABILITY_TOKENS:
            assert token not in text, f"{path.name} contains forbidden token {token!r}"


@pytest.mark.parametrize(
    ("test_rel", "srcs"),
    [
        ("tests/c/test_m68k.c", ("src/mdrt/m68k.c",)),
        ("tests/c/test_m68k_timing.c", ("src/mdrt/m68k.c",)),
        ("tests/c/test_md_vdp.c", ("src/mdrt/md_vdp.c", "src/mdrt/md_render.c")),
        ("tests/c/test_sor2_render.c", ("saturn/port/sor2_render.c", "src/mdrt/md_vdp.c")),
        ("tests/c/test_md_dac.c", ("src/mdrt/md_dac.c",)),
        ("tests/c/test_md_dac_flag.c", ("src/mdrt/md_dac.c", "tests/c/md_dac_ref.c")),
        (
            "tests/c/test_md_bus.c",
            ("src/mdrt/md_bus.c", "src/mdrt/m68k.c", "src/mdrt/md_vdp.c", "src/mdrt/md_dac.c"),
        ),
        ("tests/c/test_aot_shift.c", ()),
        ("tests/c/test_aot_div.c", ("src/mdrt/m68k.c",)),
        ("tests/c/test_ym_scsp.c", ("src/audio/ym_scsp.c", "src/mdrt/m68k.c", "src/mdrt/md_dac.c")),
        ("tests/c/test_replay.c", ("src/mdrt/m68k.c",)),
        ("tests/c/test_native.c", ("src/mdrt/m68k.c",)),
        ("tests/c/test_hwcost_format.c", ("saturn/hwcost/rows.c",)),
        ("tests/c/test_sampler_index.c", ()),

        ("tests/c/test_card_text.c", ("saturn/card/card_text.c",)),
        ("tests/c/test_card_write.c", ("saturn/card/card_write.c", "saturn/card/card_text.c")),
    ],
)
def test_mdrt_c_unit_suites_compile_and_pass(
    tmp_path: Path, test_rel: str, srcs: tuple[str, ...]
) -> None:
    compiler = _find_c_compiler()
    if compiler is None:
        pytest.skip("C compiler not available")

    exe = tmp_path / Path(test_rel).stem
    cmd = [
        compiler,
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-O2",
        f"-I{MDRT_DIR}",
        f"-I{REPO_ROOT / 'src' / 'audio'}",
        str(REPO_ROOT / test_rel),
        *(str(REPO_ROOT / src) for src in srcs),
        "-o",
        str(exe),
    ]
    compile_res = subprocess.run(cmd, capture_output=True, text=True, check=False)
    assert compile_res.returncode == 0, compile_res.stderr

    run_res = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
    assert run_res.returncode == 0, run_res.stdout + run_res.stderr


def test_native_routines_and_their_replay_tool_compile(tmp_path: Path) -> None:
    """The second game's native routines build with the runtime and with the
    replay harness's native candidate (running them needs the cartridge)."""
    compiler = _find_c_compiler()
    if compiler is None:
        pytest.skip("C compiler not available")
    flags = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", f"-I{MDRT_DIR}"]
    natives = [str(path) for path in sorted((NATIVE_DIR / "sor2").glob("*.c"))]
    assert natives
    builds = [
        [
            "-DMDRT_NATIVE_SOR2",
            str(REPO_ROOT / "tools" / "mdrt" / "run_mdrt.c"),
            *(str(MDRT_DIR / name) for name in
              ("m68k.c", "md_bus.c", "md_vdp.c", "md_render.c", "md_dac.c")),
        ],
        [
            "-DMDRT_NATIVE_SOR2",
            "-DREPLAY_NO_AOT",
            f"-I{NATIVE_DIR}",
            f"-I{REPO_ROOT / 'tools' / 'mdrt'}",
            str(REPO_ROOT / "tools" / "mdrt" / "replay_run.c"),
            str(MDRT_DIR / "m68k.c"),
        ],
    ]
    for index, extra in enumerate(builds):
        for mutant in ([], ["-DSOR2_MUTANT"], ["-DSOR2_FORCE_INTERPRETER"]):
            cmd = [compiler, *flags, *mutant, *extra, *natives, "-o",
                   str(tmp_path / f"build{index}")]
            res = subprocess.run(cmd, capture_output=True, text=True, check=False)
            assert res.returncode == 0, res.stderr
