"""The SoR2 JP/EU cartridge rebuilt in USA addresses (M2.3-region).

The native game keeps USA addresses everywhere, so its Japan and Europe
packs are made by the ordinary USA packer from this image. Each USA byte
takes the JP/EU byte at its address-map position. The map is the
`pack_sor2.address_map` anchors, corrected where a code-area pointer
names a data object's JP/EU address. A 32-bit pointer that moved with the
code is written back to its USA value. Each LZ stream of the layout is
copied whole, from its JP/EU start, so a stream whose content changed
(the title art at `$039018`) decodes to the JP/EU data. JP/EU code the
USA cartridge lacks is not in the image; it becomes edition branches in
the C.

The image is derived from the cartridges: keep it under build/ or local/.
Its recipe (tools/pack/sor2_jpeu_recipe.json, tracked) holds no cartridge
bytes: copies from the JP/EU cartridge, and literals that are only the
restored USA addresses. With it the JP/EU cartridge alone rebuilds the
image (USA given as `-`), checked by both cartridges' hashes.

    python -m tools.pack.sor2_jp_image USA|- JPEU OUT [--layout FILE]
        [--layout-out FILE] [--map FILE] [--recipe FILE] [--recipe-out FILE]

The map file (`--map`) is what tests/parity/sor2_native_run.c's `--jpeu`
takes to compare a native run on these packs with the JP/EU cartridge.
"""

from __future__ import annotations

import argparse
import bisect
import hashlib
import json
from collections.abc import Callable, Iterator, Sequence
from pathlib import Path
from typing import Any

from tools.pack import pack_sor2, sor2_census, sor2_lz

RECIPE = Path(__file__).with_name("sor2_jpeu_recipe.json")
CODE_END = (
    0x25000  # code area: the two cartridges' shifts are exact below here (INV-002 §2)
)


def shift_table(
    us: bytes,
    jp: bytes,
    objects: frozenset[int] = frozenset(),
    same: Sequence[tuple[int, int]] = (),
) -> list[tuple[int, int]]:
    """(USA address, JP/EU shift) from that address on, sorted. `same`:
    (address, length) objects at the same address in both cartridges
    (the layout's `jpeu_same_address`), where repeated data can make
    false anchors."""
    anchors = pack_sor2.address_map(us, jp, step=16, width=32)
    keys = [a for a, _ in anchors]

    def anchor_shift(a: int) -> int:
        i = bisect.bisect_right(keys, a) - 1
        return anchors[i][1] if i >= 0 else 0

    named: dict[int, int] = {}  # a pointer's word for an object wins over the anchors
    for at in range(0x200, min(CODE_END, len(us) - 3), 2):
        v = int.from_bytes(us[at : at + 4], "big")
        if not CODE_END <= v < len(us):
            continue
        b = at + anchor_shift(at)
        vj = int.from_bytes(jp[b : b + 4], "big")
        # an unmoved word counts only for a known object:
        # code words can look like pointers
        if vj == v and v not in objects:
            continue
        if abs(vj - v) < 0x20000 and vj - v != anchor_shift(v):
            named.setdefault(v, vj - v)
    # Data-area pointer tables (sprite layouts): a moved word counts when
    # the bytes it names are the same in both cartridges.
    for at in range(CODE_END, len(us) - 3, 2):
        v = int.from_bytes(us[at : at + 4], "big")
        if not CODE_END <= v < len(us) - 8 or v in named:
            continue
        b = at + anchor_shift(at)
        vj = int.from_bytes(jp[b : b + 4], "big")
        if (
            vj != v
            and abs(vj - v) < 0x20000
            and vj - v != anchor_shift(v)
            and jp[vj : vj + 8] == us[v : v + 8]
        ):
            named[v] = vj - v
    table = sorted({**dict(anchors), **named}.items())
    for v, n in same:
        keys = [a for a, _ in table]
        after = table[bisect.bisect_right(keys, v + n) - 1][1]
        table = [(a, s) for a, s in table if not v <= a <= v + n]
        table = sorted([*table, (v, 0), (v + n, after)])
    return table


def same_address(layout: dict[str, Any]) -> list[tuple[int, int]]:
    return [(int(a, 16), n) for a, n in layout.get("jpeu_same_address", [])]


def shift_map(
    us: bytes,
    jp: bytes,
    objects: frozenset[int] = frozenset(),
    same: Sequence[tuple[int, int]] = (),
) -> Callable[[int], int]:
    """USA address -> JP/EU shift."""
    table = shift_table(us, jp, objects, same)
    tkeys = [a for a, _ in table]

    def shift(a: int) -> int:
        i = bisect.bisect_right(tkeys, a) - 1
        return table[i][1] if i >= 0 else 0

    return shift


