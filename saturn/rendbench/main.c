/*
 * RENDBENCH (M2.2b): SoR2's Saturn renderer (src/sor2/render/sor2_rnd.c)
 * on recorded frames of the game's VDP port traffic (rendbench.h). No
 * 68000 code, no Genesis VDP: the recorded port writes go through the port
 * decoder (sor2_vdp_port.c) to the renderer, which drives VDP1 and VDP2.
 *
 * The disc holds checkpoints C<k>A.BIN (frame F - 1) and C<k>B.BIN (frame
 * F), k = 0, 1, ... For each, in order:
 *   1. GAP frames of black (display off), while the files load;
 *   2. F - 1's start state into the renderer (the decoder's port state
 *      through its own ports, then VRAM, CRAM and VSRAM as events), three
 *      frames built and shown so both map copies and both VDP1 stores hold
 *      it; then F - 1's port writes replayed, built and shown;
 *   3. F's port writes replayed and built, timed with the cache purged
 *      first and interrupts masked (free-running timer at clock/8: a tick
 *      is 8 SH-2 cycles), then shown and held for HOLD frames;
 *   4. F's port writes again from F's start state through the decoder
 *      alone (a sink that does nothing), timed the same way.
 * Results go to g_out (magic "RNDBENCH", big-endian words), which
 * tools/saturn/rendbench_result.py reads from Mednafen's save state
 * (-autosave 1). The picture of each checkpoint is the last frame before
 * the next black gap of a capture.
 */
#include <yaul.h>

#include <string.h>

#include "rendbench.h"
#include "rendbench_replay.h"
#include "sat_pak.h"
#include "sat_video.h"
#include "sor2_rnd.h"

enum {
    MAX_CP = 12,
    HOLD = 75,
    GAP = 20,
    LOW_WRAM = 0x00200000,
    FTCSR_OVF = 0x02,
    FTCSR_CCLRA = 0x01,
};

typedef struct {
    uint32_t frame;
    uint32_t flags;        /* RB_OK_* */
    uint32_t replay_ticks; /* F's writes: decoder and renderer events */
    uint32_t build_ticks;  /* sor2_rnd_build after them */
    uint32_t decoder_ticks;/* F's writes through the decoder alone */
    uint32_t commit_ticks; /* the VBlank's queued writes (sat_video) */
    uint32_t cost;         /* sor2_rnd_stats: this frame's words */
    uint32_t tiles, tiles_v1, map_cells, colors, sprite_cmds, queued_bytes, direct_bytes, event_bytes;
    uint32_t v1_waits, unsupported, map_rebuilds;
} cp_result_t;

enum {
    RB_OK_PORT = 1u,      /* the decoder's start state restored exactly */
    RB_OK_PREV = 2u,      /* F - 1's records replayed whole */
    RB_OK_CHAIN = 4u,     /* F's start state is F - 1's end state */
    RB_OK_REPLAY = 8u,    /* F's records replayed whole */
    RB_OK_TIMER = 16u,    /* no timer overflow */
    RB_OK_DECODER = 32u,  /* the decoder-only pass replayed whole */
};

static struct {
    uint32_t magic[2];
    uint32_t version;
    uint32_t count;
    uint32_t done;
    uint32_t mutant;
    uint32_t pad[2];
    cp_result_t cp[MAX_CP];
} g_out __attribute__((aligned(16)));

static uint8_t *const g_prev = (uint8_t *)LOW_WRAM;
static uint8_t *const g_file = (uint8_t *)(LOW_WRAM + RB_MAX_FILE);

static void frames(uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        sor2_rnd_build();
        sor2_rnd_commit();
    }
}

static bool load(const char *name, uint8_t *dst) {
    sat_pak_loc_t loc;
    if (!sat_pak_find(name, &loc) || loc.size == 0u || sat_pak_sector_round(loc.size) > RB_MAX_FILE) {
        return false;
    }
    if (!sat_pak_read(loc.fad, loc.size, dst)) return false;
    return rb_be32(dst) == RB_MAGIC && rb_be32(dst + 4u * RB_H_FILE_SIZE) == loc.size;
}

static void timer_start(void) {
    cpu_frt_count_set(0);
    MEMORY_WRITE_AND(8, CPU(FTCSR), (uint8_t)~(FTCSR_OVF | FTCSR_CCLRA));
}

static uint32_t timer_read(bool *ovf) {
    const uint32_t t = cpu_frt_count_get();
    *ovf |= (MEMORY_READ(8, CPU(FTCSR)) & FTCSR_OVF) != 0u;
    return t;
}

