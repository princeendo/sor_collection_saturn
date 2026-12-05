/*
 * SOR2.BIN, the M2.2b slice: SoR2's lifted game logic (src/sor2/game) on
 * the Saturn, with no 68000 code. Boot, the packs, and the frame scheduler.
 *
 * Boot: the §3.1 handoff (LAUNCHER.BIN starts it), Backup RAM before video,
 * the packs into their §3.2 regions (CORE_US.PAK into g_core_pak; P_AXEL
 * and P_BLAZE into the player slots; MENU, COMMON and STG1 into the stage
 * region; all read before the first stream, the CD being shared), then the
 * full sound reset into Streamed mode with SFX.PAK's bank, the decoder with
 * the renderer's sink, and the logic fiber at reset.
 *
 * Frame scheduler (one Saturn frame, 3,507 FRT/128 ticks):
 *
 *   VBlank-in V(n)    sat_video_commit returns: frame n-1's VDP1 list and
 *                     VDP2 writes have been latched; t0
 *   logic             resume the fiber; it runs the game until its frame
 *                     wait (sor2_wait_vblank, the original's poll of
 *                     $FFFC10 at $001A4E or $001A6C) and yields; t1
 *   pads              wait until the INTBACK issued at this frame's
 *                     VBlank-out has finished (PAD_READY_TICKS after V(n)),
 *                     then sat_pad_poll: the newest SMPC pad data
 *   VBlank handler    sor2_vblank_interrupt() ($00049A): reads the pads
 *                     into $FFFC08-$FFFC0B through the I/O shim, sends the
 *                     tables the logic just built (sprites, tiles, colours,
 *                     the mode's VBlank work) through the VDP decoder to the
 *                     renderer's sink, clears $FFFC10, steps $FFFC11
 *   sound             the frame's music request starts its stream;
 *                     sat_audio_update moves at most 2 sectors; t2
 *   render            sor2_render_frame(): the VDP1 list and VDP2 queue
 *                     from the sink's events; t3
 *   commit            sat_video_commit: waits for V(n+1), latches them
 *
 * Why this is the Genesis order with lag-free logic: on the Genesis the
 * logic sets $FFFC10 = 3 (or 2) and $FFFC4B = 0, then polls; the VBlank
 * interrupt runs $00049A, which (with $FFFC4B clear) reads the pads, DMAs
 * what the logic built and clears $FFFC10 (bit 1 at once, bit 0 after the
 * sprite DMA), so the poll ends and the next frame's logic starts with
 * those pads. The handler and the polling logic touch nothing in between,
 * so running the handler as soon as the logic waits gives the same work
 * RAM and the same port writes as running it at the VBlank line. The
 * lag-free reference (M2.2a, run_mdrt --lag-free) is exactly this: the
 * VBlank comes only once the 68000 is in its poll. Frame n's logic uses
 * the pads the handler read before it and is on screen after V(n+1), as on
 * the Genesis (pad read at VBlank, logic, DMA at the next VBlank). No
 * output queue: one frame in flight, committed at the first VBlank. The
 * one difference is the pad sample's age: SMPC data come from the INTBACK
 * issued at VBlank-out (rule 6), about 2.4 ms after V(n), where the
 * Genesis reads its pads at the VBlank line itself (rule 3's timeline
 * records it).
 *
 * The logic starts at the lifted reset ($000208) and main loop when they
 * are linked (sor2_reset, sor2_main_loop: weak references); until then a
 * placeholder does what $000300-$000494 do with the lifted routines and
 * dispatches the lifted mode handlers through the table at $00118C.
 */
#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"
#include "sat_audio.h"
#include "sat_bup.h"
#include "sat_diag.h"
#include "sat_exec.h"
#include "sat_hw.h"
#include "sat_pad.h"
#include "sat_pak.h"
#include "sat_video.h"
#include "sor_fiber.h"
#include "sor_game_mem.h"
#include "sor2_game.h"
#include "sor2_sat.h"
#include "sor2_vdp_port.h"