def lz_sources(layout: dict[str, Any]) -> Iterator[int]:
    for st in layout["stages"]:
        for src, _ in st["lz"]:
            yield int(src, 16)
    for key in ("common_lz", "menu_lz", "ending_lz", "menu_lz_jpeu"):
        for src, _ in layout.get(key) or []:
            yield int(src, 16)


def dma_source(rom: bytes | bytearray, a: int) -> int:
    """The address in the DMA source register words at `a`."""
    return (rom[a + 5] & 0x7F) << 17 | rom[a + 3] << 9 | rom[a + 1] << 1


def build_image(
    us: bytes, jp: bytes, layout: dict[str, Any]
) -> tuple[bytes, dict[str, Any]]:
    shift = shift_map(us, jp, frozenset(lz_sources(layout)), same_address(layout))
    img = bytearray(us)
    for a in range(len(us)):
        b = a + shift(a)
        if 0 <= b < len(jp):
            img[a] = jp[b]
    pointers = 0
    restored: set[int] = set()  # bytes holding a USA address (the recipe's literals)
    for a in range(0, len(us) - 3, 2):
        uv = int.from_bytes(us[a : a + 4], "big")
        iv = int.from_bytes(img[a : a + 4], "big")
        if uv != iv and uv < len(us) and iv - uv == shift(uv):
            img[a : a + 4] = us[a : a + 4]
            restored.update(range(a, a + 4))
            pointers += 1
    # DMA source registers kept as words ($95ll $96mm $97hh: the art tables)
    for a in range(0, len(us) - 5, 2):
        if (
            us[a] != 0x95
            or us[a + 2] != 0x96
            or us[a + 4] != 0x97
            or img[a : a + 6 : 2] != us[a : a + 6 : 2]
        ):
            continue
        uv = dma_source(us, a)
        if uv != dma_source(img, a) and dma_source(img, a) - uv == shift(uv):
            img[a + 1 : a + 6 : 2] = us[a + 1 : a + 6 : 2]
            restored.update(range(a + 1, a + 6, 2))
            pointers += 1
    streams = 0
    for a in lz_sources(layout):
        b = a + shift(a)
        _, used_us = sor2_lz.unpack(us, a)
        data, used_jp = sor2_lz.unpack(jp, b)
        if used_jp > used_us:
            raise ValueError(
                f"${a:06X}: the JP/EU stream ({used_jp} B) is longer"
                f" than the USA one ({used_us} B)"
            )
        img[a : a + used_jp] = jp[b : b + used_jp]
        if sor2_lz.unpack(bytes(img), a)[0] != data:
            raise ValueError(f"${a:06X}: the stream does not decode to the JP/EU data")
        streams += 1
    differ = sum(1 for x, y in zip(us, img, strict=True) if x != y)
    moved = move_art(img, jp, shift)
    moved_data = move_records(us, img, jp)
    return bytes(img), {
        "pointers_restored": pointers,
        "lz_streams": streams,
        "bytes_differing_from_usa": differ,
        "moved": moved,
        "moved_data": moved_data,
        "restored": restored,
        "shift": shift,
    }


def write_recipe(
    jp: bytes, img: bytes, info: dict[str, Any], rows: list[str]
) -> dict[str, Any]:
    """The image as copies from the JP/EU cartridge plus literal bytes, which
    must all be restored USA addresses (pointers, DMA source registers): a
    build with the JP/EU cartridge alone replays it (from_recipe)."""
    shift, restored = info["shift"], set(info["restored"])
    # the moves' rewritten words: new addresses (DMA register bytes, record pointers)
    restored.update(a + k for *_, a in info["moved"] for k in (1, 3, 5))
    restored.update(a + k for *_, a in info["moved_data"] for k in range(4))
    block = {}  # moved blocks: image address -> JP/EU delta
    for new, b, n, _ in info["moved"] + info["moved_data"]:
        for k in range(n):
            block[new + k] = b - new
    copies: list[list[int]] = []
    literals: list[list[Any]] = []
    a, last = 0, 0
    while a < len(img):
        run, delta = 0, 0
        for d in (last, block.get(a, shift(a))):
            n = 0
            while (
                a + n < len(img)
                and 0 <= a + n + d < len(jp)
                and img[a + n] == jp[a + n + d]
            ):
                n += 1
            if n > run:
                run, delta = n, d
        if run >= 4 or (run and a not in restored):
            copies.append([a, a + delta, run])
            a, last = a + run, delta
            continue
        if a not in restored:
            raise ValueError(
                f"${a:06X}: an image byte neither from the JP/EU cartridge"
                " nor an address"
            )
        if literals and literals[-1][0] + len(literals[-1][1]) // 2 == a:
            literals[-1][1] += f"{img[a]:02x}"
        else:
            literals.append([a, f"{img[a]:02x}"])
        a += 1
    return {
        "jpeu_sha256": hashlib.sha256(jp).hexdigest(),
        "image_sha256": hashlib.sha256(img).hexdigest(),
        "size": len(img),
        "copies": copies,
        "literals": literals,
        "moved": info["moved"],
        "moved_data": info["moved_data"],
        "map": rows,
    }


