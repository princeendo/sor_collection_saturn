"""Streets of Rage 2 LZ streams ($0030C0), unpacked offline (M2.1b).

The format, from the 68000 routine (tools/host_ref/sor2_lifted_seed/sor2/
sor2_0030c0.c): a list of blocks, each a little-endian length word (the
block ends at its start plus the length) and opcodes to that end, then a
flag byte (nonzero: another block follows). Opcode byte ``b``:

- ``b7 = 0, b6 = 0``: copy ``b & $1F`` literal bytes, or ``(b & $1F) << 8 |
  next`` when ``b5`` is set; a count of 0 copies 65,536.
- ``b7 = 0, b6 = 1``: ``(b & $2F) + 4`` copies of the next byte, or
  ``((b & $2F) << 8 | next) + 4`` when ``b4`` is set.
- ``b7 = 1``: copy ``((b >> 5) & 3) + 4`` bytes from ``((b & $1F) << 8 |
  next)`` back in the output; while the next byte's top bits are ``%011``
  and the block has not ended, ``that byte & $1F`` (0: 65,536) more bytes
  from where the copy left off.

``tools/host_ref/mdrt/lz_ref.c`` runs the 68000 routine itself on the same
streams; the packer's check compares the two byte for byte.
"""

from __future__ import annotations


class LzError(ValueError):
    pass


def unpack(rom: bytes, src: int) -> tuple[bytes, int]:
    """(output, packed length) of the stream at ``src``."""
    out = bytearray()
    a0 = src
    while True:
        if a0 + 2 > len(rom):
            raise LzError(f"${src:06X}: header past the cartridge")
        end = a0 + (rom[a0] | rom[a0 + 1] << 8)
        a0 += 2
        while a0 != end:
            if a0 > end or a0 >= len(rom):
                raise LzError(f"${src:06X}: opcode past its block end ${end:06X}")
            b = rom[a0]
            a0 += 1
            if b & 0x80:
                n = ((b >> 5) & 3) + 4
                dist = (b & 0x1F) << 8 | rom[a0]
                a0 += 1
                pos = len(out) - dist
                while True:
                    if pos < 0:
                        raise LzError(
                            f"${src:06X}: copy from before the output's start"
                        )
                    for _ in range(n):
                        out.append(out[pos])
                        pos += 1
                    if rom[a0] & 0xE0 != 0x60 or a0 == end:
                        break
                    n = rom[a0] & 0x1F or 0x10000
                    a0 += 1
            elif b & 0x40:
                v = b & 0x2F
                if b & 0x10:
                    v = v << 8 | rom[a0]
                    a0 += 1
                out += bytes([rom[a0]]) * (v + 4)
                a0 += 1
            else:
                v = b & 0x1F
                if b & 0x20:
                    v = v << 8 | rom[a0]
                    a0 += 1
                n = v or 0x10000
                out += rom[a0 : a0 + n]
                a0 += n
        flag = rom[a0]
        a0 += 1
        if flag == 0:
            return bytes(out), a0 - src