static void ev_none_regs(void *c, uint8_t r, uint8_t v) { (void)c; (void)r; (void)v; }
static void ev_none_vram(void *c, uint16_t d, const uint8_t *b, uint32_t n) { (void)c; (void)d; (void)b; (void)n; }
static void ev_none_words(void *c, uint8_t i, const uint8_t *w, uint32_t n) { (void)c; (void)i; (void)w; (void)n; }
static void ev_none_fill(void *c, uint16_t d, uint8_t b, uint32_t n, uint8_t i) { (void)c; (void)d; (void)b; (void)n; (void)i; }
static void ev_none_copy(void *c, uint16_t d, uint16_t s, uint32_t n, uint8_t i) { (void)c; (void)d; (void)s; (void)n; (void)i; }
static const sor2_vdp_sink_t k_none = { ev_none_regs, ev_none_vram, ev_none_words, ev_none_words,
                                        ev_none_fill, ev_none_copy, NULL };

static void checkpoint(uint32_t k) {
    cp_result_t *const r = &g_out.cp[k];
    const sor2_vdp_sink_t *const sink = sor2_rnd_sink();
    bool ovf = false;

    /* F - 1: its start state, settled, then its own writes. */
    sor2_rnd_reset();
    if (rb_restore_port(g_prev, sink)) r->flags |= RB_OK_PORT;
    sink->vram(sink->ctx, 0u, g_prev + RB_VRAM_OFF, 0x10000u);
    sink->cram(sink->ctx, 0u, g_prev + RB_CRAM_OFF, 64u);
    sink->vsram(sink->ctx, 0u, g_prev + RB_VSRAM_OFF, 40u);
    frames(3u);
    if (rb_replay_frame(g_prev)) r->flags |= RB_OK_PREV;
    frames(1u);
    if (rb_be32(g_file + 4u * RB_H_START_HASH) == rb_be32(g_prev + 4u * RB_H_END_HASH)) r->flags |= RB_OK_CHAIN;

    /* F, timed. */
    const sor2_rnd_stats_t before = *sor2_rnd_stats();
    const uint8_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    cpu_cache_purge();
    timer_start();
    const bool replay_ok = rb_replay_frame(g_file);
    r->replay_ticks = timer_read(&ovf);
    cpu_cache_purge();
    timer_start();
    sor2_rnd_build();
    r->build_ticks = timer_read(&ovf);
    cpu_intc_mask_set(mask);
    sor2_rnd_commit();
    r->commit_ticks = sat_video_stats()->commit_ticks;
    if (replay_ok) r->flags |= RB_OK_REPLAY;
    const sor2_rnd_stats_t *const st = sor2_rnd_stats();
    r->frame = rb_be32(g_file + 4u * RB_H_FRAME);
    r->cost = st->cost;
    r->tiles = st->tiles - before.tiles;
    r->tiles_v1 = st->tiles_v1 - before.tiles_v1;
    r->map_cells = st->map_cells - before.map_cells;
    r->colors = st->colors - before.colors;
    r->sprite_cmds = st->sprite_cmds;
    r->queued_bytes = st->queued_bytes - before.queued_bytes;
    r->direct_bytes = st->direct_bytes - before.direct_bytes;
    r->event_bytes = st->event_bytes - before.event_bytes;
    r->v1_waits = st->v1_waits - before.v1_waits;
    r->unsupported = st->unsupported - before.unsupported;
    r->map_rebuilds = st->map_rebuilds - before.map_rebuilds;

    frames(HOLD);

    /* The decoder alone on F's writes, from F's start state. */
    (void)rb_restore_port(g_file, &k_none);
    cpu_intc_mask_set(15);
    cpu_cache_purge();
    timer_start();
    const bool dec_ok = rb_replay_frame(g_file);
    r->decoder_ticks = timer_read(&ovf);
    cpu_intc_mask_set(mask);
    if (dec_ok) r->flags |= RB_OK_DECODER;
    if (!ovf) r->flags |= RB_OK_TIMER;
}

static void black(uint32_t n) {
    sor2_rnd_reset();
    frames(n);
}

void user_init(void) {
    cd_block_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_8);
}

int main(void) {
    g_out.magic[0] = 0x524E4442u; /* "RNDB" */
    g_out.magic[1] = 0x454E4348u; /* "ENCH" */
    g_out.version = 1u;
#ifdef SOR2_RND_MUTANT
    g_out.mutant = SOR2_RND_MUTANT;
#endif
    sat_video_init();
    sor2_rnd_init();
    black(GAP);
    const bool pak = sat_pak_init();
    for (uint32_t k = 0; pak && k < MAX_CP; k++) {
        char a[] = "C0A.BIN", b[] = "C0B.BIN";
        a[1] = b[1] = (char)('0' + k);
        if (k >= 10u) a[1] = b[1] = (char)('A' + k - 10u);
        if (!load(a, g_prev) || !load(b, g_file)) break;
        checkpoint(k);
        g_out.count = k + 1u;
#ifdef RB_KEEP_LAST
        /* Debugging: the last checkpoint stays on screen and in VRAM. */
        char c[] = "C0A.BIN";
        c[1] = (char)(k + 1u >= 10u ? 'A' + k + 1u - 10u : '0' + k + 1u);
        sat_pak_loc_t loc;
        if (!sat_pak_find(c, &loc)) break;
#endif
        black(GAP);
    }
    g_out.done = 0x444F4E45u; /* "DONE" */
    for (;;) frames(1u);
}
