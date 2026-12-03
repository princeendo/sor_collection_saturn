/*
 * The World sound driver's YM2612 register writes (EXP-0027), run natively
 * at a JSR d16(PC) to one of its routines. Each instruction is charged as the
 * translated code charges it: the refresh delay at its start, then any Z80
 * bus wait, which is also when its access happens, then its cost. Callers
 * check aot_ym_ready first, so no step can leave the slice or the region.
 *
 *   0x73298 BUS   request the Z80 bus, wait for it and for the YM2612
 *   0x73206 R1    part I write: register d0, data d1
 *   0x731FA R2    part I or II by bit 2 of 1(a3), register d0 + 1(a3)
 *   0x73286 BUSR1 BUS, R1, release the bus
 *   0x7326E CHKR2 unless bit 0 of (a3): BUS, R2, release the bus
 */
enum { AOT_YM_BUS, AOT_YM_R1, AOT_YM_R2, AOT_YM_BUSR1, AOT_YM_CHKR2 };

typedef struct {
    m68k_t *cpu;
    md_system_t *md;
    uint8_t *wram;
    uint32_t cyc;
    uint32_t rdl;
    uint32_t insns;
} aot_ym_t;

/* Start an instruction: the refresh delay, as AOT_REFRESH. */
static inline void aot_ym_insn(aot_ym_t *k) {
    if (k->cyc >= k->rdl) {
        k->rdl = k->cyc + k->cpu->refresh_period;
        k->cyc += 2u;
    }
    k->insns++;
}

/* A Z80-area access of the current instruction: the wait, then its time. */
static inline int32_t aot_ym_access(aot_ym_t *k) {
    if (k->md->z80_busreq && !k->md->z80_reset) {
        k->cyc += 1u;
    }
    return (int32_t)(uint32_t)(k->cpu->cycles + k->cyc - k->md->cycle_base) * 7 +
           k->md->mclk_base;
}

static inline void aot_ym_set_z(m68k_t *cpu, bool zero) {
    if (zero) cpu->sr |= AOT_SR_Z; else cpu->sr &= (uint16_t)~AOT_SR_Z;
}

static void aot_ym_jsr(aot_ym_t *k, uint32_t ret) {
    aot_ym_insn(k);
    k->cpu->a[7] -= 4u;
    aot_ww32(k->wram, k->cpu->a[7], ret);
    k->cyc += 18u;
}

static void aot_ym_rts(aot_ym_t *k) {
    aot_ym_insn(k);
    k->cpu->a[7] += 4u;
    k->cyc += 16u;
}

static void aot_ym_nops(aot_ym_t *k) {
    for (unsigned i = 0; i < 5u; i++) {
        aot_ym_insn(k);
        k->cyc += 4u;
    }
}

/* The frame master clock of a bus request write (no Z80 wait). */
static inline int32_t aot_ym_busreq_time(const aot_ym_t *k) {
    const uint32_t t = (uint32_t)(k->cpu->cycles + k->cyc);
    return (int32_t)(t - (uint32_t)k->md->cycle_base) * 7 + k->md->mclk_base;
}

/* MOVE.W #imm,$A11100.l (20): request or release the Z80 bus. */
static void aot_ym_busreq(aot_ym_t *k, uint16_t value) {
    aot_ym_insn(k);
    /* The DAC model sees the Z80 wait from the write's time (EXP-0061). */
    md_system_set_busreq_at(k->md, (value & 0x0100u) != 0u, aot_ym_busreq_time(k));
    aot_nz_w(k->cpu, value);
    k->cyc += 20u;
}

/* BTST.B #7,(A2) (12) / BNE.S back (10 taken, 8 not) until the YM2612 is free. */
static void aot_ym_poll(aot_ym_t *k) {
    for (;;) {
        aot_ym_insn(k);
        const bool busy = aot_ym_access(k) < k->md->ym_busy_mclk;
        aot_ym_set_z(k->cpu, !busy);
        k->cyc += 12u;
        aot_ym_insn(k);
        if (!busy) {
            k->cyc += 8u;
            return;
        }
        k->cyc += 10u;
    }
}