enum {
    FRAME_TICKS = 3507,      /* FRT/128 ticks a frame (NTSC 320x224) */
    STATUS_EVERY = 32,       /* null sink: frames between status screens */
    PAD_READY_TICKS = 1169,  /* a third of a frame after VBlank-in: past VBlank-out (~520) and its INTBACK */
    P1_ADDR = 0x00200000,    /* §3.2 Low WRAM */
    P2_ADDR = 0x00228000,
    PLAYER_SIZE = 0x28000,
};

#define SFX_PAK "SOR2/SFX.PAK"

static sat_hw_info_t s_hw;
static sor_fiber_t s_fiber;
static volatile bool s_in_fiber;

/* Why the game stopped, for the halt screen. */
static struct {
    sor2_sat_stop_t why;
    uint32_t addr;
    uint32_t len;
} s_stop;

/*
 * Frame times in FRT/128 ticks. "game" is the logic plus the VBlank work
 * (handler, sound): the frame's cost before rendering. "busy" adds the
 * render hook; with the null sink that is the status text, which is only
 * drawn every STATUS_EVERY frames.
 */
typedef struct {
    uint32_t frames;     /* frames the scheduler ran */
    uint32_t waits;      /* sor2_wait_vblank calls */
    uint32_t late;       /* commits that missed their VBlank */
    uint32_t late_text;  /* of which on a frame that drew the status text */
    uint16_t logic, vblank, render, game; /* the last frame's */
    uint16_t game_max, busy_max;
    uint32_t game_max_frame;
    uint32_t game_sum;
    uint32_t over[4];    /* frames whose game time was < 50%, < 80%, < 100%, >= 100% of a frame */
} times_t;
static times_t s_t;
static volatile uint32_t s_frame_counter; /* for sat_exec */

/* --- the null sink: counts the decoder's events until the renderer lands --- */

typedef struct {
    uint32_t regs, vram_bytes, cram_words, vsram_words, fills, copies;
} sink_counts_t;
static sink_counts_t s_sink_counts;

static void count_regs(void *ctx, uint8_t reg, uint8_t value) {
    (void)reg;
    (void)value;
    ((sink_counts_t *)ctx)->regs++;
}
static void count_vram(void *ctx, uint16_t dest, const uint8_t *bytes, uint32_t len) {
    (void)dest;
    (void)bytes;
    ((sink_counts_t *)ctx)->vram_bytes += len;
}
static void count_cram(void *ctx, uint8_t index, const uint8_t *words, uint32_t n) {
    (void)index;
    (void)words;
    ((sink_counts_t *)ctx)->cram_words += n;
}
static void count_vsram(void *ctx, uint8_t index, const uint8_t *words, uint32_t n) {
    (void)index;
    (void)words;
    ((sink_counts_t *)ctx)->vsram_words += n;
}
static void count_fill(void *ctx, uint16_t dest, uint8_t byte, uint32_t len, uint8_t inc) {
    (void)dest;
    (void)byte;
    (void)len;
    (void)inc;
    ((sink_counts_t *)ctx)->fills++;
}
static void count_copy(void *ctx, uint16_t dest, uint16_t src, uint32_t len, uint8_t inc) {
    (void)dest;
    (void)src;
    (void)len;
    (void)inc;
    ((sink_counts_t *)ctx)->copies++;
}

static const sor2_vdp_sink_t k_null_sink = {
    count_regs, count_vram, count_cram, count_vsram, count_fill, count_copy, &s_sink_counts,
};

/* --- renderer hooks: weak defaults (sor2_sat.h) --- */

__attribute__((weak)) void sor2_render_init(void) {}

__attribute__((weak)) const sor2_vdp_sink_t *sor2_render_sink(void) { return &k_null_sink; }

static void status_screen(void);

static bool s_text_frame;

__attribute__((weak)) void sor2_render_frame(void) {
    s_text_frame = s_t.frames % STATUS_EVERY == 0u;
    if (s_text_frame) status_screen();
}

/* --- the logic's start: the lifted reset and main loop, or the placeholder --- */

extern void sor2_reset(void) __attribute__((weak));
extern void sor2_main_loop(void) __attribute__((weak));

enum {
    MODE_REQUEST = 0xFFFFFC00u, /* word: the next mode, $FFFF none */
    MODE = 0xFFFFFC02u,         /* word: the mode; & $7C indexes MODE_TABLE */
    MODE_TABLE = 0x00118Cu,     /* longs: the modes' main-loop handlers */
};

