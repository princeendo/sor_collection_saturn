"""SoR3's packer and the check that reads its packs back, on made-up cartridges."""

from __future__ import annotations

import hashlib
import json
import random
import zipfile
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path
from typing import Any

import pytest

from tools.pack import enigma, nemesis, pack_sor3, sfx_pak, spak, verify_sor3_packs
from tools.pack.pack_sor3 import CORE, EDITIONS, FIRST, PLAIN, PLAY, SET_UP, SONGS
from tools.pack.sor3_budget import hexes, merge, shape_of, without


def bits(text: str) -> bytes:
    text = text.replace(" ", "")
    text += "0" * (-len(text) % 8)
    return bytes(int(text[i : i + 8], 2) for i in range(0, len(text), 8))


# One tile, eight rows of one color each; four cells of $1234.
NEM = b"\x00\x01\xff" + bits(" ".join(f"111111 111 {p:04b}" for p in range(1, 9)))
ENI = b"\x04\x00\x00\x00\x12\x34" + bits("0 1 0011  1 11 1111")
STREAMS = {"nem": (0x1000, 0x1100, 0x1200, 0x1300), "eni": (0x1400,)}

# The driver's start: three jumps, its name, a routine that calls by the jump table
# behind it, whose two words lead to the code after it.
DRIVER = bytes.fromhex("6000009E 60000268 60000934 00000000") + b"Ancient Music".ljust(
    144
)
DRIVER += bytes.fromhex("343B0006 4EBB2002 0004 0006 4E71 4E75")
DEAD = bytes.fromhex("2D4800224E75")
DATA = ["000000+608", "000300+10", "000400+9", "000500+8", "000580+32", "000600+5"]
FILL = 0x1AAB5C, 0x1D0000
CODE = ["000590+16", "1A8000+12", "1A80A0+8", "1A80AC+4"]


def cartridge(name: str) -> bytes:
    rng = random.Random("jp" if name == "jp" else "west")
    rom = bytearray(0x200000)
    for at, end in shape_of(DATA):
        rom[at:end] = rng.randbytes(end - at)
    rom[0x100:0x102] = name.encode()
    for kind, stream in (("nem", NEM), ("eni", ENI)):
        for at in STREAMS[kind]:
            rom[at : at + len(stream)] = stream
    for n, at in ((0, 0x40), (0x12, 0x8040)):
        packed = rng.randbytes(50 + n)
        entry = 0x1D0000 + (n >> 4) * 0x8000 + 4 * (n & 15)
        rom[entry : entry + 4] = b"\x40\x80" + len(packed).to_bytes(2, "little")
        rom[0x1D0000 + at : 0x1D0000 + at + len(packed)] = packed
    # Two songs and an effect, fill, and all that the driver reads besides them.
    rom[0x1A8000 : 0x1A8000 + len(DRIVER)] = DRIVER
    rom[0x1A9364:0x1A936A] = DEAD
    rom[0x1A9084:0x1A908C] = rng.randbytes(8)
    rom[0x1A9EFA:0x1AA6E4] = rng.randbytes(0x7EA)
    rom[0x1AAAE4:0x1D0000] = (rng.randbytes(119) + b"\x01").ljust(0x2551C, b"\xff")
    for number, at in ((0, 0x400), (3, 0x41E), (0x40, 0x450)):
        entry = 0x1AA6E4 + 4 * number
        rom[entry : entry + 4] = at.to_bytes(4, "big")
    return bytes(rom)


