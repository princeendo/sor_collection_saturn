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

    python -m tools.pack.sor2_jp_image USA JPEU OUT [--layout FILE] [--layout-out FILE] [--map FILE]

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

from tools.pack import pack_sor2, sor2_lz

CODE_END = 0x25000  # code area: the two cartridges' shifts are exact below here (INV-002 §2)


def shift_table(us: bytes, jp: bytes, objects: frozenset[int] = frozenset()) -> list[tuple[int, int]]:
    """(USA address, JP/EU shift) from that address on, sorted."""
    anchors = pack_sor2.address_map(us, jp, step=16, width=32)
    keys = [a for a, _ in anchors]

    def anchor_shift(a: int) -> int:
        i = bisect.bisect_right(keys, a) - 1
        return anchors[i][1] if i >= 0 else 0

    named: dict[int, int] = {}  # a pointer's word for an object wins over the anchors
    for at in range(0x200, min(CODE_END, len(us) - 3), 2):
        v = int.from_bytes(us[at:at + 4], "big")
        if not CODE_END <= v < len(us):
            continue
        b = at + anchor_shift(at)
        vj = int.from_bytes(jp[b:b + 4], "big")
        # an unmoved word counts only for a known object: code words can look like pointers
        if vj == v and v not in objects:
            continue
        if abs(vj - v) < 0x20000 and vj - v != anchor_shift(v):
            named.setdefault(v, vj - v)
    return sorted({**dict(anchors), **named}.items())


def shift_map(us: bytes, jp: bytes, objects: frozenset[int] = frozenset()) -> Callable[[int], int]:
    """USA address -> JP/EU shift."""
    table = shift_table(us, jp, objects)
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


def build_image(us: bytes, jp: bytes, layout: dict[str, Any]) -> tuple[bytes, dict[str, int]]:
    shift = shift_map(us, jp, frozenset(lz_sources(layout)))
    img = bytearray(us)
    for a in range(len(us)):
        b = a + shift(a)
        if 0 <= b < len(jp):
            img[a] = jp[b]
    pointers = 0
    for a in range(0, len(us) - 3, 2):
        uv = int.from_bytes(us[a:a + 4], "big")
        iv = int.from_bytes(img[a:a + 4], "big")
        if uv != iv and uv < len(us) and iv - uv == shift(uv):
            img[a:a + 4] = us[a:a + 4]
            pointers += 1
    # DMA source registers kept as words ($95ll $96mm $97hh: the art tables)
    for a in range(0, len(us) - 5, 2):
        if us[a] != 0x95 or us[a + 2] != 0x96 or us[a + 4] != 0x97 or img[a:a + 6:2] != us[a:a + 6:2]:
            continue
        uv = dma_source(us, a)
        if uv != dma_source(img, a) and dma_source(img, a) - uv == shift(uv):
            img[a + 1:a + 6:2] = us[a + 1:a + 6:2]
            pointers += 1
    streams = 0
    for a in lz_sources(layout):
        b = a + shift(a)
        _, used_us = sor2_lz.unpack(us, a)
        data, used_jp = sor2_lz.unpack(jp, b)
        if used_jp > used_us:
            raise ValueError(f"${a:06X}: the JP/EU stream ({used_jp} B) is longer than the USA one ({used_us} B)")
        img[a:a + used_jp] = jp[b:b + used_jp]
        if sor2_lz.unpack(bytes(img), a)[0] != data:
            raise ValueError(f"${a:06X}: the stream does not decode to the JP/EU data")
        streams += 1
    differ = sum(1 for x, y in zip(us, img) if x != y)
    return bytes(img), {"pointers_restored": pointers, "lz_streams": streams, "bytes_differing_from_usa": differ}


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("usa", type=Path)
    ap.add_argument("jpeu", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--layout", type=Path, default=pack_sor2.LAYOUT)
    ap.add_argument("--layout-out", type=Path,
                    help="also write the layout for packing the image: its hash, menu_lz_jpeu in MENU.PAK")
    ap.add_argument("--map", type=Path, help="also write the shift table, one 'USA SHIFT' line per change")
    args = ap.parse_args(argv)
    img, info = build_image(args.usa.read_bytes(), args.jpeu.read_bytes(), json.loads(args.layout.read_text()))
    args.out.write_bytes(img)
    if args.layout_out:
        layout = json.loads(args.layout.read_text())
        layout["rom_sha256"] = hashlib.sha256(img).hexdigest()
        layout["menu_lz"] = layout["menu_lz"] + layout.pop("menu_lz_jpeu", [])
        args.layout_out.write_text(json.dumps(layout, indent=1) + "\n")
    if args.map:
        rows, last = [], None
        streams = frozenset(lz_sources(json.loads(args.layout.read_text())))
        for a, s in shift_table(args.usa.read_bytes(), args.jpeu.read_bytes(), streams):
            if s != last:
                rows.append(f"{a:06X} {s}")
                last = s
        args.map.write_text("\n".join(rows) + "\n")
    print(json.dumps(info))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
