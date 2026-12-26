"""The launcher's art packs (M1.1): committed art alone, the user's own files,
bad files, and the manifest. Every picture here is made by the test."""

from __future__ import annotations

import ctypes
import os
import shutil
import struct
import subprocess
import zlib
from pathlib import Path

import pytest

from tools.disc import manifest
from tools.pack import make_launcher_art as art
from tools.pack import pack_gallery, spak
from tools.pack.rom_catalog import EDITIONS

REPO = Path(__file__).resolve().parents[2]
SCRIPT = REPO / "saturn" / "disc" / "build_collection.sh"

RED, GREEN, BLUE = (248, 0, 0), (0, 248, 0), (0, 0, 248)
EDITION = {name: number for name, number, _, _ in EDITIONS}
needs_sips = pytest.mark.skipif(shutil.which("sips") is None, reason="needs macOS sips")


def solid(path: Path, colour: art.RGB, width: int = 32, height: int = 44) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(art.png([[colour] * width] * height))
    return path


def rgb1555(colour: art.RGB) -> bytes:
    r, g, b = (v >> 3 for v in colour)
    value = 0x8000 | b << 10 | g << 5 | r
    return (0x8421 if value == 0x8000 else value).to_bytes(2, "big")


def words(pixels: list[list[art.RGB]]) -> bytes:
    return b"".join(rgb1555(p) if p != art.KEY else b"\0\0" for r in pixels for p in r)


def entries(blob: bytes) -> dict[int, tuple[int, int, int, bytes]]:
    """id -> (width, height, offset, bytes)"""
    pack = spak.parse(blob)
    return {
        i: (size >> 16, size & 0xFFFF, at, pack.data[at : at + n])
        for i, size, at, n in pack.index
    }


def test_the_committed_art_is_what_the_generator_draws() -> None:
    def pixels(data: bytes) -> tuple[bytes, bytes]:
        at = data.index(b"IDAT")
        (size,) = struct.unpack_from(">I", data, at - 4)
        return data[16:29], zlib.decompress(data[at + 4 : at + 4 + size])

    drawn = art.pictures()
    committed = {
        str(p.relative_to(pack_gallery.ASSETS).with_suffix("")): p.read_bytes()
        for p in pack_gallery.ASSETS.rglob("*.png")
    }
    assert set(committed) == set(drawn)
    for name, rows in drawn.items():
        assert pixels(committed[name]) == pixels(art.png(rows)), name


def test_the_font_draws_every_character_differently() -> None:
    glyphs = [tuple(g) for g in art.font_rows()]
    assert len(glyphs) == len(set(glyphs)) == 96
    assert not any(glyphs[0]) and all(any(g) for g in glyphs[1:])


@pytest.fixture(scope="module")
def plain(tmp_path_factory: pytest.TempPathFactory) -> dict[str, bytes]:
    """The packs without a local/art folder."""
    return pack_gallery.build(tmp_path_factory.mktemp("art"))


@needs_sips
def test_clean_room_covers(plain: dict[str, bytes]) -> None:
    packs = plain
    assert list(packs) == ["COVERS.PAK", "SNDROOM.PAK"]
    pack = spak.parse(packs["COVERS.PAK"])
    assert (pack.kind, pack.data_offset) == (spak.KIND_COVERS, 2048)
    got = entries(packs["COVERS.PAK"])
    assert all(at % 2048 == 0 for _, _, at, _ in got.values())
    drawn = art.pictures()
    for name, number, game, _ in EDITIONS:
        japan = "_JP" if name.endswith("_JP") else ""
        for face, stem in enumerate((japan, f"{japan}_spine", "_back")):
            width, height, _, data = got[number << 4 | face]
            assert (width, height) == ((24 if face == 1 else 128), 176)
            assert data == words(drawn[f"covers/SOR{game}{stem}"]), (name, face)
    # One copy of a picture two editions share.
    assert got[EDITION["SOR2_USA"] << 4][2] == got[EDITION["SOR2_EU"] << 4][2]
    assert len({at for i, (_, _, at, _) in got.items() if i < 0x100}) == 15
    font = got[pack_gallery.FONT_ID]
    assert font[:2] == (8, 8) and font[3] == b"".join(map(bytes, art.font_rows()))
    icons = got[pack_gallery.ICONS_ID]
    assert icons[:2] == (16, 16) and icons[3] == words(drawn["icons"])
    assert b"\0\0" in icons[3] and len(icons[3]) == 512 * len(art.ICONS)


