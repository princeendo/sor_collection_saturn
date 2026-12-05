/*
 * src/sor2/render/sor2_vdp_port.c against the host reference VDP
 * (tools/host_ref/mdrt/md_vdp.c): the same synthetic port writes go to
 * both, as the 68000 bus delivers them, and the decoder's events (through
 * the shadow sink, tools/host_ref/mdrt/vdp_port_shadow.h) must leave the
 * same VRAM, CRAM, VSRAM, registers and port state. Directed cases for what
 * SoR2's routes never do (DMA length 0, a source crossing its 128 KiB
 * window, data words to odd VRAM addresses, copies), then random writes,
 * among them stretches of data words (sor2_vdp_port_data_words).
 * Also the area classification with SoR2's registers.
 */
#include <stdio.h>
#include <string.h>

#include "../../tools/host_ref/mdrt/vdp_port_shadow.h"

enum { ROM_SIZE = 0x100000 };

static uint8_t g_rom[ROM_SIZE];
static uint8_t g_wram[0x10000];
static uint8_t g_vram[MD_VRAM_SIZE];
static md_vdp_t g_vdp;
static vdp_shadow_t g_shadow;
static unsigned g_bad;
static bool g_runs; /* the decoder's runs on (sor2_vdp_port_set_runs) */

/* The reference bus's DMA reads (md_bus_dma_read16). */
static uint8_t bus_byte(uint32_t a) {
    a &= 0xFFFFFFu;
    if (a < 0x400000u) return a < ROM_SIZE ? g_rom[a] : 0xFFu;
    if (a >= 0xE00000u) return g_wram[a & 0xFFFFu];
    return 0u;
}

static uint16_t ref_read16(void *ctx, uint32_t addr) {
    (void)ctx;
    addr &= 0xFFFFFEu;
    if (addr >= 0x400000u && addr < 0xE00000u) return 0u;
    return (uint16_t)((bus_byte(addr) << 8) | bus_byte(addr + 1u));
}

const uint8_t *sor2_vdp_port_source(uint32_t m68k_addr, uint32_t len) {
    static uint8_t buf[0x10000];
    if (len > sizeof buf || ((m68k_addr & 0xFFFFu) + len) > 0x10000u) {
        printf("source asked across a 64 KiB block: %06X + %X\n", (unsigned)m68k_addr, (unsigned)len);
        g_bad++;
        len = len > sizeof buf ? (uint32_t)sizeof buf : len;
    }
    for (uint32_t i = 0; i < len; i++) buf[i] = bus_byte(m68k_addr + i);
    return buf;
}

static void reset(void) {
    md_vdp_init(&g_vdp, g_vram, ref_read16, NULL);
    g_vdp.dma_rom = g_rom;
    g_vdp.dma_rom_size = ROM_SIZE;
    g_vdp.dma_wram = g_wram;
    const sor2_vdp_sink_t sink = vdp_shadow_sink(&g_shadow);
    sor2_vdp_port_init(&sink);
    sor2_vdp_port_set_runs(g_runs);
}

/* One word to the reference as md_bus.c delivers it. */
static void ref_word(uint32_t addr, uint16_t v) {
    if ((addr & 0xE700E0u) != 0xC00000u) return;
    if ((addr & 0x1Fu) < 4u) {
        md_vdp_data_write16(&g_vdp, v);
    } else if ((addr & 0x1Fu) < 8u) {
        md_vdp_ctrl_write16(&g_vdp, v);
    }
}

static void both(uint32_t addr, uint32_t v, uint8_t size) {
    if (size == 1u) {
        ref_word(addr, (uint16_t)((v & 0xFFu) << 8 | (v & 0xFFu)));
    } else if (size == 2u) {
        ref_word(addr, (uint16_t)v);
    } else {
        ref_word(addr, (uint16_t)(v >> 16));
        ref_word(addr + 2u, (uint16_t)v);
    }
    sor2_vdp_port_write(addr, v, size);
}

