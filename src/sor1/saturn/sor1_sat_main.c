/*
 * SOR1.BIN, the native game (M3.3-slice): SoR1's lifted logic (src/sor1/game)
 * on the Saturn. Built with SOR1_SLICE=1 (saturn/disc/build_collection.sh); without it
 * SOR1.BIN is the stub.
 *
 * The frame is SoR2's (src/sor2/saturn/sor2_sat_main.c says why it is the Genesis
 * order, with no output queue). From VBlank-in V(n):
 *
 *   pads     the newest SMPC results, then the VBlank handler's pad read ($00810C),
 *            held back from the last frame's handler (--wrap, saturn/disc/Makefile)
 *   logic    the fiber runs to its next frame wait (sor1_wait_vblank)
 *   handler  sor1_vblank ($019D16): what the logic built goes through the VDP port
 *            decoder to the renderer
 *   render   sor2_rnd_build, sor2_rnd_commit: shown at V(n+1)
 *   sound    after the commit: music requests and the stream
 *
 * So frame k's logic is tick k of run_mdrt --lag-free. SoR1's lost ticks (D-140) are not
 * lost here (Colin, 2026-12-22).
 *
 * CORE.PAK is in g_core_pak, PLAYERS.PAK in the first player slot and ART.PAK in the stage
 * region, all read before the first stream; after that only the music reads the CD.
 *
 * Test builds (build_collection.sh): SOR1_ROUTE, SOR1_STOP_TICK, SOR1_HOLD_LIFE and
 * SOR1_END_MARK are SOR2_*'s twins.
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
#include "sat_pak.h"
#include "sat_video.h"
#include "sor1_game.h"
#include "sor1_sat.h"
#include "sor2_rnd.h"
#include "sor2_sat.h"
#include "sor2_vdp_port.h"
#include "sor_fiber.h"
#include "sor_game_mem.h"

#ifdef SOR1_ROUTE
#include "sor1_route.inc"
#define ROUTE_COUNT (sizeof(k_sor1_route) / sizeof(k_sor1_route[0]))
#endif
#ifndef SOR1_STOP_TICK
#define SOR1_STOP_TICK 0u
#endif
#ifndef SOR1_END_MARK
#define SOR1_END_MARK 0u
#endif

enum {
    FRAME_TICKS = 3507, /* FRT/128 ticks a frame (NTSC, 320 dots) */
    PLAYERS_ADDR = 0x00200000,
    PLAYERS_SIZE = 0x28000,
    MODE = 0xFFFF01,
    STAGE = 0xFFFF02,
};

static sat_hw_info_t s_hw;
static sor_fiber_t s_fiber;
static volatile bool s_in_fiber;
static bool s_in_handler, s_pads_due, s_extra_wait;
static volatile uint32_t s_frame_counter; /* for sat_exec */
static vdp2_registers_t s_text_vdp2; /* as the text console set them */
static struct {
    sor2_sat_stop_t why;
    uint32_t addr, len;
} s_stop;

/* The probe and its arrays, read from a save state (sor2_sat.h). */
sor2_probe_t g_sor2_probe;
static sor2_frame_rec_t s_ring[SOR2_FRAME_RING];
static uint8_t s_load[SOR2_LOAD_FRAMES];
static int8_t s_v1[SOR2_LOAD_FRAMES];

/* --- the platform boundary (sor1_game.h) --- */

void __real_sor1_pads_read(void);
void __wrap_sor1_pads_read(void);
static bool s_no_pad[2];
/* The game asks if a pad answers at each port ($FFFC06, $FFFC0A): without a second one its menu has no
 * two-player game. sor2_sat_io.c always answers as a pad. */
static void pads_now(void) {
    __real_sor1_pads_read();
    if (s_no_pad[0]) sor1_w8(0xFFFC06u, 1u);
    if (s_no_pad[1]) sor1_w8(0xFFFC0Au, 1u);
}

void __wrap_sor1_pads_read(void) {
    if (s_in_handler) s_pads_due = true;
    else pads_now();
}

