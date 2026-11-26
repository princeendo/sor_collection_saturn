"""Build the SCSP register sequencer for the Saturn sound CPU (EXP-0031).

The SH-2 queues timed SCSP register writes in sound RAM; this 68000
program applies each one when the SCSP's own sample clock reaches its time,
so FM changes land on the same timeline as the DAC ring. There is no 68000
toolchain in the build image, so the program is written here as hand-encoded
instruction words with labelled branches, and written out as a C include:

    ./invenv.sh python -m tools.audio.scsp_seq68k > src/audio/scsp_seq68k.inc

Sound RAM, as the 68000 sees it (SCSP registers at 0x100000):

    0x0000  vectors: SSP 0x0E00, entry 0x0400, then every other vector to
            `halt`, the program's last word (written by ym_scsp_init)
    0x0400  this program (the generated include holds only the program)
    0x0F00  control: +0 write index (SH-2), +2 read index (68000),
            +4 SCSP samples now, low 16 bits (68000), +6 0x5351 once running
    0x11000 queue: 1,024 entries of 8 bytes: time (SCSP samples, 32 bits),
            register offset (or 0xFFFF: busy-wait `value` loop iterations),
            value

Clock: slot 29 plays a 65,536-sample loop at OCT 7 (128 wave samples per
SCSP sample), so its monitored address (bits 15-12, read at 0x408 bits 10-7)
steps once per 32 SCSP samples and wraps every 512. The program keeps time
in wave samples (1/128 SCSP sample) and must poll at least every 512 SCSP
samples, which its loop does about every sample.

Registers: a0 SCSP, a1 queue, a2 control, a3 entry; d4 read index, d5 time
in wave samples, d6 last monitored step.
"""

from __future__ import annotations

import sys
from collections.abc import Sequence

ORIGIN = 0x0400
STACK = 0x0E00
CONTROL = 0x0F00
QUEUE = 0x11000
QUEUE_ENTRIES = 1024
MAGIC = 0x5351

# (kind, ...): ("label", name), ("w", word, ...), ("b", opcode_high_byte, label)
# for a short branch, ("dbra", data_register, label).
PROGRAM: list[tuple] = [
    ("label", "entry"),
    ("w", 0x41F9, 0x0010, 0x0000),  # lea     $100000,a0
    ("w", 0x43F9, QUEUE >> 16, QUEUE & 0xFFFF),  # lea $11000,a1
    ("w", 0x45F8, CONTROL),  # lea     $0F00.w,a2
    ("w", 0x7800),  # moveq   #0,d4
    ("w", 0x7A00),  # moveq   #0,d5
    ("w", 0x3C28, 0x0408),  # move.w  $408(a0),d6
    ("w", 0xEE4E),  # lsr.w   #7,d6
    ("w", 0x0246, 0x000F),  # andi.w  #$F,d6
    ("w", 0x357C, MAGIC, 0x0006),  # move.w  #MAGIC,6(a2)
    ("label", "poll"),
    ("w", 0x3028, 0x0408),  # move.w  $408(a0),d0
    ("w", 0xEE48),  # lsr.w   #7,d0
    ("w", 0x0240, 0x000F),  # andi.w  #$F,d0
    ("w", 0x3200),  # move.w  d0,d1
    ("w", 0x9246),  # sub.w   d6,d1
    ("w", 0x0281, 0x0000, 0x000F),  # andi.l  #$F,d1   (steps since last poll)
    ("w", 0x3C00),  # move.w  d0,d6
    ("w", 0x740C),  # moveq   #12,d2
    ("w", 0xE5A9),  # lsl.l   d2,d1     (4,096 wave samples a step)
    ("w", 0xDA81),  # add.l   d1,d5
    ("w", 0x2005),  # move.l  d5,d0
    ("w", 0xEE88),  # lsr.l   #7,d0
    ("w", 0x3540, 0x0004),  # move.w  d0,4(a2)   (publish SCSP samples)
    ("label", "drain"),
    ("w", 0xB852),  # cmp.w   (a2),d4
    ("b", 0x67, "idle"),  # beq.s   idle       (queue empty)
    ("w", 0x3404),  # move.w  d4,d2
    ("w", 0xE74A),  # lsl.w   #3,d2
    ("w", 0x47F1, 0x2000),  # lea     0(a1,d2.w),a3
    ("w", 0x2613),  # move.l  (a3),d3
    ("w", 0xEF8B),  # lsl.l   #7,d3
    ("w", 0x9685),  # sub.l   d5,d3
    ("b", 0x6E, "idle"),  # bgt.s   idle       (not due yet)
    ("w", 0x342B, 0x0004),  # move.w  4(a3),d2
    ("b", 0x6B, "delay"),  # bmi.s   delay
    ("w", 0x31AB, 0x0006, 0x2000),  # move.w  6(a3),0(a0,d2.w)
    ("label", "next"),
    ("w", 0x5244),  # addq.w  #1,d4
    ("w", 0x0244, QUEUE_ENTRIES - 1),  # andi.w  #$3FF,d4
    ("w", 0x3544, 0x0002),  # move.w  d4,2(a2)
    ("b", 0x60, "drain"),  # bra.s   drain
    ("label", "delay"),
    ("w", 0x342B, 0x0006),  # move.w  6(a3),d2
    ("label", "delay_loop"),
    ("dbra", 2, "delay_loop"),  # dbra    d2,delay_loop
    ("b", 0x60, "next"),  # bra.s   next
    ("label", "idle"),
    ("w", 0x740F),  # moveq   #15,d2     (pause: fewer register reads)
    ("label", "idle_loop"),
    ("dbra", 2, "idle_loop"),  # dbra    d2,idle_loop
    ("b", 0x60, "poll"),  # bra.s   poll
    ("label", "halt"),
    ("b", 0x60, "halt"),  # bra.s   halt       (any exception)
]


