/* A read that no resident pack holds gets its pack at once (M2.3-demo-halt):
 * sor2_data() through sor2_residency.c, whose reads over frames are still in
 * flight when the read comes. Synthetic packs (tests/unit/test_sor2_residency.py):
 * pack p holds an entry of 1,056 bytes, all p + 1, at (p + 1) << 16 (and one
 * that no test reads), and the core the first word of each, as CORE_US.PAK does
 * for player art. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sor2_game.h"
#include "sor2_residency.h"
#include "sor2_vdp_port.h"

enum { MODE_TITLE = 0x04, MODE_DEMO = 0x08, MODE_GAME = 0x14, MODE_SELECT = 0x18, OUT = 0x36, ART = 1056 };
enum { MAX = SOR2_RES_P_MAX, AXEL, BLAZE, SKATE };

uint8_t g_wram[SOR_GAME_WRAM_SIZE] __attribute__((aligned(4)));
static uint8_t s_file[SOR2_RES_PACKS + 1][8192] __attribute__((aligned(4)));
static uint32_t s_size[SOR2_RES_PACKS + 1];
static uint8_t s_region[508u * 1024u], s_area[2][160u * 1024u];
static struct { bool on; unsigned pack; void *dst; } s_req;
static unsigned s_faults;

const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    static const uint8_t zeros[ART];
    printf("no pack $%06X, %u bytes\n", (unsigned)addr, (unsigned)len);
    s_faults++;
    return zeros;
}

bool sor2_res_platform_read(unsigned pack, void *dst, uint32_t size) {
    memcpy(dst, s_file[pack], size);
    return true;
}
void sor2_res_platform_sync(void) {}
bool sor2_res_platform_request(unsigned pack, void *dst, uint32_t size) {
    (void)size;
    s_req.on = true;
    s_req.pack = pack;
    s_req.dst = dst;
    return true;
}
int sor2_res_platform_poll(void) { return 1; } /* never done by itself */
bool sor2_res_platform_wait(void) {
    s_req.on = false;
    return sor2_res_platform_read(s_req.pack, s_req.dst, s_size[s_req.pack]);
}
void sor2_res_platform_cancel(void) { s_req.on = false; }

const uint8_t *sor2_vdp_port_source(uint32_t addr, uint32_t len) { return sor2_data(addr, len); }

static void no_regs(void *ctx, uint8_t reg, uint8_t value) { (void)ctx, (void)reg, (void)value; }

static void state(unsigned mode, unsigned section, unsigned kind1, unsigned state1, unsigned kind2, unsigned state2) {
    sor2_w16(0xFFFC02u, (uint16_t)mode);
    sor2_w16(0xFFFC44u, (uint16_t)section);
    sor2_w16(0xFFEF0Cu, (uint16_t)kind1);
    sor2_w16(0xFFEF00u, (uint16_t)state1);
    sor2_w16(0xFFF00Cu, (uint16_t)kind2);
    sor2_w16(0xFFF000u, (uint16_t)state2);
}

/* The handler's DMA of a player's tiles: the whole block, not its first word. */
static void art(unsigned pack, const char *what) {
    const uint8_t *const p = sor2_data((pack + 1u) << 16, ART);
    if (p[0] != pack + 1u || p[ART - 1] != pack + 1u) {
        printf("%s: not pack %u's bytes\n", what, pack);
        s_faults++;
    }
}

static void boot(void) {
    memset(g_wram, 0, sizeof(g_wram)); /* a black palette: the picture is dark */
    s_req.on = false;
    sor2_res_init(s_size, s_region, s_area[0], s_area[1]);
    sor2_close_packs();
    (void)sor2_res_update();
}

/* The demo as the frames have it: its mode with the players cleared, the
 * update, then its set-up (Axel; player 2's kind stays 0, Max, and is out of the
 * game) and in the same frame the handler's DMA, before the next update. */
static void demo(const char *what) {
    state(MODE_TITLE, 0, 0, 0, 0, 0);
    (void)sor2_res_update();
    state(MODE_DEMO, 0, 0, 0, 0, 0);
    (void)sor2_res_update();
    state(MODE_DEMO, 0, 2, 0x32, 0, 0);
    art(AXEL, what);
    (void)sor2_res_update();
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    for (unsigned p = 0; p <= SOR2_RES_PACKS; p++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", argv[1], p < SOR2_RES_PACKS ? g_sor2_res_names[p] : "CORE_US.PAK");
        FILE *const f = fopen(path, "rb");
        if (f == NULL) return 2;
        s_size[p] = (uint32_t)fread(s_file[p], 1, sizeof(s_file[p]), f);
        (void)fclose(f);
    }
    if (sor2_open_core(s_file[SOR2_RES_PACKS], s_size[SOR2_RES_PACKS]) != SAT_SPAK_OK) return 2;

    sor2_vdp_port_init(&(sor2_vdp_sink_t){.regs = no_regs});
    boot();
    demo("the demo after power on");
    demo("the second demo");
    /* After a game (one player or two) with any characters. */
    for (unsigned k = 0; k < 32u; k++) {
        const unsigned k1 = k & 3u, k2 = k >> 2 & 3u, state2 = k >= 16u ? OUT : 0u;
        char what[64];
        snprintf(what, sizeof(what), "the demo after characters %u and %u%s", k1, k2, state2 ? " (one player)" : "");
        boot();
        state(MODE_SELECT, 0, 0, 0, 0, 0);
        (void)sor2_res_update();
        state(MODE_GAME, 0, 2u * k1, 0, 2u * k2, state2);
        (void)sor2_res_update();
        art(MAX + k1, "the game");
        demo(what);
    }
    /* Player 2 joins as Max on a lit screen, first while the next section's
     * objects are read, then with nothing but his own pack being read. */
    for (unsigned i = 0; i < 2u; i++) {
        const unsigned section = i == 0u ? 6u : 0u;
        boot();
        state(MODE_SELECT, 0, 0, 0, 0, 0);
        (void)sor2_res_update();
        state(MODE_GAME, 0, 2, 0, 4, OUT);
        (void)sor2_res_update();
        sor2_w16(0xFFEC00u, 0x0EEEu);
        sor2_vdp_port_write(0xC00004u, 0x8144u, 2u); /* the display on */
        state(MODE_GAME, section, 2, 0, 4, OUT);
        (void)sor2_res_update();
        if (s_req.on != (section != 0u) || (s_req.on && s_req.pack != SOR2_RES_OBJ1 + 1u)) return 2;
        state(MODE_GAME, section, 2, 0, 0, 0);
        (void)sor2_res_update();
        if (!s_req.on || (section == 0u && s_req.pack != MAX)) return 2;
        art(MAX, "a join in play");
        if (section != 0u) art(SOR2_RES_OBJ1 + 1u, "the objects");
    }

    if (sor2_res_stats()->failures != 0u) s_faults++;
    if (s_faults == 0u) printf("sor2_residency OK\n");
    return s_faults != 0u;
}
