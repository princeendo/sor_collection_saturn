/*
 * SOR2.BIN, the M2.2b slice: SoR2's lifted game logic (src/sor2/game) on
 * the Saturn, with no 68000 code. Boot, the packs, and the frame scheduler.
 *
 * Boot: the §3.1 handoff (LAUNCHER.BIN starts it), Backup RAM before video,
 * the packs into their §3.2 regions (CORE_US.PAK into g_core_pak; the two
 * player packs into the player slots; MENU, COMMON, STG1 and Stage 1's
 * object packs OBJ1 and OBJ2 into the stage region; all read before the
 * first stream, the CD being shared), then the full sound reset into
 * Streamed mode with SFX.PAK's bank, the renderer (sor2_rnd) as the
 * decoder's sink, and the logic fiber at reset.
 *
 * Frame scheduler (one Saturn frame, 3,507 FRT/128 ticks):
 *
 *   VBlank-in V(n)    sor2_rnd_commit returns: frame n-1's VDP2 writes and
 *                     registers have been latched; t0
 *   pads              the newest SMPC results: the INTBACK issued at the
 *                     last VBlank-out with acquisition time optimisation
 *                     (sat_hw_intback_timed), which the SMPC delivers just
 *                     before V(n), about 20 lines (1.4 ms) earlier
 *                     (sat_pad, or the built-in route, SOR2_ROUTE); then
 *                     the VBlank handler's pad step that the last frame's
 *                     handler held back: its pad read ($0019AE, into
 *                     $FFFC08-$FFFC0B through the I/O shim) and pad frame
 *                     ($0007C8), on these pads
 *   logic             resume the fiber; it runs the game until its frame
 *                     wait (sor2_wait_vblank, the original's poll of
 *                     $FFFC10 at $001A4E or $001A6C) and yields; t1.
 *                     Not when the last handler lost the tick (D-107,
 *                     sor2_vblank_tick_lost: a long stage DMA with the
 *                     display on), as the Genesis's logic does not run
 *                     then (SOR2_FL_LOST)
 *   VBlank handler    sor2_vblank_interrupt() ($00049A) without its pad
 *                     step (the --wrap pair below): sends the tables the
 *                     logic just built (sprites, tiles, colours, the mode's
 *                     VBlank work) through the VDP decoder to the
 *                     renderer's event handlers, clears $FFFC10, steps
 *                     $FFFC11
 *   sound             the frame's music request starts its stream;
 *                     sat_audio_update moves at most 2 sectors
 *   render            sor2_rnd_build: the VDP1 list and the VDP2 queue; t3
 *   commit            sor2_rnd_commit: the VDP1 list is DMAed to VDP1 VRAM
 *                     and plotted at once (sat_video_vdp1_at_commit, Yaul's
 *                     variable interval); the VDP2 queue and registers are
 *                     written at V(n+1), and the VDP1 changes frame buffers
 *                     at the VBlank-out after V(n+1) if the plot has ended
 *                     by then: sprites and planes show together, from the
 *                     first line after V(n+1). A plot that has not ended by
 *                     V(n+1) shows a frame later and the next frame's list
 *                     is dropped (SOR2_FL_V1_DROP) rather than waited for
 *                     (research/m2.2b-sor2-slice.md, frame timeline).
 *
 * The pad step's deferral: the handler calls sor2_read_pads_z80_off and
 * sor2_pad_frame; the link wraps both (saturn/disc/Makefile) so that inside
 * the handler they only mark themselves due, and the next frame runs them
 * first, after its SMPC read. They touch only the pad bytes ($FFFC08-$FFFC0B,
 * $FFFC60-$FFFC63, $FFFC6D-$FFFC71), the demo state ($FFFC00,
 * $FFFD10-$FFFD28) and the player objects' pad fields, which nothing else
 * in the handler reads, so the work RAM each frame's logic starts from is
 * the Genesis one; only the pad sample is newer (rule 3: on the Genesis the
 * handler reads the pads at V(n) and the logic uses them at once).
 *
 * Every frame's times go to the frame log (sor2_frame_rec_t, sor2_sat.h)
 * and the probe block, which a script reads from Mednafen's save state
 * (tools/saturn/sor2_slice_probe.py).
 *
 * Test knobs (saturn/disc/build_collection.sh):
 *   SOR2_ROUTE       the pads come from k_sor2_route (sor2_route.inc,
 *                    tools/saturn/pad_script.py --name k_sor2_route
 *                    --compact: two bytes a span, D-115), a
 *                    route in run_mdrt's script format, both ports, through
 *                    sat_pad's Classic profile; idle once it ends. The
 *                    route's first tick is skipped: the reference's first
 *                    frame has no VBlank interrupt (md_bus.c: vint_armed is
 *                    false at power on), so its pads are never read; the
 *                    handler of Saturn frame k reads route tick k + 1, as
 *                    the reference's handler at the start of tick k + 1
 *                    does.
 *   SOR2_STOP_TICK=T at frame T, once its logic has run (the work RAM the
 *                    reference has after tick T: run_mdrt --wram-final on
 *                    the route cut to T ticks), hold: no more logic, the
 *                    music stops, and the renderer keeps showing frame
 *                    T - 1's tables (the reference's picture of tick T),
 *                    VDP1 list included.
 *   SOR2_P1, SOR2_P2 the player packs (0 AXEL, 1 MAX, 2 BLAZE, 3 SKATE;
 *                    default 0 and 2).
 *   SOR2_HOLD_LIFE   after each frame's logic, each player object
 *                    ($FFEF00, $FFF000) in use with a life of 1-103 gets
 *                    104: run_mdrt --hold-life (md_sor2_hold_life), with
 *                    which the M2.2a bot routes were recorded and replay.
 *   SOR2_LOG_BYTE=A  the frame log's flags bits 8-15 hold the work RAM
 *                    byte at A (default $FFFC03, the mode), for comparing
 *                    a counter with run_mdrt --frame-extra.
 *   SOR2_END_MARK=1  emulator runs only: on holding at SOR2_STOP_TICK or
 *                    halting, write the end mark (end_mark) over the end of
 *                    the internal backup RAM, so the host can stop the run
 *                    (tools/saturn/sor2_slice_run.sh). It overwrites backup
 *                    RAM: keep it off on a console.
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
 * VBlank comes only once the 68000 is in its poll. No output queue: one
 * frame in flight, committed at the first VBlank. The frame timeline
 * matches it to within the pad sample's age (about 20 lines) unless a
 * frame runs late or its plot overruns.
 *
 * The logic is the lifted reset ($000208, sor2_reset), which ends in the
 * lifted main loop ($00046A, sor2_main_loop); a mode handler the slice has
 * not lifted stops at sor2_outside_slice.
 */
#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"
#include "sat_audio.h"
#include "sat_bup.h"
#include "sat_diag.h"
#include "sat_exec.h"
#include "sat_heap.h"
#include "sat_hw.h"
#include "sat_pad.h"
#include "sat_crc32.h"
#include "sat_pak.h"
#include "sat_video.h"
#include "sor_fiber.h"
#include "sor_game_mem.h"
#include "sor2_game.h"
#include "sor2_rnd.h"
#include "sor2_residency.h"
#include "sor2_sat.h"
#include "sor2_vdp_port.h"

