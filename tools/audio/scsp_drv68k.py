"""Build `scsp_drv68k`, the Streamed-mode sound CPU program (master plan §4.1).

The 68EC000 decodes a stereo 4-bit IMA ADPCM stream (`tools/pack/adp.py`)
into two 16-bit PCM rings that SCSP slots 0 (left) and 1 (right) loop over.
At the stream's loop end it switches to the loop head pinned at 0x60000
without waiting for the SH-2, and after the head it rejoins the input FIFO
(which the SH-2 fills with body bytes from the rejoin point). Sound effects
(slots 2-27) and PSG voices (28-31) are hardware slots the SH-2 keys
directly; this program never touches them.

    ./invenv.sh python -m tools.audio.scsp_drv68k > src/common/scsp_drv68k.inc

Sound RAM in Streamed mode (68000 addresses; SCSP registers at 0x100000):

    0x0000  vectors (sat_hw_sound_start: SSP 0x0F00, entry 0x0400)
    0x0400  this program; its stack runs down from 0x0F00
    0x0F00  mailbox (MB_* below)
    0x1000  PSG waves (sat_audio.c)
    0x2000  left PCM ring, RING samples of 16 bits, then one guard sample
            (0x4000); 0x4100 the right ring, guard at 0x6100. A slot playing
            at another rate than 44.1 kHz interpolates past its loop end with
            the sample at LEA, so each guard holds its ring's sample 0
            (copied after every chunk). Without it the right channel had one
            wrong sample a ring revolution in Mednafen (M0.3).
    0x6200  decode table: per step index 16 entries of (difference, next
            row offset), 64 bytes a row (TABLE_BYTES)
    0x8000  SFX bank (SFX.PAK) up to 0x5FFFF (352 KiB since M2.1b)
    0x60000 loop head (at most 32 KiB)
    0x68000 input FIFO, 64 KiB, written by the SH-2
    0x78000 pause scratch: the decoded lead at a pause, left/right words
            interleaved (at most RING samples, 16 KiB), to 0x7C000

Time: timer A runs with no prescaler from 0, so its pending bit (SCIPD bit 6)
sets every 256 samples; the program polls it at least every 128 decoded
samples and keeps the play position in samples (d5). It keys on slots 0 and
1 right after a timer overflow, so a slot's ring position is d5 plus at most
256 samples and the poll latency. It keeps the write position LEAD_MAX
samples or less ahead of d5.

Registers: a0 input, a1/a3 left/right table row, a2 table, a4 left ring
write address (the right ring is 0x2000 above), a5 mailbox, a6 SCSP; d3/d4
left/right predictor, d5 play position, d6 the nibble mask 0x3C.
"""

from __future__ import annotations

import sys
from collections.abc import Sequence
from typing import Any

from tools.audio import m68k_asm as A
from tools.audio.scsp_seq68k import assemble
from tools.pack import adp

AsmItem = tuple[Any, ...]

ORIGIN = 0x0400
STACK = 0x0F00
MAILBOX = 0x0F00
MAGIC = 0x5351
PSG_WAVES = 0x1000
RING_L = 0x2000
RING = 4096  # samples per channel
RING_L_END = RING_L + 2 * RING  # 0x4000: the left guard sample
RING_R = 0x4100
RING_R_END = RING_R + 2 * RING  # 0x6100: the right guard sample
RING_GAP = RING_R - RING_L  # a5 = a4 + RING_GAP
TABLE = 0x6200
TABLE_BYTES = 89 * 64
SFX_BANK = 0x8000
SFX_BANK_END = 0x60000
LOOP_HEAD = 0x60000
FIFO = 0x68000
FIFO_BYTES = 0x10000
SCSP = 0x100000
CHUNK = 128  # samples decoded between timer polls
LEAD_MAX = RING - 512  # write position at most this far ahead of d5
LEAD_START = 512
STARVE_LEAD = 1024