/* `n` data port words, big-endian at `be`, to the reference one at a time
 * and to the decoder as one stretch (sor2_vdp_port_data_words). */
static void data_words(const uint8_t *be, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) ref_word(0xC00000u, (uint16_t)(be[2u * i] << 8 | be[2u * i + 1u]));
    sor2_vdp_port_data_words(be, n);
}

static void ctrl(uint16_t v) { both(0xC00004u, v, 2u); }
static void ctrl32(uint32_t v) { both(0xC00004u, v, 4u); }
static void data(uint16_t v) { both(0xC00000u, v, 2u); }

static void status(void) {
    (void)md_vdp_ctrl_read16(&g_vdp);
    if (sor2_vdp_port_status() != 0x3600u) {
        printf("status not $3600\n");
        g_bad++;
    }
}

static void check(const char *what) {
    sor2_vdp_port_flush();
    const uint32_t diff = vdp_shadow_diff(&g_shadow, &g_vdp);
    const sor2_vdp_port_state_t *ps = sor2_vdp_port_state();
    const bool same = ps->addr == g_vdp.addr && ps->code == g_vdp.code && ps->pending == g_vdp.pending &&
                      ps->fill_pending == g_vdp.dma_fill_pending &&
                      (!ps->pending || ps->latch == g_vdp.cmd_latch);
    if (diff != 0u || !same) {
        if (g_bad < 10u) {
            printf("%s: %u bytes differ, state %s (addr %04X/%04X code %02X/%02X)\n", what, (unsigned)diff,
                   same ? "same" : "differs", ps->addr, g_vdp.addr, ps->code, g_vdp.code);
        }
        g_bad++;
    }
}

/* A command word pair for `code` (CD0-CD5) at `addr`. */
static uint32_t command(uint8_t code, uint16_t addr) {
    return (uint32_t)(((code & 3u) << 14) | (addr & 0x3FFFu)) << 16 | (uint32_t)((code & 0x3Cu) << 2) |
           (addr >> 14);
}

static void dma_regs(uint32_t len, uint32_t src_word_addr, uint8_t mode_bits) {
    ctrl((uint16_t)(0x9300u | (len & 0xFFu)));
    ctrl((uint16_t)(0x9400u | ((len >> 8) & 0xFFu)));
    ctrl((uint16_t)(0x9500u | (src_word_addr & 0xFFu)));
    ctrl((uint16_t)(0x9600u | ((src_word_addr >> 8) & 0xFFu)));
    ctrl((uint16_t)(0x9700u | mode_bits | ((src_word_addr >> 16) & 0x7Fu)));
}

static uint32_t g_seed = 4242u;
static uint32_t next(void) {
    g_seed = g_seed * 1103515245u + 12345u;
    return g_seed >> 8;
}

