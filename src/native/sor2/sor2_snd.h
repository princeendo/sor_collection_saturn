/*
 * The sound driver's per-frame work as native code (EXP-0049): what the two
 * entries ($040000, sor2_snd.c) share with the channel routines.
 *
 * The driver keeps its state in work RAM from $FFA000 (A5 in the 68000
 * code): a header of $14 bytes and $A0-byte channel blocks (A6). The
 * channel routines are static C functions called with C arguments; they
 * leave no registers behind (both entries restore every register and SR
 * from their stack frame), so only work RAM, the stack below the frame, the
 * bus accesses and the time are reproduced.
 *
 * Time. `cyc` is the original's instruction time not yet passed to the bus.
 * Before each access to a device (the Z80 area, the YM2612, the Z80 bus
 * request register, the PSG) the routine passes it (nat_spend) so that the
 * access happens at the original's bus time: the start of the instruction
 * that makes it. The instruction's own time is counted after the access.
 */
#ifndef NATIVE_SOR2_SND_H
#define NATIVE_SOR2_SND_H

#include <stdint.h>

#include "../native.h"

typedef struct {
    m68k_t *cpu;
    uint8_t *ram;  /* work RAM (nat_wram) */
    uint32_t cyc;  /* the original's time not yet passed to the bus */
    uint32_t sp;   /* the original's A7 at the top level (below the saved registers) */
} snd_t;

enum {
    SND_BASE = 0x00FFA000u,     /* A5: the driver's header */
    SND_YM = 0x00A04000u,       /* YM2612 port 0 */
    SND_PSG = 0x00C00011u,      /* SN76489 */
    SND_BUSREQ = 0x00A11100u,   /* Z80 bus request */
};

/* A device access at the original's bus time: the time so far to the bus first. */
static inline void snd_sync(snd_t *s) {
    nat_spend(s->cpu, s->cyc);
    s->cyc = 0u;
}
static inline uint8_t snd_dev_r8(snd_t *s, uint32_t addr) {
    snd_sync(s);
    return nat_r8(s->cpu, addr);
}
static inline void snd_dev_w8(snd_t *s, uint32_t addr, uint8_t v) {
    snd_sync(s);
    nat_w8(s->cpu, addr, v);
}
static inline void snd_dev_w16(snd_t *s, uint32_t addr, uint16_t v) {
    snd_sync(s);
    nat_w16(s->cpu, addr, v);
}

/* A BSR to 68000 code at `entry` from the original's A7 `sp`. */
static inline void snd_call68k(snd_t *s, uint32_t entry, uint32_t sp) {
    s->cyc += 18u; /* BSR */
    s->cpu->a[7] = sp;
    nat_call(s->cpu, entry, &s->cyc);
}

#endif
