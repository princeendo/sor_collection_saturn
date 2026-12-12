"""Native routine benchmark (EXP-0044): the host tools and the Saturn
program's native variants compile (running them needs the cartridge)."""

from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

REPO_ROOT = Path(__file__).resolve().parents[2]
MDRT_DIR = REPO_ROOT / "tools" / "host_ref" / "mdrt"
NATIVE_DIR = REPO_ROOT / "tools" / "host_ref" / "sor2_lifted_seed"
NATBENCH_DIR = REPO_ROOT / "saturn" / "natbench"
TOOLS_DIR = REPO_ROOT / "tools" / "host_ref" / "mdrt"
FLAGS = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", f"-I{MDRT_DIR}"]
NATIVE_FILES = ("020d0e", "020df4", "021dd8", "021e98", "021f6a", "natives")


def _compiler() -> str:
    compiler = shutil.which("clang") or shutil.which("cc")
    if compiler is None:
        pytest.skip("C compiler not available")
    return compiler


def _run(cmd: list[str]) -> None:
    res = subprocess.run(cmd, capture_output=True, text=True, check=False)
    assert res.returncode == 0, res.stderr


def test_natbench_host_tools_compile(tmp_path: Path) -> None:
    compiler = _compiler()
    mdrt = [
        str(MDRT_DIR / name)
        for name in ("m68k.c", "md_bus.c", "md_vdp.c", "md_render.c", "md_dac.c")
    ]
    natives = [str(path) for path in sorted((NATIVE_DIR / "sor2").glob("*.c"))]
    _run(
        [
            compiler,
            *FLAGS,
            f"-I{TOOLS_DIR}",
            "-DMDRT_TRACE_HOOK",
            str(TOOLS_DIR / "natbench_capture.c"),
            *mdrt,
            "-o",
            str(tmp_path / "capture"),
        ]
    )
    _run(
        [
            compiler,
            *FLAGS,
            f"-I{TOOLS_DIR}",
            "-DMDRT_TRACE_HOOK",
            str(TOOLS_DIR / "drawbench_capture.c"),
            *mdrt,
            "-o",
            str(tmp_path / "drawbench"),
        ]
    )
    _run(
        [
            compiler,
            *FLAGS,
            f"-I{TOOLS_DIR}",
            f"-I{NATIVE_DIR}",
            f"-I{NATBENCH_DIR}",
            "-DREPLAY_NO_AOT",
            "-DMDRT_NATIVE_SOR2",
            "-DNAT_CHECK_ALIGN",
            str(TOOLS_DIR / "natbench_pack.c"),
            mdrt[0],
            *natives,
            "-o",
            str(tmp_path / "pack"),
        ]
    )


@pytest.mark.parametrize("variant", ["lean", "check"])
def test_natbench_native_variants_compile(tmp_path: Path, variant: str) -> None:
    """The wrappers saturn/natbench/build.sh writes, laid out as there."""
    compiler = _compiler()
    work = tmp_path / "work"
    shutil.copytree(NATIVE_DIR, work / "native")
    shutil.copy(NATBENCH_DIR / f"natbench_{variant}.h", work)
    objects = []
    for name in NATIVE_FILES:
        wrapper = work / f"{variant}_{name}.c"
        wrapper.write_text(
            f'#include "natbench_{variant}.h"\n#include "native/sor2/sor2_{name}.c"\n',
            encoding="utf-8",
        )
        obj = tmp_path / f"{variant}_{name}.o"
        _run(
            [
                compiler,
                *FLAGS,
                f"-I{work}",
                f"-I{work / 'native'}",
                "-c",
                str(wrapper),
                "-o",
                str(obj),
            ]
        )
        objects.append(obj)
    prefix = "lean" if variant == "lean" else "chk"
    symbols = subprocess.run(
        ["nm", *map(str, objects)], capture_output=True, text=True, check=True
    ).stdout
    assert f"{prefix}_natives" in symbols
    assert "sor2_natives" not in symbols


def test_liftbench_header_compiles(tmp_path: Path) -> None:
    """saturn/liftbench/liftbench.h (lift_call: every hot lifted entry) is
    not empty and compiles with the game header; host parity does not
    build it, so a bad merge of it shows here first."""
    compiler = _compiler()
    header = REPO_ROOT / "saturn" / "liftbench" / "liftbench.h"
    assert "lift_call" in header.read_text()
    src = tmp_path / "use.c"
    src.write_text(
        '#include "liftbench.h"\nint main(void) { lb_result_t r = 0; '
        "return lift_call(0u, (const uint32_t[8]){0}, "
        "(const uint32_t[8]){0}, &r) ? 1 : 0; }\n"
    )
    _run(
        [
            compiler,
            *FLAGS,
            f"-I{REPO_ROOT / 'saturn' / 'liftbench'}",
            f"-I{REPO_ROOT / 'src' / 'sor2' / 'game'}",
            f"-I{REPO_ROOT / 'src' / 'common'}",
            "-fsyntax-only",
            str(src),
        ]
    )