static void directed(void) {
    reset();
    /* Registers, one and two at a time; a register write with a command
     * pending is the command's second word. */
    ctrl(0x8174u);
    ctrl32(0x8F028C81u);
    ctrl(0x8230u);
    ctrl(0x4000u);
    ctrl(0x8000u);
    check("registers");

    /* Data words: VRAM at 2, 1, $80 and 0 increments; odd addresses; byte
     * and long writes. */
    ctrl32(command(1u, 0x1234u));
    for (unsigned i = 0; i < 40u; i++) data((uint16_t)(0x1111u * i + 7u));
    ctrl(0x8F01u);
    ctrl32(command(1u, 0x2001u));
    for (unsigned i = 0; i < 9u; i++) data((uint16_t)(0xA55Au + i));
    ctrl(0x8F80u);
    ctrl32(command(1u, 0xFF83u));
    for (unsigned i = 0; i < 9u; i++) data((uint16_t)(0x0F0Fu * i));
    ctrl(0x8F00u);
    data(0x7777u);
    ctrl(0x8F02u);
    ctrl32(command(1u, 0x3001u));
    both(0xC00001u, 0x5Au, 1u);
    both(0xC00002u, 0x9ABCDEF0u, 4u);
    both(0xC00010u, 0x12u, 1u); /* the PSG: ignored */
    check("vram data words");

    /* CRAM and VSRAM, past their ends. */
    ctrl32(command(3u, 0x0070u));
    for (unsigned i = 0; i < 20u; i++) data((uint16_t)(0xFFFFu - 0x111u * i));
    ctrl32(command(5u, 0x0044u));
    for (unsigned i = 0; i < 40u; i++) data((uint16_t)(0x0123u * i));
    check("cram and vsram words");

    /* A status read cancels a waiting first word. */
    ctrl(0x4000u);
    status();
    ctrl(0x8F04u);
    check("status read");

    for (unsigned i = 0; i < ROM_SIZE; i++) g_rom[i] = (uint8_t)(next() >> 16);
    for (unsigned i = 0; i < 0x10000u; i++) g_wram[i] = (uint8_t)(next() >> 16);

    /* 68000 to VRAM: work RAM, cartridge, past the cartridge, across the
     * 128 KiB window, to an odd address, at increment 4, and length 0. */
    ctrl(0x8174u);
    ctrl(0x8F02u);
    dma_regs(0x140u, 0xFFEC80u >> 1, 0u);
    ctrl32(command(0x21u, 0xD400u));
    dma_regs(0x300u, 0x08F000u >> 1, 0u);
    ctrl32(command(0x21u, 0x3000u));
    dma_regs(0x40u, (ROM_SIZE - 0x20u) >> 1, 0u);
    ctrl32(command(0x21u, 0x5000u));
    dma_regs(0x100u, 0x09FF80u >> 1, 0u);
    ctrl32(command(0x21u, 0xFFC0u));
    check("dma across the source window and the end of vram");
    dma_regs(0x20u, 0xFFFFE0u >> 1, 0u);
    ctrl32(command(0x21u, 0x6001u));
    ctrl(0x8F04u);
    dma_regs(0x30u, 0xFF0100u >> 1, 0u);
    ctrl32(command(0x21u, 0x7000u));
    ctrl(0x8F02u);
    check("dma to vram");
    dma_regs(0u, 0xFF0000u >> 1, 0u);
    ctrl32(command(0x21u, 0x0000u));
    check("dma of length 0");

    /* 68000 to CRAM and VSRAM, wrapping the index; a read code. */
    dma_regs(0x40u, 0xFFEC00u >> 1, 0u);
    ctrl32(command(0x23u, 0x0000u));
    dma_regs(0x30u, 0x012340u >> 1, 0u);
    ctrl32(command(0x23u, 0x0061u));
    dma_regs(0x28u, 0xFFEBB0u >> 1, 0u);
    ctrl32(command(0x25u, 0x0000u));
    dma_regs(0x30u, 0xFFEBB0u >> 1, 0u);
    ctrl32(command(0x25u, 0x0050u));
    ctrl(0x8F06u);
    dma_regs(0x10u, 0xFF4000u >> 1, 0u);
    ctrl32(command(0x23u, 0x0002u));
    ctrl(0x8F02u);
    dma_regs(0x10u, 0xFF4000u >> 1, 0u);
    ctrl32(command(0x20u, 0x0000u));
    check("dma to cram and vsram");

    /* DMA off in register 1: the command is an ordinary one. */
    ctrl(0x8164u);
    dma_regs(0x10u, 0xFF4000u >> 1, 0u);
    ctrl32(command(0x21u, 0x0100u));
    data(0x4321u);
    ctrl(0x8174u);
    check("dma disabled");

    /* Fills: increment 1 from even and odd addresses, 2, length 0, a
     * control word between command and data word, a CRAM fill. */
    ctrl(0x8F01u);
    dma_regs(0x0DFFu, 0u, 0x80u);
    ctrl32(command(0x21u, 0xD000u));
    data(0x0000u);
    status();
    dma_regs(0x123u, 0u, 0x80u);
    ctrl32(command(0x21u, 0x2345u));
    ctrl(0x8F01u);
    both(0xC00000u, 0xABu, 1u);
    ctrl(0x8F02u);
    dma_regs(0x80u, 0u, 0x80u);
    ctrl32(command(0x21u, 0x4000u));
    data(0x5A00u);
    ctrl(0x8F01u);
    dma_regs(0u, 0u, 0x80u);
    ctrl32(command(0x21u, 0x8000u));
    data(0x3300u);
    ctrl(0x8F02u);
    dma_regs(0x20u, 0u, 0x80u);
    ctrl32(command(0x23u, 0x0010u));
    data(0x0EEEu);
    check("fills");

    /* Copies, overlapping, increments 1 and 2, length 0. */
    ctrl(0x8F01u);
    dma_regs(0x200u, 0x1000u, 0xC0u);
    ctrl32(command(0x30u, 0x1010u));
    ctrl(0x8F02u);
    dma_regs(0x100u, 0x3000u, 0xC0u);
    ctrl32(command(0x30u, 0x9001u));
    ctrl(0x8F01u);
    dma_regs(0u, 0x0000u, 0xC0u);
    ctrl32(command(0x30u, 0x8000u));
    check("copies");
}