def layout_of(rom: bytes) -> dict[str, Any]:
    def place(**more: list[str]) -> dict[str, list[str]]:
        keys = ("nem", "eni", "in_play", "players", "other_art", "data")
        return {k: [] for k in keys} | more

    here: dict[str, Any] = {
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "players": {"Axel": "6"},
        "kinds": {
            "6 36": {"art": ["000200+64"], "animations": ["000300+7", "000305+5"]},
            "4A": {"art": ["000240+32"], "animations": ["000400+9"]},
        },
        "core": [
            *("000004+4", "000580+16", "1A9084+8", "1A9EFA+180", "1AA6E4+1024"),
            "1AAB34+40",
        ],
        "songs": ["1AAAE4+80"],
        "code": CODE,
        "not_in_packs": [
            *("000000+4", "000008+504", "1A800C+148", "1A80A8+4", "1A9364+6"),
            *("1A9FAE+1846", "1D0000+196608"),
        ],
        "in_no_pack": ["000500+8"],
        "streams_in_no_place": [["nem", "001300"]],
        "places": {
            "0.0": place(
                nem=["001000", "001100"],
                eni=["001400"],
                in_play=["001100"],
                kinds=["36"],
                other_art=["000230+32"],  # its half is the kind's too
                data=["000600+3"],
            ),
            "2.2": place(
                nem=["001000", "001200"],
                in_play=["001200"],
                kinds=["4A"],
                data=["000603+2"],
            ),
            "mode 1C": place(nem=["001200"], animations_of=["4A"]),
            "6.0": place(data=["000500+4"]),
        },
    }
    named = [x for t in here["kinds"].values() for part in t.values() for x in part]
    for key in ("core", "songs", "code", "not_in_packs", "in_no_pack"):
        named += here[key]
    named += [x for p in here["places"].values() for x in p["other_art"] + p["data"]]
    taken = shape_of(named)
    taken += [(a, a + len(NEM)) for a in STREAMS["nem"]]
    taken += [(a, a + len(ENI)) for a in STREAMS["eni"]]
    here["blank"] = hexes(without([(0, len(rom))], merge([*taken, FILL])))
    here["blank"] += hexes([FILL])
    return here


def row(load: int, play: int, plain: int, **more: Any) -> dict[str, Any]:
    room = 500  # for headers and indexes
    figures = {"load": load, "play": play, "data": plain}
    figures |= {"moving_art": 0, "animations": 0, "enemy_art": 0}
    after = play + plain + room
    return {**figures, "sum": load + room + after, "sum_in_play": after, **more}


# Written out by hand: a tile is 32 B and its code table 1, the map 8.
BUDGET = {
    "core": {"bytes": 4 + 16 + 8 + 180 + 1024 + 40, "with_index": 1400},
    "songs": {"bytes": 80, "with_index": 130},
    "players": {"Axel": {"art": 64, "animations": 10, "pack": 170}},
    "streams": [
        *(["nem", a, 16, 32] for a in ("001000", "001100", "001200", "001300")),
        *(["eni", "001400", 8, 8], ["nem", "001500", 0, 0]),  # the last is none
    ],
    # The cartridge, the index, five streams.
    "whole_file": 0x200000 + 4096 + 2048,
    "in_no_pack": 8,
    "places": {
        "0.0": row(41, 33, 80 + 10 + 3),
        "2.2": row(
            *(33, 33, 32 + 9 + 2),
            two_steps={"first": 4096, "second": 4096, "in_play": 6144},
        ),
        "mode 1C": row(33, 0, 9),
        "6.0": row(0, 0, 4),
    },
    "free_with_the_next_section": [[26624 - 6 * 2048, "2.2", "0.0"]],
}
LOW_WRAM = {"player 1": "00200000", "player 2": "00200800", "core": "00201000"}
LOW_WRAM |= {"section": "00201800", "late": "00208000", "end": "00209000"}


@pytest.fixture
def roms(monkeypatch: pytest.MonkeyPatch) -> dict[str, bytes]:
    out = {name: cartridge(name) for name in EDITIONS}
    for name, rom in out.items():
        digest = hashlib.sha256(rom).hexdigest()
        edition = EDITIONS[name]._replace(sha256=digest)
        monkeypatch.setitem(EDITIONS, name, edition)
    return out


def made_up(roms: Mapping[str, bytes]) -> dict[str, Any]:
    editions = {name: layout_of(rom) for name, rom in roms.items()}
    return {"left_out": ["6.0"], "editions": editions, "low_wram": LOW_WRAM}


def unpack(
    _: str, rom: bytes, streams: Sequence[tuple[str, int]]
) -> dict[tuple[str, int], tuple[bytes, int]]:
    tool = {"nem": nemesis.unpack, "eni": enigma.unpack}
    return {(k, a): tool[k](rom, a) for k, a in streams}


