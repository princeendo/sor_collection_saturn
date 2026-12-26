/*
 * The lag-free reference (M2.2a, md_system_set_no_lag), on a synthetic
 * cartridge: a main loop whose work takes about two frames of 68000 time
 * before it waits for VBlank the way Streets of Rage 2 does (TST.B $FC10 /
 * BNE back), and a VBlank handler that clears the flag.
 */
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "md_bus.h"

static uint8_t g_wram[MD_WRAM_SIZE];
static uint8_t g_vram[MD_VRAM_SIZE];
static uint8_t g_rom[0x1000];

static void put16(uint32_t a, uint16_t v) {
    g_rom[a] = (uint8_t)(v >> 8);
    g_rom[a + 1u] = (uint8_t)v;
}

static void put32(uint32_t a, uint32_t v) {
    put16(a, (uint16_t)(v >> 16));
    put16(a + 2u, (uint16_t)v);
}

static void build_rom(uint16_t work) {
    memset(g_rom, 0, sizeof(g_rom));
    put32(0x000, 0x00FFFE00u); /* SSP */
    put32(0x004, 0x00000200u); /* reset */
    for (uint32_t v = 2u; v < 64u; v++) put32(v * 4u, 0x0000030Au); /* RTE */
    put32(0x078, 0x00000300u); /* level 6: VBlank */
    static const uint16_t main_loop[] = {
        0x46FC, 0x2000,                         /* 200 move #$2000,sr */
        0x33FC, 0x8164, 0x00C0, 0x0004,         /* 204 VDP reg 1: display, VInt */
        0x5279, 0x00FF, 0x0000,                 /* 20C addq.w #1,$FF0000 (ticks) */
        0x303C, 0x0000,                         /* 212 move.w #work,d0 */
        0x51C8, 0xFFFE,                         /* 216 dbf d0,216 */
        0x11FC, 0x0001, 0xFC10,                 /* 21A move.b #1,$FC10.w */
        0x4A38, 0xFC10,                         /* 220 tst.b $FC10.w */
        0x66FA,                                 /* 224 bne.s 220 */
        0x60E4,                                 /* 226 bra.s 20C */
    };
    for (size_t i = 0; i < sizeof(main_loop) / sizeof(main_loop[0]); i++) {
        put16(0x200u + 2u * (uint32_t)i, main_loop[i]);
    }
    put16(0x214, work);
    static const uint16_t vblank[] = {
        0x4238, 0xFC10,                         /* 300 clr.b $FC10.w */
        0x5279, 0x00FF, 0x0002,                 /* 304 addq.w #1,$FF0002 (VBlanks) */
        0x4E73,                                 /* 30A rte */
    };
    for (size_t i = 0; i < sizeof(vblank) / sizeof(vblank[0]); i++) {
        put16(0x300u + 2u * (uint32_t)i, vblank[i]);
    }
}

/* Logic ticks (loop passes) after `frames` frames. */
static unsigned run(bool lag_free, uint16_t work, unsigned frames, md_system_t *sys) {
    build_rom(work);
    memset(g_wram, 0, sizeof(g_wram));
    memset(g_vram, 0, sizeof(g_vram));
    md_system_init(sys, g_wram, g_vram, g_rom, sizeof(g_rom), false);
    md_system_set_timing(sys, M68K_TIMING_EXACT);
    md_system_set_no_lag(sys, lag_free);
    for (unsigned f = 0; f < frames; f++) md_system_step_frame(sys);
    assert(!sys->cpu.faulted);
    return (unsigned)((g_wram[0] << 8) | g_wram[1]);
}

/* m68k_idle_poll_done at the TST and at its branch, each operand size. */
static void check_poll_done(md_system_t *sys) {
    static const struct { uint16_t tst; bool long_address; uint32_t last; } polls[] = {
        {0x4A38, false, 0xFC10}, {0x4A78, false, 0xFC11}, {0x4AB8, false, 0xFC13},
        {0x4A39, true, 0xFC10},  {0x4A79, true, 0xFC11},  {0x4AB9, true, 0xFC13},
    };
    for (size_t i = 0; i < sizeof(polls) / sizeof(polls[0]); i++) {
        for (unsigned beq = 0; beq < 2u; beq++) {
            build_rom(0x0100u);
            put16(0x220, polls[i].tst);
            uint32_t at = 0x222u;
            if (polls[i].long_address) { put16(at, 0x00FF); at += 2u; }
            put16(at, 0xFC10);
            at += 2u;
            put16(at, (uint16_t)((beq ? 0x6700u : 0x6600u) | ((0x220u - at - 2u) & 0xFFu)));
            memset(g_wram, 0, sizeof(g_wram));
            md_system_init(sys, g_wram, g_vram, g_rom, sizeof(g_rom), false);
            for (unsigned at_byte = 0; at_byte < 3u; at_byte++) {
                /* No byte of the operand set, its last, its first. */
                const unsigned set = at_byte != 0u;
                g_wram[polls[i].last] = (uint8_t)(at_byte == 1u);
                if (at_byte == 2u) g_wram[0xFC10] = 1u;
                g_wram[polls[i].last + 1u] = 1u; /* outside the operand */
                sys->cpu.pc = 0x220u;
                assert(m68k_at_idle_poll(&sys->cpu) && m68k_idle_poll_done(&sys->cpu) == (set == beq));
                sys->cpu.pc = at;
                assert(m68k_at_idle_poll(&sys->cpu) && m68k_idle_poll_done(&sys->cpu) == (set == beq));
            }
            sys->cpu.pc = 0x21Au;
            assert(!m68k_idle_poll_done(&sys->cpu));
        }
    }
}