#ifdef SOR2_ROUTE
#include "sor2_route.inc" /* k_sor2_route: the built-in route (SOR2_ROUTE) */
#define ROUTE_COUNT (sizeof(k_sor2_route) / sizeof(k_sor2_route[0]))
#endif
#ifndef SOR2_STOP_TICK
#define SOR2_STOP_TICK 0u
#endif
#ifndef SOR2_END_MARK
#define SOR2_END_MARK 0u
#endif
#ifndef SOR2_P1
#define SOR2_P1 0
#endif
#ifndef SOR2_P2
#define SOR2_P2 2
#endif
#ifndef SOR2_LOG_BYTE
#define SOR2_LOG_BYTE 0xFFFFFC03u
#endif

#ifdef SOR2_HOLD_LIFE
/* md_pad_script.h's md_sor2_hold_life on g_wram. */
static void hold_life(void) {
    for (uint32_t obj = 0xFFFFEF00u; obj <= 0xFFFFF000u; obj += 0x100u) {
        const uint16_t life = sor2_r16(obj + 0x80u);
        if (sor2_r16(obj) != 0u && life >= 1u && life < 104u) sor2_w16(obj + 0x80u, 104u);
    }
}
#endif

enum {
    FRAME_TICKS = 3507,      /* FRT/128 ticks a frame (NTSC 320x224) */
    FRAME_LINES = 263,       /* NTSC */
    VBLANK_LINE = 224,       /* VCNT at VBlank-in (224-line display) */
    P1_ADDR = 0x00200000,    /* §3.2 Low WRAM */
    P2_ADDR = 0x00228000,
    PLAYER_SIZE = 0x28000,
};

#define VDP1_EDSR_CEF 0x0002u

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

/* Frame times in FRT/128 ticks: the last frame's, and the run's. */
typedef struct {
    uint32_t frames;     /* frames the scheduler ran */
    uint32_t waits;      /* sor2_wait_vblank calls */
    uint32_t late;       /* commits that missed their VBlank */
    uint16_t logic, vblank, render, busy; /* the last frame's (vblank: handler, decoder and sound) */
    uint16_t busy_max;
    uint32_t busy_max_frame;
    uint32_t busy_sum;
    uint32_t over[4];    /* frames whose busy time was < 50%, < 80%, < 100%, >= 100% of a frame */
} times_t;
static times_t s_t;
static volatile uint32_t s_frame_counter; /* for sat_exec */
static bool s_extra_wait;                 /* SOR2_FL_WAITS for this frame */
static bool s_tick_lost;                  /* the last handler lost the next frame's logic (D-107) */

/* The frame log and the probe (sor2_sat.h), read from a save state. */
static sor2_frame_rec_t s_ring[SOR2_FRAME_RING];
static uint8_t s_load[SOR2_LOAD_FRAMES];
static int8_t s_v1[SOR2_LOAD_FRAMES];
static sor2_heavy_rec_t s_heavy[SOR2_HEAVY_LIST];
sor2_probe_t g_sor2_probe;

#ifdef SOR2_ROUTE
static sat_pad_script_cursor_t s_route;

/* sat_pad_script_step on the compact route: span k holds k_sor2_route[k][0]
 * ticks of the pair k_sor2_route_pads[k_sor2_route[k][1]]. */
static bool route_step(uint16_t raw[2]) {
    while (s_route.line < ROUTE_COUNT && s_route.used >= k_sor2_route[s_route.line][0]) {
        s_route.line++;
        s_route.used = 0u;
    }
    if (s_route.line >= ROUTE_COUNT) {
        raw[0] = 0u;
        raw[1] = 0u;
        return false;
    }
    const uint16_t *const pads = k_sor2_route_pads[k_sor2_route[s_route.line][1]];
    raw[0] = pads[0];
    raw[1] = pads[1];
    s_route.used++;
    s_route.tick++;
    return true;
}
#endif

/* --- the logic: the lifted reset ($000208), which ends in the main loop --- */

enum {
    MODE = 0xFFFFFC02u, /* word: the mode; & $7C indexes the table at $00118C */
};

static void game_logic(void *arg) {
    (void)arg;
    sor2_reset(); /* never returns: it ends in sor2_main_loop ($00046A) */
}

/*
 * The VBlank handler's pad step, held back to the start of the next frame
 * (rule 3). The slice links with --wrap for sor2_read_pads_z80_off ($0019AE,
 * the controller reads) and sor2_pad_frame ($0007C8, the frame's buffered
 * presses), so the handler's calls come here. While the scheduler runs the
 * handler they are only noted; the scheduler runs them, in that order,
 * once the next frame's pads are in, just before the logic: the Genesis
 * order (VBlank interrupt: pads, then the logic) on the newest SMPC data.
 * The rest of the handler neither reads nor writes what the two touch
 * ($FFFC08-$FFFC0B, $FFFC6D, $FFFC60-$FFFC63, $FFFC6E-$FFFC71, the demo
 * state at $FFFD10-$FFFD28 and $FFFC00, the players' +$48, +$52, +$58,
 * +$59, +$AE), and nothing else runs between the two places, so the work
 * RAM the next logic starts from is the same. Calls from the logic itself
 * (the main loop's mode table runs on into the VBlank mode handlers) run
 * at once.
 */
void __real_sor2_read_pads_z80_off(void);
void __real_sor2_pad_frame(void);
void __wrap_sor2_read_pads_z80_off(void);
void __wrap_sor2_pad_frame(void);

static bool s_in_handler;
static uint32_t s_music_listed; /* g_sor2_probe.music_at entries */
static uint32_t s_v1_drop_listed; /* g_sor2_probe.drop_list entries */
static bool s_pad_read_due, s_pad_frame_due;
static bool s_pal; /* 50 Hz: SoR2 Europe with video_hz 1 */

void __wrap_sor2_read_pads_z80_off(void) {
    if (s_in_handler) {
        s_pad_read_due = true;
        return;
    }
    __real_sor2_read_pads_z80_off();
}

void __wrap_sor2_pad_frame(void) {
    if (s_in_handler) {
        s_pad_frame_due = true;
        return;
    }
    __real_sor2_pad_frame();
}

static void run_pad_step(void) {
    if (s_pad_read_due) __real_sor2_read_pads_z80_off();
    if (s_pad_frame_due) __real_sor2_pad_frame();
    s_pad_read_due = false;
    s_pad_frame_due = false;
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
    for (;;) {
        sor_yield_frame();
        if (sor2_r8(0xFFFFFC10u) == 0u) break;
        s_extra_wait = true;
    }
}

void sor2_outside_slice(uint32_t pc) { sor2_sat_stop(SOR2_SAT_OUTSIDE_SLICE, pc, 0u); }

static __attribute__((noreturn)) void halt_loop(void);

/*
 * The run has ended (SOR2_END_MARK=1): "SOR2END", the reason ('H' held at
 * the stop tick, 'S' stopped) and the frame, big-endian, in the last 16
 * bytes of the 32 KiB internal backup RAM (its odd bytes from $00180001).
 * Mednafen writes backup RAM to its .bkr file (in the profile's sav/
 * folder) about 3 emulated seconds after a write, where sor2_slice_run.sh
 * looks for it. Called once, after the last frame that counts, so no
 * measured frame changes. The switch is a data
 * byte, not #ifdef: builds with and without the mark have the same code,
 * so the same layout and the same cache timing.
 */