void sor1_wait_vblank(void) {
    for (;;) {
        sor_yield_frame();
        if (sor1_r8(0xFFFA00u) == 0u) return;
        s_extra_wait = true;
    }
}

uint32_t sor1_dev_read(uint32_t addr, uint8_t size) { return sor2_sat_io_read(addr, size); }

void sor1_dev_write(uint32_t addr, uint32_t value, uint8_t size) {
    if (addr == 0xC00000u && size == 2u) {
        sor2_vdp_port_data((uint16_t)value); /* the decoder's short path */
    } else if (addr < 0xA00000u || addr >= 0xA02000u) { /* there is no Z80 whose RAM to load */
        sor2_sat_io_write(addr, value, size);
    }
}

const uint8_t *sor2_vdp_port_source(uint32_t addr, uint32_t len) { return sor1_data(addr, len); }

const uint8_t *sor1_fault(uint32_t addr, uint32_t len) { sor2_sat_stop(SOR2_SAT_NO_PACK, addr, len); }
/* sor2_sat_io.c's, for a device access it does not answer. */
const uint8_t *sor2_fault(uint32_t addr, uint32_t len);
const uint8_t *sor2_fault(uint32_t addr, uint32_t len) { sor2_sat_stop(SOR2_SAT_DEVICE, addr, len); }
void sor1_outside_slice(uint32_t pc) { sor2_sat_stop(SOR2_SAT_OUTSIDE_SLICE, pc, 0u); }

/* --- stopping --- */

/* sor2_sat_main.c's end mark, which sor2_slice_run.sh looks for. A data byte, not
 * #ifdef, so builds with and without it have the same code. */
static volatile const uint8_t s_end_mark_on = SOR1_END_MARK;

static void end_mark(char why, uint32_t frame) {
    if (s_end_mark_on == 0u) return;
    uint8_t mark[16] = "SOR2END";
    mark[7] = (uint8_t)why;
    for (unsigned i = 0; i < 4u; i++) mark[8u + i] = (uint8_t)(frame >> (24u - 8u * i));
    volatile uint8_t *const bup = (volatile uint8_t *)0x00180001UL + 2u * (32768u - 16u);
    for (unsigned i = 0; i < 16u; i++) bup[2u * i] = mark[i];
}