@needs_sips
def test_own_covers_replace_by_edition_then_game(
    tmp_path: Path, plain: dict[str, bytes]
) -> None:
    solid(tmp_path / "covers" / "SOR2.png", RED)
    solid(tmp_path / "covers" / "sor2_jp.png", GREEN)
    solid(tmp_path / "covers" / "SOR3_EU_spine.png", BLUE)
    solid(tmp_path / "covers" / "SOR1_back.png", (0, 0, 0))
    (tmp_path / "covers" / ".DS_Store").write_bytes(b"x")
    got = entries(pack_gallery.build(tmp_path)["COVERS.PAK"])
    before = entries(plain["COVERS.PAK"])
    changed = {
        EDITION["SOR2_USA"] << 4: RED,
        EDITION["SOR2_EU"] << 4: RED,
        EDITION["SOR2_JP"] << 4: GREEN,
        EDITION["SOR3_EU"] << 4 | 1: BLUE,
        EDITION["SOR1_USA"] << 4 | 2: (0, 0, 0),  # black stays opaque
        EDITION["SOR1_JP"] << 4 | 2: (0, 0, 0),
    }
    for i, (width, height, _, data) in got.items():
        if i in changed:
            assert data == rgb1555(changed[i]) * (width * height), hex(i)
        else:
            assert data == before[i][3], hex(i)


