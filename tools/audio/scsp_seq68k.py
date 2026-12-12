"""Build the SCSP register sequencer for the Saturn sound CPU (EXP-0031).

The SH-2 queues timed SCSP register writes in sound RAM; this 68000
program applies each one when the SCSP's own sample clock reaches its time,
so FM changes land on the same timeline as the DAC ring. It also plays the
Streets of Rage Z80 driver's DAC samples (EXP-0033): from an image of Z80
RAM, or of a ROM bank the SH-2 copies in (EXP-0054), it decodes each
sample's 4-bit deltas at the driver's rate (the
md_dac model: T-states per write by code path and delay) and fills the DAC
ring, up to the point each frame releases. There is no 68000 toolchain in
the build image, so the program is written here as hand-encoded instruction
words with labelled branches, and written out as a C include:

    ./invenv.sh python -m tools.audio.scsp_seq68k > src/audio/scsp_seq68k.inc

Sound RAM, as the 68000 sees it (SCSP registers at 0x100000):

    0x0000  vectors: SSP 0x0E00, entry 0x0400, then every other vector to
            `halt`, the program's last word (written by ym_scsp_init)
    0x0400  this program (the generated include holds only the program)
    0x0F00  control: +0 write index (SH-2), +2 read index (68000),
            +4 SCSP samples now, low 16 bits (68000), +6 0x5351 once running,
            +8 DAC queue write index (SH-2), +A DAC queue read index, +C main
            loop passes (wrapping; the console sound check measures them),
            +E guard fills (wrapping, EXP-0090), +10 guard threshold
            (samples; the SH-2 writes GUARD_MIN at init, $8000 turns it off)
    0x0F40  DAC player state (STATE_* offsets below)
    0x2000  DAC ring: 4,096 8-bit samples
    0x11000 queue: 1,024 entries of 8 bytes: time (SCSP samples, 32 bits),
            register offset (or 0xFFFF: busy-wait `value` loop iterations),
            value
    0x13000 DAC queue: 256 entries of 16 bytes: op, argument, three words,
            a time (16.16 ring samples; a signed count for a shift), then a
            long.
            1 release: fill the ring with decoded samples up to the time.
            2 play (argument 1; delta table and end offsets, delay, and the
            sound RAM address the offsets count from) or stop (argument 0),
            requested at the time. 3 shift the timeline; back drops
            unplayed samples. 4 output on or off from the time. 5 output
            the argument from the time.
    0x14000 Z80 RAM image (8 KiB): the driver's samples
    0x20000 ROM bank images (32 KiB each): banked samples (ym_scsp.c)

Clock: slot 29 plays a 65,536-sample loop at OCT 7 (128 wave samples per
SCSP sample), so its monitored address (bits 15-12, read at 0x408 bits 10-7)
steps once per 32 SCSP samples and wraps every 512. The program keeps time
in wave samples (1/128 SCSP sample) and must poll at least every 512 SCSP
samples. A release decodes at most 32 writes between polls.

Registers: a0 SCSP, a1 queue, a2 control, a3 entry, a4 DAC state, a5 DAC
queue, a6 DAC ring address filled to; d4 read index, d5 time in wave
samples, d6 last monitored step.
"""

from __future__ import annotations

import sys
from collections.abc import Sequence
from typing import Any

AsmItem = tuple[Any, ...]