def from_recipe(jp: bytes, recipe: dict[str, Any]) -> bytes:
    if hashlib.sha256(jp).hexdigest() != recipe["jpeu_sha256"]:
        raise ValueError("not the JP/EU cartridge the recipe was made from")
    img = bytearray(recipe["size"])
    for dst, src, n in recipe["copies"]:
        img[dst : dst + n] = jp[src : src + n]
    for dst, hexed in recipe["literals"]:
        raw = bytes.fromhex(hexed)
        img[dst : dst + len(raw)] = raw
    if hashlib.sha256(img).hexdigest() != recipe["image_sha256"]:
        raise ValueError("the recipe does not rebuild its image")
    return bytes(img)


RECORD = (
    0x100  # bytes moved per record: more than a sprite layout needs; the rest is unused
)


def move_records(
    us: bytes, img: bytearray, jp: bytes
) -> list[tuple[int, int, int, int]]:
    """A data-table pointer the map could not put back names a record the
    JP/EU cartridge changed (Blaze's redrawn sprite layouts): the record
    goes past the image's end and the pointer there. A pointer counts when
    a word within $40 bytes also points within $1000 of it (layout bytes
    can look like addresses) and the image holds that word unchanged, and
    the pointer moved by less than $400 (the map's shifts here are
    smaller). Returns (new address, JP/EU address, length, pointer word)
    per pointer."""

    def word(rom: bytes | bytearray, a: int) -> int:
        return int.from_bytes(rom[a : a + 4], "big")

    placed: dict[int, int] = {}
    moved: list[tuple[int, int, int, int]] = []
    for a in range(CODE_END, len(us) - 3, 2):
        uv, iv = word(us, a), word(img, a)
        if not (
            CODE_END <= uv < len(us)
            and CODE_END <= iv < len(us)
            and uv != iv
            and abs(iv - uv) < 0x400
        ):
            continue
        # shortcut: these bounds are heuristic; check any new moved record by hand
        if not any(
            abs(word(us, k) - uv) < 0x1000 and word(us, k) == word(img, k)
            for k in range(a - 0x40, a + 0x41, 2)
            if abs(k - a) >= 4
        ):
            continue
        if iv not in placed:
            placed[iv] = len(img)
            img += jp[iv : iv + RECORD]
        img[a : a + 4] = placed[iv].to_bytes(4, "big")
        moved.append((placed[iv], iv, RECORD, a))
    return moved


def move_art(
    img: bytearray, jp: bytes, shift: Callable[[int], int]
) -> list[tuple[int, int, int, int]]:
    """Art the JP/EU cartridge redrew at other lengths has no USA address:
    each art-table block whose JP/EU bytes are not at its source goes past
    the image's end, and the table's words point there. A block runs to
    the next JP/EU block, `MAX_ART_BLOCK` at most (the census's rule).
    Returns (new address, JP/EU address, length, table word) per block."""
    jp_tables = sor2_census.group_tables(sor2_census.find_dma_source_blocks(jp))
    jp_targets = sorted({t for table in jp_tables for t in table.targets})
    length: dict[
        int, int
    ] = {}  # the census's rule: to the next block, else the table's longest
    for table in jp_tables:
        own = {}
        for t in table.targets:
            i = bisect.bisect_right(jp_targets, t)
            if i < len(jp_targets) and jp_targets[i] - t <= sor2_census.MAX_ART_BLOCK:
                own[t] = jp_targets[i] - t
        longest = max(own.values(), default=sor2_census.MAX_ART_BLOCK)
        for t in table.targets:
            length[t] = own.get(t, longest)
    placed: dict[int, int] = {}
    moved: list[tuple[int, int, int, int]] = []
    for table in sor2_census.group_tables(
        sor2_census.find_dma_source_blocks(bytes(img))
    ):
        for a in range(table.first, table.last + 1, 2):
            if img[a] != 0x95 or img[a + 2] != 0x96 or img[a + 4] != 0x97:
                continue
            b = dma_source(jp, a + shift(a)) if jp[a + shift(a)] == 0x95 else -1
            if b not in length:
                continue
            n = length[b]
            src = dma_source(img, a)
            if img[src : src + n] == jp[b : b + n]:
                continue
            if b not in placed:
                placed[b] = len(img)
                img += jp[b : b + n]
                if len(img) % 2:
                    img.append(0)
            new = placed[b] >> 1
            img[a + 1], img[a + 3], img[a + 5] = new & 0xFF, new >> 8 & 0xFF, new >> 16
            moved.append((placed[b], b, n, a))
    return moved