static volatile const uint8_t s_end_mark_on = SOR2_END_MARK;

static void end_mark(char why, uint32_t frame) {
    if (!s_end_mark_on) return;
    static const char magic[7] = { 'S', 'O', 'R', '2', 'E', 'N', 'D' };
    volatile uint8_t *const bup = (volatile uint8_t *)0x00180001UL + 2u * (32768u - 16u);
    for (uint32_t i = 0; i < 16u; i++) {
        uint8_t b = 0u;
        if (i < 7u) b = (uint8_t)magic[i];
        else if (i == 7u) b = (uint8_t)why;
        else if (i < 12u) b = (uint8_t)(frame >> (8u * (11u - i)));
        bup[2u * i] = b;
    }
}

void sor2_sat_stop(sor2_sat_stop_t why, uint32_t addr, uint32_t len) {
    if (s_stop.why == SOR2_SAT_RUNNING) {
        s_stop.why = why;
        s_stop.addr = addr;
        s_stop.len = len;
        g_sor2_probe.stop_why = (uint32_t)why;
        g_sor2_probe.stop_addr = addr;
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
    const sor2_rnd_stats_t *const r = sor2_rnd_stats();
    sat_video_text_printf("  frame %lu  waits %lu  mode %04X\n", (unsigned long)s_t.frames,
                          (unsigned long)s_t.waits, (unsigned)sor2_r16(MODE));
    sat_video_text_printf("  ticks logic %u vbl %u rnd %u\n", s_t.logic, s_t.vblank, s_t.render);
    sat_video_text_printf("  busy %u%% max %u%% @%lu avg %lu%%\n", (unsigned)pct(s_t.busy),
                          (unsigned)pct(s_t.busy_max), (unsigned long)s_t.busy_max_frame,
                          (unsigned long)(s_t.frames ? pct(s_t.busy_sum / s_t.frames) : 0u));
    sat_video_text_printf("  <50 %lu <80 %lu <100 %lu over %lu\n", (unsigned long)s_t.over[0],
                          (unsigned long)s_t.over[1], (unsigned long)s_t.over[2], (unsigned long)s_t.over[3]);
    sat_video_text_printf("  late %lu\n", (unsigned long)s_t.late);
    sat_video_text_printf("  vdp ctrl %lu data %lu dma %lu/%lu/%lu\n", (unsigned long)v->ctrl_writes,
                          (unsigned long)v->data_writes, (unsigned long)v->dma_vram, (unsigned long)v->dma_cram,
                          (unsigned long)v->dma_vsram);
    sat_video_text_printf("  rnd tiles %lu cells %lu unsup %lu\n", (unsigned long)r->tiles,
                          (unsigned long)r->map_cells, (unsigned long)r->unsupported);
    sat_video_text_printf("  pads %lu  z80 %lu  pad1 %02X%02X pad2 %02X%02X\n", (unsigned long)io->pad_reads,
                          (unsigned long)io->z80_requests, sor2_r8(0xFFFFFC08u), sor2_r8(0xFFFFFC09u),
                          sor2_r8(0xFFFFFC0Au), sor2_r8(0xFFFFFC0Bu));
    sat_video_text_printf("  snd %lu last %04X music %lu miss %lu sfx %lu\n", (unsigned long)snd->requests,
                          (unsigned)snd->last_request, (unsigned long)snd->music, (unsigned long)snd->music_missing,
                          (unsigned long)snd->effects);
    sat_video_text_printf("  fiber stack %u B\n", (unsigned)sor_fiber_stack_used(&s_fiber));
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

/*
 * The renderer owns VDP1 and VDP2 while the game runs; the halt screen
 * takes them back for the text console: the renderer's screens off, an
 * empty VDP1 list, then the console (sat_video_init, sat_video_text_init).
 */
static vdp2_registers_t s_text_vdp2; /* VDP2's registers as the text console set them, before the renderer */

static void text_screen(void) {
    /* The renderer's VRAM layout, cycle patterns, maps and special
     * priority would hide the console (A15): its registers go back first. */
    *vdp2_regs_get() = s_text_vdp2;
    vdp2_scrn_display_clear();
    sat_video_init();
    sat_video_text_init();
}

static void halt_loop(void) {
    sat_pad_state_t pad;
    memset(&pad, 0, sizeof(pad));
    sat_diag_t *const d = sat_diag();
    const boot_handoff_t *const h = sat_exec_handoff();
    const uint8_t *const profile = h->pad_profile;
    end_mark('S', s_t.frames); /* first: the route run's halt has hung before its loop */
    sat_audio_bgm_stop();
    text_screen();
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
        g_sor2_probe.vblank_in = sat_video_stats()->vblank_in;
        sat_video_commit(NULL, 0);
    }
}

/*
 * SOR2_STOP_TICK reached: keep showing the last frame (the renderer gets
 * no new events, so each build hands over what it holds; the VDP1 plots
 * the last list). The work RAM stays as the stop tick's logic left it.
 */
static __attribute__((noreturn)) void hold_loop(void) {
    sat_audio_bgm_stop();
    sor2_vdp_port_flush();
    end_mark('H', g_sor2_probe.stopped_at);
    for (;;) {
        scu_ihr_guard();
        sor2_rnd_build();
        sor2_rnd_commit();
        g_sor2_probe.vblank_in = sat_video_stats()->vblank_in;
    }
}

/* --- packs --- */

/* `path` ("SOR2/NAME.PAK") in the edition's folder: /SOR2J for JP/EU. */
static const char *pak_path(const char *path) {
    static char out[24];
    if (!g_sor2_jpeu) return path;
    strcpy(out, "SOR2J/");
    strcat(out, path + 5);
    return out;
}

static uint32_t load(const char *path, uint32_t addr, uint32_t cap, uint32_t step) {
    sat_pak_loc_t loc;
    path = pak_path(path);
    if (!sat_pak_find(path, &loc)) sor2_sat_stop(SOR2_SAT_BOOT, step, 0u);
    const uint32_t size = sat_pak_sector_round(loc.size);
    if (size > cap) sor2_sat_stop(SOR2_SAT_BOOT, step, size);
    if (!sat_pak_read(loc.fad, loc.size, (void *)(SAT_UNCACHED | addr))) sor2_sat_stop(SOR2_SAT_BOOT, step, 1u);
    return loc.size;
}

static const char *const k_players[4] = {
    "SOR2/P_AXEL.PAK", "SOR2/P_MAX.PAK", "SOR2/P_BLAZE.PAK", "SOR2/P_SKATE.PAK",
};

/* The stage region (§3.2): the menus, the streams three or more stages
 * load, Stage 1's own, and the object sets its sections show (OBJ1 in
 * section 6, OBJ2 in 10 and 12: sor2_layout.json). 500 KiB of the 508. */
static const char *const k_stage[] = {
    "SOR2/MENU.PAK", "SOR2/COMMON.PAK", "SOR2/STG1.PAK", "SOR2/OBJ1.PAK", "SOR2/OBJ2.PAK",
};
#define STAGE_PACKS (sizeof(k_stage) / sizeof(k_stage[0]))

#ifdef SOR2_CART_PACKS
/* Verification builds only (M2.3-video picture checks past Stage 1): the
 * other stage, object and ending packs in the 4 MiB cartridge, all open
 * at once. This is not the 2 MiB residency M2.3-load implements. */
static const char *const k_cart[] = {
    "SOR2/STG2.PAK", "SOR2/STG3.PAK", "SOR2/STG4.PAK", "SOR2/STG5.PAK", "SOR2/STG6.PAK",
    "SOR2/STG7.PAK", "SOR2/STG8.PAK", "SOR2/OBJ3.PAK", "SOR2/OBJ4.PAK", "SOR2/OBJ5.PAK",
    "SOR2/OBJ6.PAK", "SOR2/OBJ7.PAK", "SOR2/ENDING.PAK",
};
#define CART_PACKS (sizeof(k_cart) / sizeof(k_cart[0]))
#define CART_ADDR 0x02400000u
#define CART_SIZE 0x00400000u
#endif

#ifndef SOR2_CART_PACKS
/*
 * Stock 2 MiB residency (M2.3-load, sor2_residency.c): the core at boot;
 * the stage region and the player areas follow the work RAM, updated after
 * each frame's commit and on a lookup miss. Reads share the CD with the
 * music (sat_audio_pak_read).
 */
static sat_pak_loc_t s_res_loc[SOR2_RES_PACKS];

/*
 * The optional 4 MiB cart cache (INV-005): with the cart, boot copies all
 * 22 packs to 0x02400000 in whole sectors, a table of name, offset, size
 * and CRC-32 in its last sector; loads then copy from the cart, checking the
 * CRC as they copy, and read the CD instead if it does not match. Without
 * the cart nothing changes.
 */
#define CACHE_ADDR 0x02400000u
#define CACHE_TABLE 0x027FF000u /* the cart's last sector (INV-005 put it at 0x025FD000, before MENU grew 2 KiB) */
#define CACHE_STEP 4096u /* a live load's copy a frame: ~185 FRT/128 ticks from the cart, plus its CRC */
typedef struct {
    char name[12];
    uint32_t off, size, crc;
} cache_ent_t;
#define CACHE ((cache_ent_t *)CACHE_TABLE)
static bool s_cached[SOR2_RES_PACKS];
static struct {
    const uint8_t *src;
    uint8_t *dst;
    uint32_t size, at, crc;
    unsigned pack;
    bool on;
} s_copy;

static const uint8_t *cache_src(unsigned p) { return (const uint8_t *)(CACHE_ADDR + CACHE[p].off); }

static void cache_fill(void) {
    if (s_hw.extram_mb != 4u) return;
    uint32_t off = 0u;
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        const uint32_t n = sat_pak_sector_round(s_res_loc[p].size);
        if (CACHE_ADDR + off + n > CACHE_TABLE ||
            !sat_audio_pak_read(s_res_loc[p].fad, s_res_loc[p].size, (void *)(SAT_UNCACHED | (CACHE_ADDR + off)))) {
            return; /* the CD path for this pack and the rest */
        }
        cpu_cache_purge();
        cache_ent_t *const e = &CACHE[p];
        memcpy(e->name, g_sor2_res_names[p], sizeof e->name);
        e->off = off;
        e->size = s_res_loc[p].size;
        e->crc = sat_crc32_update(0u, cache_src(p), e->size);
        s_cached[p] = true;
        g_sor2_probe.cache_packs++;
        off += n;
    }
#ifdef SOR2_CACHE_CORRUPT
    /* Verification: one byte of a pack's cart copy changed after the table (falls back to the CD). */
    *(volatile uint8_t *)(SAT_UNCACHED | (uint32_t)cache_src(SOR2_CACHE_CORRUPT) + 4096u) ^= 0x5Au;
    cpu_cache_purge();
#endif
}

