"""Host C11 unit-test and portability checks for the clean-room Mega Drive runtime."""

from __future__ import annotations

import re
import shutil
import subprocess
from pathlib import Path

import pytest

REPO_ROOT = Path(__file__).resolve().parents[2]
MDRT_DIR = REPO_ROOT / "tools" / "host_ref" / "mdrt"
NATIVE_DIR = REPO_ROOT / "tools" / "host_ref" / "sor2_lifted_seed"
# The FM channels that SOR1.BIN plays over a stream, as its Makefile gives them.
SOR1_FX_MASK = re.findall(
    r"-DSAT_AUDIO_FX_FM_MASK=\S+",
    (REPO_ROOT / "saturn" / "disc" / "Makefile").read_text(encoding="utf-8"),
)
FORBIDDEN_PORTABILITY_TOKENS = ("stdio.h", "malloc", "calloc", "realloc", "free")


def _find_c_compiler() -> str | None:
    return shutil.which("clang") or shutil.which("cc")


def test_mdrt_sources_avoid_stdio_and_heap_allocation() -> None:
    # The runtime core only: the host runners (run_mdrt.c, replay_*.c, ...) share
    # tools/host_ref/mdrt/ since M0.1 and may use stdio.
    core = [
        p
        for pattern in ("m68k*.[ch]", "md_*.[ch]", "mdrt_*.h")
        for p in MDRT_DIR.glob(pattern)
    ]
    files = sorted(core) + sorted(NATIVE_DIR.rglob("*.[ch]"))
    assert files
    for path in files:
        text = path.read_text(encoding="utf-8")
        for token in FORBIDDEN_PORTABILITY_TOKENS:
            assert token not in text, f"{path.name} contains forbidden token {token!r}"