/*
 * $000300-$000468 without the parts the Saturn has no use for: the boot
 * block before it ($000208: TMSS, the Z80's program, PSG silence, VDP
 * registers and VRAM, CRAM and VSRAM cleared; work RAM cleared, which main
 * does) and the cartridge checksum ($00031E-$00035E).
 */
static void placeholder_reset(void) {
    while ((sor2_dev_read(0xC00004u, 2u) & 0x0002u) != 0u) {
    }
    sor2_vdp_init_regs(); /* $0015F4 */
    sor2_clear_screen();  /* $00164C */
    if ((sor2_dev_read(0xA1000Du, 1u) & 0x40u) == 0u) {
        /* A cold start ($00040E-$00044C): settings, then the table at $000360. */
        sor2_w16(0xFFFFFD04u, 4u);
        sor2_w16(0xFFFFFD06u, 2u);
        sor2_w16(0xFFFFFD08u, 0u);
        sor2_w16(0xFFFFFD0Au, 0u);
        sor2_w16(0xFFFFFD0Cu, 0u);
        sor2_w16(0xFFFFFD0Eu, 0u);
        sor2_w16(0xFFFFFD28u, 0u);
        sor2_w16(0xFFFFFD12u, 0u);
        sor2_w8(0xFFFFFD14u, 0u);
        sor2_w8(0xFFFFFD11u, 0u);
        const uint8_t *const table = sor2_data(0x000360u, 40u * 4u);
        for (uint32_t i = 0; i < 40u * 4u; i++) sor2_w8(0xFFFFFD30u + i, table[i]);
    }
    for (uint32_t a = 0xFFE7B0u; a < 0xFFFD00u; a += 4u) sor2_w32(a, 0u); /* $00044E */
    sor2_init_io_ports();          /* $001998 */
    sor2_sound_driver(0x04000Cu);  /* the driver's start */
}

/* $00046A-$000492: take a requested mode, then its handler, forever. */
static void placeholder_main_loop(void) {
    for (;;) {
        const uint16_t request = sor2_r16(MODE_REQUEST);
        if (request != 0xFFFFu) {
            sor2_w16(MODE_REQUEST, 0xFFFFu);
            sor2_w16(MODE, request);
        }
        const uint32_t handler = sor2_be32(sor2_data(MODE_TABLE + (sor2_r16(MODE) & 0x7Cu), 4u));
        switch (handler) {
        case 0x00574Cu: sor2_logo_screen(); break;
        case 0x005A42u: sor2_title_screen(); break;
        case 0x0069BEu: sor2_select_screen(); break;
        case 0x022F34u: sor2_intro_frame(); break;
        default: sor2_outside_slice(handler); break;
        }
    }
}

static void game_logic(void *arg) {
    (void)arg;
    if (sor2_reset != NULL) {
        sor2_reset();
    } else {
        placeholder_reset();
    }
    if (sor2_main_loop != NULL) {
        sor2_main_loop();
    } else {
        placeholder_main_loop();
    }
}

/* --- the platform boundary --- */

/*
 * The original's poll (TST.B $FFFC10; BNE at $001A4E and $001A6C): yield a
 * frame at a time until the VBlank handler has cleared $FFFC10. The handler
 * leaves it set only when it skips its work ($FFFC4B still set); the
 * Genesis then waits another frame too.
 */
void sor2_wait_vblank(void) {
    s_t.waits++;
    do {
        sor_yield_frame();
    } while (sor2_r8(0xFFFFFC10u) != 0u);
}

void sor2_outside_slice(uint32_t pc) { sor2_sat_stop(SOR2_SAT_OUTSIDE_SLICE, pc, 0u); }

static __attribute__((noreturn)) void halt_loop(void);

void sor2_sat_stop(sor2_sat_stop_t why, uint32_t addr, uint32_t len) {
    if (s_stop.why == SOR2_SAT_RUNNING) {
        s_stop.why = why;
        s_stop.addr = addr;
        s_stop.len = len;
    }
    if (s_in_fiber) {
        for (;;) sor_yield_frame(); /* the scheduler shows the halt screen */
    }
    halt_loop();
}

