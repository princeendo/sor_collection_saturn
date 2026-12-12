"""Write and read SFX.PAK, the Streamed-mode SFX bank (src/common/sat_audio.h).

`tools/pack/pack_sor2.py` fills it with SoR2's decoded DAC samples (M2.1b);
`synthetic` builds a clean-room test bank (no ROM data) for the M0.3 gate.
Effects that play the same PCM share one copy:

    python -m tools.pack.sfx_pak synthetic OUT.PAK
    python -m tools.pack.sfx_pak info FILE.PAK

Layout (big-endian): "SFXP", u16 version 1, u16 count, u32 data_offset
(2,048-aligned), u32 data_bytes (<= 352 KiB), u32 CRC-32 of the data,
u32 CRC-32 of bytes 0..19 plus the entries, then 16-byte entries (u32
offset, u32 samples, u16 SCSP pitch word, u8 flags, u8 level, u32 loop
start), then the data. Samples are signed 8-bit PCM unless flag bit 1.
"""

from __future__ import annotations

import math
import struct
import sys
import zlib
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

MAGIC = b"SFXP"
VERSION = 1
MAX_COUNT = 128
MAX_DATA = 0x58000  # Sound RAM 0x08000-0x5FFFF (352 KiB since M2.1b)
FLAG_LOOP = 1
FLAG_16BIT = 2
SCSP_RATE = 44100


@dataclass
class Sfx:
    pcm: bytes  # signed 8-bit (or big-endian 16-bit with FLAG_16BIT)
    rate: int
    flags: int = 0
    level: int = 7
    loop_start: int = 0


def pitch_word(rate: int) -> int:
    """SCSP OCT/FNS word playing `rate` Hz samples at 44.1 kHz output."""
    ratio = rate / SCSP_RATE
    octave = math.floor(math.log2(ratio))
    if not -8 <= octave <= 7:
        raise ValueError(f"rate {rate} out of the SCSP's octave range")
    fns = round((ratio / 2.0**octave - 1.0) * 1024)
    if fns == 1024:
        octave, fns = octave + 1, 0
    return ((octave & 0xF) << 11) | fns


def build(effects: Sequence[Sfx]) -> bytes:
    if not 0 < len(effects) <= MAX_COUNT:
        raise ValueError(f"{len(effects)} effects (1..{MAX_COUNT})")
    data = bytearray()
    entries = bytearray()
    placed: dict[
        tuple[bytes, int], int
    ] = {}  # one copy of PCM that several effects play
    for e in effects:
        width = 2 if e.flags & FLAG_16BIT else 1
        samples = len(e.pcm) // width
        if not 0 < samples <= 0xFFFF:
            raise ValueError("an effect needs 1..65,535 samples (one slot's LEA)")
        key = (e.pcm, width)
        if key not in placed:
            while len(data) % 2:
                data.append(0)  # SCSP sample addresses: 16-bit samples need even ones
            placed[key] = len(data)
            data += e.pcm
        entries += struct.pack(
            ">IIHBBI",
            placed[key],
            samples,
            pitch_word(e.rate),
            e.flags,
            e.level,
            e.loop_start,
        )
    if len(data) > MAX_DATA:
        raise ValueError(f"bank {len(data)} B over {MAX_DATA // 1024} KiB")
    table_end = 24 + len(entries)
    data_offset = -(-table_end // 2048) * 2048
    head = MAGIC + struct.pack(
        ">HHIII", VERSION, len(effects), data_offset, len(data), zlib.crc32(bytes(data))
    )
    head += struct.pack(">I", zlib.crc32(head + bytes(entries)))
    out = bytearray(head + entries)
    out += bytes(data_offset - len(out))
    out += data
    out += bytes(-len(out) % 2048)
    return bytes(out)


def parse(blob: bytes) -> tuple[dict[str, int], list[dict[str, int]]]:
    if blob[:4] != MAGIC:
        raise ValueError("not an SFX.PAK")
    version, count, data_offset, data_bytes, data_crc, table_crc = struct.unpack_from(
        ">HHIIII", blob, 4
    )
    entries_raw = blob[24 : 24 + 16 * count]
    if version != VERSION or zlib.crc32(blob[:20] + entries_raw) != table_crc:
        raise ValueError("bad SFX.PAK header")
    data = blob[data_offset : data_offset + data_bytes]
    if len(data) != data_bytes or zlib.crc32(data) != data_crc:
        raise ValueError("SFX.PAK data CRC mismatch")
    entries = [
        dict(
            zip(
                ("offset", "samples", "pitch", "flags", "level", "loop_start"),
                struct.unpack_from(">IIHBBI", entries_raw, 16 * i),
                strict=True,
            )
        )
        for i in range(count)
    ]
    return {
        "count": count,
        "data_offset": data_offset,
        "data_bytes": data_bytes,
        "data_crc": data_crc,
    }, entries


def synthetic() -> bytes:
    """Clean-room test effects: a decaying 880 Hz tone and a noise burst."""

    def tone(n: int, rate: int) -> bytes:
        return bytes(
            int(
                100
                * math.exp(-i / (0.08 * rate))
                * math.sin(2 * math.pi * 880 * i / rate)
            )
            & 0xFF
            for i in range(n)
        )

    def burst(n: int) -> bytes:
        x, out = 1, bytearray()
        for i in range(n):
            x = (x * 1103515245 + 12345) & 0x7FFFFFFF
            out.append(int(((x >> 16) % 200 - 100) * (1 - i / n)) & 0xFF)
        return bytes(out)

    return build([Sfx(tone(11025, 22050), 22050), Sfx(burst(8000), 16000)])


def main(argv: Sequence[str] | None = None) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    if len(args) == 2 and args[0] == "synthetic":
        Path(args[1]).write_bytes(synthetic())
    elif len(args) == 2 and args[0] == "info":
        head, entries = parse(Path(args[1]).read_bytes())
        print(head)
        for e in entries:
            print(e)
    else:
        print(__doc__, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
