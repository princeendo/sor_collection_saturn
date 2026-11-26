/*
 * HW-COST microbenchmarks (EXP-0035). This header compiles on the host:
 * it includes no Yaul header.
 */
#ifndef HWCOST_ROWS_H
#define HWCOST_ROWS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { HWCOST_OVF_TICKS = 60000 };

enum {
    /* A 32 KiB straight run of 16-bit instructions, then rts and nop. */
    HWCOST_CODE_INSNS = 16384,
    HWCOST_CODE_WORDS = HWCOST_CODE_INSNS + 2,
};

/* Markers returned by hwcost_cycles_x100 and shown by hwcost_format. */
#define HWCOST_X100_OVF UINT32_MAX        /* a chunk overflowed: "OVF" */
#define HWCOST_X100_NEG (UINT32_MAX - 1u) /* empty ticks >= row ticks: "NEG" */

/*
 * SH-2 cycles x100 per unit, from FRT clock/8 ticks; HWCOST_X100_OVF when any
 * chunk overflowed, HWCOST_X100_NEG when overhead_ticks >= ticks.
 */
uint32_t hwcost_cycles_x100(uint32_t ticks, uint32_t units, uint32_t overhead_ticks, bool overflowed);
/* A chunk overflows when it reads more than HWCOST_OVF_TICKS or the counter wrapped. */
bool hwcost_chunk_overflowed(uint32_t ticks, bool counter_wrapped);
/*
 * The label left-aligned in 12 columns, then the value right-aligned in 10:
 * "CAL LOOP          4.00", or "OVF" / "NEG" for the markers. Returns the length
 * written, or -1 (with an empty string when cap > 0) if out is too small.
 */
int hwcost_format(char *out, size_t cap, const char *label, uint32_t cycles_x100);
/* The label in 12 columns, then total, empty-loop and largest-chunk ticks in 7, 7 and 6. */
int hwcost_format_raw(char *out, size_t cap, const char *label, uint32_t ticks,
                      uint32_t overhead_ticks, uint32_t max_chunk_ticks);
/*
 * The state line, hex: "TV bbbb aaaa ED bbbb aaaa SN oo SS oo": VDP2 TVMD and
 * VDP1 EDSR read before (b) and after (a) the rows, then OREG31 after the
 * SNDOFF and SSHOFF commands.
 */
int hwcost_format_state(char *out, size_t cap, uint16_t tvmd_before, uint16_t tvmd_after,
                        uint16_t edsr_before, uint16_t edsr_after, uint8_t sndoff,
                        uint8_t sshoff);
/*
 * Fill HWCOST_CODE_WORDS words with `add #1,r0`, ending in rts and nop.
 * With mix, every 16th instruction is instead `mov.l @(disp,r4),r1`, the
 * displacement stepping through a 64-byte block.
 */
void hwcost_code_fill(uint16_t *code, bool mix);

/* Saturn side (rows.c under __sh__). */

/* A measured routine: r4 = p, r5 = n. Generated code runs ignore n. */
typedef void (*hwcost_fn_t)(uintptr_t p, uint32_t n);

typedef enum {
    HWCOST_CCR_NORMAL, /* four-way, both replacements enabled */
    HWCOST_CCR_OD,     /* data replacement disabled */
    HWCOST_CCR_ID,     /* instruction replacement disabled */
} hwcost_ccr_t;

/*
 * Each chunk c calls fn(base + c * chunk_stride, n) `calls` times, timed as
 * one interval with interrupts masked. The empty version makes the same
 * calls to `empty` with `empty_n`. With warm, one untimed chunk's worth of
 * calls (to each) runs after the purge, so the timed chunks see a warm cache.
 */
typedef struct {
    const char *label;
    hwcost_fn_t fn;
    hwcost_fn_t empty;
    uintptr_t base;
    uint32_t chunk_stride;
    uint32_t n;
    uint32_t empty_n;
    uint32_t calls;
    uint32_t chunks;
    uint32_t units;
    hwcost_ccr_t ccr;
    bool warm;
} hwcost_row_t;

typedef struct {
    uint32_t ticks;
    uint32_t overhead_ticks;
    uint32_t max_chunk_ticks;
    bool overflowed;
} hwcost_result_t;

/* Purges the cache, measures the empty version and the row, restores the cache. */
void hwcost_measure(const hwcost_row_t *row, hwcost_result_t *result);

/* Assembly routines in rows.c, each aligned to a 16-byte cache line. */
void hwcost_ret(uintptr_t p, uint32_t n);   /* returns at once */
void hwcost_cal(uintptr_t p, uint32_t n);   /* n x { dt r5; bf } */
void hwcost_add4(uintptr_t p, uint32_t n);  /* n x { 4 x add #1,r0; dt r5; bf } */
void hwcost_skip(uintptr_t p, uint32_t n);  /* n x { add #64,r4; dt r5; bf } */
void hwcost_rd32(uintptr_t p, uint32_t n);  /* n x 16 32-bit loads over 64 bytes */
void hwcost_wr32(uintptr_t p, uint32_t n);  /* n x 16 32-bit stores over 64 bytes */
void hwcost_wr16(uintptr_t p, uint32_t n);  /* n x 16 16-bit stores over 32 bytes */
void hwcost_wr8(uintptr_t p, uint32_t n);   /* n x 16 8-bit stores over 16 bytes */

#endif /* HWCOST_ROWS_H */