static bool cache_bad(unsigned p) {
    s_cached[p] = false;
    g_sor2_probe.cache_fallbacks++;
    return false;
}

static bool read_pack(unsigned pack, void *dst, uint32_t size);

bool sor2_res_platform_read(unsigned pack, void *dst, uint32_t size) {
    const bool ok = read_pack(pack, dst, size);
#ifdef SOR2_FAULT_PACK
    /* Verification (A15): this pack's bytes are wrong after every read, so
     * its CRC fails, the game's lookup misses and the build halts. */
    if (ok && pack == SOR2_FAULT_PACK) ((volatile uint8_t *)(SAT_UNCACHED | ((uint32_t)dst & 0x07FFFFFFu)))[size / 2u] ^= 0x5Au;
#endif
    return ok;
}

static bool read_pack(unsigned pack, void *dst, uint32_t size) {
    if (s_cached[pack]) {
        if (sat_crc32_update(0u, cache_src(pack), size) == CACHE[pack].crc) {
            memcpy(dst, cache_src(pack), size);
            g_sor2_probe.cache_hits++;
            return true;
        }
        (void)cache_bad(pack);
    }
    return sat_audio_pak_read(s_res_loc[pack].fad, size, (void *)(SAT_UNCACHED | ((uint32_t)dst & 0x07FFFFFFu)));
}

void sor2_res_platform_sync(void) { cpu_cache_purge(); }

bool sor2_res_platform_request(unsigned pack, void *dst, uint32_t size) {
    if (s_cached[pack]) {
        s_copy.src = cache_src(pack);
        s_copy.dst = dst;
        s_copy.size = size;
        s_copy.at = s_copy.crc = 0u;
        s_copy.pack = pack;
        s_copy.on = true;
        return true;
    }
    return sat_audio_pak_request(s_res_loc[pack].fad, size, (void *)(SAT_UNCACHED | ((uint32_t)dst & 0x07FFFFFFu)));
}

/* Copy and check `n` more bytes; 1 done, 0 more to do, -1 the CD now reads it. */
static int copy_step(uint32_t n) {
    if (n > s_copy.size - s_copy.at) n = s_copy.size - s_copy.at;
    s_copy.crc = sat_crc32_update(s_copy.crc, s_copy.src + s_copy.at, n);
    memcpy(s_copy.dst + s_copy.at, s_copy.src + s_copy.at, n);
    s_copy.at += n;
    if (s_copy.at < s_copy.size) return 0;
    s_copy.on = false;
    if (s_copy.crc == CACHE[s_copy.pack].crc) {
        g_sor2_probe.cache_hits++;
        return 1;
    }
    (void)cache_bad(s_copy.pack);
    return sat_audio_pak_request(s_res_loc[s_copy.pack].fad, s_copy.size,
                                 (void *)(SAT_UNCACHED | ((uint32_t)s_copy.dst & 0x07FFFFFFu)))
               ? -1
               : -2;
}

int sor2_res_platform_poll(void) {
    if (!s_copy.on) return sat_audio_pak_status();
    const int r = copy_step(CACHE_STEP); /* to sat_audio_pak_status's 1 in flight, 0 done, -1 failed */
    return r == 1 ? 0 : r == -2 ? -1 : 1;
}
bool sor2_res_platform_wait(void) {
    if (s_copy.on) {
        const int r = copy_step(s_copy.size);
        if (r == 1) return true;
        if (r == -2) return false;
    }
    return sat_audio_pak_wait();
}
void sor2_res_platform_cancel(void) {
    if (s_copy.on) {
        s_copy.on = false;
        return;
    }
    sat_audio_pak_cancel();
}

