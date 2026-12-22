"""M3.2a: is every cartridge byte the routes read in SoR1's packs?

    ./invenv.sh python -m tools.pack.sor1_reads ROM PACK_DIR MAP...

MAP is a ``run_mdrt --rom-map`` plane file. Data reads, DMA sources and samples
must lie in a raw entry of ``CORE.PAK`` or ``PLAYERS.PAK`` that holds the
cartridge's bytes; the unpackers' reads must lie in a stream of ``ART.PAK``, in
the two bytes after one (they read ahead) or in their own code and tables.
Prints each route's counts; exit 1 when a byte is in neither.
"""

from __future__ import annotations

import argparse
from collections.abc import Sequence
from pathlib import Path

from tools.pack import spak

READ, LZ, DMA, DAC = 0x02, 0x04, 0x10, 0x20  # run_mdrt.c ROMAP_*
UNPACKERS = range(0x0081AE, 0x008642)  # run_mdrt.c S1_NEM to S1_KOS_END


def flags(planes: bytes, size: int) -> bytes:
    """The contexts' planes of a map file, combined."""
    if not planes or len(planes) % size:
        raise ValueError("not a map of this cartridge")
    out = 0
    for at in range(0, len(planes), size):
        out |= int.from_bytes(planes[at : at + size], "big")
    return out.to_bytes(size, "big")


def held(rom: bytes, packs: Sequence[bytes], raw: bool) -> bytearray:
    """1 for each cartridge byte an entry of the packs covers."""
    out = bytearray(len(rom))
    for blob in packs:
        pack = spak.parse(blob)
        for at, length, off, size in pack.index:
            if raw and pack.data[off : off + size] != rom[at : at + length]:
                raise ValueError(f"${at:06X}: not the cartridge's bytes")
            out[at : at + length] = b"\1" * length
    return out


def with_read_ahead(cover: bytearray) -> bytearray:
    return bytearray(max(cover[max(0, a - 2) : a + 1]) for a in range(len(cover)))


def outside(used: bytes, mask: int, cover: bytearray) -> list[int]:
    return [a for a, f in enumerate(used) if f & mask and not cover[a]]


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("rom", type=Path)
    ap.add_argument("packs", type=Path)
    ap.add_argument("maps", type=Path, nargs="+")
    args = ap.parse_args(argv)
    rom = args.rom.read_bytes()
    data = held(
        rom, [(args.packs / f"{n}.PAK").read_bytes() for n in ("CORE", "PLAYERS")], True
    )
    art = held(rom, [(args.packs / "ART.PAK").read_bytes()], False)
    art = with_read_ahead(art)
    art[UNPACKERS.start : UNPACKERS.stop] = b"\1" * len(UNPACKERS)
    bad = 0
    for path in args.maps:
        used = flags(path.read_bytes(), len(rom))
        lost = outside(used, READ | DMA | DAC, data) + outside(used, LZ, art)
        bad += len(lost)
        reads = sum(1 for f in used if f & (READ | LZ | DMA | DAC))
        print(
            f"{path.stem}: {reads} bytes read, {len(lost)} outside the packs",
            *(f"${a:06X}" for a in lost[:8]),
        )
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