# Mailbox (offsets from 0x0F00; words unless marked L).
MB_CMD_SEQ = 0x00  # SH-2 increments it after writing a command
MB_CMD = 0x02  # 1 play, 2 stop, 3 pause, 4 resume
MB_ACK_SEQ = 0x04  # the program copies MB_CMD_SEQ once the command is done
MB_STATUS = 0x06  # 0x5351 once running
MB_FIFO_W = 0x08  # SH-2: bytes written into the FIFO, modulo 65,536
MB_FIFO_R = 0x0A  # 68000: bytes read
MB_LOOP_END = 0x0C  # L: first segment's samples (loop_end, or total for one-shot)
MB_HEAD_BYTES = 0x10  # L
MB_REJOIN_LEN = 0x14  # L: loop_end - (loop_start + loop_head_bytes)
MB_LOOP_FLAG = 0x18
MB_FREE = 0x1A  # nonzero: decode flat out, FIFO taken as full (decode cost bench)
MB_STATE0 = 0x1C  # left predictor, left index, right predictor, right index
MB_STATE1 = 0x24
MB_POS = 0x30  # L: samples decoded since play
MB_WRAPS = 0x34
MB_REJOINS = 0x36
MB_STARVES = 0x38  # FIFO empty with under STARVE_LEAD samples written ahead
MB_TICKS = 0x3A  # timer overflows since start (256 samples each)
MB_WRITTEN = 0x3C  # ring samples written, modulo 65,536
MB_PLAYING = 0x3E  # 0 idle, 1 stream, 2 silence after a one-shot
MB_MIN_LEAD = 0x40  # least lead seen while playing (samples)
MB_LATE = 0x42  # times the slots caught up with the write position
MB_PASSES = 0x44  # main loop passes (wrapping)
MB_SRC = 0x46  # 0 FIFO, 1 loop head
MB_SEG_LEFT = 0x48  # L
MB_PLAY_TICKS = 0x4C  # MB_TICKS at the last play command
MB_END_TICKS = 0x4E  # MB_TICKS when the first segment ended
MB_STARVED = 0x50  # internal: in a starve event
MB_TICK_STEP = 0x2C  # L, SH-2 before SNDON: ring samples per timer overflow, 16.16
MB_PAUSE_N = 0x52  # samples kept at a pause (the slots' lead, in the scratch area)
MB_PAUSE_STATE = 0x54  # MB_PLAYING before the pause
MAILBOX_BYTES = 0x60

SLOT_CTRL = 0x0020  # LPCTL normal loop, 16-bit PCM, SA bits 19-16 = 0
SCIPD = 0x420
# The slots play the rings at 44,100 x 1,486 / 2,048 Hz (OCT -1, FNS 462:
# 31,998.3 Hz) for a 32 kHz stream: 185.75 ring samples per timer overflow.
STREAM_RATE = 32000
SLOT_PITCH = (0xF << 11) | 462
TICK_STEP_32K = int(256 * 1486 / 2048 * 65536)
TICK_STEP_44K = 256 << 16
SCIRE = 0x422
TIMER_A = 0x418
TIMER_A_BIT = 6
PAUSE_SCRATCH = 0x78000
PAUSED = 3  # MB_PLAYING while paused: slots keyed off, nothing decoded

D0, D1, D2, D3, D4, D5, D6, D7 = range(8)


def mb(off: int) -> A.Ea:
    return A.absw(MAILBOX + off)


def _load_state(base: int) -> list[AsmItem]:
    """d3/a1 and d4/a3 from a (predictor, index) x 2 block of the mailbox."""
    return [
        A.move("w", mb(base), A.d(D3)),
        A.move("w", mb(base + 2), A.d(D0)),
        A.lsl("w", 6, D0),
        A.lea(A.idx(2, D0), 1),
        A.move("w", mb(base + 4), A.d(D4)),
        A.move("w", mb(base + 6), A.d(D0)),
        A.lsl("w", 6, D0),
        A.lea(A.idx(2, D0), 3),
    ]