@pytest.mark.parametrize(
    ("test_rel", "srcs"),
    [
        ("tests/c/test_m68k.c", ("tools/host_ref/mdrt/m68k.c",)),
        ("tests/c/test_m68k_timing.c", ("tools/host_ref/mdrt/m68k.c",)),
        (
            "tests/c/test_md_vdp.c",
            ("tools/host_ref/mdrt/md_vdp.c", "tools/host_ref/mdrt/md_render.c"),
        ),
        (
            "tests/c/test_sor2_render.c",
            ("saturn/port/sor2_render.c", "tools/host_ref/mdrt/md_vdp.c"),
        ),
        (
            "tests/c/test_sor2_draw.c",
            (
                "src/sor2/render/sor2_draw.c",
                "saturn/port/sor2_render.c",
                "tools/host_ref/mdrt/md_vdp.c",
            ),
        ),
        ("tests/c/test_sor2_draw_limits.c", ("src/sor2/render/sor2_draw.c",)),
        ("tests/c/test_sor1_draw_masks.c", ()),
        (
            "tests/c/test_sor2_vdp_port.c",
            ("src/sor2/render/sor2_vdp_port.c", "tools/host_ref/mdrt/md_vdp.c"),
        ),
        ("tests/c/test_sor1_vdp_port.c", ("tools/host_ref/mdrt/md_vdp.c",)),
        (
            "tests/c/test_sor1_rnd.c",
            (
                "src/sor2/render/sor2_vdp_port.c",
                "tools/host_ref/mdrt/md_vdp.c",
                "tools/host_ref/mdrt/md_render.c",
            ),
        ),
        ("tests/c/test_md_dac.c", ("tools/host_ref/mdrt/md_dac.c",)),
        (
            "tests/c/test_md_dac_flag.c",
            ("tools/host_ref/mdrt/md_dac.c", "tests/c/md_dac_ref.c"),
        ),
        (
            "tests/c/test_md_bus.c",
            (
                "tools/host_ref/mdrt/md_bus.c",
                "tools/host_ref/mdrt/m68k.c",
                "tools/host_ref/mdrt/md_vdp.c",
                "tools/host_ref/mdrt/md_dac.c",
            ),
        ),
        (
            "tests/c/test_md_lag_free.c",
            (
                "tools/host_ref/mdrt/md_bus.c",
                "tools/host_ref/mdrt/m68k.c",
                "tools/host_ref/mdrt/md_vdp.c",
                "tools/host_ref/mdrt/md_dac.c",
            ),
        ),
        (
            "tests/c/test_hold_life.c",
            (
                "tools/host_ref/mdrt/md_bus.c",
                "tools/host_ref/mdrt/m68k.c",
                "tools/host_ref/mdrt/md_vdp.c",
                "tools/host_ref/mdrt/md_dac.c",
            ),
        ),
        ("tests/c/test_aot_shift.c", ()),
        ("tests/c/test_aot_div.c", ("tools/host_ref/mdrt/m68k.c",)),
        (
            "tests/c/test_ym_scsp.c",
            (
                "src/audio/ym_scsp.c",
                "tools/host_ref/mdrt/m68k.c",
                "tools/host_ref/mdrt/md_dac.c",
            ),
        ),
        ("tests/c/test_ym_scsp_direct.c", ("src/audio/ym_scsp.c",)),
        (
            "tests/c/test_sat_audio_key.c",
            ("src/audio/ym_scsp.c", "src/common/sat_crc32.c"),
        ),
        (
            "tests/c/test_sat_audio_key.c",
            (
                "src/audio/ym_scsp.c",
                "src/common/sat_crc32.c",
                "-DFX_FM4=1",
                *SOR1_FX_MASK,
            ),
        ),
        (
            "tests/c/test_sat_audio_stream.c",
            ("src/audio/ym_scsp.c", "src/common/sat_crc32.c"),
        ),
        ("tests/c/test_sat_exec.c", ("src/common/sat_crc32.c",)),
        ("tests/c/test_sat_hw_frt.c", ()),
        ("tests/c/test_sat_cd.c", ()),
        ("tests/c/test_sat_loading_bar.c", ()),
        ("tests/c/test_sat_pak.c", ("src/common/sat_pak_table.c",)),
        ("tests/c/test_ov_text.c", ("src/common/sor_game_mem.c",)),
        (
            "tests/c/test_ov_text.c",
            ("src/common/sor_game_mem.c", "-DSOR1_RENDER", "-DSOR1_SLICE"),
        ),
        ("tests/c/test_sor1_sat_sound.c", ("src/common/sor_game_mem.c",)),
        ("tests/c/test_sor1_sat_provider.c", ("src/common/sor_game_mem.c",)),
        ("tests/c/test_sor2_sat_provider.c", ()),
        ("tests/c/test_sor2_options_levels.c", ("src/common/sor_game_mem.c",)),
        (
            "tests/c/test_sor1_sat_load.c",
            (
                "src/sor1/game/sor1_data.c",
                "src/common/sat_crc32.c",
                "src/common/sat_pak_table.c",
                "src/common/sat_spak.c",
                "src/common/sor_game_mem.c",
            ),
        ),
        (
            "tests/c/test_sor1_sat_user.c",
            (
                "src/sor1/game/sor1_b05.c",
                "src/sor1/game/sor1_b18.c",
                "src/sor1/game/sor1_b65.c",
                "src/common/sor_game_mem.c",
            ),
        ),
        ("tests/c/test_sor1_sat_pause.c", ()),
        ("tests/c/test_sat_sound_provider.c", ("src/common/sat_sound_provider.c",)),
        ("tests/c/test_replay.c", ("tools/host_ref/mdrt/m68k.c",)),
        ("tests/c/test_native.c", ("tools/host_ref/mdrt/m68k.c",)),
        ("tests/c/test_hwcost_format.c", ("saturn/hwcost/rows.c",)),
        ("tests/c/test_sampler_index.c", ()),
        ("tests/c/test_sat_audio_layout.c", ()),
        ("tests/c/test_card_text.c", ("saturn/card/card_text.c",)),
        (
            "tests/c/test_card_write.c",
            ("saturn/card/card_write.c", "saturn/card/card_text.c"),
        ),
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
        "-Wno-unknown-attributes",  # clang: GCC's optimize("Os") in sor2_rnd.c
        "-O2",
        f"-I{MDRT_DIR}",
        f"-I{REPO_ROOT / 'src' / 'audio'}",
        f"-I{REPO_ROOT / 'src' / 'common'}",
        f"-I{REPO_ROOT / 'src' / 'sor1' / 'game'}",
        f"-I{REPO_ROOT / 'src' / 'sor1' / 'sound'}",
        f"-I{REPO_ROOT / 'src' / 'sor2' / 'game'}",
        f"-I{REPO_ROOT / 'src' / 'sor2' / 'render'}",
        f"-I{REPO_ROOT / 'src' / 'sor2' / 'sound'}",
        f"-I{REPO_ROOT / 'tests' / 'parity' / 'host_yaul'}",
        str(REPO_ROOT / test_rel),
        *(src if src.startswith("-D") else str(REPO_ROOT / src) for src in srcs),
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
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "run_mdrt.c"),
            *(
                str(MDRT_DIR / name)
                for name in (
                    "m68k.c",
                    "md_bus.c",
                    "md_vdp.c",
                    "md_render.c",
                    "md_dac.c",
                )
            ),
        ],
        [
            "-DMDRT_NATIVE_SOR2",
            "-DREPLAY_NO_AOT",
            f"-I{NATIVE_DIR}",
            f"-I{REPO_ROOT / 'tools' / 'host_ref' / 'mdrt'}",
            str(REPO_ROOT / "tools" / "host_ref" / "mdrt" / "replay_run.c"),
            str(MDRT_DIR / "m68k.c"),
        ],
    ]
    for index, extra in enumerate(builds):
        for mutant in ([], ["-DSOR2_MUTANT"], ["-DSOR2_FORCE_INTERPRETER"]):
            cmd = [
                compiler,
                *flags,
                *mutant,
                *extra,
                *natives,
                "-o",
                str(tmp_path / f"build{index}"),
            ]
            res = subprocess.run(cmd, capture_output=True, text=True, check=False)
            assert res.returncode == 0, res.stderr