def play(rom: bytes, _: Sequence[int]) -> dict[int, tuple[bytes, float]]:
    return {n: pack_sor3.decode(d) for n, d in pack_sor3.samples(rom).items()}


def code(_: bytes) -> list[tuple[int, int]]:
    return shape_of(CODE)


def check(
    files: Mapping[str, bytes], roms: Mapping[str, bytes], layout: Any
) -> list[str]:
    budget = {"editions": dict.fromkeys(roms, BUDGET)}
    return verify_sor3_packs.check(
        files, roms, layout, budget, unpack, play, code, (2, 1, 2)
    )


@pytest.mark.parametrize(
    ("there", "files"),
    [
        ("us", ["SFX.PAK", "US.PAK", "US_ALL.PAK"]),
        ("jp", ["JP.PAK", "JP_ALL.PAK", "SFX_JP.PAK"]),
        ("eu", ["EU.PAK", "EU_ALL.PAK", "SFX.PAK"]),
        (
            "us jp",
            ["JP.PAK", "JP_ALL.PAK", "SFX.PAK", "SFX_JP.PAK", "US.PAK", "US_ALL.PAK"],
        ),
        ("us eu", ["EU.PAK", "EU_ALL.PAK", "SFX.PAK", "US.PAK", "US_ALL.PAK"]),
        (
            "jp eu",
            ["EU.PAK", "EU_ALL.PAK", "JP.PAK", "JP_ALL.PAK", "SFX.PAK", "SFX_JP.PAK"],
        ),
        (
            "us jp eu",
            [
                "EU.PAK",
                "EU_ALL.PAK",
                "JP.PAK",
                "JP_ALL.PAK",
                "SFX.PAK",
                "SFX_JP.PAK",
                "US.PAK",
                "US_ALL.PAK",
            ],
        ),
    ],
)
def test_any_cartridges_give_their_editions(
    roms: dict[str, bytes],
    tmp_path: Path,
    monkeypatch: pytest.MonkeyPatch,
    there: str,
    files: list[str],
) -> None:
    """From a folder, by content, one of them in an archive."""
    inputs, out, layout = tmp_path / "in", tmp_path / "out", tmp_path / "layout.json"
    inputs.mkdir()
    first, *rest = there.split()
    with zipfile.ZipFile(inputs / "a.zip", "w") as z:
        z.writestr("some folder/x: y.bin", roms[first])
    for name in rest:
        (inputs / f"any-{name}.md").write_bytes(roms[name])
    (inputs / "damaged.md").write_bytes(roms["us"][:-1] + b"x")
    layout.write_text(json.dumps(made_up(roms)))
    monkeypatch.setattr(pack_sor3, "LAYOUT", layout)
    assert pack_sor3.main([str(out), "--inputs", str(inputs)]) == 0
    got = {p.name: p.read_bytes() for p in (out / "SOR3").iterdir()}
    assert sorted(got) == sorted(files)
    mine = pack_sor3.cartridges(inputs)
    assert mine == {name: roms[name] for name in there.split()}
    assert check(got, mine, made_up(roms)) == []
    report = json.loads((out / "pack-report-sor3.json").read_text())
    assert (sorted(report["files"]), report["effect"]) == (
        sorted(files),
        {"00": 0, "12": 1},
    )
    # Not into the folder of an older set.
    assert pack_sor3.main([str(out), "--inputs", str(inputs)]) == 1