static void load_packs(void) {
    const uint32_t core = (uint32_t)g_core_pak & 0x07FFFFFFu;
    const uint32_t core_size = load("SOR2/CORE_US.PAK", core, sizeof(g_core_pak), 1u);
    cpu_cache_purge();
    if (sor2_open_core(g_core_pak, core_size) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 11u, 0u);
    uint32_t sizes[SOR2_RES_PACKS];
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        char path[24] = "SOR2/";
        strcat(path, g_sor2_res_names[p]);
        if (!sat_pak_find(pak_path(path), &s_res_loc[p])) sor2_sat_stop(SOR2_SAT_BOOT, 4u, p);
        sizes[p] = s_res_loc[p].size;
    }
    cache_fill();
    sor2_res_init(sizes, (uint8_t *)SAT_LOW_STAGE_ADDR, (uint8_t *)P1_ADDR, (uint8_t *)P2_ADDR);
    sor2_close_packs();
    (void)sor2_res_update();
}
#else
static void load_packs(void) {
    const uint32_t core = (uint32_t)g_core_pak & 0x07FFFFFFu;
    const uint32_t core_size = load("SOR2/CORE_US.PAK", core, sizeof(g_core_pak), 1u);
    const uint32_t p1 = load(k_players[SOR2_P1 & 3], P1_ADDR, PLAYER_SIZE, 2u);
    const uint32_t p2 = load(k_players[SOR2_P2 & 3], P2_ADDR, PLAYER_SIZE, 3u);
    uint32_t stage_size[STAGE_PACKS];
    uint32_t used = 0u;
    for (uint32_t i = 0; i < STAGE_PACKS; i++) {
        stage_size[i] = load(k_stage[i], SAT_LOW_STAGE_ADDR + used, SAT_LOW_STAGE_SIZE - used, 4u + i);
        used += sat_pak_sector_round(stage_size[i]);
    }
#ifdef SOR2_CART_PACKS
    if (s_hw.extram_mb != 4u) sor2_sat_stop(SOR2_SAT_BOOT, 30u, s_hw.extram_mb);
    uint32_t cart_size[CART_PACKS];
    uint32_t cart_used = 0u;
    for (uint32_t i = 0; i < CART_PACKS; i++) {
        cart_size[i] = load(k_cart[i], CART_ADDR + cart_used, CART_SIZE - cart_used, 31u + i);
        cart_used += sat_pak_sector_round(cart_size[i]);
    }
#endif
    cpu_cache_purge(); /* the reads went through the cache-through mirror */
    if (sor2_open_core(g_core_pak, core_size) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 11u, 0u);
    sor2_close_packs();
    if (sor2_open_pack((const void *)P1_ADDR, p1) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 12u, 0u);
    if (sor2_open_pack((const void *)P2_ADDR, p2) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 13u, 0u);
    used = 0u;
    for (uint32_t i = 0; i < STAGE_PACKS; i++) {
        if (sor2_open_pack((const void *)(SAT_LOW_STAGE_ADDR + used), stage_size[i]) != SAT_SPAK_OK) {
            sor2_sat_stop(SOR2_SAT_BOOT, 14u + i, 0u);
        }
        used += sat_pak_sector_round(stage_size[i]);
    }
#ifdef SOR2_CART_PACKS
    cart_used = 0u;
    for (uint32_t i = 0; i < CART_PACKS; i++) {
        if (sor2_open_pack((const void *)(CART_ADDR + cart_used), cart_size[i]) != SAT_SPAK_OK) {
            sor2_sat_stop(SOR2_SAT_BOOT, 50u + i, 0u);
        }
        cart_used += sat_pak_sector_round(cart_size[i]);
    }
#endif
}
#endif

/* --- boot and the scheduler --- */

void user_init(void) {
    sat_hw_init(&s_hw, NULL, 0u);
    sat_hw_intback_timed(true); /* the pads just before VBlank-in, for the frame's logic (rule 3) */
}

static void boot_halt(const char *why) {
    sat_video_backdrop(0x8000u | 24u);
    sat_video_text_clear();
    sat_video_text_printf("\n\n  SOR2 HALTED\n\n  %s\n", why);
    for (;;) sat_video_commit(NULL, 0);
}

static uint16_t frt(void) { return cpu_frt_count_get(); }
#define SOR2_SLOT_BUSY 2800u /* FRT/128 ticks: 80% of the 3,507-tick frame */

static bool vdp1_done(void) { return (MEMORY_READ(16, VDP1(EDSR)) & VDP1_EDSR_CEF) != 0u; }

static void probe_init(void) {
    sor2_probe_t *const p = &g_sor2_probe;
    memset(p, 0, sizeof(*p));
    p->magic[0] = 0x53325052u; /* "S2PR" */
    p->magic[1] = 0x4F424531u; /* "OBE1" */
    p->version = 8u;
    p->v1_slack_min = 0x7FFFFFFF;
    p->stop_tick = SOR2_STOP_TICK;
    p->wram_addr = (uint32_t)g_wram;
    p->ring_addr = (uint32_t)s_ring;
    p->ring_size = SOR2_FRAME_RING;
    p->load_addr = (uint32_t)s_load;
    p->load_size = SOR2_LOAD_FRAMES;
    p->pad_ready_ticks = 0u;
    p->self = (uint32_t)p;
    memset(s_v1, -128, sizeof(s_v1));
    p->v1_addr = (uint32_t)s_v1;
    p->heavy_addr = (uint32_t)s_heavy;
}

/*
 * When each frame's VDP1 list was first plotted to its end: the first
 * sprite draw end after the list's commit began. v1_commit_note keeps the
 * frame's place (the plot end count and the VBlank-in count then); at
 * each frame start v1_ends_note fills in the records of frames whose end
 * has come, as a VCNT and VBlank-in pair (sor2_frame_rec_t.v1_end) and as
 * lines from the first VBlank-in after the commit began (s_v1).
 */
enum { V1_PENDING = 4 };
static struct {
    uint32_t frame;  /* 0: free */
    uint32_t ends;   /* v1_ends before the commit */
    uint32_t vblank; /* vblank_in before the commit */
} s_v1_pending[V1_PENDING];

static void v1_commit_note(uint32_t frame) {
    const sat_video_stats_t *const v = sat_video_stats();
    for (unsigned i = 0; i < V1_PENDING; i++) {
        if (s_v1_pending[i].frame == 0u || frame - s_v1_pending[i].frame >= V1_PENDING) {
            s_v1_pending[i].frame = frame;
            s_v1_pending[i].ends = v->v1_ends;
            s_v1_pending[i].vblank = v->vblank_in;
            return;
        }
    }
}

/* The frame's list was dropped (sat_video): no plot of its own to wait for. */
static void v1_commit_drop(uint32_t frame) {
    for (unsigned i = 0; i < V1_PENDING; i++) {
        if (s_v1_pending[i].frame == frame) s_v1_pending[i].frame = 0u;
    }
}