def _build_host_tool(tmp_path: Path, name: str, *more: str) -> Path:
    compiler = _find_c_compiler()
    if compiler is None:
        pytest.skip("C compiler not available")
    exe = tmp_path / name
    names = (name, "m68k", "md_bus", "md_vdp", "md_dac", *more)
    sources = [str(MDRT_DIR / f"{source}.c") for source in names]
    cmd = [compiler, "-std=c11", "-O2", f"-I{MDRT_DIR}", *sources, "-o", str(exe)]
    res = subprocess.run(cmd, capture_output=True, text=True, check=False)
    assert res.returncode == 0, res.stderr
    return exe


def _write_rom(
    tmp_path: Path, before: int = 0x0A, game: bytes = b"MK 00001019-"
) -> Path:
    """A made-up cartridge under a game's code. It keeps the console's version
    register at $FF0000, waits out some frames in SoR1's mode `before`, then sets
    mode $10 (the menu) and stays there."""
    code = bytes.fromhex(
        "13F900A1000100FF0000"  # move.b $A10001,$FF0000
        f"33FC{before:04X}00FFFF00"  # move.w #before,$FFFF00
        "203C00080000"  # move.l #$80000,d0
        "538066FC"  # subq.l #1,d0; bne: several frames
        "33FC001000FFFF00"  # move.w #$10,$FFFF00
        "60FE"  # bra to itself
    )
    rom = bytearray(0x1000)
    rom[0:8] = (0x00FF0000).to_bytes(4, "big") + (0x200).to_bytes(4, "big")
    rom[0x180 : 0x180 + len(game)] = game
    rom[0x200 : 0x200 + len(code)] = code
    path = tmp_path / "rom"
    path.write_bytes(rom)
    return path


