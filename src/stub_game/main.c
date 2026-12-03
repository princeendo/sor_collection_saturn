/*
 * M0 stub game (SOR1.BIN / SOR2.BIN / SOR3.BIN, SOR_GAME_ID 1..3): the
 * game-side half of the executable switch. It holds the full §3.2 High WRAM
 * layout (sor_game_mem.c), runs a frame counter in g_wram on the frame-wait
 * fiber, and on L + R + Start saves progress to Backup RAM before staging
 * LAUNCHER.BIN (§3.1). Replaced by the real games from M2.
 */
#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"
#include "sat_bup.h"
#include "sat_diag.h"
#include "sat_exec.h"
#include "sat_heap.h"
#include "sat_hw.h"
#include "sat_pad.h"
#include "sat_video.h"
#include "sor_fiber.h"
#include "sor_game_mem.h"

#if !defined(SOR_GAME_ID) || SOR_GAME_ID < 1 || SOR_GAME_ID > 3
#error "SOR_GAME_ID is 1, 2 or 3"
#endif

static sat_hw_info_t s_hw;
static sat_save_t s_save;
static sor_fiber_t s_fiber;

/* The game's frame counter lives in the Genesis work RAM image. */
#define GAME_FRAME (*(volatile uint32_t *)(void *)&g_wram[0])

void
user_init(void)
{
    sat_hw_init(&s_hw, NULL, 0u);
}

/* Nested frame waits, as a 68000 scene calling WaitVBlank inside loops. */
static void
wait_frames(unsigned depth, unsigned n)
{
    if (depth > 0u) {
        wait_frames(depth - 1u, n);
        return;
    }
    for (unsigned i = 0; i < n; i++) {
        GAME_FRAME++;
        sor_yield_frame();
    }
}

static void
game_logic(void *arg)
{
    (void)arg;
    for (;;) {
        wait_frames(3u, 10u);
    }
}

static void
halt(const char *why)
{
    sat_video_backdrop(0x8000u | 24u);
    sat_video_text_clear();
    sat_video_text_printf("\n\n  SOR%d STUB HALTED\n\n  %s\n", SOR_GAME_ID, why);
    for (;;) {
        sat_video_commit(NULL, 0);
    }
}

int
main(void)
{
    sat_diag_t *const d = sat_diag();
    boot_handoff_t *const h = sat_exec_handoff();
    /* Backup RAM before video and text init (sat_bup.h). */
    sat_bup_report_t bup;
    (void)sat_bup_init(&bup);
    sat_video_init();

    sat_video_text_init();
    sat_video_backdrop(0x8000u | (6u << 10) | (3u << 5) | 3u);
    if (!boot_handoff_valid(h) || h->target != SOR_GAME_ID || d->magic != SAT_DIAG_MAGIC) {
        halt("no valid handoff: boot LAUNCHER.BIN");
    }
#if SOR_GAME_ID == 1
    d->boots_sor1++;
#elif SOR_GAME_ID == 2
    d->boots_sor2++;
#else
    d->boots_sor3++;
#endif
    d->sound_tries = s_hw.sound_tries;
    d->cart_id = s_hw.cart_id;
    d->cart_rw_ok = s_hw.cart_rw_ok;
    if (h->extram_mb != s_hw.extram_mb) {
        halt("RAM cartridge changed since cold boot");
    }

    (void)sat_bup_load(&s_save);

    /* The regions a game fills: CORE_*.PAK and the VDP scratch (M2). */
    memset(g_wram, 0, sizeof(g_wram));
    memset(g_core_pak, 0, sizeof(g_core_pak));
    memset(g_scratch, 0, sizeof(g_scratch));
#ifdef SOR_FOOTPRINT_OVERFLOW_TEST
    memset(g_footprint_overflow, 0, sizeof(g_footprint_overflow)); /* kept by the linker */
#endif
    sor_fiber_init(&s_fiber, g_fiber_stack, sizeof(g_fiber_stack), game_logic, NULL);
    sat_exec_watch_frame_counter(&GAME_FRAME);

    sat_pad_state_t pad;
    memset(&pad, 0, sizeof(pad));
    sat_heap_stats_t heap;
    sat_heap_sample(&heap);
    for (;;) {
        scu_ihr_guard();
        sat_pad_script_cursor_t cur = { d->script_line, d->script_used, d->script_tick };
        sat_pad_poll(&pad, &cur, h->pad_profile, h->btn_map);
        d->script_line = cur.line;
        d->script_used = cur.used;
        d->script_tick = cur.tick;

        if (pad.soft_return) {
            /* §3.1 game -> launcher: commit the save first, then stage. */
            uint8_t *const stage = &s_save.highest_stage[h->edition_id % SAT_SAVE_EDITIONS][0];
            *stage = (uint8_t)(*stage % 8u + 1u);
            int32_t verify;
            d->progress_written = *stage;
            d->progress_save_rc = (uint32_t)sat_bup_save(&s_save, &verify);
            sat_heap_sample(&heap);
            sat_exec_return_to_launcher();
        }

        (void)sor_fiber_resume(&s_fiber); /* one game frame */
        d->game_frames_total++;
        if ((GAME_FRAME & 15u) == 0u) {
            sat_heap_sample(&heap);
        }
        sat_video_text_clear();
        sat_video_text_printf("\n  SOR%d.BIN stub game\n\n  frame %lu\n  fiber stack %u B\n"
            "  hold L+R+Start to return\n  hold %u\n",
            SOR_GAME_ID, (unsigned long)GAME_FRAME, (unsigned)sor_fiber_stack_used(&s_fiber),
            (unsigned)pad.hold);
        sat_video_commit(NULL, 0);
    }
}