/* Random writes, with registers kept mostly sensible so DMAs happen. */
static void random_writes(void) {
    reset();
    for (unsigned i = 0; i < ROM_SIZE; i++) g_rom[i] = (uint8_t)(next() >> 16);
    for (unsigned i = 0; i < 0x10000u; i++) g_wram[i] = (uint8_t)(next() >> 16);
    static const uint8_t incs[] = { 0u, 1u, 2u, 2u, 2u, 4u, 0x40u, 0x80u, 0xFFu };
    static const uint8_t codes[] = { 0x01u, 0x03u, 0x05u, 0x21u, 0x23u, 0x25u, 0x30u, 0x00u, 0x04u, 0x08u, 0x0Bu };
    static const uint32_t srcs[] = { 0xFF0000u, 0xFFEC00u, 0xFFFF00u, 0x000000u, 0x08F000u, 0x0FFFF0u, 0x1FFF80u, 0x500000u };
    char what[48];
    for (unsigned op = 0; op < 60000u; op++) {
        const uint32_t r = next();
        switch (r % 12u) {
            case 0u:
                ctrl((uint16_t)(0x8F00u | incs[next() % sizeof incs]));
                break;
            case 1u:
                ctrl((next() & 7u) != 0u ? 0x8174u : 0x8164u);
                break;
            case 2u: {
                const uint32_t len = (next() & 15u) == 0u ? 0u : next() % 0x400u;
                const uint8_t kind = (uint8_t)(next() % 4u);
                const uint8_t mode = kind == 2u ? 0x80u : kind == 3u ? 0xC0u : 0u;
                const uint32_t src = srcs[next() % (sizeof srcs / sizeof srcs[0])] + (next() & 0x7FEu);
                dma_regs(len, mode >= 0x80u ? next() & 0xFFFFu : src >> 1, mode);
                break;
            }
            case 3u:
            case 4u:
                ctrl32(command(codes[next() % sizeof codes], (uint16_t)next()));
                break;
            case 5u:
                ctrl((uint16_t)next());
                break;
            case 6u:
                status();
                break;
            case 7u:
                both(0xC00000u + (next() & 3u), next() & 0xFFu, 1u);
                break;
            case 8u:
                both(0xC00000u, next() | next() << 24, 4u);
                break;
            case 9u: {
                /* A stretch of words (a tile map row): to an address near the
                 * end of VRAM now and then, so it wraps. */
                uint8_t be[2u * 80u];
                const uint32_t n = 1u + next() % 80u;
                for (uint32_t i = 0; i < 2u * n; i++) be[i] = (uint8_t)(next() >> 4);
                if ((next() & 3u) == 0u) ctrl32(command(0x01u, (uint16_t)(0xFF00u + (next() & 0xFFu))));
                data_words(be, n);
                break;
            }
            default:
                data((uint16_t)next());
                break;
        }
        if ((op & 63u) == 63u || g_vdp.dma_started) {
            g_vdp.dma_started = false;
            snprintf(what, sizeof what, "random op %u", op);
            check(what);
        }
    }
    const sor2_vdp_port_stats_t *st = sor2_vdp_port_stats();
    printf("random: %u VRAM, %u CRAM, %u VSRAM, %u read-code DMAs, %u fills, %u copies\n", st->dma_vram,
           st->dma_cram, st->dma_vsram, st->dma_none, st->fill, st->copy);
}