def _fifo_ptr() -> list[AsmItem]:
    """a0 = FIFO + MB_FIFO_R (unsigned)."""
    return [
        A.moveq(0, D0),
        A.move("w", mb(MB_FIFO_R), A.d(D0)),
        A.move("l", A.imm("l", FIFO), A.a(0)),
        A.adda("l", A.d(D0), 0),
    ]


def _ring_at(dn: int) -> list[AsmItem]:
    """a4/a5 = the left/right ring addresses of sample dn mod RING."""
    return [
        A.andi("w", RING - 1, A.d(dn)),
        A.add("w", A.d(dn), dn),
        A.lea(A.absw(RING_L), 4),
        A.adda("w", A.d(dn), 4),
        A.lea(A.disp(4, RING_GAP), 5),
    ]


def _play_pos(dn: int) -> list[AsmItem]:
    """dn.w = the slots' ring position (d5's integer part)."""
    return [A.move("l", A.d(D5), A.d(dn)), A.swap(dn)]


def _tick(done: str) -> list[AsmItem]:
    """Count a timer overflow, if one is pending, into d5 and MB_TICKS."""
    return [
        A.move("w", A.disp(6, SCIPD), A.d(D0)),
        A.btst_imm(TIMER_A_BIT, A.d(D0)),
        A.b("eq", done),
        A.move("w", A.imm("w", 1 << TIMER_A_BIT), A.disp(6, SCIRE)),
        A.add("l", mb(MB_TICK_STEP), D5),
        A.addq("w", 1, mb(MB_TICKS)),
        A.label(done),
    ]


def _sample(src_row: int, pred: int, off: int, out: int) -> list[AsmItem]:
    """One channel: predictor += row[off].diff; row = table + row[off].next;
    store. The encoder guarantees the sum fits 16 bits (tools/pack/adp.py),
    so there is no clamp."""
    return [
        A.add("w", A.idx(src_row, off), pred),
        A.move("w", A.idx(src_row, off, 2), A.d(off)),
        A.lea(A.idx(2, off), src_row),
        A.move("w", A.d(pred), A.postinc(out)),
    ]


def _split() -> list[AsmItem]:
    """A stream byte into d1 = left nibble x 4 and d0 = right nibble x 4."""
    return [
        A.move("b", A.postinc(0), A.d(D0)),
        A.move("w", A.d(D0), A.d(D1)),
        A.lsr("w", 2, D1),
        A.and_("w", A.d(D6), D1),
        A.add("w", A.d(D0), D0),
        A.add("w", A.d(D0), D0),
        A.and_("w", A.d(D6), D0),
    ]


def _stereo() -> list[AsmItem]:
    return [*_split(), *_sample(1, D3, D1, 4), *_sample(3, D4, D0, 5)]