/* MOVE.B Dn,d(A2): a YM2612 address (even port) or data (odd port) write. */
static void aot_ym_write(aot_ym_t *k, uint32_t port, uint32_t value, uint32_t cost) {
    aot_ym_insn(k);
    const int32_t now = aot_ym_access(k);
    k->md->ym_writes++;
    if (k->md->sound_write != NULL) {
        /* Report the write at its own time, as the bus would (EXP-0030). */
        k->cpu->io_cycles = k->cyc;
        k->md->sound_write(k->md->sound_ctx, (uint8_t)port, (uint8_t)value);
        k->cpu->io_cycles = 0u;
    }
    if ((port & 1u) != 0u) {
        k->md->ym_busy_mclk = ((now + 42 - 1) / 42 + 32) * 42;
    }
    aot_nz_b(k->cpu, value);
    k->cyc += cost;
}

/* 0x73206 or 0x7323E onwards: LEA $A04000,A2, then address and data writes. */
static void aot_ym_pair(aot_ym_t *k, uint32_t port) {
    aot_ym_insn(k);
    k->cpu->a[2] = 0x00A04000u;
    k->cyc += 12u;
    aot_ym_poll(k);
    aot_ym_write(k, port, k->cpu->d[0] & 0xFFu, port == 0u ? 8u : 12u);
    aot_ym_nops(k);
    aot_ym_poll(k);
    aot_ym_write(k, port + 1u, k->cpu->d[1] & 0xFFu, 12u);
    aot_ym_nops(k);
    aot_ym_rts(k);
}

static void aot_ym_r1(aot_ym_t *k) {
    aot_ym_pair(k, 0u);
}

static void aot_ym_r2(aot_ym_t *k) {
    m68k_t *cpu = k->cpu;
    const uint32_t channel = aot_wr8(k->wram, cpu->a[3] + 1u);
    /* BTST.B #2,1(A3) (16), BNE.S (10 taken, 8 not). */
    aot_ym_insn(k);
    aot_ym_set_z(cpu, (channel & 4u) == 0u);
    k->cyc += 16u;
    aot_ym_insn(k);
    if ((channel & 4u) == 0u) {
        k->cyc += 8u;
        /* ADD.B 1(A3),D0 (12). */
        aot_ym_insn(k);
        AOT_DB(0) = (uint8_t)aot_add_b(cpu, cpu->d[0], channel);
        k->cyc += 12u;
        aot_ym_pair(k, 0u);
        return;
    }
    k->cyc += 10u;
    /* MOVE.B 1(A3),D2 (12), BCLR #2,D2 (12), ADD.B D2,D0 (4). */
    aot_ym_insn(k);
    AOT_DB(2) = (uint8_t)channel;
    aot_nz_b(cpu, channel);
    k->cyc += 12u;
    aot_ym_insn(k);
    aot_ym_set_z(cpu, (cpu->d[2] & 4u) == 0u);
    cpu->d[2] &= ~UINT32_C(4);
    k->cyc += 12u;
    aot_ym_insn(k);
    AOT_DB(0) = (uint8_t)aot_add_b(cpu, cpu->d[0], cpu->d[2] & 0xFFu);
    k->cyc += 4u;
    aot_ym_pair(k, 2u);
}