# The version register ($A10001): bit 7 overseas, bit 6 PAL.
USA, JAPAN, EUROPE = 0x80, 0x00, 0xC0


@pytest.mark.parametrize(
    ("region", "argument", "before", "want", "version"),
    [
        ("ntsc-u", "4", 0x0A, 3, USA),
        ("ntsc-j", "8", 0x0A, 7, JAPAN),
        ("pal", "4", 0x12, 0, EUROPE),
        ("ntsc-u", "9", 0x0A, 0, USA),
    ],
)
def test_run_mdrt_start_stage_and_region(
    tmp_path: Path, region: str, argument: str, before: int, want: int, version: int
) -> None:
    """--start-stage sets SoR1's stage word when the menu (mode $10) opens, but not
    on the way back from the options (mode $12); the region picks the console."""
    exe = _build_host_tool(tmp_path, "run_mdrt", "md_render")
    rom = _write_rom(tmp_path, before)
    final = tmp_path / "wram"
    cmd = [str(exe), "--start-stage", argument, "--no-ppm", "--wram-final", str(final)]
    cmd += [region, str(rom), str(tmp_path / "run"), "200:-"]
    res = subprocess.run(cmd, capture_output=True, text=True, check=False)
    assert res.returncode == 0, res.stdout + res.stderr
    wram = final.read_bytes()
    assert wram[0xFF00:0xFF04] == bytes([0, 0x10, 0, want])
    assert wram[0] & 0xC0 == version


def test_run_mdrt_start_stage_refuses_other_games(tmp_path: Path) -> None:
    exe = _build_host_tool(tmp_path, "run_mdrt", "md_render")
    rom = _write_rom(tmp_path, game=b"GM MK-1563 -00")
    cmd = [str(exe), "--start-stage", "4", "--no-ppm"]
    cmd += ["ntsc-u", str(rom), str(tmp_path / "run"), "1:-"]
    res = subprocess.run(cmd, capture_output=True, text=True, check=False)
    assert res.returncode != 0
    assert "--start-stage" in res.stderr


def test_bot_server_switches(tmp_path: Path) -> None:
    """Each switch reaches the console, and bad ones are refused."""
    exe = _build_host_tool(tmp_path, "bot_server")
    rom = _write_rom(tmp_path)
    wram = tmp_path / "wram"

    def serve(*switches: str, spans: str = "200:-") -> tuple[int, list[str]]:
        cmd = [str(exe), *switches, str(rom)]
        talk = f"run {spans}\nwram {wram}\nquit\n"
        res = subprocess.run(
            cmd, input=talk, capture_output=True, text=True, check=False
        )
        return res.returncode, res.stdout.splitlines()

    for switches, version, stage in (
        ((), USA, 0),
        (("--japan",), JAPAN, 0),
        (("--europe",), EUROPE, 0),
        (("--start-stage", "7"), USA, 6),
    ):
        code, lines = serve(*switches)
        assert code == 0 and lines[0].startswith("ok 200 0 "), (switches, lines)
        got = wram.read_bytes()
        assert got[0] & 0xC0 == version, switches
        assert got[0xFF00:0xFF04] == bytes([0, 0x10, 0, stage]), switches

    # X is a button of the six-button pad only.
    assert serve(spans="1:X")[1][0] == "error span"
    assert serve("--six-button", spans="1:X")[1][0].startswith("ok 1 0 ")

    assert serve("--japan", "--europe") == (2, [])
    # --start-stage takes 1 to 8 and refuses anything else, not only 9.
    for value in ("0", "9", "x", "3x", "-1", "18", ""):
        assert serve("--start-stage", value) == (2, []), value
    for value in ("1", "8"):
        assert serve("--start-stage", value, spans="1:-")[0] == 0, value
