"""SoR2's Saturn I/O shim against the reference bus (tests/c/test_sor2_sat_io.c).

Synthetic data only: the lifted pad readers run on md_bus.c and on the shim
for the same buttons; work RAM and the device reads must agree.
"""

from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

REPO_ROOT = Path(__file__).resolve().parents[2]
SOURCES = (
    "tests/c/test_sor2_sat_io.c",
    "src/sor2/saturn/sor2_sat_io.c",
    "src/sor2/saturn/sor2_sat_save.c",
    "src/sor2/saturn/sor2_sat_pause.c",
    "src/sor2/game/sor2_io_pads.c",
    "src/sor2/game/sor2_title_io.c",
    "src/sor2/render/sor2_vdp_port.c",
    "src/common/sat_pad.c",
    "tools/host_ref/mdrt/md_bus.c",
    "tools/host_ref/mdrt/m68k.c",
    "tools/host_ref/mdrt/md_vdp.c",
    "tools/host_ref/mdrt/md_dac.c",
)
INCLUDES = (
    "src/common",
    "src/sor2/game",
    "src/sor2/render",
    "src/sor2/saturn",
    "tools/host_ref/mdrt",
)


@pytest.mark.parametrize("sanitize", [False, True])
def test_sor2_sat_io(tmp_path: Path, sanitize: bool) -> None:
    compiler = shutil.which("clang") or shutil.which("cc")
    if compiler is None:
        pytest.skip("C compiler not available")
    exe = tmp_path / "test_sor2_sat_io"
    cmd = [
        compiler,
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-O2",
        "-DSAT_PAD_HOST",
        "-DSOR2_SAT_IO_NO_BOUNDARY",
        "-DSOR2_CHECK_ALIGN",
        *(f"-I{REPO_ROOT / d}" for d in INCLUDES),
        *(str(REPO_ROOT / s) for s in SOURCES),
        "-o",
        str(exe),
    ]
    if sanitize:
        cmd[1:1] = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"]
    res = subprocess.run(cmd, capture_output=True, text=True, check=False)
    assert res.returncode == 0, res.stderr
    run = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
    assert run.returncode == 0, run.stdout + run.stderr
    assert "sor2_sat_io OK" in run.stdout