/*
 * Late ticks (the handler finds the flag clear, as SoR3's $00092E tests it)
 * in 60 frames when every VBlank handler lasts over a frame.
 */
static unsigned late_ticks(const char *code, uint16_t branch, md_system_t *sys) {
    build_rom(0x0100u);
    memcpy(g_rom + 0x180, code, strlen(code));
    static const uint16_t wait[] = {
        0x4EB8, 0x0240,                         /* 21A jsr $240 (set the flag) */
        0x4A38, 0xFC10,                         /* 21E tst.b $FC10.w */
        0x66FA,                                 /* 222 bne.s 21E */
        0x60E6,                                 /* 224 bra.s 20C */
    };
    for (size_t i = 0; i < sizeof(wait) / sizeof(wait[0]); i++) {
        put16(0x21Au + 2u * (uint32_t)i, wait[i]);
    }
    put16(0x222, branch);
    /* The flag is $FF while the main loop waits for BNE, 0 for BEQ. */
    const bool bne = (branch & 0xFF00u) == 0x6600u;
    static const uint16_t set[] = {0x11FC, 0x0000, 0xFC10, 0x4E75}; /* move.b #x,$FC10.w; rts */
    for (size_t i = 0; i < 4u; i++) put16(0x240u + 2u * (uint32_t)i, set[i]);
    put16(0x242, bne ? 1u : 0u);
    static const uint16_t vblank[] = {
        0x4A38, 0xFC10,                         /* 300 tst.b $FC10.w */
        0x6600, 0x0008,                         /* 304 bne.w 30E */
        0x5279, 0x00FF, 0x0004,                 /* 308 addq.w #1,$FF0004 (late) */
        0x11FC, 0x0000, 0xFC10,                 /* 30E move.b #0,$FC10.w */
        0x3E3C, 0x3400,                         /* 314 move.w #$3400,d7 */
        0x51CF, 0xFFFE,                         /* 318 dbf d7,318 (over a frame) */
        0x4E73,                                 /* 31C rte */
    };
    for (size_t i = 0; i < sizeof(vblank) / sizeof(vblank[0]); i++) {
        put16(0x300u + 2u * (uint32_t)i, vblank[i]);
    }
    if (!bne) put16(0x304, 0x6700);
    put16(0x310, bne ? 0u : 1u);
    memset(g_wram, 0, sizeof(g_wram));
    g_wram[0xFC10] = bne ? 1u : 0u;
    memset(g_vram, 0, sizeof(g_vram));
    md_system_init(sys, g_wram, g_vram, g_rom, sizeof(g_rom), false);
    md_system_set_timing(sys, M68K_TIMING_EXACT);
    md_system_set_no_lag(sys, true);
    for (unsigned f = 0; f < 60u; f++) md_system_step_frame(sys);
    assert(!sys->cpu.faulted && sys->no_lag_giveups == 0u);
    return (unsigned)((g_wram[4] << 8) | g_wram[5]);
}

int main(void) {
    md_system_t *sys = calloc(1, sizeof(*sys));
    assert(sys != NULL);

    /* Light work: one pass a frame either way, and no catch-up after boot. */
    const unsigned light = run(false, 0x0100u, 60u, sys);
    const unsigned light_lf = run(true, 0x0100u, 60u, sys);
    assert(light >= 59u && light <= 61u);
    assert(light_lf == light);
    assert(sys->no_lag_catchups <= 1u && sys->no_lag_giveups == 0u);

    /* Heavy work (about two frames): the plain run lags, the lag-free run
     * finishes one pass in each frame with the frame clock held. */
    const unsigned heavy = run(false, 0x6000u, 60u, sys);
    assert(heavy <= 35u);
    const unsigned heavy_lf = run(true, 0x6000u, 60u, sys);
    assert(heavy_lf >= 59u && heavy_lf <= 61u);
    assert(sys->no_lag_catchups >= 55u && sys->no_lag_giveups == 0u);
    /* One VBlank per frame, as the plain run. */
    assert((unsigned)((g_wram[2] << 8) | g_wram[3]) >= 58u);

    /* A loop that never reaches a poll: the catch-up gives up and the
     * clock runs on (bra.s to itself replaces the wait). */
    build_rom(0x0100u);
    put16(0x21A, 0x60FE);
    md_system_init(sys, g_wram, g_vram, g_rom, sizeof(g_rom), false);
    md_system_set_timing(sys, M68K_TIMING_EXACT);
    md_system_set_no_lag(sys, true);
    md_system_step_frame(sys);
    md_system_step_frame(sys);
    assert(sys->no_lag_giveups >= 1u && sys->no_lag_pc == 0x21Au);

    check_poll_done(sys);

    /* A handler longer than a frame: no late tick on SoR3 (both product
     * codes, both branches), and SoR1 and SoR2 keep the plain test. */
    assert(late_ticks(MD_CODE_SOR3, 0x66FA, sys) == 0u);
    assert(late_ticks(MD_CODE_SOR3_JP, 0x66FA, sys) == 0u);
    assert(late_ticks(MD_CODE_SOR3, 0x67FA, sys) == 0u);
    assert(late_ticks(MD_CODE_SOR1, 0x66FA, sys) > 20u);
    assert(late_ticks(MD_CODE_SOR2, 0x66FA, sys) > 20u);

    free(sys);
    return 0;
}
