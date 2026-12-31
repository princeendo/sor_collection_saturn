#include "sat_exec.h"

#include <string.h>

#include <yaul.h>

#include "sat_cd.h"
#include "sat_crc32.h"
#include "sat_diag.h"
#include "sat_hw.h"
#include "sat_loading.h"
#include "sat_pad.h"
#include "sat_pak.h"
#include "sat_video.h"

extern const uint8_t exec_switch_stub[];
extern const uint8_t exec_switch_stub_end[];

static const volatile uint32_t *s_frame_counter;
#ifdef SAT_EXEC_FAULT_CRC
static uint32_t s_faults_left = SAT_EXEC_FAULT_CRC;
#endif

boot_handoff_t *
sat_exec_handoff(void)
{
    boot_handoff_t *h = (boot_handoff_t *)BOOT_HANDOFF_ADDR;
    __asm__("" : "+r"(h)); /* a fixed address, not an object GCC can size */
    return h;
}

const char *
sat_exec_err_name(sat_exec_err_t err)
{
    switch (err) {
    case SAT_EXEC_ERR_HANDOFF: return "no handoff entry";
    case SAT_EXEC_ERR_SIZE: return "bad size";
    case SAT_EXEC_ERR_READ: return sat_cd_fault_line();
    case SAT_EXEC_ERR_CRC: return "CRC mismatch";
    }
    return "?";
}

void
sat_exec_watch_frame_counter(const volatile uint32_t *counter)
{
    s_frame_counter = counter;
}

static uint32_t
frame_now(void)
{
    return s_frame_counter != NULL ? *s_frame_counter : 0u;
}

static uintptr_t
stage_addr(exec_target_t next)
{
    return next == EXEC_TARGET_SOR3 ? SAT_SOR3_STAGE_ADDR : SAT_LOW_STAGE_ADDR;
}

/* §3.1 step 1: read and check the image while Yaul and interrupts still work. */
static sat_exec_err_t
stage(exec_target_t next)
{
    sat_diag_t *const d = sat_diag();
    const boot_handoff_t *const h = sat_exec_handoff();
    if (!boot_handoff_valid(h) || next >= EXEC_TARGET_COUNT || h->bins[next].fad == 0u) {
        return SAT_EXEC_ERR_HANDOFF;
    }
    const exec_file_loc_t loc = h->bins[next];
    if (loc.byte_size == 0u || loc.byte_size > (next == EXEC_TARGET_SOR3 ? SAT_SOR3_MAX_BYTES : SAT_EXEC_MAX_BYTES)) {
        return SAT_EXEC_ERR_SIZE;
    }
    const uint32_t v0 = sat_video_stats()->vblank_in;
    if (!sat_pak_read(loc.fad, loc.byte_size, (void *)stage_addr(next))) {
        d->read_fails++;
        return SAT_EXEC_ERR_READ;
    }
    /* Check what the stub will copy: the cache-through view. */
    uint32_t crc = sat_crc32((const void *)(stage_addr(next) | SAT_UNCACHED), loc.byte_size);
    d->crc_checks++;
#ifdef SAT_EXEC_FAULT_CRC
    if (s_faults_left != 0u) {
        s_faults_left--;
        crc ^= 1u;
        d->crc_injected++;
    }
#endif
    d->stage_vblanks_last = sat_video_stats()->vblank_in - v0;
    if (next == EXEC_TARGET_LAUNCHER) {
        d->stage_vblanks_to_launcher = d->stage_vblanks_last;
    } else {
        d->stage_vblanks_to_game = d->stage_vblanks_last;
    }
    d->stage_bytes_last = loc.byte_size;
    if (crc != loc.crc32) {
        d->crc_fails++;
        return SAT_EXEC_ERR_CRC;
    }
    return 0;
}

/* §3.1 steps 2-6. */
__attribute__((noreturn)) static void
jump(exec_target_t next)
{
    sat_diag_t *const d = sat_diag();
    boot_handoff_t *const h = sat_exec_handoff();
    const uint32_t size = h->bins[next].byte_size;

    if (sat_loading_up()) {
        sat_video_plot_stop(); /* the loading screen stays on through the switch */
    } else {
        sat_video_mask();
    }
    sat_hw_teardown();

    if (s_frame_counter != NULL) {
        d->game_frame_at_jump = frame_now(); /* game -> launcher evidence only */
    }
    d->last_to = next;
    d->switches++;
    h->target = (uint8_t)next;
    boot_handoff_seal(h);

    const size_t stub_size = (size_t)(exec_switch_stub_end - exec_switch_stub);
    memcpy((void *)(EXEC_STUB_ADDR | SAT_UNCACHED), exec_switch_stub, stub_size);
    cpu_cache_purge();
    ((void (*)(uint32_t, uintptr_t))(EXEC_STUB_ADDR | SAT_UNCACHED))(size, stage_addr(next) | SAT_UNCACHED);
    __builtin_unreachable();
}

sat_exec_err_t
sat_exec_launch(exec_target_t next)
{
    sat_diag_t *const d = sat_diag();
    d->last_from = EXEC_TARGET_LAUNCHER;
    const sat_exec_err_t err = stage(next);
    if (err != 0) {
        d->shelf_failures++;
        return err; /* the launcher needs nothing from the staging region (it reads its covers again) */
    }
    jump(next);
}

static void
retry_screen(sat_exec_err_t err)
{
    sat_diag_t *const d = sat_diag();
    d->retry_screens++;
    static bool s_text_up; /* the game's renderer had the VDPs until now */
    if (!s_text_up) sat_video_text_again();
    s_text_up = true;
    sat_video_unmask();
    sat_video_backdrop(0x8000u | (8u << 10)); /* dark blue */
    sat_video_text_clear();
    sat_video_text_printf("\n\n  Cannot load LAUNCHER.BIN\n\n  (%s)\n\n  A: retry\n",
        sat_exec_err_name(err));
    sat_video_text_puts("\n");
    sat_video_text_puts(sat_cd_fault_text());
    const boot_handoff_t *const h = sat_exec_handoff();
    sat_pad_state_t pad;
    memset(&pad, 0, sizeof(pad));
    sat_pad_script_cursor_t cur = { d->script_line, d->script_used, d->script_tick };
    for (;;) {
        sat_video_commit(NULL, 0);
        scu_ihr_guard();
        sat_pad_poll(&pad, &cur, h->pad_profile, h->btn_map);
        d->script_line = cur.line;
        d->script_used = cur.used;
        d->script_tick = cur.tick;
        if (((pad.pressed[0] | pad.pressed[1]) & SAT_BTN_A) != 0u) {
            break;
        }
    }
    sat_video_text_clear();
    sat_video_commit(NULL, 0);
    sat_video_mask();
}

void
sat_exec_return_to_launcher(void)
{
    sat_diag_t *const d = sat_diag();
    d->last_from = sat_exec_handoff()->target;
    d->game_frame_at_stage = frame_now();
    sat_video_mask();
    for (;;) {
        d->stage_rounds++;
        sat_exec_err_t err = SAT_EXEC_ERR_HANDOFF;
        for (unsigned t = 0; t < SAT_EXEC_TRIES_PER_ROUND; t++) {
            err = stage(EXEC_TARGET_LAUNCHER);
            if (err == 0) {
                jump(EXEC_TARGET_LAUNCHER);
            }
        }
        retry_screen(err);
    }
}