/* --- screens --- */

static uint32_t pct(uint32_t ticks) { return (ticks * 100u + FRAME_TICKS / 2u) / FRAME_TICKS; }

static void print_state(void) {
    const sor2_vdp_port_stats_t *const v = sor2_vdp_port_stats();
    const sor2_sat_sound_stats_t *const snd = sor2_sat_sound_stats();
    const sor2_sat_io_stats_t *const io = sor2_sat_io_stats();
    sat_video_text_printf("  frame %lu  waits %lu  mode %04X\n", (unsigned long)s_t.frames,
                          (unsigned long)s_t.waits, (unsigned)sor2_r16(MODE));
    sat_video_text_printf("  ticks logic %u vbl %u rnd %u\n", s_t.logic, s_t.vblank, s_t.render);
    sat_video_text_printf("  game %u%% max %u%% @%lu avg %lu%%\n", (unsigned)pct(s_t.game),
                          (unsigned)pct(s_t.game_max), (unsigned long)s_t.game_max_frame,
                          (unsigned long)(s_t.frames ? pct(s_t.game_sum / s_t.frames) : 0u));
    sat_video_text_printf("  <50 %lu <80 %lu <100 %lu over %lu\n", (unsigned long)s_t.over[0],
                          (unsigned long)s_t.over[1], (unsigned long)s_t.over[2], (unsigned long)s_t.over[3]);
    sat_video_text_printf("  late %lu (text %lu)  busy max %u%%\n", (unsigned long)s_t.late,
                          (unsigned long)s_t.late_text, (unsigned)pct(s_t.busy_max));
    sat_video_text_printf("  vdp ctrl %lu data %lu dma %lu/%lu/%lu\n", (unsigned long)v->ctrl_writes,
                          (unsigned long)v->data_writes, (unsigned long)v->dma_vram, (unsigned long)v->dma_cram,
                          (unsigned long)v->dma_vsram);
    sat_video_text_printf("  sink vram %lu cram %lu fill %lu\n", (unsigned long)s_sink_counts.vram_bytes,
                          (unsigned long)s_sink_counts.cram_words, (unsigned long)s_sink_counts.fills);
    sat_video_text_printf("  pads %lu  z80 %lu  pad1 %02X%02X pad2 %02X%02X\n", (unsigned long)io->pad_reads,
                          (unsigned long)io->z80_requests, sor2_r8(0xFFFFFC08u), sor2_r8(0xFFFFFC09u),
                          sor2_r8(0xFFFFFC0Au), sor2_r8(0xFFFFFC0Bu));
    sat_video_text_printf("  snd %lu last %04X music %lu miss %lu sfx %lu\n", (unsigned long)snd->requests,
                          (unsigned)snd->last_request, (unsigned long)snd->music, (unsigned long)snd->music_missing,
                          (unsigned long)snd->effects);
    sat_video_text_printf("  fiber stack %u B\n", (unsigned)sor_fiber_stack_used(&s_fiber));
}

static void status_screen(void) {
    sat_video_text_clear();
    sat_video_text_puts("\n  SOR2.BIN M2.2b slice (null sink)\n\n");
    print_state();
}

static const char *stop_name(sor2_sat_stop_t why) {
    switch (why) {
    case SOR2_SAT_OUTSIDE_SLICE: return "outside the slice at";
    case SOR2_SAT_NO_PACK: return "no pack holds";
    case SOR2_SAT_DEVICE: return "device not answered:";
    case SOR2_SAT_LOGIC_ENDED: return "logic returned";
    case SOR2_SAT_BOOT: return "boot failed, step";
    default: return "running";
    }
}