def test_no_cartridge_and_a_wrong_one_are_refused(
    roms: dict[str, bytes], tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    (tmp_path / "streets-of-rage-3-usa.md").write_bytes(roms["us"][:-1] + b"x")
    args = [str(tmp_path / "out"), "--inputs", str(tmp_path)]
    assert pack_sor3.main(args) == 1
    assert "no Streets of Rage 3 or Bare Knuckle III" in capsys.readouterr().err
    assert not (tmp_path / "out").exists()
    with pytest.raises(ValueError, match="not the cartridge"):
        pack_sor3.edition_file(roms["jp"], made_up(roms), "us")


def test_what_goes_into_which_pack(roms: dict[str, bytes]) -> None:
    blob = pack_sor3.edition_file(roms["us"], made_up(roms), "us")
    whole = spak.parse(blob)
    packs = {i: spak.parse(whole.data[at : at + n]) for i, _, at, n in whole.index}
    ids = [CORE, 0x0106, SONGS]
    ids += [0x1000 | p for p in (SET_UP, PLAIN, PLAY)]
    ids += [0x1220 | p for p in (FIRST, SET_UP, PLAIN, PLAY)]
    assert [*packs] == [*ids, 0x31C0 | SET_UP, 0x31C0 | PLAIN]  # and none for 6.0
    assert all((whole.data_offset + at) % 2048 == 0 for _, _, at, _ in whole.index)
    # The tile, its code table two bytes on, and a map.
    rows = [(0x1000, 16), (0x1002, 1), (0x1400, 8)]
    assert [e[:2] for e in packs[0x1001].index] == rows
    tile = nemesis.unpack(NEM, 0)[0]
    assert packs[0x1001].data == tile + b"\xff\0\0\0" + b"\x12\x34" * 4
    # Art and animations that overlap are one span.
    assert [e[:2] for e in packs[0x1002].index] == [
        (0x200, 80),
        (0x300, 10),
        (0x600, 3),
    ]
    assert [e[:2] for e in packs[0x1220].index] == [(0x603, 2)]
    assert [e[:2] for e in packs[0x31C2].index] == [(0x400, 9)]  # no art on a screen


def test_a_code_table_over_a_late_read_stops_the_packer(
    roms: dict[str, bytes],
) -> None:
    """Also of a stream in no place, which is in the file for late reads only."""
    rom, layout = bytearray(roms["us"]), made_up(roms)
    for length in (pack_sor3.TABLE_MAX, pack_sor3.TABLE_MAX + 1):
        long = NEM[:2] + b"\x80" * (length - 1) + NEM[2:]
        rom[0x1300 : 0x1300 + len(long)] = long
        if length == pack_sor3.TABLE_MAX:
            pack_sor3.whole_file(bytes(rom), layout, "us")
            continue
        with pytest.raises(ValueError, match="001300: a code table of 161 B"):
            pack_sor3.whole_file(bytes(rom), layout, "us")


def test_place_ids() -> None:
    labels = ("4.7", "demo 4.0", "mode 44")
    assert [pack_sor3.place_id(x) for x in labels] == [0x1470, 0x2400, 0x3440]


def test_a_pack_over_its_region_stops_the_packer(roms: dict[str, bytes]) -> None:
    layout = made_up(roms)
    layout["low_wram"] = LOW_WRAM | {"late": "00202FFF"}
    with pytest.raises(ValueError, match=r"too large: \['1000: 6,144 B .* 6,143 B"):
        pack_sor3.edition_file(roms["us"], layout, "us")
    sizes = {CORE: 2048, 0x106: 2049, 0x1221: 4096, 0x1222: 2048, 0x1220: 1}
    low = LOW_WRAM | {"late": "00203000"}  # the set-up goes before the rest is read
    assert pack_sor3.too_large(sizes, low) == [
        "0106: 4,096 B in whole sectors, 2,048 B there"
    ]
    assert len(pack_sor3.too_large(sizes | {CORE: 2049, 0x1223: 2049}, low)) == 3
    assert len(pack_sor3.too_large(sizes | {SONGS: 128 * 1024}, low)) == 1
    assert pack_sor3.too_large(sizes | {SONGS: 128 * 1024 + 1}, low)[1:] == [
        "0300: 133,120 B in whole sectors, 131,072 B there"
    ]


@pytest.mark.parametrize(
    ("to", "span", "found"),
    [
        # What the first budget had in not_in_packs: songs, effects and tables.
        ("not_in_packs", "1AAAE4+80", "1AAAE4+80 is in no pack, and for no reason"),
        ("not_in_packs", "1AAB34+40", "1AAB34+40 is in no pack, and for no reason"),
        ("not_in_packs", "1A9EFA+180", "1A9EFA+180 is in no pack, and for no reason"),
        ("not_in_packs", "1AA6E4+1024", "1AA6E4+1024 is in no pack, and for no reason"),
        ("not_in_packs", "000004+4", "000004+4 is in no pack, and for no reason"),
        ("not_in_packs", "000580+16", "000580+16 is in no pack, and for no reason"),
        ("code", "1AAAE4+80", "1AAAE4+80 is not code"),
        ("blank", "1AAAE4+80", "1AAAE4+80 is not blank"),
        # On the disc, but where nothing loads it from.
        ("in_no_pack", "1AAAE4+80", "request 100 at 1AAAE4 is not in pack 0300"),
        ("in_no_pack", "1AAB34+40", "request 140 at 1AAB34 is not in pack 0000"),
        (
            *("in_no_pack", "1A9084+8"),
            "1A9084+8, which the sound driver reads, is not in the core",
        ),
    ],
)
def test_the_check_finds_data_in_a_list_of_what_no_pack_needs(
    roms: dict[str, bytes], to: str, span: str, found: str
) -> None:
    """The packer and the check read the same layout: a class of data that it leaves
    out was in no pack and no message (round 3)."""
    layout, mine = made_up(roms), {"us": roms["us"]}
    here = layout["editions"]["us"]
    for key in ("core", "songs"):
        here[key] = [x for x in here[key] if x != span]
    here[to] = [*here[to], span]
    assert f"US.PAK: {found}" in check(pack_sor3.build(mine, layout), mine, layout)


@pytest.mark.parametrize(
    ("at", "wrong", "found"),
    [
        (0x1A80A6, b"\x20\x04", "1A80A8+4"),  # called, but from another address
        (0x1A80AA, b"\x00\x08", "1A80A8+4"),  # a word that does not lead to code
        (0x1A8010, b"\x80", "1A800C+148"),  # not a text
        (0x1A9364, b"\x2d\x49", "1A9364+6"),  # not the dead code
        (0x1D7000, b"\x01", "1D0000+196608"),  # something between the samples
    ],
)
def test_a_reason_must_show_in_the_cartridge(
    roms: dict[str, bytes], at: int, wrong: bytes, found: str
) -> None:
    here = layout_of(roms["us"])
    assert verify_sor3_packs.unexplained(roms["us"], here, code(b"")) == []
    rom = roms["us"][:at] + wrong + roms["us"][at + len(wrong) :]
    problems = verify_sor3_packs.unexplained(rom, here, code(b""))
    assert problems == [f"{found} is in no pack, and for no reason"]


def test_the_check_has_its_own_number_of_songs_and_effects(
    roms: dict[str, bytes],
) -> None:
    whole = spak.parse(pack_sor3.edition_file(roms["us"], made_up(roms), "us"))
    packs = {i: spak.parse(whole.data[at : at + n]) for i, _, at, n in whole.index}
    assert verify_sor3_packs.check_sound(packs, roms["us"], 2, 1) == []
    problems = verify_sor3_packs.check_sound(packs, roms["us"], 36, 92)
    assert problems == ["2 songs and 1 effects, not 36 and 92"]


Change = Callable[[list[spak.Entry]], list[spak.Entry]]


def changed(blob: bytes, pack: int, change: Change) -> bytes:
    """The file with other entries in one pack, and right checksums."""

    def entries(pak: spak.Pack) -> list[spak.Entry]:
        return [spak.Entry(a, n, pak.data[at : at + m]) for a, n, at, m in pak.index]

    whole = spak.parse(blob)
    out = []
    for e in entries(whole):
        if e.address == pack:
            old = spak.parse(e.data)
            new = spak.build(old.kind, old.edition, change(entries(old)))
            e = spak.Entry(pack, len(new), new)
        out.append(e)
    return spak.build(whole.kind, whole.edition, out, 2048, 2048)


def flip(entries: list[spak.Entry]) -> list[spak.Entry]:
    e = entries[0]
    wrong = bytes([e.data[0] ^ 1]) + e.data[1:]
    return [spak.Entry(e.address, e.rom_bytes, wrong), *entries[1:]]


def other_table(entries: list[spak.Entry]) -> list[spak.Entry]:
    return [entries[0], spak.Entry(0x1002, 1, b"\xfe"), *entries[2:]]


def grow(entries: list[spak.Entry]) -> list[spak.Entry]:
    return [*entries, spak.Entry(0x700, 2048, bytes(2048))]


@pytest.mark.parametrize(
    ("pack", "change", "found"),
    [
        (CORE, flip, "pack 0000: 000004+4 is not the cartridge's"),
        (0x0106, flip, "pack 0106: 000200+64 is not the cartridge's"),
        (0x1001, flip, "pack 1001: stream 001000 is not what the cartridge unpacks"),
        (0x1002, lambda e: e[1:], "pack 1002: 000200+80 missing"),
        (0x1001, lambda e: e[1:], "pack 1001: stream 001000 missing"),
        (
            0x1001,
            other_table,
            "pack 1001: stream 001002 is not what the cartridge unpacks",
        ),
        (
            0x1001,
            lambda e: [e[0], spak.Entry(0x1002, 0, b"\xff"), *e[2:]],
            "pack 1001: stream 001002 is not what the cartridge unpacks",
        ),
        (
            0x1001,
            lambda e: [e[0], spak.Entry(0x1002, 2, b"\xff"), *e[2:]],
            "pack 1001: stream 001002 is not what the cartridge unpacks",
        ),
        (0x1001, lambda e: [e[0], *e[2:]], "pack 1001: stream 001002 missing"),
        (CORE, lambda e: e[1:], "000004+4 is in no pack and no list"),
        (0x0106, grow, "too large: 0106: 4,096 B in whole sectors, 2,048 B there"),
        (0x0106, grow, "Axel: 2,122 B, 74 in the budget"),
        (0x1002, grow, "0.0 in play: with index 2,337 B, 626 in the budget"),
        (0x1222, grow, "0.0 ahead in 2.2: 12,288 B free, 14,336 in the budget"),
    ],
)
def test_the_check_finds_a_planted_fault(
    roms: dict[str, bytes], pack: int, change: Change, found: str
) -> None:
    layout, mine = made_up(roms), {"us": roms["us"]}
    files = pack_sor3.build(mine, layout)
    assert check(files, mine, layout) == []
    files["US.PAK"] = changed(files["US.PAK"], pack, change)
    assert f"US.PAK: {found}" in check(files, mine, layout)


def test_the_check_finds_lost_and_foreign_files_and_packs(
    roms: dict[str, bytes],
) -> None:
    layout, mine = made_up(roms), {"us": roms["us"], "jp": roms["jp"]}
    files = pack_sor3.build(mine, layout)
    for lost in ("JP.PAK", "JP_ALL.PAK"):
        rest = {k: v for k, v in files.items() if k != lost}
        assert check(rest, mine, layout) == [f"{lost} missing"]
    assert "JP.PAK: no cartridge for it" in check(files, {"us": roms["us"]}, layout)
    foreign = check(files | {"US.PAK": files["JP.PAK"]}, mine, layout)
    assert "US.PAK: not this edition's file" in foreign
    broken = bytearray(files["US.PAK"])
    broken[-1] ^= 1
    crc = check(files | {"US.PAK": bytes(broken)}, mine, layout)
    assert crc == ["US.PAK: SPAK data CRC mismatch"]
    for at in (28 - 4, 32 + 3, 32 + 16 + 11):  # the index's CRC, an id, an offset
        broken = bytearray(files["US.PAK"])
        broken[at] ^= 1
        index = check(files | {"US.PAK": bytes(broken)}, mine, layout)
        assert index == ["US.PAK: bad SPAK header"]
    whole = spak.parse(files["US.PAK"])
    entries = [spak.Entry(i, n, whole.data[at : at + n]) for i, n, at, _ in whole.index]
    fewer = [e for e in entries if e.address != 0x1003]
    files["US.PAK"] = spak.build(spak.KIND_SOR3, 0, fewer, 2048, 2048)
    problems = check(files, mine, layout)
    assert "US.PAK: pack 1003 missing" in problems
    assert "US.PAK: 0.0 streams in play: 0 B, 33 in the budget" in problems


def test_the_check_finds_a_damaged_index_inside_the_file(
    roms: dict[str, bytes],
) -> None:
    """The file's own checksums are right, the pack's is not."""
    layout, mine = made_up(roms), {"us": roms["us"]}
    files = pack_sor3.build(mine, layout)
    whole = spak.parse(files["US.PAK"])
    out = [spak.Entry(i, n, whole.data[at : at + n]) for i, n, at, _ in whole.index]
    core = bytearray(out[0].data)
    core[32 + 3] ^= 1
    out[0] = spak.Entry(CORE, len(core), bytes(core))
    files["US.PAK"] = spak.build(spak.KIND_SOR3, 0, out, 2048, 2048)
    assert check(files, mine, layout) == ["US.PAK: bad SPAK header"]


ROM, INDEX, LAST = 0, 0x200000, 0x201000  # the parts of the file for late reads


def test_the_file_for_late_reads(roms: dict[str, bytes]) -> None:
    layout, rom = made_up(roms), roms["us"]
    blob = pack_sor3.whole_file(rom, layout, "us")
    assert blob[:INDEX] == rom
    # Also the stream that no place asks for; 8 B of sizes before each.
    rows = [(0x1000, 0), (0x1100, 40), (0x1200, 80), (0x1300, 120), (0x1400, 160)]
    index = b"".join(a.to_bytes(3, "big") + at.to_bytes(3, "big") for a, at in rows)
    assert blob[INDEX:LAST] == index.ljust(4096, b"\xff")
    tile = bytes([0, 0, 0, 32, 0, 0, 0, 16]) + nemesis.unpack(NEM, 0)[0]
    cells = bytes([0, 0, 0, 8, 0, 0, 0, 8]) + b"\x12\x34" * 4
    assert blob[LAST:] == (tile * 4 + cells).ljust(2048, b"\xff")
    layout["editions"]["us"]["places"]["6.0"]["nem"] = ["001000"] * 2  # once
    assert pack_sor3.whole_file(rom, layout, "us") == blob


@pytest.mark.parametrize(
    ("at", "wrong", "found"),
    [
        (ROM + 0x123456, b"\x55", "not the cartridge's bytes"),
        (INDEX + 2, b"\x01", "stream 001000 missing"),
        (INDEX + 2, b"\x01", "stream 001001 is in no list"),
        (INDEX + 6, bytes.fromhex("001000"), "the index is not sorted"),
        (INDEX + 11, b"\x29", "stream 001100 does not follow the one before it"),
        (INDEX + 24, b"\xff\xff\xff", "stream 001400 missing"),
        (INDEX + 4095, b"\x00", "something behind the index"),
        (LAST + 3, b"\x21", "stream 001000 is not what the cartridge unpacks"),
        (LAST + 47, b"\x11", "stream 001100 is not what the cartridge unpacks"),
        (LAST + 90, b"\x99", "stream 001200 is not what the cartridge unpacks"),
        (LAST + 175, b"\x00", "stream 001400 is not what the cartridge unpacks"),
        (LAST + 176, b"\x00", "something behind the last stream"),
        (LAST + 2048, bytes(2048), "2,105,344 B, 2,103,296 in the budget"),
    ],
)
def test_the_check_finds_a_fault_in_the_file_for_late_reads(
    roms: dict[str, bytes], at: int, wrong: bytes, found: str
) -> None:
    layout, mine = made_up(roms), {"us": roms["us"]}
    files = pack_sor3.build(mine, layout)
    old = files["US_ALL.PAK"]
    files["US_ALL.PAK"] = old[:at] + wrong + old[at + len(wrong) :]
    assert f"US_ALL.PAK: {found}" in check(files, mine, layout)


def test_the_check_knows_the_streams_from_the_budget(roms: dict[str, bytes]) -> None:
    """A stream that the layout loses is lost from the file too."""
    layout, mine = made_up(roms), {"us": roms["us"]}
    layout["editions"]["us"]["streams_in_no_place"] = []
    problems = check(pack_sor3.build(mine, layout), mine, layout)
    assert "US_ALL.PAK: stream 001300 missing" in problems
    layout = made_up(roms)
    layout["editions"]["us"]["in_no_pack"] = ["000500+7"]
    problems = check(pack_sor3.build(mine, layout), mine, layout)
    assert "US.PAK: in no pack: 7 B, 8 in the budget" in problems


def test_the_samples_and_a_wrong_one(roms: dict[str, bytes]) -> None:
    # $19: a step of 0, then -96; $00: the last step three times each; $2F.
    played, rate = pack_sor3.decode(b"\x19\x00\x2f")
    assert played == bytes([0x80, 0x20, 0xC0, 0x60, 0, 0xA0, 0x40, 0xE0, 0xE1, 0xE0])
    assert rate == round(3_579_545 * 10 / (4 * 345 + 2 * 860))
    layout, mine = made_up(roms), {"us": roms["us"]}
    files = pack_sor3.build(mine, layout)
    head, entries = sfx_pak.parse(files["SFX.PAK"])
    data = files["SFX.PAK"][head["data_offset"] :]
    pcm = [data[e["offset"] :][: e["samples"]] for e in entries]
    fault = "SFX.PAK (us): sample 12 is not what the cartridge plays"
    for wrong, hz in ((pcm[1][:-1] + b"\x01", 10_300), (pcm[1], 11_100)):
        both = [
            sfx_pak.Sfx(
                pcm[0], pack_sor3.decode(pack_sor3.samples(roms["us"])[0])[1], level=5
            ),
            sfx_pak.Sfx(wrong, hz, level=5),
        ]
        assert check(files | {"SFX.PAK": sfx_pak.build(both)}, mine, layout) == [fault]
    fewer = sfx_pak.build([sfx_pak.Sfx(pcm[0], 10_300)])
    problems = check(files | {"SFX.PAK": fewer}, mine, layout)
    assert problems == ["SFX.PAK (us): 1 of 2 samples, 2 played"]


def test_the_check_has_its_own_number_of_samples_and_level(
    roms: dict[str, bytes], monkeypatch: pytest.MonkeyPatch
) -> None:
    """A mistake in the packer's list or level is in both tools (review round 1)."""
    layout, rom = made_up(roms), roms["us"]
    sfx = pack_sor3.build({"us": rom}, layout)["SFX.PAK"]
    assert verify_sor3_packs.check_sfx(sfx, rom, play(rom, ()), 2) == []
    problems = verify_sor3_packs.check_sfx(sfx, rom, play(rom, ()), 44)
    assert problems == ["2 of 44 samples, 2 played"]
    monkeypatch.setattr(pack_sor3, "VOICE_LEVEL", 0)
    sfx = pack_sor3.build({"us": rom}, layout)["SFX.PAK"]
    problems = verify_sor3_packs.check_sfx(sfx, rom, play(rom, ()), 2)
    assert problems == [f"sample {n:02X}: level 0, not 5" for n in play(rom, ())]


def test_the_check_finds_an_entry_off_a_longword() -> None:
    rom = bytes(range(16))
    entries = [spak.Entry(0, 2, rom[:2]), spak.Entry(8, 4, rom[8:12])]
    faults = [
        verify_sor3_packs.check_pack(
            spak.parse(spak.build(spak.KIND_OBJECT, 0, entries, align)),
            rom,
            {},
            [(0, 2), (8, 12)],
        )
        for align in (4, 2)
    ]
    assert faults == [[], ["an entry that is not on a longword, as SCU DMA needs"]]


def test_an_enigma_map_with_an_index_of_no_bits() -> None:
    """It gets bits that were read before it, under the word before the masks."""
    stream = bytes(6) + bits("1 11 0000  1 11 1111")
    assert enigma.unpack(stream, 0, mask0=0x60D8) == (b"\x00\x50", 8)
    assert enigma.unpack(stream, 0) == (b"\x00\x00", 8)