@needs_sips
def test_gallery_pages_are_tiled_in_name_order(tmp_path: Path) -> None:
    folder = tmp_path / "gallery" / "sor2"
    # 101 x 70: two columns and two rows of tiles, the last ones part filled,
    # and a width whose rows the BMP pads.
    page = [[(8 * (x // 8), 8 * (y // 8), 128) for x in range(101)] for y in range(70)]
    folder.mkdir(parents=True)
    (folder / "02.png").write_bytes(art.png(page))
    solid(folder / "01.png", RED, 768, 1152)
    solid(folder / "03.png", GREEN, 1000, 400)
    (tmp_path / "gallery" / "sor3").mkdir()  # no pages: no pack
    packs = pack_gallery.build(tmp_path)
    assert sorted(packs) == ["COVERS.PAK", "GAL_SOR2.PAK", "SNDROOM.PAK"]
    got = entries(packs["GAL_SOR2.PAK"])
    assert spak.parse(packs["GAL_SOR2.PAK"]).data_offset == 2048
    assert [v[:2] for v in got.values()] == [(384, 576), (101, 70), (576, 230)]
    assert [len(v[3]) for v in got.values()] == [54 * 8192, 4 * 8192, 36 * 8192]
    assert got[0][3] == rgb1555(RED) * (384 * 576)
    data = got[1][3]
    for y in range(128):
        for x in range(128):
            at = 8192 * (y // 64 * 2 + x // 64) + 2 * (y % 64 * 64 + x % 64)
            want = rgb1555(page[y][x]) if x < 101 and y < 70 else b"\0\0"
            assert data[at : at + 2] == want, (x, y)


@needs_sips
def test_jpeg_and_paletted_png(tmp_path: Path) -> None:
    folder = tmp_path / "art" / "gallery" / "SOR1"
    source = solid(tmp_path / "source.png", (200, 40, 80), 64, 64)
    folder.mkdir(parents=True)
    subprocess.run(
        ["sips", "-s", "format", "jpeg", source, "--out", folder / "1.jpg"],
        check=True,
        capture_output=True,
    )

    def chunk(kind: bytes, body: bytes) -> bytes:
        crc = struct.pack(">I", zlib.crc32(kind + body))
        return struct.pack(">I", len(body)) + kind + body + crc

    (folder / "2.png").write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", 3, 1, 8, 3, 0, 0, 0))
        + chunk(b"PLTE", bytes((*RED, *GREEN, *BLUE)))
        + chunk(b"IDAT", zlib.compress(bytes((0, 2, 0, 1))))
        + chunk(b"IEND", b"")
    )
    got = entries(pack_gallery.build(tmp_path / "art")["GAL_SOR1.PAK"])
    (value,) = struct.unpack_from(">H", got[0][3], 8192 - 2)
    assert abs((value & 31) - 25) <= 1 and value >> 15 == 1
    assert abs((value >> 5 & 31) - 5) <= 1 and abs((value >> 10 & 31) - 10) <= 1
    assert got[1][3][:8] == rgb1555(BLUE) + rgb1555(RED) + rgb1555(GREEN) + b"\0\0"


@needs_sips
def test_same_input_same_packs(tmp_path: Path) -> None:
    for side in ("a", "b"):
        for name in ("p2.png", "p1.png") if side == "a" else ("p1.png", "p2.png"):
            solid(tmp_path / side / "gallery" / "sor1" / name, RED, 500, 900)
        solid(tmp_path / side / "covers" / "SOR1.png", BLUE, 333, 444)
    a, b = (tmp_path / side for side in ("a", "b"))
    assert pack_gallery.main([str(a / "out"), "--art", str(a)]) == 0
    assert pack_gallery.main([str(b / "out"), "--art", str(b)]) == 0
    names = ["COVERS.PAK", "GAL_SOR1.PAK", "SNDROOM.PAK"]
    assert sorted(p.name for p in (a / "out").iterdir()) == names
    for name in names:
        assert (a / "out" / name).read_bytes() == (b / "out" / name).read_bytes()


GOOD = art.png([[RED] * 64] * 64)
FLIPPED = bytearray(GOOD)
FLIPPED[GOOD.index(b"IDAT") + 12] ^= 0xFF
WIDE = art.png([[RED] * (pack_gallery.MAX_SIDE + 1)])


@needs_sips
@pytest.mark.parametrize(
    "name,data,why",
    [
        ("covers/SOR1.png", b"not a picture", "not a PNG or JPEG"),
        ("covers/SOR1.png", b"", "not a PNG or JPEG"),
        ("covers/SOR1.png", bytes(FLIPPED), "damaged"),
        ("covers/SOR1.png", GOOD[:-20], "damaged"),
        ("covers/SOR1.png", WIDE, "over the limit"),
        ("covers/SOR1.gif", GOOD, "only .png"),
        ("covers/SOR4.png", GOOD, "not a cover name"),
        ("gallery/sor1/1.png", bytes(FLIPPED), "damaged"),
        ("gallery/sor1/1.jpg", b"\xff\xd8\xff\xe0 thumb \xff\xd9 \xff\xda", "cut-off"),
        ("gallery/sor1/1.jpg", b"\xff\xd8\xff\xe0 \xff\xda \xff\xd9", "cannot decode"),
        ("gallery/sor1/1.pdf", b"%PDF", "only .png"),
        ("gallery/sor4/1.png", GOOD, "sor1, sor2, sor3"),
        ("gallery/1.png", GOOD, "sor1, sor2, sor3"),
        ("SOR1.png", GOOD, "holds covers/ and gallery/"),
        ("cover/SOR1.png", GOOD, "holds covers/ and gallery/"),
        ("galery/sor1/1.png", GOOD, "holds covers/ and gallery/"),
        ("covers", GOOD, "not a folder"),
        ("gallery", GOOD, "not a folder"),
    ],
)
def test_a_bad_file_stops_the_build_and_is_named(
    name: str,
    data: bytes,
    why: str,
    tmp_path: Path,
    capsys: pytest.CaptureFixture[str],
) -> None:
    path = tmp_path / "art" / name
    path.parent.mkdir(parents=True)
    path.write_bytes(data)
    out = tmp_path / "out"
    assert pack_gallery.main([str(out), "--art", str(tmp_path / "art")]) == 1
    message = capsys.readouterr().err
    folders = [
        f for f in ("cover", "galery", "gallery/sor4") if name.startswith(f"{f}/")
    ]
    named = tmp_path / "art" / (folders or [name])[0]
    assert f"{named}: " in message and why in message
    assert not out.exists()


@needs_sips
def test_two_files_for_one_cover_and_too_many_pages(tmp_path: Path) -> None:
    solid(tmp_path / "a" / "covers" / "SOR1.png", RED)
    solid(tmp_path / "a" / "covers" / "SOR1.jpg", RED)
    with pytest.raises(ValueError, match=r"SOR1\.png: SOR1\.jpg is the same cover"):
        pack_gallery.build(tmp_path / "a")
    pages = [Path(f"/x/{i}.png") for i in range(pack_gallery.MAX_PAGES + 1)]
    with pytest.raises(ValueError, match="127 pages, over 126"):
        pack_gallery.pack_pages(pages)


@needs_sips
def test_the_manifest_lists_the_gallery(tmp_path: Path) -> None:
    solid(tmp_path / "art" / "gallery" / "sor1" / "1.png", RED)
    root = tmp_path / "cd"
    assert (
        pack_gallery.main([str(root / "GALLERY"), "--art", str(tmp_path / "art")]) == 0
    )
    (root / "LAUNCHER.BIN").write_bytes(b"x")
    out = root / "MANIFEST.BIN"
    assert (
        manifest.main([str(out), str(root / "LAUNCHER.BIN"), "--root", str(root)]) == 0
    )
    listed = manifest.parse_extension(out.read_bytes())["files"]
    names = ["COVERS.PAK", "GAL_SOR1.PAK", "SNDROOM.PAK"]
    assert [f["path"] for f in listed] == [f"GALLERY/{n}" for n in names]
    for f in listed:
        data = (root / f["path"]).read_bytes()
        assert (f["size"], f["crc32"]) == (len(data), zlib.crc32(data))


def test_the_full_disc_manifest_fits_with_the_gallery() -> None:
    """An estimate of the trilogy: the packs of master plan 2.2, 90 songs."""
    from tools.pack import adp

    pcm = [0] * 40_000
    head = adp.loop_head_bytes(500)
    stream, _ = adp.build(
        pcm[:36_000], pcm[:36_000], adp.RATE, (500, 36_000), (pcm[:head], pcm[:head])
    )
    counts = {"SOR1": 4, "SOR2": 25, "SOR2J": 24, "SOR3": 19}
    packs = [(f"{d}/P{i}.PAK", b"x") for d, n in counts.items() for i in range(n)]
    packs += [(f"AUDIO/S{1 + i % 3}_{i:02X}.ADP", stream) for i in range(90)]
    packs += [(f"GALLERY/{n}.PAK", b"x") for n in ("COVERS", "SNDROOM")]
    packs += [(f"GALLERY/GAL_{g}.PAK", b"x") for g in pack_gallery.GAMES]
    files = [(name, b"x") for name in manifest.TARGETS]
    blob = manifest.build(files, packs, [(i, 1, True, 0) for i in range(8)])
    assert len(blob) == 7332  # of MAX_MANIFEST_BYTES, 8,192


@needs_sips
@pytest.mark.parametrize("orientation", range(1, 9))
def test_a_photo_is_packed_upright(orientation: int, tmp_path: Path) -> None:
    # Stored wide, red on the left and blue on the right.
    source = tmp_path / "source.png"
    source.write_bytes(art.png([[RED] * 600 + [BLUE] * 600] * 800))
    plain = tmp_path / "plain.jpg"
    subprocess.run(
        ["sips", "-s", "format", "jpeg", source, "--out", plain],
        check=True,
        capture_output=True,
    )
    entry = struct.pack(">HHHIHH", 1, 0x112, 3, 1, orientation, 0)
    exif = b"Exif\0\0MM\0*\0\0\0\x08" + entry + bytes(4)
    data = plain.read_bytes()
    segment = b"\xff\xe1" + struct.pack(">H", len(exif) + 2) + exif
    page = tmp_path / "art" / "gallery" / "sor1" / "1.jpg"
    page.parent.mkdir(parents=True)
    page.write_bytes(data[:2] + segment + data[2:])

    turned = orientation >= 5
    upright = pack_gallery.load(page)
    want = (384, 576) if turned else (576, 384)
    assert (upright.width, upright.height) == want
    cover = pack_gallery.load(page, (128, 176))
    assert (cover.width, cover.height) == (128, 176)
    first_is_red = orientation in (1, 4, 5, 6)  # the top or the left half
    for p in (upright, cover):
        near = 2 * (8 * p.width + 8)
        far = 2 * ((p.height - 8) * p.width + 8) if turned else near + 2 * p.width - 32
        (a,), (b,) = (struct.unpack_from(">H", p.data, at) for at in (near, far))
        red, blue = (a, b) if first_is_red else (b, a)
        assert red & 31 > 24 and red >> 10 & 31 < 6
        assert blue & 31 < 6 and blue >> 10 & 31 > 24


@needs_sips
def test_a_transparent_part_stays_so_when_resized(tmp_path: Path) -> None:
    source = tmp_path / "1.png"
    source.write_bytes(art.png([[art.KEY] * 128 + [RED] * 128] * 352))
    data = pack_gallery.load(source, (128, 176)).data
    assert data[2 * 128 * 88 : 2 * 128 * 88 + 100] == bytes(100)
    assert data[2 * 128 * 89 - 100 : 2 * 128 * 89] == rgb1555(RED) * 50


def test_bmp_rows_from_the_bottom_up_and_other_depths() -> None:
    def bmp(height: int, bits: int, body: bytes) -> bytes:
        head = b"BM" + struct.pack("<IIIIiiHH", 0, 0, 54, 40, 1, height, 1, bits)
        return head.ljust(54, b"\0") + body

    path = Path("x.png")
    rows = bytes((0, 0, 248, 0)) + bytes((248, 0, 0, 0))  # red, then blue; BGR
    up = pack_gallery.read_bmp(path, bmp(2, 24, rows))
    down = pack_gallery.read_bmp(path, bmp(-2, 24, rows))
    assert (up.width, up.height) == (down.width, down.height) == (1, 2)
    assert up.data == rgb1555(BLUE) + rgb1555(RED)
    assert down.data == rgb1555(RED) + rgb1555(BLUE)
    with pytest.raises(ValueError, match=r"x\.png: 8-bit"):
        pack_gallery.read_bmp(path, bmp(1, 8, b"\0" * 4))
    with pytest.raises(ValueError, match=r"x\.png: this kind"):
        pack_gallery.read_bmp(path, b"no header")


def test_only_the_default_art_folder_may_be_absent(
    tmp_path: Path, capsys: pytest.CaptureFixture[str], monkeypatch: pytest.MonkeyPatch
) -> None:
    absent = tmp_path / "absent"
    assert pack_gallery.main([str(tmp_path / "out"), "--art", str(absent)]) == 1
    assert f"{absent}: not a folder" in capsys.readouterr().err
    seen: list[Path | None] = []

    def build(where: Path | None) -> dict[str, bytes]:
        seen.append(where)
        return {}

    monkeypatch.setattr(pack_gallery, "build", build)
    monkeypatch.setattr(pack_gallery, "LOCAL_ART", absent)
    assert pack_gallery.main([str(tmp_path / "out")]) == 0
    absent.symlink_to(tmp_path / "nowhere")  # a broken link is not "absent"
    assert pack_gallery.main([str(tmp_path / "out")]) == 0
    assert seen == [None, absent]


def test_without_sips_the_message_says_so(
    tmp_path: Path, capsys: pytest.CaptureFixture[str], monkeypatch: pytest.MonkeyPatch
) -> None:
    monkeypatch.setattr(shutil, "which", lambda _: None)
    assert pack_gallery.main([str(tmp_path / "out"), "--art", str(tmp_path)]) == 1
    assert "needs macOS (sips)" in capsys.readouterr().err


def run_script(cwd: Path, art_dir: str, **slices: str) -> str:
    """build_collection.sh up to a failure before the container starts."""
    drop = ("AUDIO_DIR", "SOR1_SLICE", "SOR2_SLICE")
    env = {k: v for k, v in os.environ.items() if k not in drop}
    env |= slices or {"SOR1_SLICE": "0", "SOR2_SLICE": "0"}
    env |= {"ART_DIR": art_dir, "SOR2_PACKS": "", "SOR1_PACKS": ""}
    run = subprocess.run(
        ["sh", str(SCRIPT), "arttest"],
        cwd=cwd,
        env=env,
        capture_output=True,
        text=True,
        check=False,
    )
    for line in run.stderr.splitlines():
        if line.startswith("Build directory: "):
            shutil.rmtree(line.removeprefix("Build directory: "))
    assert run.returncode == 1, run.stderr
    return run.stderr


def test_the_build_script_takes_art_dir_from_the_callers_folder(tmp_path: Path) -> None:
    (tmp_path / "mine" / "galery").mkdir(parents=True)  # stops the packer
    message = run_script(tmp_path, "mine")
    assert f"{(tmp_path / 'mine' / 'galery').resolve()}: the art folder" in message
    assert "ART_DIR: no such folder: absent" in run_script(tmp_path, "absent")


def test_the_native_games_are_the_default_and_need_their_packs(tmp_path: Path) -> None:
    needs = "the native {}.BIN needs its packs"
    assert needs.format("SOR1") in run_script(tmp_path, "absent", SOR2_SLICE="0")
    assert needs.format("SOR2") in run_script(tmp_path, "absent", SOR1_SLICE="0")


def test_the_makefile_builds_the_native_games_unless_told(tmp_path: Path) -> None:
    make = shutil.which("make")
    if make is None:
        pytest.skip("make not available")
    (tmp_path / "share").mkdir()
    (tmp_path / "share" / "pre.common.mk").write_text("")
    (tmp_path / "share" / "post.common.mk").write_text(
        "print:\n\t@echo $(SH_SRCS)\n.PHONY: print\n"
    )
    for name in ("sor1_sat_main.c", "sor2_sat_main.c"):
        (tmp_path / name).touch()

    def sources(*args: str) -> str:
        makefile = str(REPO / "saturn" / "disc" / "Makefile")
        command = [make, "-f", makefile, f"YAUL_INSTALL_ROOT={tmp_path}", *args]
        return subprocess.run(
            [*command, "print"],
            cwd=tmp_path,
            capture_output=True,
            text=True,
            check=True,
        ).stdout

    for game in ("sor1", "sor2"):
        native, stub = f"{game}_sat_main.c", "stub_game_main.c"
        text = sources(f"TARGET={game}")
        assert native in text and stub not in text
        text = sources(f"TARGET={game}", f"{game.upper()}_SLICE=0")
        assert stub in text and native not in text


def test_equal_entries_are_stored_once_only_when_asked() -> None:
    pair = [spak.Entry(1, 4, b"same"), spak.Entry(2, 4, b"same")]
    plain = spak.parse(spak.build(spak.KIND_CORE, 0, pair))
    assert [at for _, _, at, _ in plain.index] == [0, 4] and len(plain.data) == 8
    shared = spak.parse(spak.build(spak.KIND_CORE, 0, pair, share=True))
    assert [at for _, _, at, _ in shared.index] == [0, 0] and len(shared.data) == 4


def test_the_saturn_reader_needs_the_first_sector_and_the_files_size(
    tmp_path: Path,
) -> None:
    """The docstring's recipe, with src/common/sat_spak.c on the host."""
    compiler = shutil.which("clang")
    if compiler is None:
        pytest.skip("clang not available")
    common, library = REPO / "src" / "common", tmp_path / "spak.so"
    sources = [common / "sat_spak.c", common / "sat_crc32.c"]
    subprocess.run(
        [compiler, "-shared", "-fPIC", f"-I{common}", *sources, "-o", library],
        check=True,
    )
    reader = ctypes.CDLL(str(library))
    reader.sat_spak_entry.restype = ctypes.c_void_p
    pages = [spak.Entry(i, 64 << 16 | 64, bytes([i + 1]) * 8192) for i in range(3)]
    blob = spak.build(spak.KIND_GALLERY, 0, pages, 2048, 2048)
    sector = ctypes.create_string_buffer(blob[:2048], 2048)
    pack = ctypes.create_string_buffer(64)  # sat_spak_t
    assert reader.sat_spak_open_index(pack, sector, 2048) == 1  # BAD_HEADER
    assert reader.sat_spak_open_index(pack, sector, len(blob)) == 0
    size, word = ctypes.c_uint32(), ctypes.c_uint32()
    at = reader.sat_spak_entry(pack, 2, ctypes.byref(size), ctypes.byref(word))
    place = at - ctypes.addressof(sector)
    assert (size.value, word.value) == (8192, 64 << 16 | 64)
    assert blob[place : place + 8192] == pages[2].data
    assert (
        reader.sat_spak_entry(pack, 3, ctypes.byref(size), ctypes.byref(word)) is None
    )
