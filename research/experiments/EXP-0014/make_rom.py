"""Create the original EXP-0014 68000 memory and DMA workload."""

import struct
import sys
from pathlib import Path

rom = bytearray(0x80000)
entry = 0x200
struct.pack_into(">II", rom, 0, 0x00FFFFFC, entry)
code: list[int] = []


def pc() -> int:
    return entry + 2 * len(code)


def vdp(word: int) -> None:
    code.extend((0x33FC, word, 0x00C0, 0x0004))  # MOVE.W #word,$c00004.l


for setting in (0x8154, 0x8208, 0x8402, 0x8530, 0x8C81, 0x8D1C, 0x8F02):
    vdp(setting)

restart = pc()
code.extend((0x207C, 0x00FF, 0x0000))  # MOVEA.L #$ff0000,A0
code.append(0x741F)  # MOVEQ #31,D2
chunk = pc()
code.extend((0x323C, 0x03FF))  # MOVE.W #1023,D1
word_loop = pc()
code.append(0x5258)  # ADDQ.W #1,(A0)+
code.extend((0x51C9, (word_loop - (pc() + 2)) & 0xFFFF))  # DBRA D1

# DMA 16 words from $ff0000 to tile 0, dirtying one tile each chunk.
for setting in (0x9310, 0x9400, 0x9500, 0x9680, 0x977F, 0x4000, 0x0080):
    vdp(setting)
code.extend((0x51CA, (chunk - (pc() + 2)) & 0xFFFF))  # DBRA D2
code.extend((0x4EF9, 0x0000, restart))  # JMP restart.l

struct.pack_into(f">{len(code)}H", rom, entry, *code)
Path(sys.argv[1]).write_bytes(rom)
