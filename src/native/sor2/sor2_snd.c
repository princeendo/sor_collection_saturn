/*
 * $040000 and $040004: the sound driver's two per-frame entries, called by
 * the vertical interrupt handler (JSR $40000, JSR $40004 at $000794 and
 * $00079A) (EXP-0049).
 *
 * Both are a BRA to the code ($040060, $040132) that pushes SR, raises the
 * interrupt mask to 7, saves D0-D7/A0-A6 on the stack, runs channel
 * routines on the channel blocks at $FFA014 + $A0 * n with A5 = $FFA000,
 * restores the registers and SR and returns. Both therefore leave every
 * register and the condition codes as they found them; they change driver
 * work RAM ($FFA000-$FFA7FF), the stack below A7, and the sound hardware.
 *
 * $040000, unless bit 0 of $FFA00C is set (then straight to the Z80 part):
 *   - FM: five blocks through $040E46 with A3 = A4 = $A04000 (YM2612 part
 *     1 for D7 = 0-2, then A3 = $A04002, part 2, for D7 = 4-5);
 *   - $FFA514 through $04262E (the sample channel);
 *   - PSG: three blocks through $042030 with A3 = $C00011 and D7.B = $80,
 *     $A0, $C0 (the PSG channel's latch bits);
 *   - the Z80 part: request the Z80 bus, wait for it, and when the byte at
 *     $A01FF6 is zero clear the byte $FFA514+$19; release the bus.
 * $040004: two FM blocks ($FFA5B4, $FFA654) with D7 = $80000001 and
 * $80000002 (bit 31 marks the sound-effect set) and two PSG blocks
 * ($FFA6F4, $FFA794) with D7 = $800000A0 and $800000C0.
 *
 * EXP-0049: the top level in C (stage A), the channel routines as C
 * functions (stages B-D), each called with the registers the original
 * passes. The FM channels leave D0 and D7 in the CPU as the original does:
 * the top level goes on from D7, and an FM channel can read the D0 the
 * previous one (or, for the first, the entry's caller) left.
 *
 * Stack: as the original's: SR at A7 - 6 (A7 at the hook, which pushes no
 * return address), D0-D7/A0-A6 from A7 - 66, and the channel routines run
 * at A7 - 66 so their return addresses and data go where the original's do.
 *
 * Time: the call instruction (JSR abs.l, 20 cycles) is charged by the hook
 * after the routine returns, so at entry the bus time is the JSR's start.
 * The routine passes those 20 cycles to the bus first, so that its device
 * accesses happen at the original's bus time, and returns 20 less
 * (modulo 2^32): the total stays the original's.
 */
#include "../native.h"
#include "sor2.h"
#include "sor2_snd.h"

enum {
    CALL_TIME = 20u,          /* JSR abs.l, the only call to either entry */
    FLAGS = 0x00FFA00Cu,      /* bit 0: driver paused (no channels) */
    Z80_FLAG = 0x00A01FF6u,   /* Z80 RAM byte read with the bus held */
    SAMPLE_BLOCK = 0x00FFA514u,
};

/*
 * The prologue both entries share (BRA, MOVE SR,-(A7), ORI #$0700,SR,
 * MOVEM.L D0-D7/A0-A6,-(A7)): the frame written as the original writes it.
 * Returns false when A7 is not in work RAM (the routine hands itself back).
 */
static bool begin(m68k_t *cpu, snd_t *s, uint32_t regs[15], uint16_t *sr) {
    const uint32_t sp = cpu->a[7];
    if (!nat_in_wram(sp) || nat_wram(cpu) == 0) return false;
    s->cpu = cpu;
    s->ram = nat_wram(cpu);
    *sr = cpu->sr;
    for (unsigned i = 0u; i < 8u; i++) regs[i] = cpu->d[i];
    for (unsigned i = 0u; i < 7u; i++) regs[8u + i] = cpu->a[i];
    nat_ram_w16(s->ram, sp - 6u, *sr);
    for (unsigned i = 0u; i < 15u; i++) nat_ram_w32(s->ram, sp - 66u + 4u * i, regs[i]);
    s->sp = sp - 66u;
    cpu->sr = (uint16_t)(*sr | 0x0700u);
    nat_spend(cpu, CALL_TIME);
    s->cyc = 10u + 14u + 20u + 128u; /* BRA, MOVE SR, ORI, MOVEM */
    return true;
}

/* The epilogue: MOVEM.L (A7)+,D0-D7/A0-A6, MOVE (A7)+,SR. Returns the cycles. */
static uint32_t end(snd_t *s, const uint32_t regs[15], uint16_t sr) {
    m68k_t *cpu = s->cpu;
    for (unsigned i = 0u; i < 8u; i++) cpu->d[i] = regs[i];
    for (unsigned i = 0u; i < 7u; i++) cpu->a[i] = regs[8u + i];
    cpu->a[7] = s->sp + 66u;
    cpu->sr = sr;
    return s->cyc + 132u + 16u - CALL_TIME;
}

/* An FM channel from the top level (LEA block,A6; BSR $040E46). */
static void channel(snd_t *s, uint32_t block) {
    m68k_t *cpu = s->cpu;
    cpu->a[6] = block;
    s->cyc += 12u + 18u;
    snd_fm_channel(s, block, cpu->d[7], cpu->a[3], cpu->a[4]);
}

