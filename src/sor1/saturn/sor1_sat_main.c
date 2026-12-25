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
 *   sound    after the commit: the sound driver's frame, its effects and the stream
 *            (sor1_sat_sound.c)
 *
 * So frame k's logic is tick k of run_mdrt --lag-free. SoR1's lost ticks (D-140) are not
 * lost here (Colin, 2026-12-22); only a check build takes a route's from SOR1_LOST_TICKS, as
 * tests/parity/sor1_native_run.c takes the reference's as given.
 *
 * CORE.PAK is in g_core_pak, PLAYERS.PAK in the first player slot, ART.PAK in the stage
 * region and SFX.PAK's samples in Sound RAM, all read before the first frame
 * (sor1_sat_load.c); after that only the music reads the CD.
 *
 * Test builds (build_collection.sh): SOR1_ROUTE, SOR1_STOP_TICK, SOR1_HOLD_LIFE and
 * SOR1_END_MARK are SOR2_*'s twins. SOR1_LATE_TABLE=n lists every late frame, up to n.
 * SOR1_PLANT=1 or 2 (EXTRA_CFLAGS_ALL) breaks the rule at frame 1,000, to show that the
 * counters see it: a pack's sector read again, or a lookup no pack answers.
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
#ifdef SOR1_LOST_TICKS
static const uint32_t k_lost[] = { SOR1_LOST_TICKS };
#endif
#ifdef SOR1_LATE_TABLE
/* A check build's list of every late frame, in ticks of the clock (tools/saturn/sor1_late.py reads it from the
 * save state). `sound` is the frame before's, which runs in this one; `commit` includes its wait for the VBlank. */
static volatile struct {
    char magic[8];
    uint32_t self, late, room;
    struct {
        uint32_t frame, logic;
        uint16_t vblanks, sound, pad_at, handler, build, commit;
        uint8_t mode, dark, dropped, waits_in; /* waits_in: bit k, a timed INTBACK waited in step k */
    } row[SOR1_LATE_TABLE];
} s_late __attribute__((used));
/* Commits still being written with the display on after the VBlank, or with a write refused; and those written with it off. */
static volatile uint8_t s_commits_torn __attribute__((used)), s_commits_blanked __attribute__((used));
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
#include "sor2_sat_v1.h"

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
#ifdef SOR1_PLANT
    if (SOR1_PLANT == 2 && g_sor2_probe.frames == 999u) (void)sor1_data(0x090000u, 2u);
#endif
    for (;;) {
        sor_yield_frame();
        if (sor1_r8(0xFFFA00u) == 0u) return;
        s_extra_wait = true;
    }
}

uint32_t sor1_dev_read(uint32_t addr, uint8_t size) { return sor2_sat_io_read(addr, size); }

void sor1_dev_write(uint32_t addr, uint32_t value, uint8_t size) {
    if (addr == 0xC00000u && size != 1u) { /* the decoder's short path */
        if (size == 4u) sor2_vdp_port_data((uint16_t)(value >> 16));
        sor2_vdp_port_data((uint16_t)value);
    } else if (addr == 0xC00004u || addr == 0xC00000u) {
        sor2_vdp_port_write(addr, value, size);
    } else if (addr < 0xA00000u || addr >= 0xA02000u) { /* there is no Z80 whose RAM to load */
        sor2_sat_io_write(addr, value, size);
    }
}

/* Whole tiles at once: a screen's art takes about half the time (research/m3.3-load.md). */
void sor1_dev_tiles(const uint8_t *from, uint32_t size) { sor2_vdp_port_data_words(from, size / 2u); }
void sor1_dev_cells(const uint8_t *from, uint32_t n) { sor2_vdp_port_data_words(from, n); }

const uint8_t *sor2_vdp_port_source(uint32_t addr, uint32_t len) { return sor1_data(addr, len); }

const uint8_t *sor1_fault(uint32_t addr, uint32_t len) {
    g_sor2_probe.res_misses++;
    sor2_sat_stop(SOR2_SAT_NO_PACK, addr, len);
}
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