ORIGIN = 0x0400
STACK = 0x0E00
CONTROL = 0x0F00
QUEUE = 0x11000
QUEUE_ENTRIES = 1024
MAGIC = 0x5351
DAC_QUEUE = 0x13000
DAC_ENTRIES = 256
MIRROR = 0x14000
DAC_RING = 0x16000  # 4 KiB ring, then 4 KiB a pass may run into
DAC_RING_END = 0x17000
STATE = 0x0F40
DAC_WRITES = 32  # decoded writes per release pass
SPILL_GAP = 128  # longest gap between writes filled without wrapping
DAC_WRITE, DAC_READ, LOOPS, GUARDS, GUARD_AT = 8, 10, 12, 14, 16  # control block
# Underrun guard (EXP-0090): at each poll, when the ring is filled less than
# the threshold at GUARD_AT (GUARD_MIN, written by the SH-2 at init) ahead
# of playback (the SH-2 is late), it is filled with
# the held value up to GUARD_FILL samples ahead, so the slot plays that value
# instead of the samples a ring's length older.
GUARD_MIN = 64
GUARD_FILL = 128
# DAC player state, words unless noted (byte values in the low byte). While
# a sample plays, the next write is decoded ahead: VALUE, PATH (x8) and TIME
# are that write's, unless FIRST (none decoded yet). NEXT is the step to
# resume: 0 write then a high nibble, 1 write then a repeat or the low
# nibble, 2 write then a low nibble, 3 write then a repeat or a high nibble.
(ACTIVE, POS, NEXT, REPEAT, VALUE, DELTA, PATH, FIRST, FILLED, HELD, PTR) = range(
    0, 22, 2
)
TIME = 24  # long, 16.16 ring samples
END = 28  # long: the sample's end in sound RAM
PERIODS = 32  # 8 longs: 16.16 ring samples between writes, by base; then 0
LUT_OFFSET = 64  # 56 bytes: offset of the period by (previous, next) path
BASE = 120  # long: the sound RAM address PTR and POS count from
STATE_SIZE = 124
# Code paths of a write: high or low nibble, first or later zero-nibble
# repeat; NONE before a play's first write. Z80 T-states between writes are
# BASE_T[index] + 13 * delay, the index set by the previous and next paths.
H, L, H0F, L0F, H0R, L0R, NONE = range(7)
BASE_T = (219, 242, 218, 194, 294, 266, 238)


def base_index(prev: int, nxt: int) -> int:
    """Which BASE_T applies between paths `prev` and `nxt` (md_dac.c)."""
    if nxt in (H0R, L0R):
        return 0
    prev_low = prev in (L, L0F, L0R)
    prev_repeat = prev not in (H, L)
    first_repeat = nxt in (H0F, L0F)
    if not prev_low:
        return (1 if first_repeat else 2) if prev_repeat else (2 if first_repeat else 3)
    return (4 if first_repeat else 5) if prev_repeat else (5 if first_repeat else 6)


# 16.16 ring samples per Z80 T-state, as 8.24: 2^24 * 15 * 44,100 /
# (1,008 * 53,267), split for 16-bit multiplies. START is the 1,060 T-states
# from a request to its first write.
K24 = 206695
K24_HIGH, K24_LOW = divmod(K24, 65536)
START = (1060 * K24) >> 8
# Period offsets in the state block by (previous, next) path: a play's
# first write (previous NONE) takes the zero period.
LUT = [
    PERIODS + 4 * (7 if p == NONE else base_index(p, n)) if n < NONE else 0
    for p in range(7)
    for n in range(8)
]
# Resume steps (NEXT).
STEP_H, STEP_HR, STEP_L, STEP_LR = range(4)


def _emit(step: int) -> list[AsmItem]:
    """Write the decoded write: stop if it is at or past the release time;
    fill the ring with the held value up to it; hold its value."""
    t = f"emit{step}"
    return [
        ("w", 0x2005),  # move.l  d5,d0
        ("w", 0x9086),  # sub.l   d6,d0
        ("bw", 0x6A, f"stop{step}"),  # bpl.w   stop      (at or past the time)
        ("w", 0x2005),  # move.l  d5,d0
        ("w", 0x4840),  # swap    d0         (the write's sample)
        ("w", 0x3400),  # move.w  d0,d2
        ("w", 0x944D),  # sub.w   a5,d2      (samples since the last)
        ("b", 0x67, f"{t}_held"),  # beq.s   held
        ("b", 0x6B, f"{t}_held"),  # bmi.s   held
        ("w", 0x3A40),  # movea.w d0,a5
        # Gaps under SPILL_GAP samples spill past the ring's end, at most
        # 32 x 127 bytes a pass, which save wraps; longer ones (timeline
        # jumps) go through fill_n (EXP-0054).
        ("w", 0x0C42, SPILL_GAP),  # cmpi.w  #SPILL_GAP,d2
        ("b", 0x64, f"{t}_long"),  # bcc.s   long
        ("w", 0x5342),  # subq.w  #1,d2
        ("label", f"{t}_fill"),
        ("w", 0x1CC3),  # move.b  d3,(a6)+   (may run past the ring's end)
        ("dbra", 2, f"{t}_fill"),  # dbra    d2,fill
        ("b", 0x60, f"{t}_held"),  # bra.s   held
        ("label", f"{t}_long"),
        ("w", 0x48E7, 0x00C0),  # movem.l a0-a1,-(sp)
        ("bw", 0x61, "wrap"),  # bsr.w   wrap       (any spill first)
        ("w", 0x4CDF, 0x0300),  # movem.l (sp)+,a0-a1
        ("bw", 0x61, "fill_n"),  # bsr.w   fill_n
        ("label", f"{t}_held"),
        ("w", 0x1604),  # move.b  d4,d3
        ("w", 0x0A03, 0x0080),  # eori.b  #$80,d3
    ]