static void v1_ends_note(uint32_t frame) {
    const sat_video_stats_t *const v = sat_video_stats();
    for (unsigned i = 0; i < V1_PENDING; i++) {
        const uint32_t f = s_v1_pending[i].frame;
        if (f == 0u) continue;
        if (frame - f > V1_PENDING) { /* none seen in time */
            s_v1_pending[i].frame = 0u;
            continue;
        }
        const uint32_t first = s_v1_pending[i].ends + 1u;
        if (v->v1_ends < first) continue;
        s_v1_pending[i].frame = 0u;
        if (v->v1_ends - first >= SAT_VIDEO_V1_ENDS) continue; /* its mark is overwritten */
        const sat_video_mark_t m = v->v1_end[first % SAT_VIDEO_V1_ENDS];
        /* NTSC 224-line VCNT jumps inside the VBlank (to $1E5-$1FF, the
         * field's last lines): count those as lines up to 262. */
        const uint32_t raw = m.vcnt & 0x3FFu;
        const uint32_t line = raw >= 0x100u ? FRAME_LINES - (0x200u - raw) : raw;
        /* A line from VBLANK_LINE on, before the VBlank-in callback's own
         * line, came before that callback counted it. */
        const uint32_t vb = m.vblank + (line >= VBLANK_LINE && line < v->vin_vcnt ? 1u : 0u);
        const int32_t rel = (int32_t)(vb - (s_v1_pending[i].vblank + 1u)) * FRAME_LINES +
                            (int32_t)(line >= VBLANK_LINE ? line - VBLANK_LINE : line + FRAME_LINES - VBLANK_LINE);
        const uint32_t delta = m.vblank - s_v1_pending[i].vblank;
        s_ring[(f - 1u) % SOR2_FRAME_RING].v1_end = (uint16_t)(line | (delta < 7u ? delta : 7u) << 12);
        if (-rel < g_sor2_probe.v1_slack_min) {
            g_sor2_probe.v1_slack_min = -rel;
            g_sor2_probe.v1_slack_min_frame = f;
        }
        if (rel > 0) g_sor2_probe.v1_overruns++;
        if (f <= SOR2_LOAD_FRAMES) {
            const int32_t half = rel / 2;
            s_v1[f - 1u] = (int8_t)(half < -127 ? -127 : half > 127 ? 127 : half);
        }
    }
}

/* SOR_COLL_01 (M2.3-user): loaded at boot; SoR2's table goes in after the
 * first frame's cold start writes the cartridge's, and changes to it or to
 * the highest stage are written outside play (a Backup RAM write takes
 * frames) and before a return to the shelf. */
static sat_save_t s_save;
static bool s_save_dirty;
static uint8_t s_save_edition;

static void save_flush(void) {
    if (!s_save_dirty) return;
    s_save_dirty = false; /* one try: a full or failing device runs unsaved */
    sat_diag_t *const d = sat_diag();
    int32_t verify;
    d->progress_save_rc = (uint32_t)sat_bup_save(&s_save, &verify);
    d->progress_written = 0u;
    for (unsigned c = 0; c < 8u; c++) {
        if (s_save.highest_stage[s_save_edition][c] > d->progress_written) {
            d->progress_written = s_save.highest_stage[s_save_edition][c];
        }
    }
}

static void save_frame(uint32_t frame, uint8_t edition, uint8_t start_stage) {
    s_save_edition = edition;
    uint8_t *const rows = s_save.sor2_rows[SAT_SAVE_SOR2_INDEX(edition)];
    if (frame == 1u) {
        /* The launcher's start stage: the first-stage option word the
         * game's hidden options line sets ($FFFD0E = stage - 1), so a new
         * game starts there. The cold start has just cleared it. */
        if (start_stage >= 2u && start_stage <= 8u) sor2_w16(0xFFFFFD0Eu, (uint16_t)(start_stage - 1u));
        sor2_save_rows_in(rows);
        (void)sor2_save_rows_out(rows); /* the table as it now stands */
        return;
    }
    if (sor2_save_rows_out(rows)) s_save_dirty = true;
    if (sor2_save_track_stage(s_save.highest_stage[edition])) s_save_dirty = true;
    if (!sor2_save_in_play()) save_flush();
}

/* The frame's pads: the built-in route (SOR2_ROUTE), or SMPC and the
 * launcher's script (PAD_SCRIPT). */
static void read_pads(sat_pad_state_t *pad, const uint8_t profile[2], const boot_handoff_t *h) {
#ifdef SOR2_ROUTE
    uint16_t raw[2];
    const bool scripted = route_step(raw);
    sat_pad_update(pad, raw, scripted, profile, h->btn_map);
    g_sor2_probe.route_ticks = s_route.tick;
#else
    sat_diag_t *const d = sat_diag();
    sat_pad_script_cursor_t cur = { d->script_line, d->script_used, d->script_tick };
    sat_pad_poll(pad, &cur, profile, h->btn_map);
    d->script_line = cur.line;
    d->script_used = cur.used;
    d->script_tick = cur.tick;
#endif
}