def _size(item: tuple) -> int:
    if item[0] == "label":
        return 0
    if item[0] == "w":
        return 2 * (len(item) - 1)
    return 2 if item[0] == "b" else 4


def assemble(
    program: Sequence[tuple] = PROGRAM, origin: int = ORIGIN
) -> tuple[list[int], dict]:
    """Return the program's 16-bit words and its label addresses."""
    labels: dict[str, int] = {}
    at = origin
    for item in program:
        if item[0] == "label":
            labels[item[1]] = at
        at += _size(item)
    words: list[int] = []
    at = origin
    for item in program:
        if item[0] == "w":
            words.extend(item[1:])
        elif item[0] == "b":
            disp = labels[item[2]] - (at + 2)
            if not -128 <= disp <= 127 or disp == 0:
                raise ValueError(f"short branch to {item[2]} out of range: {disp}")
            words.append((item[1] << 8) | (disp & 0xFF))
        elif item[0] == "dbra":
            disp = labels[item[2]] - (at + 2)
            words.extend([0x51C8 | item[1], disp & 0xFFFF])
        at += _size(item)
    return words, labels


def image() -> bytes:
    """Sound RAM 0x0000 up to the end of the program: vectors, then code."""
    words, labels = assemble()
    vectors = [STACK, labels["entry"]] + [labels["halt"]] * 254
    out = bytearray()
    for v in vectors:
        out += v.to_bytes(4, "big")
    assert len(out) == ORIGIN
    for w in words:
        out += w.to_bytes(2, "big")
    return bytes(out)


def c_include() -> str:
    words, labels = assemble()
    if labels["entry"] != ORIGIN or labels["halt"] != ORIGIN + 2 * len(words) - 2:
        raise ValueError("the program must start at `entry` and end with `halt`")
    data = image()[ORIGIN:]
    lines = [
        "/* Generated by tools/audio/scsp_seq68k.py (EXP-0031): the SCSP register",
        " * sequencer for the sound CPU, sound RAM 0x0400 onwards; it starts at",
        " * its first word and ends with `halt`. Do not edit. */",
    ]
    for i in range(0, len(data), 16):
        lines.append("    " + ", ".join(f"0x{b:02X}" for b in data[i : i + 16]) + ",")
    return "\n".join(lines) + "\n"


def main(argv: Sequence[str] | None = None) -> int:
    del argv
    sys.stdout.write(c_include())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