static __attribute__((noreturn)) void halt_loop(void) {
    static const char *const k_why[] = { "running", "no routine at", "no pack holds", "device not answered:",
                                         "logic returned", "boot failed, step" };
    const boot_handoff_t *const h = sat_exec_handoff();
    sat_pad_state_t pad;
    memset(&pad, 0, sizeof pad);
    end_mark('S', g_sor2_probe.frames);
    sat_audio_bgm_stop();
    *vdp2_regs_get() = s_text_vdp2; /* the renderer's screens off, the console back */
    vdp2_scrn_display_clear();
    sat_video_init();
    sat_video_text_init();
    sat_video_backdrop(0x8000u | 20u);
    for (;;) {
        scu_ihr_guard();
        sat_video_text_clear();
        sat_video_text_printf("\n  SOR1 STOPPED\n\n  %s $%06lX (%lu)\n\n  frame %lu  mode %02X  stage %u\n"
                              "\n  hold L+R+Start to return\n",
                              k_why[s_stop.why], (unsigned long)s_stop.addr, (unsigned long)s_stop.len,
                              (unsigned long)g_sor2_probe.frames, sor1_r8(MODE), sor1_r16(STAGE) + 1u);
        sat_pad_poll(&pad, NULL, h->pad_profile, h->btn_map);
        if (pad.soft_return) sat_exec_return_to_launcher();
        sat_video_commit(NULL, 0);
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
    while (s_in_fiber) sor_yield_frame(); /* the scheduler shows the halt screen */
    halt_loop();
}

/* SOR1_STOP_TICK reached: the work RAM and the picture stay as they are. */
static __attribute__((noreturn)) void hold_loop(uint32_t frame) {
    g_sor2_probe.stopped_at = frame;
    sat_audio_bgm_stop();
    sor2_vdp_port_flush();
    end_mark('H', frame);
    for (;;) {
        scu_ihr_guard();
        sor2_rnd_build();
        sor2_rnd_commit();
        g_sor2_probe.vblank_in = sat_video_stats()->vblank_in;
    }
}

/* --- boot --- */

static uint32_t load(const char *path, uint32_t addr, uint32_t cap, uint32_t step) {
    sat_pak_loc_t loc;
    if (!sat_pak_find(path, &loc)) sor2_sat_stop(SOR2_SAT_BOOT, step, 0u);
    if (sat_pak_sector_round(loc.size) > cap) sor2_sat_stop(SOR2_SAT_BOOT, step, loc.size);
    if (!sat_pak_read(loc.fad, loc.size, (void *)(SAT_UNCACHED | addr))) sor2_sat_stop(SOR2_SAT_BOOT, step, 1u);
    return loc.size;
}

static void load_packs(void) {
    (void)sat_pak_init();
    const uint32_t core = load("SOR1/CORE.PAK", (uint32_t)g_core_pak & 0x07FFFFFFu, sizeof g_core_pak, 1u);
    const uint32_t players = load("SOR1/PLAYERS.PAK", PLAYERS_ADDR, PLAYERS_SIZE, 2u);
    const uint32_t art = load("SOR1/ART.PAK", SAT_LOW_STAGE_ADDR, SAT_LOW_STAGE_SIZE, 3u);
    cpu_cache_purge(); /* the reads went through the cache-through mirror */
    if (sor1_open_core(g_core_pak, core) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 4u, 0u);
    if (sor1_open_pack((const void *)PLAYERS_ADDR, players) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 5u, 0u);
    if (sor1_open_pack((const void *)SAT_LOW_STAGE_ADDR, art) != SAT_SPAK_OK) sor2_sat_stop(SOR2_SAT_BOOT, 6u, 0u);
}

void user_init(void) {
    sat_hw_init(&s_hw, NULL, 0u);
    sat_hw_intback_timed(true); /* the pads just before VBlank-in */
}

static uint16_t frt(void) { return cpu_frt_count_get(); }

static void probe_init(void) {
    sor2_probe_t *const p = &g_sor2_probe;
    memset(p, 0, sizeof *p);
    p->magic[0] = 0x53325052u; /* "S2PR" */
    p->magic[1] = 0x4F424531u; /* "OBE1" */
    p->version = 8u;
    p->stop_tick = SOR1_STOP_TICK;
    p->wram_addr = (uint32_t)g_wram;
    p->ring_addr = (uint32_t)s_ring;
    p->ring_size = SOR2_FRAME_RING;
    p->load_addr = (uint32_t)s_load;
    p->load_size = SOR2_LOAD_FRAMES;
    p->self = (uint32_t)p;
    p->v1_slack_min = 0x7FFFFFFF;
    memset(s_v1, -128, sizeof s_v1); /* shortcut: plot ends are not timed; take sor2_sat_main.c's v1_ends_note when M3.3-video needs them */
    p->v1_addr = (uint32_t)s_v1;
    p->heavy_addr = (uint32_t)s_ring; /* heavy stays 0 */
}

static void game_logic(void *arg) {
    (void)arg;
    sor1_reset(); /* $000208, into the main loop */
}

/* --- the frame --- */

static void read_pads(sat_pad_state_t *pad, const boot_handoff_t *h) {
#ifdef SOR1_ROUTE
    /* Tick k + 1 at frame k; the reference's first two ticks read no pads. */
    static uint32_t span, used;
    uint16_t raw[2] = { 0u, 0u };
    while (span < ROUTE_COUNT && used >= k_sor1_route[span][0]) {
        span++;
        used = 0u;
    }
    if (span < ROUTE_COUNT) {
        raw[0] = k_sor1_route_pads[k_sor1_route[span][1]][0];
        raw[1] = k_sor1_route_pads[k_sor1_route[span][1]][1];
        used++;
        g_sor2_probe.route_ticks++;
    }
    static const uint8_t k_classic[2] = { SAT_PAD_PROFILE_CLASSIC, SAT_PAD_PROFILE_CLASSIC };
    if (pad != NULL) sat_pad_update(pad, raw, true, k_classic, h->btn_map);
#else
    sat_diag_t *const d = sat_diag();
    if (pad == NULL) return;
    sat_pad_script_cursor_t cur = { d->script_line, d->script_used, d->script_tick };
    sat_pad_poll(pad, &cur, h->pad_profile, h->btn_map);
    d->script_line = cur.line;
    d->script_used = cur.used;
    d->script_tick = cur.tick;
    for (unsigned p = 0; p < 2u; p++) {
        smpc_peripheral_digital_t digital;
        smpc_peripheral_digital_port((uint8_t)(p + 1u), &digital);
        s_no_pad[p] = !pad->scripted && !digital.connected;
    }
#endif
}

#ifdef SOR1_HOLD_LIFE
/* md_pad_script.h's md_sor1_hold_life. */
static void hold_life(void) {
    if (sor1_r16(0xFFFF00u) != 0x16u || sor1_r8(0xFFFA43u) != 0u) return;
    for (uint32_t object = 0xFFB800u; object <= 0xFFB880u; object += 0x80u) {
        const uint16_t life = sor1_r16(object + 0x32u);
        if (sor1_r8(object) != 0u && life >= 1u && life < 80u) sor1_w16(object + 0x32u, 80u);
    }
}
#endif

/* The frame's figures; `now` is the VBlank-in count after its commit. */
static void note_frame(uint32_t frame, sor2_frame_rec_t *r, uint32_t busy, uint32_t vblanks, uint32_t now) {
    sor2_probe_t *const p = &g_sor2_probe;
    const uint32_t share = (busy * 100u + FRAME_TICKS / 2u) / FRAME_TICKS;
    const uint32_t stage = sor1_r16(STAGE) < SOR2_STAGE_SLOTS - 1u ? sor1_r16(STAGE) : SOR2_STAGE_SLOTS - 1u;
    if (busy > p->busy_max) {
        p->busy_max = busy;
        p->busy_max_frame = frame;
    }
    if (busy > p->stage_busy_max[stage]) {
        p->stage_busy_max[stage] = busy;
        p->stage_busy_frame[stage] = frame;
    }
    if (frame <= SOR2_LOAD_FRAMES) s_load[frame - 1u] = (uint8_t)(share < 255u ? share : 255u);
    if (now - vblanks > 1u) {
        r->flags |= SOR2_FL_LATE;
        if (p->late < 16u) p->late_first[p->late] = frame;
        if (p->late < SOR2_LATE_LIST) p->late_list[p->late] = frame;
        p->late++;
        if (!sor2_rnd_dark()) p->late_display_on++;
    }
    const uint32_t dropped = sat_video_stats()->v1_dropped;
    if (dropped != p->v1_dropped) {
        r->flags |= SOR2_FL_V1_DROP;
        if (p->v1_dropped < SOR2_LATE_LIST) p->drop_list[p->v1_dropped] = frame;
        p->v1_dropped = dropped;
    }
    p->frames = frame;
    p->vblank_in = now;
    p->vin_vcnt = sat_video_stats()->vin_vcnt;
    p->v1_ends = sat_video_stats()->v1_ends;
    p->music_starts = sor1_sat_sound_stats()->music;
    if ((frame & 15u) == 0u) sat_audio_status(&p->audio);
    if ((frame & 1023u) == 0u) {
        sat_heap_stats_t heap;
        sat_heap_sample(&heap);
        if (heap.high_water > p->heap_high_water) p->heap_high_water = heap.high_water;
    }
}

int main(void) {
    sat_diag_t *const d = sat_diag();
    boot_handoff_t *const h = sat_exec_handoff();
    sat_video_init();
    sat_video_text_init();
    sat_video_backdrop(0x8000u);
    s_text_vdp2 = *vdp2_regs_get();
    if (!boot_handoff_valid(h) || h->target != EXEC_TARGET_SOR1 || d->magic != SAT_DIAG_MAGIC ||
        h->extram_mb != s_hw.extram_mb) {
        sor2_sat_stop(SOR2_SAT_BOOT, 0u, 0u);
    }
    d->boots_sor1++;
    d->sound_tries = s_hw.sound_tries;
    probe_init();
    memset(g_wram, 0, sizeof g_wram);
    load_packs();
    (void)sat_audio_init("SOR1/SFX.PAK");
    sat_audio_mode_report_t mode;
    (void)sat_audio_set_mode(SAT_AUDIO_STREAMED, &mode);
    d->audio_boot_tries = mode.tries;

    sor2_sat_io_reset();
    sor2_sat_io_set_six_button(false);
    sor2_sat_io_set_version(h->edition_id == ED_SOR1_JP ? SOR2_SAT_VERSION_JP : SOR2_SAT_VERSION);
    sat_video_vdp1_at_commit(); /* sprites with the planes, at V(n+1) */
    sor2_rnd_init();
    sor2_rnd_set_original(h->sprite_mode == 1u);
    sor2_vdp_port_init(sor2_rnd_sink());
    sor2_vdp_port_set_runs(true);
    sor_fiber_init(&s_fiber, g_fiber_stack, sizeof g_fiber_stack, game_logic, NULL);
    sat_exec_watch_frame_counter(&s_frame_counter);

    sat_pad_state_t pad;
    memset(&pad, 0, sizeof pad);
    read_pads(NULL, h); /* a route's tick 1 */
    sor2_rnd_commit();  /* start at a VBlank-in */
    uint32_t vblanks = sat_video_stats()->vblank_in;
    for (uint32_t frame = 1u;; frame++) {
        const uint16_t t0 = frt();
        scu_ihr_guard();
        if (frame > 1u) read_pads(&pad, h);
        if (pad.soft_return) {
            sat_audio_bgm_stop(); /* the CD is shared */
            sat_exec_return_to_launcher();
        }
        const uint16_t buttons[2] = { sor2_sat_pad_from_actions(pad.actions[0]),
                                      sor2_sat_pad_from_actions(pad.actions[1]) };
        sor2_sat_io_set_pads(buttons);
        if (s_pads_due) pads_now();
        s_pads_due = false;
        s_extra_wait = false;
        const uint16_t t1 = frt();

        s_in_fiber = true;
        const int alive = sor_fiber_resume(&s_fiber);
        s_in_fiber = false;
        if (!alive) sor2_sat_stop(SOR2_SAT_LOGIC_ENDED, 0u, 0u);
        if (s_stop.why != SOR2_SAT_RUNNING) halt_loop();
#ifdef SOR1_HOLD_LIFE
        hold_life();
#endif
        const uint16_t t2 = frt();
        if (SOR1_STOP_TICK != 0u && frame == SOR1_STOP_TICK) hold_loop(frame);

        s_in_handler = true;
        sor1_vblank();
        s_in_handler = false;
        sor2_vdp_port_flush();
        const uint16_t t3 = frt();
        sor2_rnd_build();
        const uint16_t t4 = frt();
        sor2_rnd_commit();
        const uint32_t now = sat_video_stats()->vblank_in;
        const uint16_t t5 = frt();
        sor1_sat_sound_frame();

        sor2_frame_rec_t *const r = &s_ring[(frame - 1u) % SOR2_FRAME_RING];
        *r = (sor2_frame_rec_t){
            .pad_at = (uint16_t)(t1 - t0),
            .logic = (uint16_t)(t2 - t1),
            .vblank = (uint16_t)(t3 - t2), /* the decoder's time included */
            .build = (uint16_t)(t4 - t3),
            .sound = (uint16_t)(frt() - t5),
            .flags = (uint16_t)((uint16_t)sor1_r8(MODE) << 8 | (s_extra_wait ? SOR2_FL_WAITS : 0u)),
            .smpc = (uint16_t)(sat_hw_smpc_mark()->vcnt & 0x3FFu),
            .v1_end = 0xFFFFu,
        };
        note_frame(frame, r, (uint16_t)(t4 - t0), vblanks, now);
        vblanks = now;
        s_frame_counter = frame;
        d->game_frames_total++;
    }
}