int main(void) {
    sat_diag_t *const d = sat_diag();
    boot_handoff_t *const h = sat_exec_handoff();
    sat_bup_report_t bup;
    (void)sat_bup_init(&bup); /* before video and text init (sat_bup.h) */
    (void)sat_bup_load(&s_save); /* defaults when there is none */
    sat_hw_boot_mark(5u);
    sat_video_init();
    sat_video_text_init();
    sat_video_backdrop(0x8000u);
    sat_hw_boot_mark(6u);
    if (!boot_handoff_valid(h) || h->target != 2u || d->magic != SAT_DIAG_MAGIC) {
        boot_halt("no valid handoff: boot LAUNCHER.BIN");
    }
    d->boots_sor2++;
    d->sound_tries = s_hw.sound_tries;
    if (h->extram_mb != s_hw.extram_mb) boot_halt("RAM cartridge changed since cold boot");
    probe_init();

    sat_video_text_clear();
    sat_video_text_puts("\n  SOR2.BIN M2.2b slice: loading packs\n");
    sat_video_commit(NULL, 0);
    memset(g_wram, 0, sizeof(g_wram)); /* $000208's work RAM clear */
    /* The JP/EU editions' packs come from that cartridge (/SOR2J); Europe
     * at 60 Hz passes its region lock (D-132). At 50 Hz (Q-002 (d), Europe
     * only) the version byte reads PAL ($E0), which the lock lets through
     * itself, and one Saturn frame in six runs no tick. */
    g_sor2_jpeu = h->edition_id == ED_SOR2_JP || h->edition_id == ED_SOR2_EU;
    s_pal = h->video_hz == 1u && h->edition_id == ED_SOR2_EU;
    g_sor2_lock_bypass = h->edition_id == ED_SOR2_EU && !s_pal;
    (void)sat_pak_init();
    load_packs();
    (void)sat_audio_init(pak_path(SFX_PAK));
    sat_audio_mode_report_t mode;
#if defined(SOR2_SYNTH)
    (void)sat_audio_set_mode(SAT_AUDIO_SYNTHESIZED, &mode); /* full sound reset; Slave SH-2 stays off */
#else
    (void)sat_audio_set_mode(h->audio_mode == 1u ? SAT_AUDIO_SYNTHESIZED : SAT_AUDIO_STREAMED, &mode);
#endif
    d->audio_boot_tries = mode.tries;

    sor2_sat_io_reset();
    sor2_sat_io_set_version((uint8_t)(sor2_sat_version_for(h->edition_id) | (s_pal ? 0x40u : 0u)));
    sor2_sat_io_set_clock(frt);
    sat_video_vdp1_at_commit(); /* sprites with the planes, at V(n+1) (rule 3) */
    s_text_vdp2 = *vdp2_regs_get();
    sor2_rnd_init(); /* the renderer takes VDP1 and VDP2 from the text console */
#ifdef SOR2_SPRITE_MODE
    sor2_rnd_set_original(SOR2_SPRITE_MODE == 1); /* a picture check's build: the launcher has no option yet */
#else
    sor2_rnd_set_original(h->sprite_mode == 1u);
#endif
    sor2_vdp_port_init(sor2_rnd_sink());
    sor2_vdp_port_set_runs(true); /* consecutive VRAM words as one renderer event; flushed before each build */
    sor_fiber_init(&s_fiber, g_fiber_stack, sizeof(g_fiber_stack), game_logic, NULL);
    sat_exec_watch_frame_counter(&s_frame_counter);
#ifdef SOR2_ROUTE
    {
        uint16_t skip[2];
        (void)route_step(skip); /* the reference's tick 1 */
    }
#endif

    sat_pad_state_t pad;
    memset(&pad, 0, sizeof(pad));
    uint8_t profile[2] = { h->pad_profile[0], h->pad_profile[1] }; /* the launcher's, per port (§6.2); the pause menu toggles them */
    static sor2_pause_t s_pause;
    static const char *s_menu[4];
    const sor2_sat_io_stats_t *const io = sor2_sat_io_stats();
    const sor2_sat_sound_stats_t *const snd = sor2_sat_sound_stats();
    sor2_rnd_commit(); /* start at a VBlank-in */
    uint32_t vblanks = sat_video_stats()->vblank_in;
    uint32_t smpc_seen = sat_hw_smpc_mark()->count;
    uint32_t pal_phase = 0u;
    for (;;) {
        if (s_pal && ++pal_phase == 6u) {
            /* 50 ticks a second on 60 Hz output: this frame shows the last
             * picture again; no pads, logic, handler or sound frame, as a
             * VBlank the 50 Hz console does not have. The NTSC lost-tick
             * rule (D-107) stays (the PAL one is an open question). */
            pal_phase = 0u;
            scu_ihr_guard();
            sor2_rnd_commit();
            vblanks = sat_video_stats()->vblank_in;
            continue;
        }
        const uint16_t t0 = frt();
        const bool v1_done_t0 = vdp1_done();
        scu_ihr_guard();
        const uint32_t frame = s_t.frames + 1u;
        v1_ends_note(frame);
#if defined(SOR2_SWITCH_FRAMES)
        { /* test builds (SOR2_SWITCH): toggle the audio mode at these frames */
            static const uint32_t k_switch[] = { SOR2_SWITCH_FRAMES };
            for (uint32_t i = 0; i < sizeof(k_switch) / sizeof(k_switch[0]); i++) {
                if (frame == k_switch[i]) {
                    sor2_sat_sound_switch(sat_audio_mode() == SAT_AUDIO_STREAMED ? SAT_AUDIO_SYNTHESIZED
                                                                                 : SAT_AUDIO_STREAMED);
                }
            }
        }
#endif

        /* The pads: the newest SMPC results (the INTBACK issued at the
         * last VBlank-out), then the pad step the last frame's VBlank
         * handler held back, then this frame's logic. */
        const sat_hw_smpc_mark_t smpc = *sat_hw_smpc_mark();
        const uint32_t smpc_new = smpc.count - smpc_seen;
        smpc_seen = smpc.count;
        if (frame > 1u) read_pads(&pad, profile, h); /* frame 1: no handler has run (the route's tick 1) */
        uint16_t act[2] = { pad.actions[0], pad.actions[1] };
        if (pad.soft_return || sor2_pause_input(&s_pause, act, profile) == SOR2_PAUSE_RETURN) {
            sat_audio_bgm_stop(); /* the CD is shared: before the staging reads */
            save_flush();
            sat_exec_return_to_launcher();
        }
        const uint16_t buttons[2] = { sor2_sat_pad_from_actions(act[0]), sor2_sat_pad_from_actions(act[1]) };
        sor2_sat_io_set_pads(buttons);
        run_pad_step();
        const uint16_t tp = frt();

        const uint32_t dec0 = io->vdp_ticks;
        const uint32_t data0 = sor2_vdp_port_stats()->data_writes;
        const uint32_t fill0 = sor2_vdp_port_stats()->fill, copy0 = sor2_vdp_port_stats()->copy;
        const uint64_t dma0 = sor2_vdp_port_stats()->dma_bytes;
        const uint32_t spin0 = sat_hw_smpc_mark()->spins;
        const uint32_t ev0 = sor2_rnd_stats()->vram_events;
        s_extra_wait = false;
        /* The lost tick (D-107; AGENTS.md's exception, Colin's decision of
         * 2026-12-05): after a long display-on stage DMA in the last
         * handler the Genesis's logic does not run this tick, so neither
         * does this one. A data rule (sor2_vblank_tick_lost): no timing. */
        const bool lost = s_tick_lost;
        const bool paused_before = sor2_pause_flag();
        if (lost) {
            if (g_sor2_probe.lost < SOR2_LATE_LIST) g_sor2_probe.lost_list[g_sor2_probe.lost] = frame;
            g_sor2_probe.lost++;
        } else {
            s_in_fiber = true;
            const int alive = sor_fiber_resume(&s_fiber);
            s_in_fiber = false;
            if (!alive) sor2_sat_stop(SOR2_SAT_LOGIC_ENDED, 0u, 0u);
        }
        if (s_stop.why != SOR2_SAT_RUNNING) halt_loop();
        sor2_pause_after(&s_pause, paused_before, sor2_pause_flag(), (uint16_t)(buttons[0] | buttons[1]));
        const uint16_t t1 = frt();
        const uint32_t dec1 = io->vdp_ticks;
#ifdef SOR2_HOLD_LIFE
        hold_life(); /* after the tick's logic, as run_mdrt after each step */
#endif
        if (SOR2_STOP_TICK != 0u && frame == SOR2_STOP_TICK) {
            g_sor2_probe.stopped_at = frame;
            hold_loop();
        }

        s_in_handler = true; /* its pad step waits for the next frame's pads */
        sor2_vblank_interrupt();
        s_in_handler = false;
        s_tick_lost = sor2_vblank_tick_lost();
        sor2_vdp_port_flush(); /* the last run of VRAM words, before the build reads them */
        const uint16_t t2h = frt();
        const uint32_t dec2 = io->vdp_ticks;
        const uint32_t music0 = snd->music;
        const uint16_t t2 = t2h; /* the sound step runs after the commit (below) */
        sor2_rnd_build();
        const uint16_t t3 = frt();
        const bool v1_done_t3 = vdp1_done();

        const uint16_t dec_vbl = (uint16_t)(dec2 - dec1);
        sor2_frame_rec_t *const r = &s_ring[(frame - 1u) % SOR2_FRAME_RING];
        r->pad_at = (uint16_t)(tp - t0);
        r->logic = (uint16_t)(t1 - tp);
        r->dec_logic = (uint16_t)(dec1 - dec0);
        r->vblank = (uint16_t)((uint16_t)(t2h - t1) - dec_vbl);
        r->dec_vbl = dec_vbl;
        r->build = (uint16_t)(t3 - t2);
        r->flags = (uint16_t)((uint16_t)sor2_r8(SOR2_LOG_BYTE) << 8 |
                              (v1_done_t0 ? SOR2_FL_V1_DONE_T0 : 0u) | (v1_done_t3 ? SOR2_FL_V1_DONE_T3 : 0u) |
                              (s_extra_wait ? SOR2_FL_WAITS : 0u) | (lost ? SOR2_FL_LOST : 0u));
        r->smpc = (uint16_t)((smpc.vcnt & 0x3FFu) | (uint16_t)((smpc_new < 7u ? smpc_new : 7u) << 12));
        r->v1_end = 0xFFFFu;

        s_t.frames = frame;
        s_frame_counter = frame;
        d->game_frames_total++;
        s_t.logic = r->logic;
        s_t.vblank = (uint16_t)(t2 - t1);
        s_t.render = r->build;
        s_t.busy = (uint16_t)(t3 - t0);
        s_t.busy_sum += s_t.busy;
        const uint32_t share = pct(s_t.busy);
        s_t.over[share < 50u ? 0 : share < 80u ? 1 : share < 100u ? 2 : 3]++;
        if (s_t.busy > s_t.busy_max) {
            s_t.busy_max = s_t.busy;
            s_t.busy_max_frame = frame;
        }
        if (frame <= SOR2_LOAD_FRAMES) s_load[frame - 1u] = (uint8_t)(share < 255u ? share : 255u);
        {
            const uint32_t st = sor2_r16(0xFFFFFC42u) >> 1;
            const uint32_t k = st < SOR2_STAGE_SLOTS - 1u ? st : SOR2_STAGE_SLOTS - 1u;
            if (s_t.busy > g_sor2_probe.stage_busy_max[k]) {
                g_sor2_probe.stage_busy_max[k] = s_t.busy;
                g_sor2_probe.stage_busy_frame[k] = frame;
            }
        }

        v1_commit_note(frame);
        const uint32_t dropped0 = sat_video_stats()->v1_dropped;
        sor2_rnd_text(s_menu, sor2_pause_lines(&s_pause, profile, s_menu), s_pause.row);
        sor2_rnd_commit();
        {
            /* The sound step after the commit: the VDP1 plot starts at the
             * commit and must end by V(n+1), so nothing the picture does not
             * need runs before it (M2.3-verify). */
            const uint16_t ts = frt();
            const uint32_t handled0 = snd->music + snd->music_missing;
            sor2_sat_sound_frame();
            if (snd->music + snd->music_missing != handled0 && s_music_listed < SOR2_MUSIC_LIST) {
                g_sor2_probe.music_at[s_music_listed++] = frame;
            }
            r->sound = (uint16_t)(frt() - ts);
            if (snd->music != music0) r->flags |= SOR2_FL_MUSIC;
        }
#ifndef SOR2_CART_PACKS
        (void)sor2_res_update(); /* the packs the next frame's logic reads */
        /* The next area's map block, a step at a time in frames that had the
         * room (a 4 KiB step from Low WRAM is about 150 ticks). */
        if (s_t.busy < SOR2_SLOT_BUSY) (void)sor2_res_slot_step();
        {
            const sor2_res_stats_t *const rs = sor2_res_stats();
            g_sor2_probe.res_loads = rs->loads;
            g_sor2_probe.res_copies = rs->copies;
            g_sor2_probe.res_bytes = rs->bytes;
            g_sor2_probe.res_misses = rs->misses;
            g_sor2_probe.res_failures = rs->failures;
            g_sor2_probe.res_last_fail = rs->last_fail;
            g_sor2_probe.res_requests = rs->requests;
            g_sor2_probe.res_waits = rs->waits;
            g_sor2_probe.pak_buffer_min = sat_audio_pak_buffer_min();
            g_sor2_probe.res_slot_hits = rs->slot_hits;
        }
#endif
        if (!lost) save_frame(frame, h->edition_id, h->start_stage);
        if (sat_video_stats()->v1_dropped != dropped0) {
            r->flags |= SOR2_FL_V1_DROP;
            v1_commit_drop(frame);
            if (s_v1_drop_listed < SOR2_LATE_LIST) g_sor2_probe.drop_list[s_v1_drop_listed++] = frame;
        }
        const uint32_t now = sat_video_stats()->vblank_in;
        if (now - vblanks > 1u) {
            r->flags |= SOR2_FL_LATE;
            if (s_t.late < 16u) g_sor2_probe.late_first[s_t.late] = frame;
            if (s_t.late < SOR2_LATE_LIST) g_sor2_probe.late_list[s_t.late] = frame;
            s_t.late++;
            /* a black picture held while a pack loads is not seen (M2.3-load) */
            if (!sor2_rnd_dark()) g_sor2_probe.late_display_on++;
        }
        vblanks = now;
        if (frame >= SOR2_HEAVY_FROM &&
            ((r->flags & (SOR2_FL_LATE | SOR2_FL_LOST)) != 0u || s_t.busy >= SOR2_HEAVY_TICKS ||
             sat_video_stats()->commit_ticks >= SOR2_HEAVY_COMMIT)) {
            if (g_sor2_probe.heavy < SOR2_HEAVY_LIST) {
                sor2_heavy_rec_t *const hv = &s_heavy[g_sor2_probe.heavy];
                hv->frame = frame;
                hv->rec = *r;
                hv->tiles = (uint16_t)sor2_rnd_stats()->tile_ticks;
                hv->commit = (uint16_t)sat_video_stats()->commit_ticks;
                hv->maps = (uint16_t)sor2_rnd_stats()->map_ticks;
                hv->data = (uint16_t)(sor2_vdp_port_stats()->data_writes - data0);
                hv->fills = (uint16_t)((sor2_vdp_port_stats()->fill - fill0) << 8 |
                                       ((sor2_vdp_port_stats()->copy - copy0) & 0xFFu));
                hv->dma = (uint16_t)((sor2_vdp_port_stats()->dma_bytes - dma0) >> 4);
                hv->spin = (uint16_t)(sat_hw_smpc_mark()->spins - spin0);
                hv->events = (uint16_t)(sor2_rnd_stats()->vram_events - ev0);
            }
            g_sor2_probe.heavy++;
        }

        sor2_probe_t *const p = &g_sor2_probe;
        p->frames = frame;
        p->late = s_t.late;
        p->busy_max = s_t.busy_max;
        p->busy_max_frame = s_t.busy_max_frame;
        p->music_starts = snd->music;
        p->vblank_in = now;
        p->vin_vcnt = sat_video_stats()->vin_vcnt;
        p->smpc_irqs = smpc_seen;
        p->v1_ends = sat_video_stats()->v1_ends;
        p->v1_dropped = sat_video_stats()->v1_dropped;
        if ((frame & 15u) == 0u) sat_audio_status(&p->audio);
        if ((frame & 1023u) == 0u) {
            sat_heap_stats_t hs;
            sat_heap_sample(&hs);
            if (hs.high_water > p->heap_high_water) p->heap_high_water = hs.high_water;
        }
    }
}