/* The probe's figures of the packs and the CD, for the run's report. */
static void note_disc(void) {
    sor2_probe_t *const p = &g_sor2_probe;
    const sor1_sat_load_t *const l = sor1_sat_load_stats();
    const sor1_sat_sound_stats_t *const snd = sor1_sat_sound_stats();
    p->res_loads = l->packs;
    p->res_bytes = l->bytes;
    p->res_copies = l->reads_at_boot; /* not 0, or the count of the next line is broken */
    p->res_requests = l->reads_after_boot;
    p->audio.starves = snd->starves;
    p->audio.cd_errors = snd->cd_errors + snd->music_missing;
}

static void print_pack_fault(void) {
    static const char *const k_fault[] = { "good", "missing from the disc", "too large", "not readable", "damaged or not readable" };
    const sor1_sat_load_t *const l = sor1_sat_load_stats();
    sat_video_text_printf("\n  SOR1 CANNOT START\n\n  /%s\n  is %s.\n", l->name, k_fault[l->fault]);
    if (l->fault == SOR1_PACK_TOO_LARGE) {
        sat_video_text_printf("\n  %lu bytes, room for %lu\n", (unsigned long)l->size, (unsigned long)l->room);
    }
}

static __attribute__((noreturn)) void halt_loop(void) {
    static const char *const k_why[] = { "running", "no routine at", "no pack holds", "device not answered:",
                                         "logic returned", "bad handoff" };
    const boot_handoff_t *const h = sat_exec_handoff();
    sat_pad_state_t pad;
    memset(&pad, 0, sizeof pad);
    note_disc();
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
        if (sor1_sat_load_stats()->fault != SOR1_PACK_GOOD) {
            print_pack_fault();
        } else {
            sat_video_text_printf("\n  SOR1 STOPPED\n\n  %s $%06lX (%lu)\n\n  frame %lu  mode %02X  stage %u\n",
                                  k_why[s_stop.why], (unsigned long)s_stop.addr, (unsigned long)s_stop.len,
                                  (unsigned long)g_sor2_probe.frames, sor1_r8(MODE), sor1_r16(STAGE) + 1u);
        }
        sat_video_text_puts("\n  hold L+R+Start to return\n");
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
    note_disc();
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

#ifdef SOR1_SHOW_TICKS
/*
 * A check build's pictures (tools/saturn/sor1_picture_check.sh): each of these ticks is held for 20 seconds, 30
 * VBlanks in Smooth and 30 in Original in turn, and then the game goes on. The music stops at the first one.
 */
static const uint32_t k_show[] = { SOR1_SHOW_TICKS };
static void show(uint32_t frame) {
    for (uint32_t i = 0; i < sizeof k_show / sizeof k_show[0]; i++) {
        if (k_show[i] != frame) continue;
        sat_audio_bgm_stop();
        end_mark('H', frame);
        for (uint32_t k = 0; k < 1200u; k++) {
            scu_ihr_guard();
            sor2_rnd_set_original(k / 30u % 2u != 0u);
            sor2_rnd_build();
            sor2_rnd_commit();
        }
        sor2_rnd_set_original(false);
    }
}
#endif

/* --- boot --- */

void sor1_sat_load_sync(void) { cpu_cache_purge(); }

/* The stop's address: the pack, then the fault (sor1_sat.h). */
static void load_packs(void) {
    uint8_t *const at[] = { g_core_pak, (uint8_t *)PLAYERS_ADDR, (uint8_t *)SAT_LOW_STAGE_ADDR };
    static const uint32_t k_room[] = { sizeof g_core_pak, PLAYERS_SIZE, SAT_LOW_STAGE_SIZE };
    if (sor1_sat_load(at, k_room)) return;
    const sor1_sat_load_t *const l = sor1_sat_load_stats();
    sor2_sat_stop(SOR2_SAT_BOOT, l->pack << 8 | (uint32_t)l->fault, l->size);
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
    memset(s_v1, -128, sizeof s_v1);
    p->v1_addr = (uint32_t)s_v1;
    p->heavy_addr = (uint32_t)s_ring; /* heavy stays 0 */
}

static void game_logic(void *arg) {
    (void)arg;
    sor1_reset(); /* $000208, into the main loop */
}

/* --- the frame --- */

static void read_pads(sat_pad_state_t *pad, const uint8_t profile[2], const boot_handoff_t *h) {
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
    if (pad != NULL) sat_pad_update(pad, raw, true, profile, h->btn_map);
#else
    sat_diag_t *const d = sat_diag();
    if (pad == NULL) return;
    sat_pad_script_cursor_t cur = { d->script_line, d->script_used, d->script_tick };
    sat_pad_poll(pad, &cur, profile, h->btn_map);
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

/* The frame's figures; `now` is the VBlank-in count after its commit. The probe's lost_list, which has no
 * use here, holds the VBlanks that each frame in late_list took. From its middle on, late_list takes
 * only frames of three VBlanks or more, so that a whole game's screen changes fit. */
static void note_frame(uint32_t frame, sor2_frame_rec_t *r, uint32_t busy, uint32_t vblanks, uint32_t now) {
    sor2_probe_t *const p = &g_sor2_probe;
    /* The clock goes round every 65,536 ticks, 18.7 frames: put back the rounds. */
    busy += ((now - vblanks) * FRAME_TICKS - busy + 0x8000u) & ~0xFFFFu;
    const uint32_t share = (busy * 100u + FRAME_TICKS / 2u) / FRAME_TICKS;
    const uint32_t stage = sor1_r16(STAGE) < SOR2_STAGE_SLOTS - 1u ? sor1_r16(STAGE) : SOR2_STAGE_SLOTS - 1u;
    if (busy > p->busy_max) {
        p->busy_max = busy;
        p->busy_max_frame = frame;
    }
    if (sor1_r8(MODE) == 0x16u && busy > p->stage_busy_max[stage]) { /* in play: the room left */
        p->stage_busy_max[stage] = busy;
        p->stage_busy_frame[stage] = frame;
    }
    if (frame <= SOR2_LOAD_FRAMES) s_load[frame - 1u] = (uint8_t)(share < 255u ? share : 255u);
    if (now - vblanks > 1u) {
        r->flags |= SOR2_FL_LATE;
        if (p->late < 16u) p->late_first[p->late] = frame;
        static uint32_t listed;
        if (listed < SOR2_LATE_LIST && (listed < SOR2_LATE_LIST / 2u || now - vblanks > 2u)) {
            p->late_list[listed] = frame;
            p->lost_list[listed++] = now - vblanks;
        }
        p->late++;
        if (!sor2_rnd_dark()) p->late_display_on++;
    }
    const uint32_t dropped = sat_video_stats()->v1_dropped;
    if (dropped != p->v1_dropped) {
        v1_commit_drop(frame);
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
    note_disc();
    if ((frame & 1023u) == 0u) {
        sat_heap_stats_t heap;
        sat_heap_sample(&heap);
        if (heap.high_water > p->heap_high_water) p->heap_high_water = heap.high_water;
    }
}

#ifdef SOR1_LATE_TABLE
static uint32_t s_spun[6]; /* timed INTBACKs that waited, as counted at the end of each step of STEPS (sor1_late.py) */
#define STEP_END(step) (s_spun[step] = sat_hw_smpc_mark()->spins)
static void note_late(uint32_t frame, const sor2_frame_rec_t *r, uint32_t busy, uint32_t commit, uint32_t frames) {
    static uint16_t sound;
    static uint32_t spins;
    uint8_t waits_in = 0u;
    for (uint32_t i = 0; i < 6u; i++) {
        if (s_spun[i] != spins) waits_in |= (uint8_t)(1u << i);
        spins = s_spun[i];
    }
    if (s_late.self == 0u) {
        memcpy((void *)s_late.magic, "S1LATE01", 8u);
        s_late.self = (uint32_t)(uintptr_t)&s_late;
        s_late.room = SOR1_LATE_TABLE;
    }
    if (frames > 1u) {
        const uint32_t at = s_late.late++;
        busy += (frames * FRAME_TICKS - busy + 0x8000u) & ~0xFFFFu; /* as note_frame does */
        if (at < SOR1_LATE_TABLE) {
            s_late.row[at].frame = frame;
            s_late.row[at].logic = busy - r->pad_at - r->vblank - r->build;
            s_late.row[at].vblanks = (uint16_t)frames;
            s_late.row[at].sound = sound;
            s_late.row[at].pad_at = r->pad_at;
            s_late.row[at].handler = r->vblank;
            s_late.row[at].build = r->build;
            s_late.row[at].commit = (uint16_t)commit;
            s_late.row[at].mode = (uint8_t)(r->flags >> 8);
            s_late.row[at].dark = sor2_rnd_dark();
            s_late.row[at].dropped = (r->flags & SOR2_FL_V1_DROP) != 0u;
            s_late.row[at].waits_in = waits_in;
        }
    }
    const sat_video_stats_t *const v = sat_video_stats();
    const uint32_t torn = v->queue_spill + v->queue_full;
    s_commits_torn = (uint8_t)(torn < 255u ? torn : 255u);
    s_commits_blanked = (uint8_t)(v->blanked < 255u ? v->blanked : 255u);
    sound = r->sound;
}
#else
#define STEP_END(step) ((void)0)
#endif

static sat_save_t s_save;

/* One try: a full or failing device runs unsaved. The figures are sor2_sat_main.c's. */
static void save_write(uint8_t edition) {
    sat_diag_t *const d = sat_diag();
    int32_t verify;
    d->progress_save_rc = (uint32_t)sat_bup_save(&s_save, &verify);
    d->progress_written = 0u;
    for (unsigned c = 0; c < 8u; c++) {
        if (s_save.highest_stage[edition][c] > d->progress_written) d->progress_written = s_save.highest_stage[edition][c];
    }
}

int main(void) {
    sat_diag_t *const d = sat_diag();
    boot_handoff_t *const h = sat_exec_handoff();
    sat_bup_report_t bup;
    (void)sat_bup_init(&bup);    /* before video and text init (sat_bup.h) */
    (void)sat_bup_load(&s_save); /* defaults when there is none */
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

    sor2_sat_io_reset();
    sor2_sat_io_set_six_button(false);
    /* 50 ticks a second (Q-002 (d)), as on a European console: its version byte, and one frame in six without a tick */
    const bool pal = h->video_hz == 1u && h->edition_id == ED_SOR1_USA;
    sor2_sat_io_set_version(h->edition_id == ED_SOR1_JP ? SOR2_SAT_VERSION_JP : pal ? SOR2_SAT_VERSION | 0x40u : SOR2_SAT_VERSION);
    sat_video_vdp1_at_commit(); /* sprites with the planes, at V(n+1) */
    sor2_rnd_init();
    sor2_rnd_set_original(h->sprite_mode == 1u);
    sor2_vdp_port_init(sor2_rnd_sink());
    sor2_vdp_port_set_runs(true);
    load_packs(); /* after the renderer's start, so that a pack's fault and one in play stop the same way */
    d->audio_boot_tries = sor1_sat_load_stats()->sound_tries;
#ifdef SOR1_SYNTH
    const bool synth = true;
#else
    const bool synth = h->audio_mode == 1u;
#endif
    if (synth) (void)sat_audio_set_mode(SAT_AUDIO_SYNTHESIZED, NULL);
    sor_fiber_init(&s_fiber, g_fiber_stack, sizeof g_fiber_stack, game_logic, NULL);
    sat_exec_watch_frame_counter(&s_frame_counter);

    sat_pad_state_t pad;
    memset(&pad, 0, sizeof pad);
    uint8_t profile[2] = { h->pad_profile[0], h->pad_profile[1] }; /* the pause menu changes them */
    static sor2_pause_t s_pause;
    static const char *s_menu[SOR2_PAUSE_ROWS];
    read_pads(NULL, profile, h); /* a route's tick 1 */
    sor2_rnd_commit();  /* start at a VBlank-in */
    sor1_sat_load_done();
    uint32_t vblanks = sat_video_stats()->vblank_in;
    for (uint32_t frame = 1u;; frame++) {
        const uint16_t t0 = frt();
        STEP_END(0);
        scu_ihr_guard();
        v1_ends_note(frame);
        if (frame > 1u) read_pads(&pad, profile, h);
        uint16_t act[2];
        for (unsigned p = 0; p < 2u; p++) act[p] = sor1_user_actions(pad.raw[p], profile[p], h->btn_map[p]);
        const int menu = sor2_pause_input(&s_pause, act, profile);
        if (pad.soft_return || menu == SOR2_PAUSE_RETURN) {
            sat_audio_bgm_stop(); /* the CD is shared */
            if (sor1_user_changed(&s_save, h->edition_id)) save_write(h->edition_id);
            sat_exec_return_to_launcher();
        }
        if (menu == SOR2_PAUSE_RESUME) sor1_user_resume(act);
        if (menu == SOR2_PAUSE_AUDIO) sor1_sat_sound_switch();
        const uint16_t buttons[2] = { sor2_sat_pad_from_actions(act[0]), sor2_sat_pad_from_actions(act[1]) };
        sor2_sat_io_set_pads(buttons);
        if (s_pads_due) pads_now();
        s_pads_due = false;
        s_extra_wait = false;
        const uint16_t t1 = frt();
        STEP_END(1);

        s_in_fiber = true;
        bool lost = false;
#ifdef SOR1_LOST_TICKS
        for (uint32_t i = 0; i < sizeof k_lost / sizeof k_lost[0]; i++) lost = lost || k_lost[i] == frame;
#endif
        const bool paused_before = sor1_user_paused();
        const int alive = lost || sor_fiber_resume(&s_fiber);
        s_in_fiber = false;
        /* Only a Start sets SoR1's flag, but it may do so a tick late ($FFFA47 keeps it): so not by this tick's pads. */
        sor2_pause_after(&s_pause, paused_before, sor1_user_paused(), SOR2_PAD_START);
        if (!alive) sor2_sat_stop(SOR2_SAT_LOGIC_ENDED, 0u, 0u);
        if (s_stop.why != SOR2_SAT_RUNNING) halt_loop();
#ifdef SOR1_HOLD_LIFE
        hold_life();
#endif
        const uint16_t t2 = frt();
        STEP_END(2);
        if (SOR1_STOP_TICK != 0u && frame == SOR1_STOP_TICK) hold_loop(frame);

#ifdef SOR1_PLANT
        if (frame == 1000u) {
            sat_pak_loc_t loc;
            if (SOR1_PLANT == 1 && sat_pak_find("SOR1/ART.PAK", &loc)) (void)sat_pak_read(loc.fad, 2048u, (void *)SAT_LOW_SCRATCH_ADDR);
        }
#endif
        s_in_handler = true;
        sor1_vblank();
        s_in_handler = false;
        sor2_vdp_port_flush();
        const uint16_t t3 = frt();
        STEP_END(3);
        sor2_rnd_build();
        const uint16_t t4 = frt();
        STEP_END(4);
        v1_commit_note(frame);
        sor2_rnd_text(s_menu, sor2_pause_lines(&s_pause, profile, s_menu), s_pause.row);
        sor2_rnd_commit();
        const uint32_t now = sat_video_stats()->vblank_in;
        const uint16_t t5 = frt();
        STEP_END(5);
#ifdef SOR1_SWITCH_FRAMES
        static const uint32_t k_switch[] = { SOR1_SWITCH_FRAMES };
        for (uint32_t i = 0; i < sizeof k_switch / sizeof k_switch[0]; i++) {
            if (k_switch[i] == frame) sor1_sat_sound_switch();
        }
#endif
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
        static uint16_t sound; /* the frame before's runs in this one */
        note_frame(frame, r, (uint16_t)(t4 - t0) + sound, vblanks, now);
        sound = r->sound;
#ifdef SOR1_LATE_TABLE
        note_late(frame, r, (uint16_t)(t4 - t0), (uint16_t)(t5 - t4), now - vblanks);
#endif
        vblanks = now;
#ifdef SOR1_SHOW_TICKS
        show(frame + 1u); /* this frame's handler is the start of the reference's next tick */
        vblanks = sat_video_stats()->vblank_in;
#endif
        s_frame_counter = frame;
        d->game_frames_total++;
        if (frame == 1u) sor1_user_start(&s_save, h->edition_id);
        else if (sor1_user_frame(&s_save, h->edition_id, h->start_stage)) save_write(h->edition_id);
        if (pal && frame % 5u == 0u) { /* the last picture again, as sor2_sat_main.c does */
            scu_ihr_guard();
            sor2_rnd_commit();
            vblanks++; /* a repeat that takes longer makes the next tick late */
            g_sor2_probe.v1_dropped = sat_video_stats()->v1_dropped; /* the repeat's drop is counted, but is not the next tick's */
        }
    }
}