static void halt_loop(void) {
    sat_pad_state_t pad;
    memset(&pad, 0, sizeof(pad));
    sat_diag_t *const d = sat_diag();
    const uint8_t profile[2] = { SAT_PAD_PROFILE_CLASSIC, SAT_PAD_PROFILE_CLASSIC };
    const boot_handoff_t *const h = sat_exec_handoff();
    sat_audio_bgm_stop();
    sat_video_backdrop(0x8000u | 20u);
    for (;;) {
        scu_ihr_guard();
        sat_video_text_clear();
        sat_video_text_printf("\n  SOR2 SLICE STOPPED\n\n  %s $%06lX (%lu)\n\n", stop_name(s_stop.why),
                              (unsigned long)s_stop.addr, (unsigned long)s_stop.len);
        print_state();
        sat_video_text_puts("\n  hold L+R+Start to return\n");
        sat_pad_script_cursor_t cur = { d->script_line, d->script_used, d->script_tick };
        sat_pad_poll(&pad, &cur, profile, h->btn_map);
        d->script_line = cur.line;
        d->script_used = cur.used;
        d->script_tick = cur.tick;
        if (pad.soft_return) {
            sat_exec_return_to_launcher();
        }
        sat_video_commit(NULL, 0);
    }
}

/* --- packs --- */

static uint32_t load(const char *path, uint32_t addr, uint32_t cap, uint32_t step) {
    sat_pak_loc_t loc;
    if (!sat_pak_find(path, &loc)) sor2_sat_stop(SOR2_SAT_BOOT, step, 0u);
    const uint32_t size = sat_pak_sector_round(loc.size);
    if (size > cap) sor2_sat_stop(SOR2_SAT_BOOT, step, size);
    if (!sat_pak_read(loc.fad, loc.size, (void *)(SAT_UNCACHED | addr))) sor2_sat_stop(SOR2_SAT_BOOT, step, 1u);
    return loc.size;
}

static void load_packs(void) {
    const uint32_t core = (uint32_t)g_core_pak & 0x07FFFFFFu;
    const uint32_t core_size = load("SOR2/CORE_US.PAK", core, sizeof(g_core_pak), 1u);
    const uint32_t p1 = load("SOR2/P_AXEL.PAK", P1_ADDR, PLAYER_SIZE, 2u);
    const uint32_t p2 = load("SOR2/P_BLAZE.PAK", P2_ADDR, PLAYER_SIZE, 3u);
    static const char *const k_stage[] = { "SOR2/MENU.PAK", "SOR2/COMMON.PAK", "SOR2/STG1.PAK" };
    uint32_t stage_size[3];
    uint32_t used = 0u;
    for (uint32_t i = 0; i < 3u; i++) {
        stage_size[i] = load(k_stage[i], SAT_LOW_STAGE_ADDR + used, SAT_LOW_STAGE_SIZE - used, 4u + i);
        used += sat_pak_sector_round(stage_size[i]);
    }
    cpu_cache_purge(); /* the reads went through the cache-through mirror */
    if (sor2_open_core(g_core_pak, core_size) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 11u, 0u);
    sor2_close_packs();
    if (sor2_open_pack((const void *)P1_ADDR, p1) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 12u, 0u);
    if (sor2_open_pack((const void *)P2_ADDR, p2) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 13u, 0u);
    used = 0u;
    for (uint32_t i = 0; i < 3u; i++) {
        if (sor2_open_pack((const void *)(SAT_LOW_STAGE_ADDR + used), stage_size[i]) != SAT_SPAK_OK) {
            sor2_sat_stop(SOR2_SAT_BOOT, 14u + i, 0u);
        }
        used += sat_pak_sector_round(stage_size[i]);
    }
}

/* --- boot and the scheduler --- */

void user_init(void) { sat_hw_init(&s_hw, NULL, 0u); }

static void boot_halt(const char *why) {
    sat_video_backdrop(0x8000u | 24u);
    sat_video_text_clear();
    sat_video_text_printf("\n\n  SOR2 HALTED\n\n  %s\n", why);
    for (;;) sat_video_commit(NULL, 0);
}

static uint16_t frt(void) { return cpu_frt_count_get(); }

