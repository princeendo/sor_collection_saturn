/*
 * M4.1b: run_mdrt, which also records, for every address of
 * the cartridge, in USED_OUT (little-endian, one entry per byte of 4 MiB each):
 *   u64  the modes ($FFFB00 / 2) in which the instruction there started;
 *   u32  the instruction that last read the byte as data;
 *   u8   1 when DMA read it.
 * USED_POKE="FRAME ADDR WORD ..." (FRAME decimal, the rest hex) writes words to work
 * RAM before a frame: it starts a section or a scene. USED_PAL=1 is a European
 * console. USED_LIFE=1 holds both players' life full. The Z80's answer to the sound
 * driver is always given. The Z80's own reads are not recorded. Built by build.sh.
 * -DUSED_STAGES (M4.1c) records stages in the u64 instead of modes: bit 0 to 7 the stage
 * ($FFFB04) in a section's set-up, play and end (modes $0C, $0E, $20, $22), bit 8 battle,
 * bit 9 the demos, bit 10 any other mode.
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

void mdrt_trace_insn(const m68k_t *cpu);

enum { ROM_MAX = 0x400000u };
static md_system_t *s_sys;
static uint64_t s_modes[ROM_MAX];
static uint32_t s_reader[ROM_MAX];
static uint8_t s_dma[ROM_MAX];
static uint32_t s_pc;

static void used_read(const m68k_t *cpu, uint32_t addr, uint32_t size) {
    (void)cpu;
    for (uint32_t i = 0; i < size && addr + i < ROM_MAX; i++) s_reader[addr + i] = s_pc;
}

static void used_dma(uint32_t src, uint32_t bytes, uint8_t code, uint16_t dst) {
    (void)code;
    (void)dst;
    for (uint32_t i = 0; i < bytes; i++) { /* it steps within a 128 KiB window */
        const uint32_t a = (src & ~0x1FFFFu) | ((src + i) & 0x1FFFFu);
        if (a < ROM_MAX) s_dma[a] = 1u;
    }
}

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (s_sys == NULL || cpu != &s_sys->cpu) return;
    s_pc = cpu->pc & 0xFFFFFFu;
    const unsigned mode = (unsigned)(s_sys->wram[0xFB00u] << 8 | s_sys->wram[0xFB01u]) / 2u;
#ifdef USED_STAGES
    const bool play = mode == 6u || mode == 7u || mode == 16u || mode == 17u;
    const unsigned bit = play                         ? s_sys->wram[0xFB05u] & 7u
                         : mode >= 24u && mode <= 25u ? 8u
                         : mode >= 36u && mode <= 37u ? 9u
                                                      : 10u;
#else
    const unsigned bit = mode < 63u ? mode : 63u;
#endif
    if (s_pc < ROM_MAX) s_modes[s_pc] |= UINT64_C(1) << bit;
}

/* Life is the byte +$6C of the objects $FFDF00 and $FFE000, full at the byte +$6D. Held
 * only in play (mode $0E) and while the player's state is of a living one (below $5A). */
static void used_hold_life(uint8_t *wram) {
    if (wram[0xFB00u] != 0u || wram[0xFB01u] != 0x0Eu) return;
    for (uint32_t obj = 0xDF00u; obj <= 0xE000u; obj += 0x100u) {
        const uint16_t state = (uint16_t)(wram[obj] << 8 | wram[obj + 1u]);
        const uint8_t full = wram[obj + 0x6Du];
        if (state != 0u && state < 0x5Au && wram[obj + 0x6Cu] >= 1u && wram[obj + 0x6Cu] < full)
            wram[obj + 0x6Cu] = full;
    }
}

bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    if (frame == 1u) {
        s_sys = sys;
        mdrt_trace_rom_read = used_read;
        mdrt_trace_dma = used_dma;
        if (getenv("USED_PAL") != NULL) {
            sys->region_reg = 0xE0u;
            sys->vdp.pal_mode = true;
        }
    }
    if (getenv("USED_LIFE") != NULL) used_hold_life(sys->wram);
    /* The Z80's answer (run_mdrt has no Z80): it took the block. Without it the sound driver,
     * which is 68000 code, hands over one block and never the next. $C3 is the first byte of the Z80's program. */
    if (sys->zram[0] == 0xC3u) sys->zram[4] = 0u;
    const char *at = getenv("USED_POKE");
    unsigned when, addr, word;
    int n;
    for (; at != NULL && sscanf(at, "%u %x %x%n", &when, &addr, &word, &n) == 3; at += n) {
        if (when != frame) continue;
        sys->wram[addr & 0xFFFFu] = (uint8_t)(word >> 8);
        sys->wram[(addr + 1u) & 0xFFFFu] = (uint8_t)word;
    }
    return true;
}

bool mdrt_whole_end(md_system_t *sys, unsigned frame) {
    (void)sys;
    (void)frame;
    FILE *out = fopen(getenv("USED_OUT"), "wb");
    const bool ok = out != NULL && fwrite(s_modes, sizeof(s_modes), 1, out) == 1 &&
                    fwrite(s_reader, sizeof(s_reader), 1, out) == 1 && fwrite(s_dma, sizeof(s_dma), 1, out) == 1;
    return out != NULL && fclose(out) == 0 && ok;
}

int main(int argc, char **argv) {
    if (getenv("USED_OUT") == NULL) {
        fputs("USED_OUT is not set\n", stderr);
        return 2;
    }
    return run_mdrt_main(argc, argv);
}