def _period(path: int, then: str, step: int) -> list[AsmItem]:
    """Time the decoded write by the previous path and `path`, then go on to
    `then`, or stop for this pass (resuming at `step`)."""
    return [
        ("w", 0x7000),  # moveq   #0,d0
        ("w", 0x1034, 0x1000 | (LUT_OFFSET + path)),  # move.b  LUT+path(a4,d1.w),d0
        ("w", 0xDAB4, 0x0000),  # add.l   0(a4,d0.w),d5
        ("w", 0x7200 | (path * 8)),  # moveq   #path*8,d1
        ("dbra", 7, then),  # dbra    d7,then
        ("bw", 0x60, f"budget{step}"),  # bra.w   budget
    ]


def _zero(path: int, then: str, step: int) -> list[AsmItem]:
    """A zero nibble: repeat the last delta table[0] times (0: 256)."""
    return [
        ("w", 0x1410),  # move.b  (a0),d2    (repeats)
        ("b", 0x66, f"zero{path}_count"),  # bne.s   count
        ("w", 0x343C, 0x0100),  # move.w  #256,d2
        ("label", f"zero{path}_count"),
        ("w", 0x5342),  # subq.w  #1,d2
        ("w", 0x3942, REPEAT),  # move.w  d2,REPEAT(a4)
        ("w", 0xD82C, DELTA + 1),  # add.b   DELTA+1(a4),d4
        *_period(path, then, step),
    ]


def _repeat(path: int, then: str, otherwise: str, step: int) -> list[AsmItem]:
    """The next write repeats the last delta, if any repeats are left."""
    return [
        ("w", 0x342C, REPEAT),  # move.w  REPEAT(a4),d2
        ("bw", 0x67, otherwise),  # beq.w   otherwise
        ("w", 0x536C, REPEAT),  # subq.w  #1,REPEAT(a4)
        ("w", 0xD82C, DELTA + 1),  # add.b   DELTA+1(a4),d4
        *_period(path, then, step),
    ]


def _delta() -> list[AsmItem]:
    """A nonzero nibble in d2: add its delta."""
    return [
        ("w", 0x1430, 0x2000),  # move.b  0(a0,d2.w),d2
        ("w", 0x1942, DELTA + 1),  # move.b  d2,DELTA+1(a4)
        ("w", 0xD802),  # add.b   d2,d4
    ]


