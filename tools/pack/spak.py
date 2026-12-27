"""SPAK: the Saturn pack container for cartridge-addressed data (M2.1b).

Every ``/SOR2/*.PAK`` except ``SFX.PAK`` is an SPAK. The game looks a
cartridge address up in the sorted index (master plan §5.1: ``rom_offset ->
pak data``) and reads the unpacked bytes at the entry's offset. Big-endian:

    0   "SPAK"
    4   u16 version (1)
    6   u8  kind (KIND_*)       7  u8 edition (0 USA, 1 JP/EU;
                                 SoR3: 0 USA, 1 Japan, 2 Europe)
    8   u16 entries             10 u16 data alignment (bytes)
    12  u32 data_offset (from the file's start)
    16  u32 data_bytes
    20  u32 CRC-32 of the data
    24  u32 CRC-32 of bytes 0..23 and the index
    28  u32 0
    32  entries, 16 bytes each, sorted by cartridge address:
        u32 cartridge address, u32 bytes it takes in the cartridge (packed
        length for an LZ stream), u32 offset into the data, u32 size
        (unpacked bytes; equal to the cartridge length for raw data)

Each entry's data starts at a multiple of the alignment (4 by default: SCU
DMA moves longwords). Nothing is sector-aligned: a pack is read whole into
its region, so a sector of padding would come out of the region's budget
(the M2.1a review case: ``P_MAX.PAK`` has 1,068 bytes to spare in its worst
case).
"""

from __future__ import annotations

import struct
import zlib
from collections.abc import Sequence
from dataclasses import dataclass
from itertools import pairwise

MAGIC = b"SPAK"
VERSION = 1
HEADER = 32
ENTRY = 16
KIND_CORE, KIND_PLAYER, KIND_STAGE, KIND_COMMON, KIND_OBJECT, KIND_MENU = (
    1,
    2,
    3,
    4,
    5,
    6,
)
KIND_ENDING = 7  # the ending's LZ streams (M2.2a follow-up, Colin's decision)
# /GALLERY (pack_gallery.py: ids, not addresses)
KIND_COVERS, KIND_GALLERY, KIND_SOUND_ROOM = 8, 9, 10
KIND_SOR3 = 11  # /SOR3: one edition's packs (pack_sor3.py: ids, not addresses)
KINDS = {
    KIND_CORE: "core",
    KIND_PLAYER: "player",
    KIND_STAGE: "stage",
    KIND_COMMON: "common",
    KIND_OBJECT: "object",
    KIND_MENU: "menu",
    KIND_ENDING: "ending",
    KIND_COVERS: "covers",
    KIND_GALLERY: "gallery",
    KIND_SOUND_ROOM: "sound room",
    KIND_SOR3: "SoR3 edition",
}


@dataclass(frozen=True)
class Entry:
    address: int  # cartridge address
    rom_bytes: int  # bytes it takes in the cartridge
    data: bytes  # unpacked bytes


def build(
    kind: int,
    edition: int,
    entries: Sequence[Entry],
    align: int = 4,
    data_align: int = 4,
    share: bool = False,
) -> bytes:
    """``align``: each entry's data; ``data_align``: the data's start in the
    file (2,048 puts it on a sector, the layout the gate's failure case uses);
    ``share``: entries with equal bytes hold the same offset."""
    if not entries:
        raise ValueError("a pack needs at least one entry")
    order = sorted(entries, key=lambda e: e.address)
    for a, b in pairwise(order):
        if a.address == b.address:
            raise ValueError(f"two entries for ${a.address:06X}")
    data = bytearray()
    index = bytearray()
    placed: dict[bytes, int] = {}
    for e in order:
        at = placed.get(e.data) if share else None
        if at is None:
            data += bytes(-len(data) % align)
            at = placed[e.data] = len(data)
            data += e.data
        index += struct.pack(">IIII", e.address, e.rom_bytes, at, len(e.data))
    data_offset = HEADER + len(index)
    data_offset += -data_offset % data_align
    head = MAGIC + struct.pack(
        ">HBBHHIII",
        VERSION,
        kind,
        edition,
        len(order),
        align,
        data_offset,
        len(data),
        zlib.crc32(bytes(data)),
    )
    head += struct.pack(">II", zlib.crc32(head + bytes(index)), 0)
    out = bytearray(head + index)
    out += bytes(data_offset - len(out))
    out += data
    return bytes(out)


@dataclass(frozen=True)
class Pack:
    kind: int
    edition: int
    align: int
    data_offset: int
    data_bytes: int
    index: list[tuple[int, int, int, int]]
    data: bytes

    def lookup(self, address: int) -> bytes | None:
        """The bytes of the entry starting at ``address``, or for raw data the
        tail of the entry holding it (a binary search, as on the Saturn)."""
        lo, hi = 0, len(self.index)
        while lo < hi:
            mid = (lo + hi) // 2
            if self.index[mid][0] <= address:
                lo = mid + 1
            else:
                hi = mid
        if lo == 0:
            return None
        a, rom_bytes, off, size = self.index[lo - 1]
        if address == a:
            return self.data[off : off + size]
        if rom_bytes == size and address < a + size:  # raw: inside the entry
            return self.data[off + address - a : off + size]
        return None


def parse(blob: bytes) -> Pack:
    if blob[:4] != MAGIC:
        raise ValueError("not an SPAK")
    (
        version,
        kind,
        edition,
        count,
        align,
        data_offset,
        data_bytes,
        data_crc,
        head_crc,
        _,
    ) = struct.unpack_from(">HBBHHIIIII", blob, 4)
    index_raw = blob[HEADER : HEADER + ENTRY * count]
    if version != VERSION or zlib.crc32(blob[:24] + index_raw) != head_crc:
        raise ValueError("bad SPAK header")
    data = blob[data_offset : data_offset + data_bytes]
    if len(data) != data_bytes or zlib.crc32(data) != data_crc:
        raise ValueError("SPAK data CRC mismatch")
    index = [struct.unpack_from(">IIII", index_raw, ENTRY * i) for i in range(count)]
    for (a, _n, off, size), nxt in zip(index, [*index[1:], None], strict=True):
        if off + size > data_bytes or (nxt is not None and nxt[0] <= a):
            raise ValueError("SPAK index out of order or past the data")
    return Pack(kind, edition, align, data_offset, data_bytes, index, data)
