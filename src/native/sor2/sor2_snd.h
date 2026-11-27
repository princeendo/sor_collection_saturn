/*
 * The sound driver's per-frame work as native code (EXP-0049): what the two
 * entries ($040000, sor2_snd.c) share with the channel routines.
 *
 * The driver keeps its state in work RAM from $FFA000 (A5 in the 68000
 * code): a header of $14 bytes and $A0-byte channel blocks (A6). The
 * channel routines are C functions called with C arguments; both entries
 * restore every register and SR from their stack frame, so only work RAM,
 * the stack below the frame, the bus accesses and the time are reproduced,
 * and the registers one routine leaves for the next: D7 and D0 of the FM
 * channels (sor2_snd_fm.c; the shared routines leave D0 as the original).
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

/* Work RAM bytes, words and longs of the driver (addresses $FFxxxx). */
static inline uint8_t snd_r8(const snd_t *s, uint32_t a) { return nat_ram_r8(s->ram, a); }
static inline uint16_t snd_r16(const snd_t *s, uint32_t a) { return nat_ram_r16(s->ram, a); }
static inline uint32_t snd_r32(const snd_t *s, uint32_t a) { return nat_ram_r32(s->ram, a); }
static inline void snd_w8(snd_t *s, uint32_t a, uint8_t v) { nat_ram_w8(s->ram, a, v); }
static inline void snd_w16(snd_t *s, uint32_t a, uint16_t v) { nat_ram_w16(s->ram, a, v); }
static inline void snd_w32(snd_t *s, uint32_t a, uint32_t v) { nat_ram_w32(s->ram, a, v); }

/*
 * One channel routine's state: the registers the 68000 code keeps across
 * its subroutines. A6 is the channel block; A0 the sequence pointer while
 * commands are read; D7 the channel's number or PSG latch bits (bit 31: a
 * sound-effect channel; a command may change D7.B); A3 the port.
 * `sp` is the original's A7 inside the routine (its return address there).
 */
typedef struct {
    snd_t *s;
    uint32_t a6;
    uint32_t a0;
    uint32_t d7;
    uint32_t a3;
    uint32_t a4;
    uint32_t sp;
    bool gone; /* the rest of the routine ran as 68000 code (a hand-over) */
} snd_ch_t;

/* The registers 68000 code run in the channel's place may read. */
static inline void snd_ch_regs(const snd_ch_t *c) {
    m68k_t *cpu = c->s->cpu;
    cpu->a[0] = c->a0;
    cpu->a[3] = c->a3;
    cpu->a[4] = c->a4;
    cpu->a[5] = SND_BASE;
    cpu->a[6] = c->a6;
    cpu->d[7] = c->d7;
}

/*
 * Hand the rest of the channel routine to the 68000 code at `pc` (a path
 * that never ran in any test, or a forced hand-over), with A7 = `sp`. When
 * `pc` is inside a subroutine of the channel routine, `ret` is that
 * subroutine's return address, written at `sp` as its BSR wrote it (0: the
 * channel routine itself). The caller has put every other register the
 * code reads from there into the CPU. The 68000 code returns through the
 * channel routine's own RTS to the sentinel m68k_resume puts in its return
 * address slot; its time stays in the present.
 */
static inline void snd_ch_resume(snd_ch_t *c, uint32_t pc, uint32_t sp, uint32_t ret) {
    snd_t *s = c->s;
    if (ret != 0u) snd_w32(s, sp, ret);
    snd_ch_regs(c);
    s->cpu->a[7] = sp;
    snd_sync(s);
    (void)m68k_resume(s->cpu, pc, s->sp);
    c->gone = true;
}

/*
 * A sequence command handler as 68000 code from the dispatch's JSR (whose
 * time the caller counted), with A7 = `sp` before the JSR and D2 = the
 * table word as the dispatch leaves it. The handler's RTS returns to the
 * sentinel; A0 and D7 come back from it.
 */
static inline void snd_ch_call68k(snd_ch_t *c, uint32_t entry, uint32_t sp, uint16_t d2) {
    snd_t *s = c->s;
    snd_ch_regs(c);
    s->cpu->d[2] = d2;
    s->cpu->a[7] = sp;
    snd_sync(s);
    (void)m68k_call(s->cpu, entry);
    c->a0 = s->cpu->a[0];
    c->d7 = s->cpu->d[7];
}

/* Shared routines (sor2_snd_cmd.c). */
void snd_mod_reset(snd_ch_t *c);  /* $040DE4, its RTS included */
void snd_mod_step(snd_ch_t *c);   /* $040E08, its RTS included */
/*
 * Sequence commands $F0-$FF shared by the channel types, each from its
 * entry to its RTS included, with `sp` the original's A7 inside the
 * handler (the JSR's return address there). The `peek` functions say
 * whether the handler would take a path that never ran in any test (the
 * caller then runs it as 68000 code instead, snd_ch_call68k).
 */
void snd_cmd_instrument(snd_ch_t *c);          /* $041BF4 */
void snd_cmd_fm_volume(snd_ch_t *c);           /* $041C02 */
bool snd_cmd_fm_volume_add_peek(const snd_ch_t *c); /* $041DC0 */
void snd_cmd_fm_volume_add(snd_ch_t *c);       /* $041DC0 */
void snd_cmd_pan(snd_ch_t *c);                 /* $041C66 */
void snd_cmd_set_gate(snd_ch_t *c);            /* $041C5E */
void snd_cmd_loop_start(snd_ch_t *c);          /* $041DEC */
void snd_cmd_loop_end(snd_ch_t *c, uint32_t sp); /* $041E0C */
void snd_cmd_loop_exit(snd_ch_t *c);           /* $041E50 */
bool snd_cmd_modulation_peek(const snd_ch_t *c); /* $041E78 */
void snd_cmd_modulation(snd_ch_t *c);          /* $041E78 */
bool snd_cmd_extended_peek(const snd_ch_t *c); /* $041B94 */
void snd_cmd_extended(snd_ch_t *c);            /* $041B94 */

/* The channel routines (sor2_snd_psg.c, ...), each with its RTS. */
void snd_psg_channel(snd_t *s, uint32_t block, uint32_t d7); /* $042030 */
void snd_dac_channel(snd_t *s, uint32_t block, uint32_t d7, uint32_t a3, uint32_t a4); /* $04262E */
/*
 * $040E46 (sor2_snd_fm.c). Unlike the others it leaves D7 (and A0) in the
 * CPU as the original does, and D0 as the original does on every path: the
 * next FM channel can read it.
 */
void snd_fm_channel(snd_t *s, uint32_t block, uint32_t d7, uint32_t a3, uint32_t a4); /* $040E46 */

/* Forced hand-overs for the replay candidate `forced` (sor2.h SOR2_FORCE). */
#ifdef SOR2_FORCE_INTERPRETER
#define SND_FORCE true
#else
#define SND_FORCE false
#endif

#endif