/* The music's FM channel blocks (YM2612 channels 1-3, then 4-5). */
static const uint32_t FM_BLOCKS[5] = { 0x00FFA014u, 0x00FFA0B4u, 0x00FFA154u, 0x00FFA3D4u, 0x00FFA474u };

uint32_t sor2_040000_sound_frame(m68k_t *cpu) {
    snd_t s;
    uint32_t regs[15];
    uint16_t sr;
    if (!begin(cpu, &s, regs, &sr)) return nat_decline(cpu, 0x040000u);
    cpu->a[5] = SND_BASE;
    const bool paused = (nat_ram_r8(s.ram, FLAGS) & 1u) != 0u;
    s.cyc += 12u + 16u; /* LEA, BTST */
    if (paused) {
        s.cyc += 10u; /* BNE.W taken */
    } else {
        s.cyc += 12u;
        cpu->a[3] = SND_YM;
        cpu->a[4] = SND_YM;
        cpu->d[7] = 0u;
        s.cyc += 12u + 4u + 4u; /* LEA, MOVEA, MOVEQ */
        for (uint32_t n = 0u; n < 5u; n++) {
            if (n == 3u) {
                cpu->a[3] += 2u;
                cpu->d[7] = 4u;
                s.cyc += 8u + 4u; /* ADDQ.L #2,A3; MOVEQ #4,D7 */
            }
            channel(&s, FM_BLOCKS[n]);
            if (cpu->faulted) return 0u;
            if (n != 2u) {
                cpu->d[7] = nat_with_w(cpu->d[7], (uint16_t)(cpu->d[7] + 1u));
                s.cyc += 4u; /* ADDQ.W #1,D7 */
            }
        }
        s.cyc += 12u + 18u; /* LEA, BSR */
        snd_dac_channel(&s, SAMPLE_BLOCK, cpu->d[7], cpu->a[3], cpu->a[4]);
        if (cpu->faulted) return 0u;
        cpu->a[3] = SND_PSG;
        cpu->d[7] = 0u;
        s.cyc += 12u + 4u; /* LEA, MOVEQ */
        uint32_t d7 = 0u;
        for (uint32_t n = 0u; n < 3u; n++) {
            d7 = nat_with_b(d7, (uint8_t)(0x80u + 0x20u * n));
            s.cyc += 8u + 12u + 18u; /* MOVE.B #imm,D7; LEA; BSR */
            snd_psg_channel(&s, 0x00FFA1F4u + 0xA0u * n, d7);
            if (cpu->faulted) return 0u;
        }
    }
    /* The Z80 part: bus request, wait, the flag, release. */
    snd_dev_w16(&s, SND_BUSREQ, 0x0100u);
    s.cyc += 20u;
    for (;;) {
        const uint8_t held = snd_dev_r8(&s, SND_BUSREQ);
        s.cyc += 20u; /* BTST #0 */
        if ((held & 1u) == 0u) {
            s.cyc += 8u;
            break;
        }
        s.cyc += 10u; /* BNE.S back */
    }
    const uint8_t flag = snd_dev_r8(&s, Z80_FLAG);
    s.cyc += 16u; /* TST.B */
    if (flag != 0u) {
        s.cyc += 10u;
    } else {
        s.cyc += 8u + 12u + 16u; /* BNE.S, LEA, SF */
        cpu->a[6] = SAMPLE_BLOCK;
        nat_ram_w8(s.ram, SAMPLE_BLOCK + 0x19u, 0x00u);
    }
    snd_dev_w16(&s, SND_BUSREQ, 0x0000u);
    s.cyc += 20u;
    return end(&s, regs, sr);
}

uint32_t sor2_040004_sound_effects(m68k_t *cpu) {
    snd_t s;
    uint32_t regs[15];
    uint16_t sr;
    if (!begin(cpu, &s, regs, &sr)) return nat_decline(cpu, 0x040004u);
    cpu->a[5] = SND_BASE;
    cpu->a[3] = SND_YM;
    cpu->a[4] = SND_YM;
    cpu->d[7] = 0x80000001u;
    s.cyc += 12u + 12u + 4u + 12u; /* LEA, LEA, MOVEA, MOVE.L */
    channel(&s, 0x00FFA5B4u);
    if (cpu->faulted) return 0u;
    cpu->d[7] = nat_with_w(cpu->d[7], (uint16_t)(cpu->d[7] + 1u));
    s.cyc += 4u;
    channel(&s, 0x00FFA654u);
    if (cpu->faulted) return 0u;
    s.cyc += 12u + 12u + 12u + 18u; /* LEA, MOVE.L, LEA, BSR */
    snd_psg_channel(&s, 0x00FFA6F4u, 0x800000A0u);
    if (cpu->faulted) return 0u;
    s.cyc += 8u + 12u + 18u; /* MOVE.B #$C0,D7; LEA; BSR */
    snd_psg_channel(&s, 0x00FFA794u, 0x800000C0u);
    if (cpu->faulted) return 0u;
    return end(&s, regs, sr);
}
