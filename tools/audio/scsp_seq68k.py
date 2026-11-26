"""Build the SCSP register sequencer for the Saturn sound CPU (EXP-0031).

The SH-2 queues timed SCSP register writes in sound RAM; this 68000
program applies each one when the SCSP's own sample clock reaches its time,
so FM changes land on the same timeline as the DAC ring. It also fills the
DAC ring from a queue of DAC runs (EXP-0032): each repeats the held value
for a count of samples, then holds a new value. Each pass between clock
polls takes up to 32 runs. There is no 68000
toolchain in the build image, so the program is written here as hand-encoded
instruction words with labelled branches, and written out as a C include:

    ./invenv.sh python -m tools.audio.scsp_seq68k > src/audio/scsp_seq68k.inc

Sound RAM, as the 68000 sees it (SCSP registers at 0x100000):

    0x0000  vectors: SSP 0x0E00, entry 0x0400, then every other vector to
            `halt`, the program's last word (written by ym_scsp_init)
    0x0400  this program (the generated include holds only the program)
    0x0F00  control: +0 write index (SH-2), +2 read index (68000),
            +4 SCSP samples now, low 16 bits (68000), +6 0x5351 once running,
            +8 DAC queue write address (SH-2), +A DAC queue read address,
            +C ring address filled to, +10 held value (low byte)
    0x0800  DAC queue: 512 runs of 2 bytes: a count of samples (0-254) to
            fill with the held value, then the value to hold. Count 0xFF
            moves the filled address back by the second byte instead, so
            later runs overwrite unplayed samples.
    0x2000  DAC ring: 4,096 8-bit samples
    0x11000 queue: 1,024 entries of 8 bytes: time (SCSP samples, 32 bits),
            register offset (or 0xFFFF: busy-wait `value` loop iterations),
            value

Clock: slot 29 plays a 65,536-sample loop at OCT 7 (128 wave samples per
SCSP sample), so its monitored address (bits 15-12, read at 0x408 bits 10-7)
steps once per 32 SCSP samples and wraps every 512. The program keeps time
in wave samples (1/128 SCSP sample) and must poll at least every 512 SCSP
samples, which its loop does about every sample.

Registers: a0 SCSP, a1 queue, a2 control, a3 entry, a6 DAC ring address
filled to; d4 read index, d5 time in wave samples, d6 last monitored step.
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
DAC_RING = 0x2000
DAC_RING_END = 0x3000
DAC_QUEUE = 0x0800
DAC_QUEUE_END = 0x0C00
DAC_RUNS = 32  # runs per pass
# Control block offsets for the DAC.
DAC_WRITE, DAC_READ, FILLED, HELD = 8, 10, 12, 16

# (kind, ...): ("label", name), ("w", word, ...), ("b", opcode_high_byte, label)
# for a short branch, ("bw", opcode_high_byte, label) for a word branch,
# ("dbra" or "dbeq", data_register, label).
PROGRAM: list[tuple] = [
    ("label", "entry"),
    ("w", 0x41F9, 0x0010, 0x0000),  # lea     $100000,a0
    ("w", 0x43F9, QUEUE >> 16, QUEUE & 0xFFFF),  # lea $11000,a1
    ("w", 0x45F8, CONTROL),  # lea     $0F00.w,a2
    ("w", 0x7800),  # moveq   #0,d4
    ("w", 0x7A00),  # moveq   #0,d5
    ("w", 0x3C6A, FILLED),  # movea.w FILLED(a2),a6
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
    ("b", 0x67, "dac"),  # beq.s   dac        (queue empty)
    ("w", 0x3404),  # move.w  d4,d2
    ("w", 0xE74A),  # lsl.w   #3,d2
    ("w", 0x47F1, 0x2000),  # lea     0(a1,d2.w),a3
    ("w", 0x2613),  # move.l  (a3),d3
    ("w", 0xEF8B),  # lsl.l   #7,d3
    ("w", 0x9685),  # sub.l   d5,d3
    ("b", 0x6E, "dac"),  # bgt.s   dac        (not due yet)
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
    # DAC: up to DAC_RUNS runs per pass.
    ("label", "dac"),
    ("w", 0x366A, DAC_READ),  # movea.w DAC_READ(a2),a3
    ("w", 0xB6EA, DAC_WRITE),  # cmpa.w  DAC_WRITE(a2),a3
    ("b", 0x67, "idle"),  # beq.s   idle       (no runs)
    ("w", 0x162A, HELD + 1),  # move.b  HELD+1(a2),d3
    ("w", 0x7200 | (DAC_RUNS - 1)),  # moveq   #31,d1
    ("label", "run"),
    ("w", 0x1413),  # move.b  (a3),d2    (count)
    ("w", 0x0C02, 0x00FF),  # cmpi.b  #$FF,d2
    ("b", 0x67, "back"),  # beq.s   back
    ("w", 0x0242, 0x00FF),  # andi.w  #$FF,d2
    ("b", 0x67, "hold"),  # beq.s   hold
    ("w", 0x303C, DAC_RING_END),  # move.w  #$3000,d0
    ("w", 0x904E),  # sub.w   a6,d0      (room before the ring's end)
    ("w", 0xB440),  # cmp.w   d0,d2
    ("b", 0x65, "inner"),  # bcs.s   inner
    ("w", 0x9440),  # sub.w   d0,d2      (left after wrapping)
    ("w", 0x5340),  # subq.w  #1,d0
    ("label", "to_end"),
    ("w", 0x1CC3),  # move.b  d3,(a6)+
    ("dbra", 0, "to_end"),  # dbra    d0,to_end
    ("w", 0x4DF8, DAC_RING),  # lea     $2000.w,a6
    ("w", 0x4A42),  # tst.w   d2
    ("b", 0x67, "hold"),  # beq.s   hold
    ("label", "inner"),
    ("w", 0x5342),  # subq.w  #1,d2
    ("label", "fill_loop"),
    ("w", 0x1CC3),  # move.b  d3,(a6)+
    ("dbra", 2, "fill_loop"),  # dbra    d2,fill_loop
    ("label", "hold"),
    ("w", 0x162B, 0x0001),  # move.b  1(a3),d3   (hold the new value)
    ("label", "dac_next"),
    ("w", 0x544B),  # addq.w  #2,a3
    ("w", 0xB6FC, DAC_QUEUE_END),  # cmpa.w  #$0C00,a3
    ("b", 0x66, "queued"),  # bne.s   queued
    ("w", 0x47F8, DAC_QUEUE),  # lea     $0800.w,a3
    ("label", "queued"),
    ("w", 0xB6EA, DAC_WRITE),  # cmpa.w  DAC_WRITE(a2),a3
    ("dbeq", 1, "run"),  # dbeq    d1,run
    ("w", 0x354B, DAC_READ),  # move.w  a3,DAC_READ(a2)
    ("w", 0x1543, HELD + 1),  # move.b  d3,HELD+1(a2)
    ("w", 0x354E, FILLED),  # move.w  a6,FILLED(a2)
    ("bw", 0x60, "poll"),  # bra.w   poll
    ("label", "back"),
    ("w", 0x7000),  # moveq   #0,d0
    ("w", 0x102B, 0x0001),  # move.b  1(a3),d0
    ("w", 0x9CC0),  # suba.w  d0,a6
    ("w", 0xBCFC, DAC_RING),  # cmpa.w  #$2000,a6
    ("b", 0x64, "dac_next"),  # bcc.s   dac_next
    ("w", 0xDCFC, DAC_RING_END - DAC_RING),  # adda.w  #$1000,a6
    ("b", 0x60, "dac_next"),  # bra.s   dac_next
    ("label", "idle"),
    ("w", 0x740F),  # moveq   #15,d2     (pause: fewer register reads)
    ("label", "idle_loop"),
    ("dbra", 2, "idle_loop"),  # dbra    d2,idle_loop
    ("bw", 0x60, "poll"),  # bra.w   poll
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
            if item[1] in labels:
                raise ValueError(f"duplicate label {item[1]}")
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
        elif item[0] == "bw":
            disp = labels[item[2]] - (at + 2)
            words.extend([item[1] << 8, disp & 0xFFFF])
        elif item[0] in ("dbra", "dbeq"):
            disp = labels[item[2]] - (at + 2)
            base = 0x51C8 if item[0] == "dbra" else 0x57C8
            words.extend([base | item[1], disp & 0xFFFF])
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
