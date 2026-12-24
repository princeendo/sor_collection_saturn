"""The launcher's shelf (M1.2): the menu logic's C suite, and what a disc's
MANIFEST.BIN lets it launch."""

from __future__ import annotations

import re
import shutil
import subprocess
import zlib
from pathlib import Path

import pytest

from tools.disc import manifest
from tools.pack.rom_catalog import EDITIONS

REPO = Path(__file__).resolve().parents[2]
NATIVE = b"a native game"
_HEAD = b"SADP".ljust(60, b"\0")
TRACK = _HEAD + zlib.crc32(_HEAD).to_bytes(4, "big")
STUB = b"SOR%d.BIN stub game"


@pytest.fixture(scope="module")
def shelf(tmp_path_factory: pytest.TempPathFactory) -> Path:
    if shutil.which("clang") is None:
        pytest.skip("clang not available")
    exe = tmp_path_factory.mktemp("shelf") / "test_shelf_model"
    common = REPO / "src" / "common"
    subprocess.run(
        [
            *("clang", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1"),
            *("-fsanitize=address,undefined", "-fno-sanitize-recover=all"),
            *("-DSAT_PAD_HOST", f"-I{common}", f"-I{REPO / 'src' / 'launcher'}"),
            str(REPO / "tests" / "c" / "test_shelf_model.c"),
            str(REPO / "src" / "launcher" / "shelf_model.c"),
            *(str(common / n) for n in ("sat_crc32.c", "sat_save.c", "sat_pad.c")),
            *("-o", str(exe)),
        ],
        check=True,
    )
    return exe


def test_c_suite(shelf: Path) -> None:
    run = subprocess.run([str(shelf)], capture_output=True, text=True, check=False)
    assert run.returncode == 0, run.stdout + run.stderr
    assert "shelf_model OK" in run.stdout


def disc(present: set[str], native: set[int], packs: tuple[str, ...]) -> bytes:
    return manifest.build(
        [
            ("LAUNCHER.BIN", b"l"),
            *((f"SOR{g}.BIN", NATIVE if g in native else STUB) for g in (1, 2, 3)),
        ],
        [("AUDIO/S1_81.ADP", TRACK), *((p, p.encode()) for p in packs)],
        [(eid, game, name in present, 7) for name, eid, game, _ in EDITIONS],
    )


ALL = {name for name, *_ in EDITIONS}
EVERY_PACK = manifest.SOR1_PACKS + manifest.SOR2_PACKS + manifest.SOR2J_PACKS


@pytest.mark.parametrize(
    ("present", "native", "packs", "want"),
    [
        (ALL, {2}, EVERY_PACK, {"SOR2_USA", "SOR2_JP", "SOR2_EU"}),
        (ALL, set(), EVERY_PACK, set()),  # the stubs
        (ALL, {1, 2, 3}, EVERY_PACK, ALL - {"SOR3_USA", "SOR3_JP", "SOR3_EU"}),
        ({"SOR1_USA", "SOR1_JP"}, {1, 2}, EVERY_PACK, {"SOR1_USA", "SOR1_JP"}),
        (ALL, {1, 2}, manifest.SOR2_PACKS, {"SOR2_USA"}),
        (ALL, {1, 2}, manifest.SOR2J_PACKS, {"SOR2_JP", "SOR2_EU"}),
        (ALL, {2}, manifest.SOR2_PACKS[1:], set()),  # one pack is missing
        (ALL, {2}, manifest.SOR2_PACKS[:-1], set()),
    ],
)
def test_only_complete_native_games_are_playable(
    present: set[str],
    native: set[int],
    packs: tuple[str, ...],
    want: set[str],
    shelf: Path,
    tmp_path: Path,
) -> None:
    blob = disc(present, native, packs)
    number = {name: eid for name, eid, *_ in EDITIONS}
    rows = manifest.parse_extension(blob)["editions"]
    assert {e["id"] for e in rows if e["playable"]} == {number[n] for n in want}

    def read(data: bytes) -> int:
        (tmp_path / "m").write_bytes(data)
        run = [str(shelf), str(tmp_path / "m")]
        return int(subprocess.run(run, capture_output=True, check=True).stdout)

    assert read(blob) == sum(1 << number[n] for n in want)
    # A damaged or cut-off extension: nothing can be launched.
    damaged = bytearray(blob)
    damaged[8 + 4 * 24 + 4 + 12 + 3] ^= 1
    assert read(bytes(damaged)) == 0

    def resealed(offset: int, value: int) -> bytes:
        ext = bytearray(blob[8 + 4 * 24 + 4 : -4])
        ext[offset] = value
        head = blob[: 8 + 4 * 24 + 4]
        return head + bytes(ext) + zlib.crc32(ext).to_bytes(4, "big")

    assert read(resealed(12 + 3, 1)) == read(blob) | 1  # the CRC is right again
    assert read(resealed(0, 0)) == 0  # not an extension
    ninth = bytearray(resealed(12, len(EDITIONS)))  # an edition nobody knows
    assert read(bytes(ninth)) == read(blob) & ~1


def test_the_stub_says_so() -> None:
    text = (REPO / "src" / "stub_game" / "main.c").read_bytes()
    assert manifest.STUB_MARK in text
    for path in (REPO / "src").rglob("*.c"):
        if path.parent.name != "stub_game":
            assert manifest.STUB_MARK not in path.read_bytes(), path


def test_the_listed_packs_are_the_ones_the_games_open_and_the_packers_make() -> None:
    game = (REPO / "src/sor2/saturn/sor2_sat_main.c").read_text(encoding="utf-8")
    opened = set(re.findall(r'"(SOR2/[A-Z0-9_]+\.PAK)"', game))
    opened.discard("SOR2/NAME.PAK")  # a comment's
    assert set(manifest.SOR2_PACKS) == opened
    packer = (REPO / "tools/pack/pack_sor1.py").read_text(encoding="utf-8")
    made = set(re.findall(r'^        "([A-Z]+\.PAK)": ', packer, re.MULTILINE))
    assert set(manifest.SOR1_PACKS) == {f"SOR1/{n}" for n in made}


def test_every_pack_a_game_opens_is_collected_from_the_disc(tmp_path: Path) -> None:
    want = {p for packs in manifest.EDITION_PACKS.values() for p in packs}
    want |= {"AUDIO/S1_81.ADP", "GALLERY/COVERS.PAK"}
    for name in want | {"SOR2/README.TXT"}:
        (tmp_path / name).parent.mkdir(exist_ok=True)
        (tmp_path / name).write_bytes(name.encode())
    assert dict(manifest.collect_packs(tmp_path)) == {n: n.encode() for n in want}


def test_a_scripted_build_gets_the_text_shelf_unless_told_otherwise() -> None:
    """The gates' recorded pads launch with the first A."""
    script = (REPO / "saturn/disc/build_collection.sh").read_text(encoding="utf-8")
    line = next(x for x in script.splitlines() if "-DLAUNCHER_GATE" in x)
    for scripted, shelf_on, want in ((0, "", 0), (1, "", 1), (1, "1", 0)):
        test = line.strip().replace("sat_pad_script.inc", "/etc/hosts")
        if not scripted:
            test = test.replace("/etc/hosts", "/no/such/file")
        run = subprocess.run(
            ["sh", "-ec", f"flags=; {test}; echo $flags"],
            env={"PAD_SHELF": shelf_on},
            capture_output=True,
            text=True,
            check=True,
        )
        assert ("LAUNCHER_GATE" in run.stdout) == bool(want)
