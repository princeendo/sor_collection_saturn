/*
 * Function replay harness (EXP-0036). A capture is the CPU state and work RAM
 * at the entry of one call to a 68000 routine. The reference replays it on
 * the interpreter; a candidate replays it its own way. Both must end with the
 * same registers, work RAM, cycle count and bus accesses. A native routine
 * (EXP-0043) is held to the same, with two differences (replay_run.c): its
 * cycles are compared with the reference's less bus refresh delays, and the
 * return address slots the reference's BSR and JSR pushed below its exit A7
 * (and the entry slot) are not compared (task 7 of the native rewrite).
 *
 * Capture files are a sequence of replay_state_t records in host byte order;
 * wram holds 68000 work RAM ($FF0000-$FFFFFF) in bus order.
 *
 * A replay has no interrupts and no devices. Writes outside work RAM are
 * logged and otherwise ignored. A read outside ROM and work RAM returns 0 and
 * makes the replay unsupported, unless replay_device_reads is set (the
 * native candidates): it is then logged in the same sequence as the writes
 * and answered with a synthetic value that depends on replay_read_seed (the
 * capture number), the address and its place among the reads. The bus
 * refresh period is 128 cycles and the
 * first refresh is due 128 cycles after entry: the capture does not hold the
 * refresh phase, so every replay uses this one.
 */
#ifndef MDRT_REPLAY_H
#define MDRT_REPLAY_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t frame;
    uint32_t d[8], a[8];
    uint16_t sr;
    uint32_t pc;                      /* the routine's entry */
    uint8_t wram[0x10000];
} replay_state_t;
/* The most bus accesses one replay logs; one more makes it unsupported.
 * An area set-up that redraws the background through its frame waits
 * ($009ED4, $009F26: 6,866) needs more than the 4,096 it had, and SoR1's
 * stage start ($0106EA: 27,338) more than 16,384. */
#define REPLAY_MAX_WRITES 32768u
/* A bus access outside work RAM: a write, or (read set) a device read. */
typedef struct { uint32_t addr; uint32_t value; uint8_t size; uint8_t read; } replay_write_t;
typedef struct {
    replay_state_t end;               /* state at return */
    uint64_t cycles;                  /* from entry to return */
    uint64_t delay_cycles;            /* of those, bus refresh delays */
    uint32_t write_count;             /* bus accesses outside work RAM, in order */
    replay_write_t writes[REPLAY_MAX_WRITES];      /* writes and device reads, one sequence */
    uint32_t read_count;              /* of those, device reads */
    bool supported;                   /* false: did not return to its caller */
    uint32_t stack_low;               /* reference: the lowest A7 it reached */
    /* Reference: work RAM bytes (bit per offset) in a return address slot a
     * BSR or JSR pushed, or the entry slot. */
    uint8_t ret_slots[0x10000 / 8];
} replay_result_t;
/* Answer device reads with logged synthetic values instead of making the
 * replay unsupported (replay_run.c; the native candidates set it). */
extern bool replay_device_reads;
/* The synthetic answer to the `index`th device read of a replay (from 0),
 * as replay_reference gives it with replay_device_reads set: a candidate
 * that makes the same reads gets the same values (sor2_dev_read). */
uint32_t replay_device_value(uint32_t addr, uint8_t size, uint32_t index);
/* Seeds the synthetic device read values (the native candidates set it to
 * the capture number before each capture's two runs). */
extern uint32_t replay_read_seed;
/* Added to a replay's device read index (0 by default): a nested replay
 * (the sound driver run for a lifted caller) continues its caller's
 * sequence of answers. */
extern uint32_t replay_read_base;
/* Synthetic reads of the version register ($A10001) have bit 7 set, an
 * export console, as the US build answers (sor2_parity --export-console):
 * for code whose Japanese-console path is outside the slice. */
extern bool replay_export_console;
/* Nonzero: replay_reference also ends, supported, when PC reaches it
 * (a platform boundary the replay cannot pass, such as SoR2's wait for
 * VBlank at $001A4E), and sets replay_stopped. */
extern uint32_t replay_stop_pc;
extern uint32_t replay_stop_pc2; /* a second such address, or 0 */
extern bool replay_stopped;
/* Instead of ending there, clear the work RAM byte replay_wait_flag (the
 * flag the poll tests) and go on, counting replay_waits: a wait whose
 * VBlank does nothing else, which the candidate's side mirrors. */
extern bool replay_wait_through;
/* Bytes the entry's return frame holds above A7: 4 for a JSR or BSR, 6 for
 * an interrupt (SR, then the return address; the routine ends in RTE). */
extern uint32_t replay_frame;
extern uint32_t replay_wait_flag;
/* With replay_wait_through, each wait also clears replay_wait_clear_mask
 * in the work RAM byte replay_wait_clear (0: none): what VBlank does to a
 * flag a loop polls, such as SoR2's pending DMA bit 0 of $FFFC54. */
extern uint32_t replay_wait_clear;
extern uint8_t replay_wait_clear_mask;
extern uint32_t replay_waits;
/* Run from `in` until the routine returns to its caller (PC == the return
 * address on the entry stack and A7 == entry A7 + 4) or `max_insns` pass. */
void replay_reference(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                      uint32_t max_insns, replay_result_t *out);
/* A replacement under test. */
typedef void (*replay_candidate_fn)(const uint8_t *rom, uint32_t rom_size,
                                    const replay_state_t *in, replay_result_t *out);
/* 0 when equal; otherwise a bit mask: 1 registers, 2 SR, 4 work RAM, 8 cycles,
 * 16 the sequence of bus writes and device reads.
 * Registers include PC and whether the replay returned to its caller. */
unsigned replay_compare(const replay_result_t *ref, const replay_result_t *got);

#endif