PROGRAM: list[AsmItem] = [
    A.label("entry"),
    A.lea(A.absl(SCSP), 6),
    A.lea(A.absw(TABLE), 2),
    A.moveq(0x3C, D6),
    # Clear the mailbox's status half.
    A.lea(mb(MB_POS), 0),
    A.moveq((MAILBOX_BYTES - MB_POS) // 2 - 1, D0),
    A.label("clr_mb"),
    A.clr("w", A.postinc(0)),
    A.dbra(D0, "clr_mb"),
    A.move("w", A.imm("w", 0x7FFF), mb(MB_MIN_LEAD)),
    A.move("w", mb(MB_CMD_SEQ), mb(MB_ACK_SEQ)),  # nothing pending at start
    A.bw("sr", "zero_rings"),
    # Timer A: no prescaler, count from 0; overflows every 256 samples.
    A.move("w", A.imm("w", 0), A.disp(6, TIMER_A)),
    A.move("w", A.imm("w", 1 << TIMER_A_BIT), A.disp(6, SCIRE)),
    A.label("first_tick"),
    A.move("w", A.disp(6, SCIPD), A.d(D0)),
    A.btst_imm(TIMER_A_BIT, A.d(D0)),
    A.b("eq", "first_tick"),
    A.move("w", A.imm("w", 1 << TIMER_A_BIT), A.disp(6, SCIRE)),
    # Slots 0 and 1 (set up by the SH-2) start together: KYONB on both,
    # then KYONEX. The control words are written whole (loop on, 16-bit,
    # both rings below 0x10000), not read back.
    A.move("w", A.imm("w", SLOT_CTRL | 0x0800), A.disp(6, 0x20)),
    A.move("w", A.imm("w", SLOT_CTRL | 0x1800), A.ind(6)),
    A.moveq(0, D5),
    A.move("w", A.imm("w", MAGIC), mb(MB_STATUS)),
    # Main loop.
    A.label("main"),
    A.addq("w", 1, mb(MB_PASSES)),
    *_tick("no_tick"),
    A.move("w", mb(MB_CMD_SEQ), A.d(D7)),
    A.cmp("w", mb(MB_ACK_SEQ), D7),
    A.bw("ne", "command"),
    A.move("w", mb(MB_PLAYING), A.d(D0)),
    A.b("eq", "main"),
    A.cmpi("w", PAUSED, A.d(D0)),
    A.bw("eq", "main"),
    # --- One chunk: n = min(CHUNK, room ahead, ring to its end, segment,
    # FIFO to its end, FIFO bytes). d2 = n (long).
    A.moveq(0, D2),
    A.move("w", A.imm("w", CHUNK), A.d(D2)),
    A.tst("w", mb(MB_FREE)),
    A.b("ne", "room_ok"),
    *_play_pos(D0),
    A.move("w", mb(MB_WRITTEN), A.d(D1)),
    A.sub("w", A.d(D0), D1),  # lead
    A.bw("mi", "late"),
    A.cmp("w", mb(MB_MIN_LEAD), D1),
    A.b("ge", "lead_seen"),
    A.move("w", A.d(D1), mb(MB_MIN_LEAD)),
    A.label("lead_seen"),
    A.move("w", A.imm("w", LEAD_MAX), A.d(D0)),
    A.sub("w", A.d(D1), D0),  # room
    A.bw("le", "main"),
    A.cmp("w", A.d(D0), D2),
    A.b("ls", "room_ok"),
    A.move("w", A.d(D0), A.d(D2)),
    A.label("room_ok"),
    A.move("w", A.imm("w", RING_L_END), A.d(D0)),  # ring to its end
    A.sub("w", A.a(4), D0),
    A.lsr("w", 1, D0),
    A.cmp("w", A.d(D0), D2),
    A.b("ls", "ring_ok"),
    A.move("w", A.d(D0), A.d(D2)),
    A.label("ring_ok"),
    A.move("w", A.d(D2), A.d(D7)),  # what silence may write (starved)
    A.cmpi("w", 2, mb(MB_PLAYING)),
    A.bw("eq", "silence"),
    A.move("l", mb(MB_SEG_LEFT), A.d(D0)),
    A.cmp("l", A.d(D0), D2),
    A.b("ls", "seg_ok"),
    A.move("l", A.d(D0), A.d(D2)),
    A.label("seg_ok"),
    A.tst("w", mb(MB_SRC)),
    A.b("ne", "have_n"),  # the loop head is resident
    A.move("w", mb(MB_FIFO_R), A.d(D0)),  # FIFO to its end: 65,536 - r
    A.neg("w", A.d(D0)),
    A.b("eq", "fifo_end_ok"),  # r = 0: the whole FIFO
    A.cmp("w", A.d(D0), D2),
    A.b("ls", "fifo_end_ok"),
    A.move("w", A.d(D0), A.d(D2)),
    A.label("fifo_end_ok"),
    A.tst("w", mb(MB_FREE)),
    A.b("ne", "have_n"),
    A.move("w", mb(MB_FIFO_W), A.d(D0)),  # FIFO bytes
    A.sub("w", mb(MB_FIFO_R), D0),
    A.cmp("w", A.d(D0), D2),
    A.b("ls", "have_n"),
    A.move("w", A.d(D0), A.d(D2)),
    A.label("have_n"),
    A.tst("w", A.d(D2)),
    A.bw("eq", "starved"),
    A.clr("w", mb(MB_STARVED)),
    A.bw("sr", "decode"),
    A.add_to("w", D2, mb(MB_WRITTEN)),
    A.add_to("l", D2, mb(MB_POS)),
    A.sub_to("l", D2, mb(MB_SEG_LEFT)),
    A.tst("w", mb(MB_SRC)),
    A.b("ne", "src_done"),
    A.add_to("w", D2, mb(MB_FIFO_R)),
    A.cmpa("l", A.imm("l", FIFO + FIFO_BYTES), 0),
    A.b("ne", "src_done"),
    A.move("l", A.imm("l", FIFO), A.a(0)),
    A.label("src_done"),
    A.bw("sr", "ring_wrap"),
    A.tst("l", mb(MB_SEG_LEFT)),
    A.bw("ne", "main"),
    # --- The segment ended.
    A.tst("w", mb(MB_SRC)),
    A.b("ne", "head_end"),
    A.tst("w", mb(MB_END_TICKS)),
    A.b("ne", "end_noted"),
    A.move("w", mb(MB_TICKS), mb(MB_END_TICKS)),
    A.label("end_noted"),
    A.tst("w", mb(MB_LOOP_FLAG)),
    A.b("eq", "one_shot_end"),
    A.move("w", A.imm("w", 1), mb(MB_SRC)),
    A.move("l", A.imm("l", LOOP_HEAD), A.a(0)),
    A.move("l", mb(MB_HEAD_BYTES), mb(MB_SEG_LEFT)),
    *_load_state(MB_STATE0),
    A.addq("w", 1, mb(MB_WRAPS)),
    A.bw("ra", "main"),
    A.label("head_end"),
    A.clr("w", mb(MB_SRC)),
    *_fifo_ptr(),
    A.move("l", mb(MB_REJOIN_LEN), mb(MB_SEG_LEFT)),
    *_load_state(MB_STATE1),
    A.addq("w", 1, mb(MB_REJOINS)),
    A.bw("ra", "main"),
    A.label("one_shot_end"),
    A.move("w", A.imm("w", 2), mb(MB_PLAYING)),
    A.bw("ra", "main"),
    # --- Silence after a one-shot, or while starved: zeros at the same pace.
    A.label("silence"),
    A.move("w", A.d(D2), A.d(D7)),
    A.subq("w", 1, A.d(D7)),
    A.label("silence_loop"),
    A.clr("w", A.postinc(4)),
    A.clr("w", A.postinc(5)),
    A.dbra(D7, "silence_loop"),
    A.add_to("w", D2, mb(MB_WRITTEN)),
    A.bw("sr", "ring_wrap"),
    A.bw("ra", "main"),
    # --- The FIFO is empty: silence behind what was decoded, or the slots
    # play the ring round and round. The decoder's state stays.
    A.label("starved"),
    *_play_pos(D0),
    A.move("w", mb(MB_WRITTEN), A.d(D1)),
    A.sub("w", A.d(D0), D1),
    A.cmpi("w", STARVE_LEAD, A.d(D1)),
    A.bw("ge", "main"),
    A.move("w", A.d(D7), A.d(D2)),
    A.tst("w", mb(MB_STARVED)),
    A.bw("ne", "silence"),
    A.move("w", A.imm("w", 1), mb(MB_STARVED)),
    A.addq("w", 1, mb(MB_STARVES)),
    A.bw("ra", "silence"),
    # --- The slots passed the write position: restart it ahead of them.
    A.label("late"),
    A.addq("w", 1, mb(MB_LATE)),
    *_play_pos(D0),
    A.addi("w", LEAD_START, A.d(D0)),
    A.move("w", A.d(D0), mb(MB_WRITTEN)),
    *_ring_at(D0),
    A.bw("ra", "main"),
    # --- Commands.
    A.label("command"),
    A.move("w", mb(MB_CMD), A.d(D1)),
    A.cmpi("w", PAUSED, mb(MB_PLAYING)),  # stop or play after a pause: slots back on
    A.b("ne", "not_paused"),
    A.cmpi("w", 3, A.d(D1)),
    A.b("cc", "not_paused"),  # pause again or resume: not here
    A.bw("sr", "zero_rings"),
    A.bw("sr", "key_on"),
    A.clr("w", mb(MB_PLAYING)),
    A.label("not_paused"),
    A.cmpi("w", 1, A.d(D1)),
    A.bw("eq", "play"),
    A.cmpi("w", 3, A.d(D1)),
    A.bw("eq", "pause"),
    A.cmpi("w", 4, A.d(D1)),
    A.bw("eq", "resume"),
    A.cmpi("w", 2, A.d(D1)),
    A.bw("ne", "ack"),
    A.clr("w", mb(MB_PLAYING)),
    A.bw("sr", "zero_rings"),
    A.bw("ra", "ack"),
    # --- Pause: slots 0 and 1 off at once, the lead (play position to write
    # position) kept in the scratch area; the decoder's state stays.
    A.label("pause"),
    A.move("w", mb(MB_PLAYING), A.d(D0)),
    A.bw("eq", "ack"),
    A.cmpi("w", PAUSED, A.d(D0)),
    A.bw("eq", "ack"),
    A.move("w", A.d(D0), mb(MB_PAUSE_STATE)),
    A.move("w", A.imm("w", PAUSED), mb(MB_PLAYING)),
    A.move("w", A.imm("w", SLOT_CTRL), A.disp(6, 0x20)),
    A.move("w", A.imm("w", SLOT_CTRL | 0x1000), A.ind(6)),
    *_play_pos(D0),
    A.move("w", mb(MB_WRITTEN), A.d(D1)),
    A.sub("w", A.d(D0), D1),  # the lead
    A.b("pl", "pause_lead"),
    A.moveq(0, D1),
    A.label("pause_lead"),
    A.move("w", A.d(D1), mb(MB_PAUSE_N)),
    *_ring_at(D0),
    A.movem_push(0, (1 << 1) | (1 << 3)),
    A.lea(A.absl(PAUSE_SCRATCH), 1),
    A.move("w", A.d(D1), A.d(D2)),
    A.subq("w", 1, A.d(D2)),
    A.b("mi", "pause_copied"),
    A.label("pause_copy"),
    A.move("w", A.postinc(4), A.postinc(1)),
    A.move("w", A.postinc(5), A.postinc(1)),
    A.cmpa("w", A.imm("w", RING_L_END), 4),
    A.b("ne", "pause_next"),
    A.lea(A.absw(RING_L), 4),
    A.lea(A.absw(RING_R), 5),
    A.label("pause_next"),
    A.dbra(D2, "pause_copy"),
    A.label("pause_copied"),
    A.movem_pop(0, (1 << 1) | (1 << 3)),
    A.bw("ra", "ack"),
    # --- Resume: LEAD_START samples of silence, then the kept lead, then
    # the decoder goes on; the slots start again from the ring's start.
    A.label("resume"),
    A.cmpi("w", PAUSED, mb(MB_PLAYING)),
    A.bw("ne", "ack"),
    A.bw("sr", "zero_rings"),
    A.movem_push(0, (1 << 1) | (1 << 3)),
    A.lea(A.absl(PAUSE_SCRATCH), 1),
    A.lea(A.absw(RING_L + 2 * LEAD_START), 4),
    A.lea(A.absw(RING_R + 2 * LEAD_START), 5),
    A.move("w", mb(MB_PAUSE_N), A.d(D2)),
    A.subq("w", 1, A.d(D2)),
    A.b("mi", "resume_copied"),
    A.label("resume_copy"),
    A.move("w", A.postinc(1), A.postinc(4)),
    A.move("w", A.postinc(1), A.postinc(5)),
    A.cmpa("w", A.imm("w", RING_L_END), 4),
    A.b("ne", "resume_next"),
    A.lea(A.absw(RING_L), 4),
    A.lea(A.absw(RING_R), 5),
    A.label("resume_next"),
    A.dbra(D2, "resume_copy"),
    A.label("resume_copied"),
    A.movem_pop(0, (1 << 1) | (1 << 3)),
    A.move("w", A.absw(RING_L), A.absw(RING_L_END)),  # guards: sample 0
    A.move("w", A.absw(RING_R), A.absw(RING_R_END)),
    A.move("w", mb(MB_PAUSE_N), A.d(D0)),
    A.addi("w", LEAD_START, A.d(D0)),
    A.move("w", A.d(D0), mb(MB_WRITTEN)),
    *_ring_at(D0),
    A.bw("sr", "key_on"),
    A.move("w", mb(MB_PAUSE_STATE), mb(MB_PLAYING)),
    A.bw("ra", "ack"),
    A.label("play"),
    A.clr("l", mb(MB_POS)),
    A.clr("w", mb(MB_WRAPS)),
    A.clr("w", mb(MB_REJOINS)),
    A.clr("w", mb(MB_STARVES)),
    A.clr("w", mb(MB_LATE)),
    A.clr("w", mb(MB_STARVED)),
    A.clr("w", mb(MB_SRC)),
    A.clr("w", mb(MB_END_TICKS)),
    A.move("w", A.imm("w", 0x7FFF), mb(MB_MIN_LEAD)),
    A.move("w", mb(MB_TICKS), mb(MB_PLAY_TICKS)),
    A.move("l", mb(MB_LOOP_END), mb(MB_SEG_LEFT)),
    *_fifo_ptr(),
    A.moveq(0, D3),
    A.moveq(0, D4),
    A.move("l", A.a(2), A.a(1)),
    A.move("l", A.a(2), A.a(3)),
    *_play_pos(D0),
    A.addi("w", LEAD_START, A.d(D0)),
    A.move("w", A.d(D0), mb(MB_WRITTEN)),
    *_ring_at(D0),
    A.move("w", A.imm("w", 1), mb(MB_PLAYING)),
    A.label("ack"),
    A.move("w", A.d(D7), mb(MB_ACK_SEQ)),
    A.bw("ra", "main"),
    # --- Wrap a4/a5 at the rings' end.
    A.label("ring_wrap"),
    A.move("w", A.absw(RING_L), A.absw(RING_L_END)),  # guards: sample 0
    A.move("w", A.absw(RING_R), A.absw(RING_R_END)),
    A.cmpa("w", A.imm("w", RING_L_END), 4),
    A.b("ne", "ring_wrap_done"),
    A.lea(A.absw(RING_L), 4),
    A.lea(A.absw(RING_R), 5),
    A.label("ring_wrap_done"),
    A.rts(),
    # --- Zero both rings (silence), left and right at the same index
    # together, so both channels go silent at the same sample. It takes over
    # two timer overflows, and the pending bit holds one: they are counted on
    # the way, or the play position (d5) falls behind the slots at each stop.
    A.label("zero_rings"),
    A.lea(A.absw(RING_L), 4),
    A.lea(A.absw(RING_R), 5),
    A.moveq(RING // 128 - 1, D2),
    A.label("zero_block"),
    A.moveq(127, D0),
    A.label("zero_loop"),
    A.clr("w", A.postinc(4)),
    A.clr("w", A.postinc(5)),
    A.dbra(D0, "zero_loop"),
    *_tick("zero_no_tick"),
    A.dbra(D2, "zero_block"),
    A.clr("w", A.ind(4)),  # the guards
    A.clr("w", A.ind(5)),
    A.lea(A.absw(RING_L), 4),
    A.lea(A.absw(RING_R), 5),
    A.rts(),
    # --- Key slots 0 and 1 on together right after a timer overflow; the
    # play position (d5) starts again from the ring's start.
    A.label("key_on"),
    A.move("w", A.imm("w", 1 << TIMER_A_BIT), A.disp(6, SCIRE)),
    A.label("key_on_tick"),
    A.move("w", A.disp(6, SCIPD), A.d(D0)),
    A.btst_imm(TIMER_A_BIT, A.d(D0)),
    A.b("eq", "key_on_tick"),
    A.move("w", A.imm("w", 1 << TIMER_A_BIT), A.disp(6, SCIRE)),
    A.move("w", A.imm("w", SLOT_CTRL | 0x0800), A.disp(6, 0x20)),
    A.move("w", A.imm("w", SLOT_CTRL | 0x1800), A.ind(6)),
    A.moveq(0, D5),
    A.rts(),
    # --- Decode d2 (1..65,535) stereo samples, two per pass: (a0)+ into
    # (a4)+ and (a5)+. An odd count enters at the second copy.
    A.label("decode"),
    A.move("w", A.d(D2), A.d(D7)),
    A.lsr("w", 1, D7),
    A.b("cs", "decode_odd"),
    A.subq("w", 1, A.d(D7)),
    A.label("decode_pair"),
    *_stereo(),
    A.label("decode_odd"),
    *_stereo(),
    A.dbra(D7, "decode_pair"),
    A.rts(),
    A.label("halt"),
    A.b("ra", "halt"),
]


def table() -> bytes:
    """The decode table at TABLE: (difference, next row offset) words."""
    out = bytearray()
    for i in range(89):
        for n in range(16):
            out += (adp.DIFF[i][n] & 0xFFFF).to_bytes(2, "big")
            out += (adp.NEXT[i][n] * 64).to_bytes(2, "big")
    assert len(out) == TABLE_BYTES
    return bytes(out)


def program() -> bytes:
    words, labels = assemble(PROGRAM, ORIGIN)
    if labels["entry"] != ORIGIN or labels["halt"] != ORIGIN + 2 * len(words) - 2:
        raise ValueError("the program must start at `entry` and end with `halt`")
    end = ORIGIN + 2 * len(words)
    if end > STACK - 0x80:
        raise ValueError(f"program ends at {end:#x}, into its stack")
    return b"".join(w.to_bytes(2, "big") for w in words)


def c_include() -> str:
    def rows(data: bytes) -> list[str]:
        return [
            "    " + ", ".join(f"0x{b:02X}" for b in data[i : i + 16]) + ","
            for i in range(0, len(data), 16)
        ]

    _, labels = assemble(PROGRAM, ORIGIN)
    lines = [
        "/* Generated by tools/audio/scsp_drv68k.py: the Streamed-mode sound CPU",
        " * program (sound RAM 0x0400 on, ending with `halt`) and its decode table",
        f" * (sound RAM 0x{TABLE:04X}). Do not edit. */",
        f"#define SCSP_DRV68K_DECODE 0x{labels['decode']:04X}u",
        f"#define SCSP_DRV68K_RATE {STREAM_RATE}u /* .ADP sample rate */",
        f"#define SCSP_DRV68K_SLOT_PITCH 0x{SLOT_PITCH:04X}u"
        " /* slots 0/1: OCT -1, FNS 462 */",
        f"#define SCSP_DRV68K_TICK_STEP 0x{TICK_STEP_32K:08X}u"
        " /* MB_TICK_STEP: 185.75 samples */",
        "static const uint8_t k_scsp_drv68k[] = {",
        *rows(program()),
        "};",
        "static const uint8_t k_scsp_drv68k_table[] = {",
        *rows(table()),
        "};",
    ]
    return "\n".join(lines) + "\n"


def main(argv: Sequence[str] | None = None) -> int:
    del argv
    sys.stdout.write(c_include())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