static void aot_ym_bus(aot_ym_t *k) {
    m68k_t *cpu = k->cpu;
    md_system_t *md = k->md;
    aot_ym_busreq(k, 0x0100u);
    /* BTST.B #0,$A11100.l (20), BNE.S (10 taken, 8 not): the grant. */
    for (;;) {
        aot_ym_insn(k);
        const bool held = md->z80_busreq || md->z80_reset;
        aot_ym_set_z(cpu, held);
        k->cyc += 20u;
        aot_ym_insn(k);
        if (held) {
            k->cyc += 8u;
            break;
        }
        k->cyc += 10u;
    }
    /* BTST.B #7,$A01FFD.l (20), BEQ.S (taken: aot_ym_ready checked it). */
    aot_ym_insn(k);
    (void)aot_ym_access(k);
    md->z80_ram_reads++;
    aot_ym_set_z(cpu, true);
    k->cyc += 20u;
    aot_ym_insn(k);
    k->cyc += 10u;
    /* MOVE.B $A04000.l,D2 (16), BTST #7,D2 (10), BNE.S (10, 8). */
    for (;;) {
        aot_ym_insn(k);
        const uint8_t status = aot_ym_access(k) < md->ym_busy_mclk ? 0x80u : 0x00u;
        AOT_DB(2) = status;
        aot_nz_b(cpu, status);
        k->cyc += 16u;
        aot_ym_insn(k);
        aot_ym_set_z(cpu, status == 0u);
        k->cyc += 10u;
        aot_ym_insn(k);
        if (status == 0u) {
            k->cyc += 8u;
            break;
        }
        k->cyc += 10u;
    }
    aot_ym_rts(k);
}

/* Whether a call to `routine` can run natively from here. */
AOT_HELPER bool aot_ym_ready(const m68k_t *cpu, unsigned routine, uint32_t room) {
    const md_system_t *md = cpu->bus.fast_md;
    if (md == NULL || cpu->refresh_period != 128u || !cpu->irq_on_run_only ||
        aot_io_break(cpu) || room < 3000u || cpu->bus.fast_wram == NULL) {
        return false;
    }
    const uint32_t sp = cpu->a[7];
    if (!AOT_WRAM_OK32(sp - 4u) || !AOT_WRAM_OK32(sp - 8u)) {
        return false;
    }
    if ((routine == AOT_YM_R2 || routine == AOT_YM_CHKR2) &&
        (!AOT_WRAM_OK8(cpu->a[3]) || !AOT_WRAM_OK8(cpu->a[3] + 1u))) {
        return false;
    }
    if (routine != AOT_YM_R1 && routine != AOT_YM_R2 && (md->zram[0x1FFDu] & 0x80u) != 0u) {
        return false;
    }
    return true;
}

/*
 * JSR to `routine` returning to `ret`. Returns the elapsed cycles, refresh
 * deadline and instruction count by value: the caller's counters stay in
 * registers (taking their addresses spills them for the whole region).
 */
typedef struct {
    uint32_t cyc;
    uint32_t rdl;
    uint32_t insns;
} aot_ym_out_t;

AOT_HELPER aot_ym_out_t aot_ym_call(m68k_t *cpu, unsigned routine, uint32_t ret,
                                    uint32_t cyc, uint32_t rdl) {
    aot_ym_t k = { cpu, cpu->bus.fast_md, cpu->bus.fast_wram, cyc, rdl, 0u };
    aot_ym_jsr(&k, ret);
    switch (routine) {
    case AOT_YM_BUS:
        aot_ym_bus(&k);
        break;
    case AOT_YM_R1:
        aot_ym_r1(&k);
        break;
    case AOT_YM_R2:
        aot_ym_r2(&k);
        break;
    case AOT_YM_BUSR1:
        aot_ym_jsr(&k, 0x0007328Au);
        aot_ym_bus(&k);
        aot_ym_jsr(&k, 0x0007328Eu);
        aot_ym_r1(&k);
        aot_ym_busreq(&k, 0x0000u);
        aot_ym_rts(&k);
        break;
    default: {
        /* BTST.B #0,(A3) (12), BNE.S to the RTS (10 taken, 8 not). */
        const bool off = (aot_wr8(k.wram, cpu->a[3]) & 1u) != 0u;
        aot_ym_insn(&k);
        aot_ym_set_z(cpu, !off);
        k.cyc += 12u;
        aot_ym_insn(&k);
        if (!off) {
            k.cyc += 8u;
            aot_ym_jsr(&k, 0x00073278u);
            aot_ym_bus(&k);
            aot_ym_jsr(&k, 0x0007327Cu);
            aot_ym_r2(&k);
            aot_ym_busreq(&k, 0x0000u);
        } else {
            k.cyc += 10u;
        }
        aot_ym_rts(&k);
        break;
    }
    }
    const aot_ym_out_t out = { k.cyc, k.rdl, k.insns };
    return out;
}