static void classify(void) {
    uint8_t reg[24] = { 0 };
    /* SoR2 in play: H40, plane A $C000, window $D000, plane B $E000,
     * sprites $D400, line scroll $D800, 64 x 32 planes. */
    reg[2] = 0x30u;
    reg[3] = 0x34u;
    reg[4] = 0x07u;
    reg[5] = 0x6Au;
    reg[12] = 0x81u;
    reg[13] = 0x36u;
    reg[16] = 0x01u;
    static const struct {
        uint8_t r17;
        uint16_t addr;
        sor2_vram_area_t area;
        uint32_t end;
    } cases[] = {
        { 0x00u, 0x0000u, SOR2_VRAM_TILES, 0xC000u },
        { 0x00u, 0x3000u, SOR2_VRAM_TILES, 0xC000u },
        { 0x00u, 0xC000u, SOR2_VRAM_PLANE_A, 0xD000u },
        { 0x00u, 0xD000u, SOR2_VRAM_TILES, 0xD400u },
        { 0x00u, 0xD400u, SOR2_VRAM_SPRITES, 0xD680u },
        { 0x00u, 0xD680u, SOR2_VRAM_TILES, 0xD800u },
        { 0x00u, 0xD800u, SOR2_VRAM_HSCROLL, 0xDC00u },
        { 0x00u, 0xDC00u, SOR2_VRAM_TILES, 0xE000u },
        { 0x00u, 0xE000u, SOR2_VRAM_PLANE_B, 0xF000u },
        { 0x00u, 0xFF80u, SOR2_VRAM_TILES, 0x10000u },
        { 0x82u, 0xD000u, SOR2_VRAM_WINDOW, 0xD400u },
        { 0x82u, 0xD680u, SOR2_VRAM_WINDOW, 0xD800u },
        { 0x82u, 0xDC00u, SOR2_VRAM_WINDOW, 0xE000u },
        { 0x82u, 0xD500u, SOR2_VRAM_SPRITES, 0xD680u },
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        reg[17] = cases[i].r17;
        uint32_t end = 0u;
        const sor2_vram_area_t area = sor2_vdp_port_classify(reg, cases[i].addr, &end);
        if (area != cases[i].area || end != cases[i].end) {
            printf("classify %04X (r17 %02X): area %d end %X, expected %d %X\n", cases[i].addr, cases[i].r17,
                   (int)area, (unsigned)end, (int)cases[i].area, (unsigned)cases[i].end);
            g_bad++;
        }
    }
    /* H32: 64 sprites, register 5's bit 0 counts. */
    reg[12] = 0x00u;
    reg[5] = 0x6Bu;
    uint32_t end = 0u;
    if (sor2_vdp_port_classify(reg, 0xD600u, &end) != SOR2_VRAM_SPRITES || end != 0xD800u) {
        printf("classify H32 sprite table: end %X\n", (unsigned)end);
        g_bad++;
    }
}

int main(void) {
    directed();
    random_writes();
    g_runs = true; /* the same checks with the stores held in runs */
    directed();
    random_writes();
    classify();
    if (g_bad != 0u) {
        printf("%u failures\n", g_bad);
        return 1;
    }
    puts("sor2_vdp_port: decoder matches md_vdp");
    return 0;
}