PROGRAM: list[AsmItem] = [
    ("label", "entry"),
    ("w", 0x41F9, 0x0010, 0x0000),  # lea     $100000,a0
    ("w", 0x43F9, QUEUE >> 16, QUEUE & 0xFFFF),  # lea $11000,a1
    ("w", 0x45F8, CONTROL),  # lea     $0F00.w,a2
    ("w", 0x7800),  # moveq   #0,d4
    ("w", 0x7A00),  # moveq   #0,d5
    ("w", 0x49F8, STATE),  # lea     $0F40.w,a4
    ("w", 0x47FA, ("disp16", "lut_data")),  # lea     lut_data(pc),a3
    ("w", 0x4BEC, LUT_OFFSET),  # lea     LUT_OFFSET(a4),a5
    ("w", 0x7000 | (len(LUT) // 4 - 1)),  # moveq   #13,d0
    ("label", "lut_copy"),
    ("w", 0x2ADB),  # move.l  (a3)+,(a5)+
    ("dbra", 0, "lut_copy"),  # dbra    d0,lut_copy
    ("w", 0x2A7C, DAC_QUEUE >> 16, DAC_QUEUE & 0xFFFF),  # movea.l #$13000,a5
    ("w", 0x302C, FILLED),  # move.w  FILLED(a4),d0
    ("w", 0x0240, 0x0FFF),  # andi.w  #$FFF,d0
    ("w", 0x2C7C, DAC_RING >> 16, DAC_RING & 0xFFFF),  # movea.l #RING,a6
    ("w", 0xDCC0),  # adda.w  d0,a6
    ("w", 0x3C28, 0x0408),  # move.w  $408(a0),d6
    ("w", 0xEE4E),  # lsr.w   #7,d6
    ("w", 0x0246, 0x000F),  # andi.w  #$F,d6
    ("w", 0x357C, MAGIC, 0x0006),  # move.w  #MAGIC,6(a2)
    ("label", "poll"),
    ("w", 0x526A, LOOPS),  # addq.w  #1,LOOPS(a2) (passes, for measuring)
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
    ("w", 0x322C, FILLED),  # move.w  FILLED(a4),d1
    ("w", 0x9240),  # sub.w   d0,d1      (filled ahead of playback)
    ("w", 0xB26A, GUARD_AT),  # cmp.w   GUARD_AT(a2),d1
    ("b", 0x6C, "drain"),  # bge.s   drain
    ("w", 0x0640, GUARD_FILL),  # addi.w  #GUARD_FILL,d0
    ("bw", 0x61, "fill_to"),  # bsr.w   fill_to    (the held value)
    ("w", 0x526A, GUARDS),  # addq.w  #1,GUARDS(a2)
    ("label", "drain"),
    ("w", 0xB852),  # cmp.w   (a2),d4
    ("b", 0x67, "dac"),  # beq.s   dac        (queue empty)
    ("w", 0x3404),  # move.w  d4,d2
    ("w", 0xE74A),  # lsl.w   #3,d2
    ("w", 0x47F1, 0x2000),  # lea     0(a1,d2.w),a3
    ("w", 0x2613),  # move.l  (a3),d3
    ("w", 0xEF8B),  # lsl.l   #7,d3
    ("w", 0x9685),  # sub.l   d5,d3      (until due, modulo 2^32)
    # The sign of the difference, not a signed comparison of the times:
    # bgt.s here stalled the queue when the clock passed 2^31 (EXP-0065).
    ("w", 0x4483),  # neg.l   d3         (since due)
    ("b", 0x6B, "dac"),  # bmi.s   dac        (not due yet)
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
    # DAC: one queue entry, or up to DAC_WRITES decoded writes, per pass.
    ("label", "dac"),
    ("w", 0x302A, DAC_READ),  # move.w  DAC_READ(a2),d0
    ("w", 0xB06A, DAC_WRITE),  # cmp.w   DAC_WRITE(a2),d0
    ("bw", 0x67, "idle"),  # beq.w   idle       (no entries)
    ("w", 0xE948),  # lsl.w   #4,d0
    ("w", 0x47F5, 0x0000),  # lea     0(a5,d0.w),a3
    ("w", 0x1013),  # move.b  (a3),d0    (op)
    ("w", 0x0C00, 0x0001),  # cmpi.b  #1,d0
    ("bw", 0x67, "release"),  # beq.w   release
    ("w", 0x0C00, 0x0002),  # cmpi.b  #2,d0
    ("b", 0x67, "play"),  # beq.s   play
    ("w", 0x0C00, 0x0003),  # cmpi.b  #3,d0
    ("b", 0x67, "shift"),  # beq.s   shift
    # 5: output the argument from the time.
    ("w", 0x302B, 0x0008),  # move.w  8(a3),d0
    ("bw", 0x61, "fill_to"),  # bsr.w   fill_to
    ("w", 0x102B, 0x0001),  # move.b  1(a3),d0
    ("w", 0x0A00, 0x0080),  # eori.b  #$80,d0
    ("w", 0x1940, HELD + 1),  # move.b  d0,HELD+1(a4)
    ("bw", 0x60, "consume"),  # bra.w   consume
    ("label", "shift"),
    ("w", 0x202B, 0x0008),  # move.l  8(a3),d0   (signed samples)
    ("w", 0x2200),  # move.l  d0,d1
    ("w", 0x4841),  # swap    d1
    ("w", 0x4241),  # clr.w   d1
    ("w", 0xD3AC, TIME),  # add.l   d1,TIME(a4)
    ("w", 0x4A80),  # tst.l   d0
    ("bw", 0x6A, "consume"),  # bpl.w   consume
    ("w", 0xD16C, FILLED),  # add.w   d0,FILLED(a4)
    ("w", 0xDCC0),  # adda.w  d0,a6
    ("w", 0xBDFC, DAC_RING >> 16, DAC_RING & 0xFFFF),  # cmpa.l  #RING,a6
    ("bw", 0x64, "consume"),  # bcc.w   consume
    ("w", 0xDCFC, DAC_RING_END - DAC_RING),  # adda.w  #$1000,a6
    ("bw", 0x60, "consume"),  # bra.w   consume
    ("label", "play"),
    ("w", 0x202B, 0x0008),  # move.l  8(a3),d0   (requested at)
    ("w", 0x4A54),  # tst.w   (a4)       (ACTIVE)
    ("b", 0x67, "play_start"),  # beq.s   play_start
    ("w", 0x222C, TIME),  # move.l  TIME(a4),d1
    ("w", 0x9280),  # sub.l   d0,d1      (times wrap: test the difference)
    ("b", 0x67, "play_start"),  # beq.s   play_start
    ("b", 0x6B, "play_start"),  # bmi.s   play_start
    ("w", 0xD081),  # add.l   d1,d0      (after the write in progress)
    ("label", "play_start"),
    ("w", 0x0680, START >> 16, START & 0xFFFF),  # addi.l  #START,d0
    ("w", 0x4254),  # clr.w   (a4)       (ACTIVE)
    ("w", 0x4A2B, 0x0001),  # tst.b   1(a3)
    ("bw", 0x67, "consume"),  # beq.w   consume    (stop)
    ("w", 0x2940, TIME),  # move.l  d0,TIME(a4)
    ("w", 0x396B, 0x0002, PTR),  # move.w  2(a3),PTR(a4)
    ("w", 0x322B, 0x0002),  # move.w  2(a3),d1
    ("w", 0x0641, 0x0010),  # addi.w  #16,d1
    ("w", 0x3941, POS),  # move.w  d1,POS(a4)
    ("w", 0x7200),  # moveq   #0,d1
    ("w", 0x322B, 0x0004),  # move.w  4(a3),d1
    ("w", 0xD2AB, 0x000C),  # add.l   12(a3),d1  (the base)
    ("w", 0x2941, END),  # move.l  d1,END(a4)
    ("w", 0x296B, 0x000C, BASE),  # move.l  12(a3),BASE(a4)
    ("w", 0x426C, REPEAT),  # clr.w   REPEAT(a4)
    ("w", 0x397C, 0x0080, VALUE),  # move.w  #$80,VALUE(a4)
    ("w", 0x397C, 0x0001, FIRST),  # move.w  #1,FIRST(a4)
    ("w", 0x322B, 0x0006),  # move.w  6(a3),d1   (delay)
    ("w", 0xC2FC, 13),  # mulu.w  #13,d1
    ("w", 0x47EC, PERIODS),  # lea     PERIODS(a4),a3
    ("w", 0x7400),  # moveq   #0,d2
    ("w", 0x7E06),  # moveq   #6,d7
    ("label", "period_loop"),
    ("pcx", 0x303B, 0x2000, "base_t"),  # move.w  base_t(pc,d2.w),d0
    ("w", 0xD041),  # add.w   d1,d0      (T-states)
    ("w", 0x3600),  # move.w  d0,d3
    ("w", 0xC0FC, K24_LOW),  # mulu.w  #K24_LOW,d0
    ("w", 0xC6FC, K24_HIGH),  # mulu.w  #K24_HIGH,d3
    ("w", 0x4843),  # swap    d3
    ("w", 0x4243),  # clr.w   d3
    ("w", 0xD083),  # add.l   d3,d0
    ("w", 0xE088),  # lsr.l   #8,d0      (16.16 ring samples)
    ("w", 0x26C0),  # move.l  d0,(a3)+
    ("w", 0x5442),  # addq.w  #2,d2
    ("dbra", 7, "period_loop"),  # dbra    d7,period_loop
    ("w", 0x4293),  # clr.l   (a3)       (the first write's period)
    ("w", 0x38BC, 0x0001),  # move.w  #1,(a4)    (ACTIVE)
    ("bw", 0x60, "consume"),  # bra.w   consume
    ("label", "base_t"),
    ("w", *BASE_T),
    ("label", "consume"),
    ("w", 0x302A, DAC_READ),  # move.w  DAC_READ(a2),d0
    ("w", 0x5240),  # addq.w  #1,d0
    ("w", 0x0240, DAC_ENTRIES - 1),  # andi.w  #$FF,d0
    ("w", 0x3540, DAC_READ),  # move.w  d0,DAC_READ(a2)
    ("bw", 0x60, "poll"),  # bra.w   poll
    # 1: decode and fill up to the time, DAC_WRITES writes per pass, with
    # the player's state in registers: d1 previous path x8, d3 held, d4
    # value, d5 time, d6 the release's time (16.16), d7 writes left; a0
    # delta table, a1 next byte, a3 the sample's end, a5 sample filled to.
    ("label", "release"),
    ("w", 0x48E7, 0x0EC4),  # movem.l d4-d6/a0-a1/a5,-(sp)
    ("w", 0x4A54),  # tst.w   (a4)       (ACTIVE)
    ("bw", 0x67, "release_idle"),  # beq.w   release_idle
    ("w", 0x2C2B, 0x0008),  # move.l  8(a3),d6
    ("w", 0x4246),  # clr.w   d6
    ("w", 0x2A2C, TIME),  # move.l  TIME(a4),d5
    ("w", 0x7800),  # moveq   #0,d4
    ("w", 0x182C, VALUE + 1),  # move.b  VALUE+1(a4),d4
    ("w", 0x162C, HELD + 1),  # move.b  HELD+1(a4),d3
    ("w", 0x322C, PATH),  # move.w  PATH(a4),d1
    # Offsets reach $8000 at a bank's end: add them zero-extended.
    ("w", 0x7000),  # moveq   #0,d0
    ("w", 0x226C, BASE),  # movea.l BASE(a4),a1
    ("w", 0x302C, POS),  # move.w  POS(a4),d0
    ("w", 0xD3C0),  # adda.l  d0,a1
    ("w", 0x206C, BASE),  # movea.l BASE(a4),a0
    ("w", 0x302C, PTR),  # move.w  PTR(a4),d0
    ("w", 0xD1C0),  # adda.l  d0,a0
    ("w", 0x266C, END),  # movea.l END(a4),a3
    ("w", 0x3A6C, FILLED),  # movea.w FILLED(a4),a5
    ("w", 0x7E00 | (DAC_WRITES - 1)),  # moveq   #31,d7
    ("w", 0x4A6C, FIRST),  # tst.w   FIRST(a4)
    ("b", 0x67, "resume"),  # beq.s   resume
    ("w", 0x426C, FIRST),  # clr.w   FIRST(a4)
    ("w", 0x7200 | (NONE * 8)),  # moveq   #NONE*8,d1
    ("bw", 0x60, "high"),  # bra.w   high       (the play's first write)
    ("label", "resume"),
    ("w", 0x302C, NEXT),  # move.w  NEXT(a4),d0
    ("bw", 0x67, "emit0"),  # beq.w   emit0
    ("w", 0x5340),  # subq.w  #1,d0
    ("bw", 0x67, "emit1"),  # beq.w   emit1
    ("w", 0x5340),  # subq.w  #1,d0
    ("bw", 0x67, "emit2"),  # beq.w   emit2
    ("bw", 0x60, "emit3"),  # bra.w   emit3
    # Write, then a high nibble.
    ("label", "emit0"),
    *_emit(STEP_H),
    ("label", "high"),
    ("w", 0xB3CB),  # cmpa.l  a3,a1
    ("bw", 0x64, "ended"),  # bcc.w   ended      (the sample's end)
    ("w", 0x7400),  # moveq   #0,d2
    ("w", 0x1411),  # move.b  (a1),d2
    ("w", 0xE80A),  # lsr.b   #4,d2
    ("bw", 0x67, "high_zero"),  # beq.w   high_zero
    *_delta(),
    *_period(H, "emit2", STEP_L),
    ("label", "high_zero"),
    *_zero(H0F, "emit1", STEP_HR),
    # Write, then a repeat or the low nibble.
    ("label", "emit1"),
    *_emit(STEP_HR),
    *_repeat(H0R, "emit1", "low", STEP_HR),
    # Write, then a low nibble.
    ("label", "emit2"),
    *_emit(STEP_L),
    ("label", "low"),
    ("w", 0x7400),  # moveq   #0,d2
    ("w", 0x1419),  # move.b  (a1)+,d2
    ("w", 0x0202, 0x000F),  # andi.b  #$F,d2
    ("bw", 0x67, "low_zero"),  # beq.w   low_zero
    *_delta(),
    *_period(L, "emit0", STEP_H),
    ("label", "low_zero"),
    *_zero(L0F, "emit3", STEP_LR),
    # Write, then a repeat or a high nibble.
    ("label", "emit3"),
    *_emit(STEP_LR),
    *_repeat(L0R, "emit3", "high", STEP_LR),
    # Stops: out of writes for this pass (resume at the step), at or past
    # the release time, or at the sample's end.
    *[
        item
        for step in range(4)
        for item in (
            ("label", f"budget{step}"),
            ("w", 0x397C, step, NEXT),  # move.w  #step,NEXT(a4)
            ("bw", 0x60, "budget"),  # bra.w   budget
            ("label", f"stop{step}"),
            ("w", 0x397C, step, NEXT),  # move.w  #step,NEXT(a4)
            ("bw", 0x60, "stop"),  # bra.w   stop
        )
    ],
    ("label", "budget"),
    ("bw", 0x61, "save"),  # bsr.w   save
    ("w", 0x4CDF, 0x2370),  # movem.l (sp)+,d4-d6/a0-a1/a5
    ("bw", 0x60, "poll"),  # bra.w   poll
    ("label", "ended"),
    ("w", 0x4254),  # clr.w   (a4)       (ACTIVE)
    ("label", "stop"),
    ("bw", 0x61, "save"),  # bsr.w   save
    ("w", 0x2006),  # move.l  d6,d0
    ("w", 0x4840),  # swap    d0         (the release's sample)
    ("w", 0x4CDF, 0x2370),  # movem.l (sp)+,d4-d6/a0-a1/a5
    ("bw", 0x61, "fill_to"),  # bsr.w   fill_to
    ("bw", 0x60, "consume"),  # bra.w   consume
    ("label", "release_idle"),
    ("w", 0x4CDF, 0x2370),  # movem.l (sp)+,d4-d6/a0-a1/a5
    ("w", 0x302B, 0x0008),  # move.w  8(a3),d0
    ("bw", 0x61, "fill_to"),  # bsr.w   fill_to
    ("bw", 0x60, "consume"),  # bra.w   consume
    # save: the registers back to the state; samples written past the
    # ring's end go to its start.
    ("label", "save"),
    ("w", 0x2945, TIME),  # move.l  d5,TIME(a4)
    ("w", 0x1944, VALUE + 1),  # move.b  d4,VALUE+1(a4)
    ("w", 0x1943, HELD + 1),  # move.b  d3,HELD+1(a4)
    ("w", 0x3941, PATH),  # move.w  d1,PATH(a4)
    ("w", 0x2009),  # move.l  a1,d0
    ("w", 0x90AC, BASE),  # sub.l   BASE(a4),d0
    ("w", 0x3940, POS),  # move.w  d0,POS(a4)
    ("w", 0x394D, FILLED),  # move.w  a5,FILLED(a4)
    # wrap: bytes written past the ring's end go to its start. Uses d0, a0, a1.
    # Exactly at the end there is nothing to copy (EXP-0054: a zero count
    # made dbra copy 65,536 bytes, over the banked sample cache).
    ("label", "wrap"),
    ("w", 0xBDFC, DAC_RING_END >> 16, DAC_RING_END & 0xFFFF),  # cmpa.l  #RING_END,a6
    ("b", 0x65, "save_done"),  # bcs.s   save_done
    ("w", 0x200E),  # move.l  a6,d0
    ("w", 0x0480, DAC_RING_END >> 16, DAC_RING_END & 0xFFFF),  # subi.l  #RING_END,d0
    ("b", 0x67, "wrap_none"),  # beq.s   wrap_none
    ("w", 0x5340),  # subq.w  #1,d0
    ("w", 0x207C, DAC_RING_END >> 16, DAC_RING_END & 0xFFFF),  # movea.l #RING_END,a0
    ("w", 0x227C, DAC_RING >> 16, DAC_RING & 0xFFFF),  # movea.l #RING,a1
    ("label", "wrap_copy"),
    ("w", 0x12D8),  # move.b  (a0)+,(a1)+
    ("dbra", 0, "wrap_copy"),  # dbra    d0,wrap_copy
    ("label", "wrap_none"),
    ("w", 0x9CFC, DAC_RING_END - DAC_RING),  # suba.w  #$1000,a6
    ("label", "save_done"),
    ("w", 0x4E75),  # rts
    # fill_to: fill the ring with the held value up to sample d0.w.
    ("label", "fill_to"),
    ("w", 0x3400),  # move.w  d0,d2
    ("w", 0x946C, FILLED),  # sub.w   FILLED(a4),d2
    ("b", 0x67, "fill_done"),  # beq.s   fill_done
    ("b", 0x6B, "fill_done"),  # bmi.s   fill_done
    ("w", 0x3940, FILLED),  # move.w  d0,FILLED(a4)
    ("w", 0x2F03),  # move.l  d3,-(sp)
    ("w", 0x162C, HELD + 1),  # move.b  HELD+1(a4),d3
    ("bw", 0x61, "fill_n"),  # bsr.w   fill_n
    ("w", 0x261F),  # move.l  (sp)+,d3
    ("label", "fill_done"),
    ("w", 0x4E75),  # rts
    # fill_n: d2 (1 or more) bytes of d3 from a6 (below the ring's end),
    # wrapping at the end; a gap of a whole ring or more fills all of it
    # (EXP-0054: a longer gap used to run on through sound RAM). Uses d0.
    ("label", "fill_n"),
    ("w", 0x203C, DAC_RING_END >> 16, DAC_RING_END & 0xFFFF),  # move.l  #RING_END,d0
    ("w", 0x908E),  # sub.l   a6,d0      (room before the ring's end)
    ("w", 0xB440),  # cmp.w   d0,d2
    ("b", 0x65, "fill_n_short"),  # bcs.s   fill_n_short
    ("w", 0x9440),  # sub.w   d0,d2      (left after the end)
    ("w", 0x5340),  # subq.w  #1,d0
    ("label", "fill_n_end"),
    ("w", 0x1CC3),  # move.b  d3,(a6)+
    ("dbra", 0, "fill_n_end"),  # dbra    d0,fill_n_end
    ("w", 0x2C7C, DAC_RING >> 16, DAC_RING & 0xFFFF),  # movea.l #RING,a6
    ("w", 0x0C42, DAC_RING_END - DAC_RING),  # cmpi.w  #$1000,d2
    ("b", 0x65, "fill_n_rest"),  # bcs.s   fill_n_rest
    ("w", 0x303C, DAC_RING_END - DAC_RING - 1),  # move.w  #$0FFF,d0
    ("label", "fill_n_all"),
    ("w", 0x1CC3),  # move.b  d3,(a6)+
    ("dbra", 0, "fill_n_all"),  # dbra    d0,fill_n_all
    ("w", 0x2C7C, DAC_RING >> 16, DAC_RING & 0xFFFF),  # movea.l #RING,a6
    ("w", 0x0242, DAC_RING_END - DAC_RING - 1),  # andi.w  #$0FFF,d2
    ("label", "fill_n_rest"),
    ("w", 0x4A42),  # tst.w   d2
    ("b", 0x67, "fill_n_done"),  # beq.s   fill_n_done
    ("label", "fill_n_short"),
    ("w", 0x5342),  # subq.w  #1,d2
    ("label", "fill_n_loop"),
    ("w", 0x1CC3),  # move.b  d3,(a6)+
    ("dbra", 2, "fill_n_loop"),  # dbra    d2,fill_n_loop
    ("label", "fill_n_done"),
    ("w", 0x4E75),  # rts
    ("label", "lut_data"),
    ("w", *[(LUT[i] << 8) | LUT[i + 1] for i in range(0, len(LUT), 2)]),
    ("label", "idle"),
    ("w", 0x740F),  # moveq   #15,d2     (pause: fewer register reads)
    ("label", "idle_loop"),
    ("dbra", 2, "idle_loop"),  # dbra    d2,idle_loop
    ("bw", 0x60, "poll"),  # bra.w   poll
    ("label", "halt"),
    ("b", 0x60, "halt"),  # bra.s   halt       (any exception)
]


def _size(item: AsmItem) -> int:
    if item[0] == "label":
        return 0
    if item[0] == "w":
        return 2 * (len(item) - 1)
    return 2 if item[0] == "b" else 4  # bw, dbra, dbeq, pcx


def assemble(
    program: Sequence[AsmItem] = PROGRAM, origin: int = ORIGIN
) -> tuple[list[int], dict[str, int]]:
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
            for k, word in enumerate(item[1:]):
                if isinstance(word, tuple):  # ("disp16", label): pc-relative
                    word = (labels[word[1]] - (at + 2 * k)) & 0xFFFF  # from itself
                words.append(word)
        elif item[0] == "b":
            disp = labels[item[2]] - (at + 2)
            if not -128 <= disp <= 127 or disp == 0:
                raise ValueError(f"short branch to {item[2]} out of range: {disp}")
            words.append((item[1] << 8) | (disp & 0xFF))
        elif item[0] == "bw":
            disp = labels[item[2]] - (at + 2)
            words.extend([item[1] << 8, disp & 0xFFFF])
        elif item[0] == "pcx":
            disp = labels[item[3]] - (at + 2)
            if not -128 <= disp <= 127:
                raise ValueError(f"pc-relative reach to {item[3]} out of range: {disp}")
            words.extend([item[1], item[2] | (disp & 0xFF)])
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