def map_rows(table: list[tuple[int, int]], info: dict[str, Any]) -> list[str]:
    """The shift table, one 'USA SHIFT' line per change, then each moved block."""
    rows, last = [], None
    for a, sh in table:
        if sh != last:
            rows.append(f"{a:06X} {sh}")
            last = sh
    for new, b, _n, _ in sorted(
        {m[0]: m for m in info["moved"] + info["moved_data"]}.values()
    ):
        rows.append(f"{new:06X} {b - new}")
    return rows


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("usa", help="the USA cartridge, or - with --recipe")
    ap.add_argument("jpeu", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--layout", type=Path, default=pack_sor2.LAYOUT)
    ap.add_argument(
        "--layout-out",
        type=Path,
        help="also write the layout for packing the image"
        " (its hash; menu_lz_jpeu in MENU.PAK; moved data)",
    )
    ap.add_argument(
        "--map",
        type=Path,
        help="also write the shift table, one 'USA SHIFT' line per change",
    )
    ap.add_argument(
        "--recipe", type=Path, default=RECIPE, help="the recipe, with USA given as -"
    )
    ap.add_argument(
        "--recipe-out", type=Path, help="also write the recipe (both cartridges)"
    )
    args = ap.parse_args(argv)
    jp = args.jpeu.read_bytes()
    given = json.loads(args.layout.read_text())
    if args.usa == "-":
        recipe = json.loads(args.recipe.read_text())
        img = from_recipe(jp, recipe)
        info: dict[str, Any] = {
            "moved": [tuple(m) for m in recipe["moved"]],
            "moved_data": [tuple(m) for m in recipe["moved_data"]],
            "from_recipe": args.recipe.name,
        }
        rows = recipe["map"]
    else:
        us = Path(args.usa).read_bytes()
        img, info = build_image(us, jp, given)
        rows = map_rows(
            shift_table(us, jp, frozenset(lz_sources(given)), same_address(given)), info
        )
        if args.recipe_out:
            args.recipe_out.write_text(
                json.dumps(write_recipe(jp, img, info, rows)) + "\n"
            )
        del info["restored"], info["shift"]
    args.out.write_bytes(img)
    if args.layout_out:
        layout = dict(given)
        layout["rom_sha256"] = hashlib.sha256(img).hexdigest()
        layout["menu_lz"] = layout["menu_lz"] + layout.pop("menu_lz_jpeu", [])
        for new, _, n, word in {
            m[0]: m for m in info["moved"]
        }.values():  # each block once, in its table's pack
            for spec in [*layout["players"].values(), *layout["objects"].values()]:
                at, size = int(spec["table"][0], 16), spec["table"][1]
                if at <= word < at + size:
                    spec["ranges"].append([f"{new:06X}", n])
                    break
            else:
                raise ValueError(
                    f"${word:06X}: a moved block's table is in no player or object pack"
                )
        for new in sorted({m[0] for m in info["moved_data"]}):
            layout["core"]["ranges"].append(f"{new:06X}+{RECORD:X}")
        args.layout_out.write_text(json.dumps(layout, indent=1) + "\n")
    if args.map:
        args.map.write_text("\n".join(rows) + "\n")
    moved = info.pop("moved")
    info["records_moved"] = len({m[0] for m in info.pop("moved_data")})
    print(
        json.dumps(
            {
                **info,
                "art_blocks_moved": len({m[0] for m in moved}),
                "art_bytes_moved": sum(
                    n for _, _, n, _ in {m[0]: m for m in moved}.values()
                ),
            }
        )
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
