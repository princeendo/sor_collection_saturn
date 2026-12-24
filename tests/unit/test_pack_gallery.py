"""The launcher's art packs (M1.1): committed art alone, the user's own files,
bad files, and the manifest. Every picture here is made by the test."""

from __future__ import annotations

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
    return pack_gallery.build(tmp_path_factory.mktemp("art") / "absent")


@needs_sips
def test_clean_room_covers(plain: dict[str, bytes]) -> None:
    packs = plain
    assert list(packs) == ["COVERS.PAK"]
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
    # 100 x 70: two columns and two rows of tiles, the last ones part filled.
    page = [[(8 * (x // 8), 8 * (y // 8), 128) for x in range(100)] for y in range(70)]
    folder.mkdir(parents=True)
    (folder / "02.png").write_bytes(art.png(page))
    solid(folder / "01.png", RED, 768, 1152)
    solid(folder / "03.png", GREEN, 1000, 400)
    (tmp_path / "gallery" / "sor3").mkdir()  # no pages: no pack
    packs = pack_gallery.build(tmp_path)
    assert sorted(packs) == ["COVERS.PAK", "GAL_SOR2.PAK"]
    got = entries(packs["GAL_SOR2.PAK"])
    assert spak.parse(packs["GAL_SOR2.PAK"]).data_offset == 2048
    assert [v[:2] for v in got.values()] == [(384, 576), (100, 70), (576, 230)]
    assert [len(v[3]) for v in got.values()] == [54 * 8192, 4 * 8192, 36 * 8192]
    assert got[0][3] == rgb1555(RED) * (384 * 576)
    data = got[1][3]
    for y in range(128):
        for x in range(128):
            at = 8192 * (y // 64 * 2 + x // 64) + 2 * (y % 64 * 64 + x % 64)
            want = rgb1555(page[y][x]) if x < 100 and y < 70 else b"\0\0"
            assert data[at : at + 2] == want, (x, y)


@needs_sips
def test_jpeg_and_paletted_png(tmp_path: Path) -> None:
    folder = tmp_path / "gallery" / "SOR1"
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
    got = entries(pack_gallery.build(tmp_path)["GAL_SOR1.PAK"])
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
    names = ["COVERS.PAK", "GAL_SOR1.PAK"]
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
    named = path.parent if name.startswith("gallery/sor4") else path
    assert str(named) in message and why in message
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
    assert [f["path"] for f in listed] == ["GALLERY/COVERS.PAK", "GALLERY/GAL_SOR1.PAK"]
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
    counts = {"SOR1": 4, "SOR2": 23, "SOR3": 26}
    packs = [(f"{d}/P{i}.PAK", b"x") for d, n in counts.items() for i in range(n)]
    packs += [(f"AUDIO/S{1 + i % 3}_{i:02X}.ADP", stream) for i in range(90)]
    packs += [("GALLERY/COVERS.PAK", b"x")]
    packs += [(f"GALLERY/GAL_{g}.PAK", b"x") for g in pack_gallery.GAMES]
    files = [(name, b"x") for name in manifest.TARGETS]
    blob = manifest.build(files, packs, [(i, 1, True, 0) for i in range(8)])
    assert len(blob) == 6692  # of MAX_MANIFEST_BYTES, 8,192
