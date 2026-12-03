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
#include "md_bus.h"

typedef struct {
    m68k_t *cpu;
    md_system_t *md; /* fast MD system handle (NULL under forced 68000 / mock bus) */
    uint8_t *ram;    /* work RAM (nat_wram) */
    uint32_t cyc;    /* the original's time not yet passed to the bus */
    uint32_t sp;     /* the original's A7 at the top level (below the saved registers) */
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

static inline int32_t snd_mclk(const md_system_t *md, const m68k_t *cpu) {
    return (int32_t)(uint32_t)(m68k_now(cpu) - md->cycle_base) * 7 + md->mclk_base;
}

static inline void snd_bus_hold(snd_t *s) {
    if (s->md != 0) {
        /* The request as the bus makes it, so that the DAC model sees the
         * Z80 wait (EXP-0061): in place when the model has nothing due
         * (EXP-0075), else through the bus's handler (EXP-0073); the bus is
         * granted at once, so no poll. */
        snd_sync(s);
        if (!md_system_set_busreq_quick(s->md, true, snd_mclk(s->md, s->cpu))) {
            s->cpu->bus.write16(s->cpu->bus.bus_ctx, SND_BUSREQ, 0x0100u);
        }
        s->cyc += 48u;
        return;
    }
    snd_dev_w16(s, SND_BUSREQ, 0x0100u);
    s->cyc += 20u;
    for (;;) {
        const uint8_t held = snd_dev_r8(s, SND_BUSREQ);
        s->cyc += 20u;
        if ((held & 1u) == 0u) {
            s->cyc += 8u;
            return;
        }
        s->cyc += 10u;
    }
}

static inline void snd_bus_release(snd_t *s) {
    if (s->md != 0) {
        snd_sync(s);
        if (!md_system_set_busreq_quick(s->md, false, snd_mclk(s->md, s->cpu))) {
            s->cpu->bus.write16(s->cpu->bus.bus_ctx, SND_BUSREQ, 0x0000u);
        }
        s->cyc += 20u;
        return;
    }
    snd_dev_w16(s, SND_BUSREQ, 0x0000u);
    s->cyc += 20u;
}

static inline uint8_t snd_zram_r8(snd_t *s, uint32_t addr) {
    md_system_t *md = s->md;
    /* The driver's $1FF6 comes from the DAC model, through the bus (EXP-0061). */
    if (md != 0 && (addr - 0x00A00000u) < 0x4000u && (addr & 0x1FFFu) != MD_DAC_FLAG) {
        snd_sync(s);
        if (md->z80_busreq && !md->z80_reset) s->cpu->io_cycles += 1u;
        md->z80_ram_reads++;
        return md->zram[addr & 0x1FFFu];
    }
    return snd_dev_r8(s, addr);
}

static inline void snd_ym_wait(snd_t *s, uint32_t port) {
    md_system_t *md = s->md;
    if (md != 0 && (port - 0x00A04000u) < 0x2000u) {
        m68k_t *cpu = s->cpu;
        const uint32_t wait = (md->z80_busreq && !md->z80_reset) ? 1u : 0u;
        snd_sync(s);
        cpu->io_cycles += wait;
        if ((port & 3u) == 0u) {
            int32_t mclk = snd_mclk(md, cpu);
            const int32_t busy_mclk = md->ym_busy_mclk;
            if (mclk < busy_mclk) {
                const int32_t step = (int32_t)(18u + wait) * 7;
                uint32_t spins = 0u;
                do {
                    spins++;
                    mclk += step;
                } while (mclk < busy_mclk);
                nat_spend(cpu, spins * 18u);
                cpu->io_cycles += spins * wait;
            }
        }
        s->cyc = 16u;
        return;
    }
    for (;;) {
        const uint8_t status = snd_dev_r8(s, port);
        s->cyc += 8u;
        if ((status & 0x80u) == 0u) {
            s->cyc += 8u;
            return;
        }
        s->cyc += 10u;
    }
}

static inline void snd_ym_w8(snd_t *s, uint32_t addr, uint8_t v) {
    md_system_t *md = s->md;
    if (md != 0 && (addr - 0x00A04000u) < 0x2000u) {
        m68k_t *cpu = s->cpu;
        snd_sync(s);
        if (md->z80_busreq && !md->z80_reset) cpu->io_cycles += 1u;
        const uint8_t port = (uint8_t)(addr & 3u);
        md->ym_writes++;
        if (md->sound_write != 0) md->sound_write(md->sound_ctx, port, v);
        if ((port & 1u) != 0u) {
            const int32_t now = snd_mclk(md, cpu);
            const int32_t num = now + 41;
            const int32_t q = (num >= 0 && num < 4000000)
                ? (int32_t)(((uint64_t)(uint32_t)num * UINT64_C(102261127)) >> 32)
                : (num / 42);
            md->ym_busy_mclk = (q + 32) * 42;
        }
        return;
    }
    snd_dev_w8(s, addr, v);
}

/*
 * One YM2612 register write as the FM and sample channels make it: the Z80
 * bus requested (snd_bus_hold), the Z80's busy flag ($A01FFD) read
 * (BTST #7, 20 cycles; BEQ, 10 not taken), the YM status on `status` (A4)
 * polled before the register byte to `port` (an instruction of `treg`
 * cycles and five NOPs) and before the value byte to `port` + 1 (`tval`
 * and five NOPs), the bus released (snd_bus_release). False when the Z80
 * was busy: then only the request and the read happened (and the BEQ
 * taken, 8 cycles), and the caller hands over at its retry.
 *
 * The same accesses at the same times as those calls one by one; with the
 * fast MD system it is one function with the state at hand (EXP-0073).
 */
static inline void snd_ym_put_fast(snd_t *s, uint32_t status, uint32_t port, uint8_t v,
                                   uint32_t wait) {
    md_system_t *md = s->md;
    m68k_t *cpu = s->cpu;
    /* TST.B (A4); BMI: the status read, then the spins while busy. */
    snd_sync(s);
    cpu->io_cycles += wait;
    if ((status & 3u) == 0u) {
        int32_t mclk = snd_mclk(md, cpu);
        const int32_t busy_mclk = md->ym_busy_mclk;
        if (mclk < busy_mclk) {
            const int32_t step = (int32_t)(18u + wait) * 7;
            uint32_t spins = 0u;
            do {
                spins++;
                mclk += step;
            } while (mclk < busy_mclk);
            nat_spend(cpu, spins * 18u);
            cpu->io_cycles += spins * wait;
        }
    }
    /* The write, 16 cycles after the poll's start. */
    nat_spend(cpu, 16u);
    s->cyc = 0u;
    cpu->io_cycles += wait;
    md->ym_writes++;
    if (md->sound_write != 0) md->sound_write(md->sound_ctx, (uint8_t)(port & 3u), v);
    if ((port & 1u) != 0u) {
        const int32_t num = snd_mclk(md, cpu) + 41;
        const int32_t q = (num >= 0 && num < 4000000)
            ? (int32_t)(((uint64_t)(uint32_t)num * UINT64_C(102261127)) >> 32)
            : (num / 42);
        md->ym_busy_mclk = (q + 32) * 42;
    }
}

static inline bool snd_ym_pair(snd_t *s, uint32_t status, uint32_t port, uint8_t reg,
                               uint32_t treg, uint8_t val, uint32_t tval) {
    md_system_t *md = s->md;
    if (md != 0 && (status - 0x00A04000u) < 0x2000u && (port - 0x00A04000u) < 0x1FFFu) {
        snd_bus_hold(s);
        /* snd_zram_r8 of $1FFD with the bus held. */
        snd_sync(s);
        const uint32_t wait = md->z80_reset ? 0u : 1u;
        s->cpu->io_cycles += wait;
        md->z80_ram_reads++;
        const uint8_t busy = md->zram[0x1FFDu];
        if ((busy & 0x80u) != 0u) {
            s->cyc = 20u + 8u;
            return false;
        }
        s->cyc = 20u + 10u;
        snd_ym_put_fast(s, status, port, reg, wait);
        s->cyc = treg + 5u * 4u;
        snd_ym_put_fast(s, status, port + 1u, val, wait);
        s->cyc = tval + 5u * 4u;
        snd_bus_release(s);
        return true;
    }
    snd_bus_hold(s);
    const uint8_t busy = snd_zram_r8(s, 0x00A01FFDu);
    s->cyc += 20u;
    if ((busy & 0x80u) != 0u) {
        s->cyc += 8u;
        return false;
    }
    s->cyc += 10u;
    snd_ym_wait(s, status);
    snd_ym_w8(s, port, reg);
    s->cyc += treg + 5u * 4u;
    snd_ym_wait(s, status);
    snd_ym_w8(s, port + 1u, val);
    s->cyc += tval + 5u * 4u;
    snd_bus_release(s);
    return true;
}

static inline void snd_psg_w8(snd_t *s, uint32_t addr, uint8_t v) {
    md_system_t *md = s->md;
    if (md != 0 && addr == SND_PSG && !md->vdp.dma_started) {
        snd_sync(s);
        md->psg_writes++;
        if (md->sound_write != 0) md->sound_write(md->sound_ctx, MD_SOUND_PSG, v);
        return;
    }
    snd_dev_w8(s, addr, v);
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

/* Forced hand-overs for the replay candidate `forced` (sor2.h SOR2_FORCE). */
#ifdef SOR2_FORCE_INTERPRETER
#define SND_FORCE true
#else
#define SND_FORCE false
#endif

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

#endif