int main(void) {
    sat_diag_t *const d = sat_diag();
    boot_handoff_t *const h = sat_exec_handoff();
    sat_bup_report_t bup;
    (void)sat_bup_init(&bup); /* before video and text init (sat_bup.h) */
    sat_video_init();
    sat_video_text_init();
    sat_video_backdrop(0x8000u);
    if (!boot_handoff_valid(h) || h->target != 2u || d->magic != SAT_DIAG_MAGIC) {
        boot_halt("no valid handoff: boot LAUNCHER.BIN");
    }
    d->boots_sor2++;
    d->sound_tries = s_hw.sound_tries;
    if (h->extram_mb != s_hw.extram_mb) boot_halt("RAM cartridge changed since cold boot");

    sat_video_text_clear();
    sat_video_text_puts("\n  SOR2.BIN M2.2b slice: loading packs\n");
    sat_video_commit(NULL, 0);
    memset(g_wram, 0, sizeof(g_wram)); /* $000208's work RAM clear */
    memset(g_scratch, 0, sizeof(g_scratch));
    (void)sat_pak_init();
    load_packs();
    (void)sat_audio_init(SFX_PAK);
    sat_audio_mode_report_t mode;
    (void)sat_audio_set_mode(SAT_AUDIO_STREAMED, &mode); /* full sound reset; Slave SH-2 stays off */
    d->audio_boot_tries = mode.tries;

    sor2_sat_io_reset();
    sor2_render_init();
    sor2_vdp_port_init(sor2_render_sink());
    sor_fiber_init(&s_fiber, g_fiber_stack, sizeof(g_fiber_stack), game_logic, NULL);
    sat_exec_watch_frame_counter(&s_frame_counter);

    sat_pad_state_t pad;
    memset(&pad, 0, sizeof(pad));
    /* The slice maps Saturn buttons 1:1 (Classic); the launcher's QoL and
     * custom profiles come with M2.3 (§6.2). */
    const uint8_t profile[2] = { SAT_PAD_PROFILE_CLASSIC, SAT_PAD_PROFILE_CLASSIC };
    sat_video_commit(NULL, 0); /* start at a VBlank-in */
    uint32_t vblanks = sat_video_stats()->vblank_in;
    for (;;) {
        const uint16_t t0 = frt();
        scu_ihr_guard();
        s_in_fiber = true;
        const int alive = sor_fiber_resume(&s_fiber);
        s_in_fiber = false;
        if (!alive) sor2_sat_stop(SOR2_SAT_LOGIC_ENDED, 0u, 0u);
        if (s_stop.why != SOR2_SAT_RUNNING) halt_loop();
        const uint16_t t1 = frt();
        while ((uint16_t)(frt() - t0) < PAD_READY_TICKS) {
        }
        const uint16_t t1g = frt();

        sat_pad_script_cursor_t cur = { d->script_line, d->script_used, d->script_tick };
        sat_pad_poll(&pad, &cur, profile, h->btn_map);
        d->script_line = cur.line;
        d->script_used = cur.used;
        d->script_tick = cur.tick;
        if (pad.soft_return) {
            sat_audio_bgm_stop(); /* the CD is shared: before the staging reads */
            sat_exec_return_to_launcher();
        }
        const uint16_t buttons[2] = { sor2_sat_pad_from_actions(pad.actions[0]),
                                      sor2_sat_pad_from_actions(pad.actions[1]) };
        sor2_sat_io_set_pads(buttons);
        sor2_vblank_interrupt();
        sor2_sat_sound_frame();
        const uint16_t t2 = frt();
        sor2_render_frame();
        const uint16_t t3 = frt();

        s_t.frames++;
        s_frame_counter = s_t.frames;
        d->game_frames_total++;
        s_t.logic = (uint16_t)(t1 - t0);
        s_t.vblank = (uint16_t)(t2 - t1g);
        s_t.render = (uint16_t)(t3 - t2);
        s_t.game = (uint16_t)(s_t.logic + s_t.vblank);
        s_t.game_sum += s_t.game;
        const uint32_t share = pct(s_t.game);
        s_t.over[share < 50u ? 0 : share < 80u ? 1 : share < 100u ? 2 : 3]++;
        if (s_t.game > s_t.game_max) {
            s_t.game_max = s_t.game;
            s_t.game_max_frame = s_t.frames;
        }
        const uint16_t busy = (uint16_t)(s_t.game + s_t.render);
        if (busy > s_t.busy_max) s_t.busy_max = busy;
        sat_video_commit(NULL, 0);
        const uint32_t now = sat_video_stats()->vblank_in;
        if (now - vblanks > 1u) {
            s_t.late++;
            s_t.late_text += s_text_frame;
        }
        vblanks = now;
    }
}
