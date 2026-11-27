/*
 * Function replay harness (EXP-0036). A capture is the CPU state and work RAM
 * at the entry of one call to a 68000 routine. The reference replays it on
 * the interpreter; a candidate replays it its own way. Both must end with the
 * same registers, work RAM, cycle count and bus writes. A native routine
 * (EXP-0043) is held to less: its cycle count is not
 * compared.
 *
 * Capture files are a sequence of replay_state_t records in host byte order;
 * wram holds 68000 work RAM ($FF0000-$FFFFFF) in bus order.
 *
 * A replay has no interrupts and no devices. Writes outside work RAM are
 * logged and otherwise ignored. A read outside ROM and work RAM returns 0 and
 * makes the replay unsupported, unless replay_device_reads is set (the
 * native candidates): it is then logged and answered with a synthetic value. The bus refresh period is 128 cycles and the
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
typedef struct { uint32_t addr; uint32_t value; uint8_t size; } replay_write_t;
typedef struct {
    replay_state_t end;               /* state at return */
    uint64_t cycles;                  /* from entry to return */
    uint64_t delay_cycles;            /* of those, bus refresh delays */
    uint32_t write_count;             /* bus writes outside work RAM, in order */
    replay_write_t writes[4096];
    bool supported;                   /* false: did not return to its caller */
    uint32_t stack_low;               /* reference: the lowest A7 it reached */
    uint32_t read_count;              /* device reads (replay_device_reads), in order */
    replay_write_t reads[256];
} replay_result_t;
/* Answer device reads with logged synthetic values instead of making the
 * replay unsupported (replay_run.c; the native candidates set it). */
extern bool replay_device_reads;
/* Run from `in` until the routine returns to its caller (PC == the return
 * address on the entry stack and A7 == entry A7 + 4) or `max_insns` pass. */
void replay_reference(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                      uint32_t max_insns, replay_result_t *out);
/* A replacement under test. */
typedef void (*replay_candidate_fn)(const uint8_t *rom, uint32_t rom_size,
                                    const replay_state_t *in, replay_result_t *out);
/* 0 when equal; otherwise a bit mask: 1 registers, 2 SR, 4 work RAM, 8 cycles,
 * 16 bus writes or device reads.
 * Registers include PC and whether the replay returned to its caller. */
unsigned replay_compare(const replay_result_t *ref, const replay_result_t *got);

#endif
