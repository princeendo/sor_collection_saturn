/*
 * LAUNCHER.BIN / 1ST_READ.BIN: boot, MANIFEST.BIN -> handoff (every boot),
 * Backup RAM, then the shelf (M1.2: shelf_model.c, drawn by ui_shelf.c), which
 * launches a game and is returned to with L + R + Start, and the Sound Room
 * (M1.3-sound: jukebox_model.c, ui_jukebox.c).
 *
 * With LAUNCHER_GATE (build_collection.sh: PAD_SCRIPT without PAD_SHELF) the M0
 * text shelf runs instead: the gates' recorded pads expect a game to start at
 * the first A, a stub game too. It is also the screen for a disc problem.
 */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"
#include "sat_audio.h"
#include "sat_bup.h"
#include "sat_cd.h"
#include "sat_crc32.h"
#include "sat_diag.h"
#include "sat_exec.h"
#include "sat_heap.h"
#include "sat_hw.h"
#include "sat_loading.h"
#include "sat_manifest.h"
#include "sat_pad.h"
#include "sat_pak.h"
#include "sat_video.h"
#include "shelf_model.h"
#include "ui_jukebox.h"
#include "ui_shelf.h"

static sat_hw_info_t s_hw;
static sat_save_t s_save;
static shelf_t s_shelf;
static uint8_t s_manifest[SAT_MANIFEST_MAX] __attribute__((aligned(4)));
static const char *const k_names[EXEC_TARGET_COUNT] = { "LAUNCHER.BIN", "SOR1.BIN", "SOR2.BIN", "SOR3.BIN" };
static const char *const k_titles[3] = { "Streets of Rage", "Streets of Rage 2", "Streets of Rage 3" };
#ifndef LAUNCHER_SOR2_EDITION
#define LAUNCHER_SOR2_EDITION ED_SOR2_USA /* text shelf only */
#endif
#ifndef LAUNCHER_SOR1_EDITION
#define LAUNCHER_SOR1_EDITION ED_SOR1_USA /* the same */
#endif
static const uint8_t k_editions[3] = { LAUNCHER_SOR1_EDITION, LAUNCHER_SOR2_EDITION, ED_SOR3_USA };
#ifndef LAUNCHER_START_STAGE
#define LAUNCHER_START_STAGE 0u /* text shelf only; a test build may set it */
#endif
#ifndef LAUNCHER_SCRIPT_PROFILE
#define LAUNCHER_SCRIPT_PROFILE SAT_PAD_PROFILE_CLASSIC /* a scripted run's ports (§5.2); a gate may pick QoL */
#endif

void
user_init(void)
{
    sat_hw_init(&s_hw, NULL, 0u);
}

static uint32_t
be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* Every boot: executables' FADs from the ISO directory, sizes and CRCs from
 * MANIFEST.BIN (§3.1). Returns a message for the screen, NULL when fine. */
static const char *
handoff_from_manifest(boot_handoff_t *h)
{
    sat_pak_loc_t loc;
    if (!sat_pak_find("MANIFEST.BIN", &loc) || loc.size < 12u ||
        sat_pak_sector_round(loc.size) > sizeof(s_manifest)) {
        return "MANIFEST.BIN missing";
    }
    if (!sat_pak_read(loc.fad, loc.size, s_manifest)) {
        return "MANIFEST.BIN unreadable";
    }
    const uint32_t count = ((uint32_t)s_manifest[6] << 8) | s_manifest[7];
    const uint32_t body = 8u + count * 24u;
    if (be32(s_manifest) != SAT_MANIFEST_MAGIC || body + 4u > loc.size ||
        be32(s_manifest + body) != sat_crc32(s_manifest, body)) {
        return "MANIFEST.BIN corrupt";
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *e = s_manifest + 8u + 24u * i;
        const uint32_t target = be32(e + 12);
        sat_pak_loc_t bin;
        if (target >= EXEC_TARGET_COUNT || !sat_pak_find(k_names[target], &bin) ||
            bin.size != be32(e + 16)) {
            return "MANIFEST.BIN does not match the disc";
        }
        h->bins[target].fad = bin.fad;
        h->bins[target].byte_size = bin.size;
        h->bins[target].crc32 = be32(e + 20);
    }
    /* Every pack and track the manifest lists is on the disc at its size. */
    const char *const missing = sat_pak_manifest_check(s_manifest, loc.size);
    if (missing != NULL) {
        static char msg[48];
        snprintf(msg, sizeof(msg), "not on the disc: %.24s", missing);
        return msg;
    }
    return NULL;
}

static void
diag_cold(sat_diag_t *d)
{
    memset(d, 0, sizeof(*d));
    d->magic = SAT_DIAG_MAGIC;
    d->version = SAT_DIAG_VERSION;
    d->cold_boots = 1u;
}

static void
bup_report(sat_diag_t *d, const sat_bup_report_t *r, sat_bup_status_t st)
{
    d->bup_init_vector = r->init_vector;
    d->bup_vector_table = r->vector_table;
    d->bup_lib_used = r->lib_used;
    d->bup_work_used = r->work_used;
    d->bup_guard_changed = r->guard_changed;
    d->bup_stat_rc = (uint32_t)r->stat_rc;
    d->bup_total_size = r->total_size;
    d->bup_total_blocks = r->total_blocks;
    d->bup_block_size = r->block_size;
    d->bup_free_size = r->free_size;
    d->bup_free_blocks = r->free_blocks;
    d->bup_fit_count = r->fit_count;
    d->bup_found = r->found;
    d->bup_files_before = r->files;
    if (r->found) {
        d->bup_record_blocks = r->record_blocks;
        d->bup_record_size = r->record_size;
        d->bup_comment_ok = r->comment_ok;
    }
    d->bup_warned = st != SAT_BUP_OK;
}

#ifdef SAT_BUP_SEED
/* Test image builder: foreign saves written through the BIOS (SAT_BUP_SEED=1),
 * then filler files until SOR_COLL_01 no longer fits (=2). Never shipped. */
static void
seed(sat_diag_t *d)
{
    static uint8_t data[4096];
    for (uint32_t i = 0; i < sizeof(data); i++) {
        data[i] = (uint8_t)(i * 7u + 3u);
    }
    int32_t rc = sat_bup_seed_write("FOREIGN_SAV", "OTHER GAME", data, 300u);
    sat_video_text_printf("  FOREIGN_SAV: %ld\n", (long)rc);
    rc = sat_bup_seed_write("ZZ_TENCHARS", "1234567890", data + 5, 100u);
    sat_video_text_printf("  ZZ_TENCHARS: %ld\n", (long)rc);
#if SAT_BUP_SEED == 2
    uint32_t size = 4096u;
    unsigned n = 0;
    for (;;) {
        sat_bup_report_t r;
        (void)sat_bup_init(&r);
        if (r.fit_count == 0u) {
            break;
        }
        char name[12] = "FILLER_00";
        name[7] = (char)('0' + n / 10u);
        name[8] = (char)('0' + n % 10u);
        rc = sat_bup_seed_write(name, "FILL", data, size);
        if (rc != 0) {
            if (size <= 64u) {
                break;
            }
            size /= 2u;
        } else {
            n++;
        }
    }
    sat_video_text_printf("  fillers: %u\n", n);
#endif
    sat_bup_report_t r;
    bup_report(d, &r, sat_bup_init(&r));
    sat_video_text_printf("  free blocks %lu, SOR_COLL_01 fits %lu\n",
        (unsigned long)r.free_blocks, (unsigned long)r.fit_count);
}
#endif

/* --- the shelf's song (M1.3-polish) --- */

#define MENU_SONG "AUDIO/S2_18.ADP" /* SoR2's Player Select; SoR1's is AUDIO/S1_8A.ADP */
#define FADE_FRAMES 16u             /* a launch and the Sound Room wait for them */
#define FADE_LEVEL  12u             /* 4.5 dB a frame */

static bool s_song_heard;

#ifndef LAUNCHER_GATE
/* Streamed mode without the games' effects: 8 VBlanks, so never while the shelf is shown. */
static void
song_sound_on(void)
{
    (void)sat_audio_init(NULL);
    (void)sat_audio_set_mode(SAT_AUDIO_STREAMED, NULL); /* false: it has no effects */
}
#endif

/* A disc without the song leaves the shelf silent; one that brings nothing does too, and sat_audio.c tries again. */
static void
song_start(void)
{
    s_song_heard = false;
    if (s_save.menu_music_off == 0u) {
        sat_diag()->menu_starts += sat_audio_bgm_start(MENU_SONG);
    }
}

static void
song_frame(void)
{
    sat_audio_update();
    if (!s_song_heard && sat_audio_bgm_state() == SAT_BGM_PLAYING) {
        s_song_heard = true;
        sat_diag()->menu_plays++;
    }
}

/* What went wrong under the song that ends now: the next start clears the counts. */
static void
song_count(void)
{
    sat_diag_t *const d = sat_diag();
    sat_audio_status_t st;
    sat_audio_status(&st);
    d->menu_cd_errors += st.cd_errors;
    d->menu_starves += st.starves;
}

/* Quiet, and the drive free. The picture stays as it is. */
static void
song_end(void)
{
    sat_diag_t *const d = sat_diag();
    if (sat_audio_bgm_state() == SAT_BGM_PLAYING && s_save.menu_music_off == 0u) { /* off: it is fading already */
        for (unsigned n = 1u; n <= FADE_FRAMES; n++) {
            sat_audio_bgm_level(FADE_LEVEL * n);
            sat_audio_update();
            sat_video_wait_vblank();
        }
        song_count();
        d->menu_ends++;
    }
    sat_audio_bgm_stop();
}

/* Y was pressed: kept at once, since there may be no launch to keep it. */
static void
song_toggled(void)
{
    sat_diag_t *const d = sat_diag();
    int32_t verify;
    d->menu_toggles++;
    if (s_save.menu_music_off != 0u) {
        song_count();
        sat_audio_bgm_fade(FADE_FRAMES);
        if (sat_audio_bgm_state() == SAT_BGM_STARTING) {
            sat_audio_bgm_stop();
        }
    }
    d->bup_save_rc = (uint32_t)sat_bup_save(&s_save, &verify);
    d->bup_verify_rc = (uint32_t)verify;
    if (s_save.menu_music_off == 0u) {
        song_start();
    }
    sat_video_wait_vblank();
    ui_frame_start(); /* the write took frames */
}

/* Save, fill the handoff and stage `edition`'s game. Returns only when the
 * game could not be loaded: why. */
static const char *
launch(uint8_t edition, bool text_shelf)
{
    sat_diag_t *const d = sat_diag();
    boot_handoff_t *const h = sat_exec_handoff();
    const unsigned game = shelf_game_of(edition);
    d->menu_busy += sat_audio_bgm_state() != SAT_BGM_OFF; /* the program's read needs the drive */
    s_save.sessions++;
    s_save.last_shelf_cursor = (uint8_t)game;
    s_save.last_edition[game] = edition;
    int32_t verify;
    d->bup_save_rc = (uint32_t)sat_bup_save(&s_save, &verify);
    d->bup_verify_rc = (uint32_t)verify;
    shelf_handoff(&s_save, edition, h);
    if (text_shelf) {
#ifdef LAUNCHER_VIDEO_HZ
        h->video_hz = LAUNCHER_VIDEO_HZ; /* a test build's (build_collection.sh VIDEO_HZ) */
#endif
        h->start_stage = LAUNCHER_START_STAGE;
        for (unsigned p = 0; p < 2u && sat_pad_script_present(); p++) {
            h->pad_profile[p] = LAUNCHER_SCRIPT_PROFILE;
        }
    }
    boot_handoff_seal(h);
    sat_heap_stats_t heap;
    sat_heap_sample(&heap);
    sat_loading_read(SAT_BAR_PROGRAM(h->bins[EXEC_TARGET_SOR1 + game].byte_size));
    return sat_exec_err_name(sat_exec_launch((exec_target_t)(EXEC_TARGET_SOR1 + game)));
}

int
main(void)
{
    sat_diag_t *const d = sat_diag();
    boot_handoff_t *const h = sat_exec_handoff();
    const bool returning = boot_handoff_valid(h) && h->target == EXEC_TARGET_LAUNCHER &&
        d->magic == SAT_DIAG_MAGIC;
    if (!returning) {
        diag_cold(d);
    }
    d->boots_launcher++;
    d->sound_tries = s_hw.sound_tries;
    d->cart_id = s_hw.cart_id;
    d->cart_rw_ok = s_hw.cart_rw_ok;

    /* Backup RAM before video and text init (sat_bup.h). */
    sat_bup_report_t bup;
    const sat_bup_status_t bup_status = sat_bup_init(&bup);
    bup_report(d, &bup, bup_status);
    sat_hw_boot_mark(5u);

    sat_video_init();
    sat_hw_boot_mark(6u);

    const char *problem = NULL;
    if (!sat_pak_init()) {
        problem = "CD directory unreadable";
    }
    sat_hw_boot_mark(7u);
    if (!returning) {
        memset(h, 0, sizeof(*h));
        h->magic = BOOT_HANDOFF_MAGIC;
        h->version = BOOT_HANDOFF_VERSION;
        h->target = EXEC_TARGET_LAUNCHER;
        h->pad_profile[0] = SAT_PAD_PROFILE_CLASSIC; /* the shelf's own; a game gets its saved ones */
        h->pad_profile[1] = SAT_PAD_PROFILE_CLASSIC;
    }
    /* Also when returning: a reset, or another image in the drive, leaves a
     * sealed handoff that names the last disc's files (Low WRAM survives).
     * Cleared even when the directory read failed, so the shelf lists none. */
    memset(h->bins, 0, sizeof(h->bins));
    if (problem == NULL) {
        problem = handoff_from_manifest(h);
    }
    sat_hw_boot_mark(8u);
    h->extram_mb = (uint8_t)s_hw.extram_mb;
    boot_handoff_seal(h);

    d->bup_load_rc = (uint32_t)sat_bup_load(&s_save);
    d->bup_sessions = s_save.sessions;
    d->bup_highest_stage = 0u; /* the edition's highest stage over its characters */
    for (unsigned c = 0; c < 8u; c++) {
        if (s_save.highest_stage[h->edition_id][c] > d->bup_highest_stage) {
            d->bup_highest_stage = s_save.highest_stage[h->edition_id][c];
        }
    }
    {
        uint32_t blocks, size, files;
        if (sat_bup_record_info(&blocks, &size, &files)) {
            d->bup_record_blocks = blocks;
            d->bup_record_size = size;
        }
        d->bup_files_after = files;
    }

#ifdef SAT_BUP_SEED
    sat_video_text_init();
    sat_video_text_clear();
    sat_video_text_puts("\n  BACKUP RAM SEED IMAGE\n\n");
    seed(d);
    d->verdict = SAT_DIAG_PASS;
    for (;;) {
        sat_video_commit(NULL, 0);
    }
#endif

    /* Editions the disc holds whose program the directory shows too. */
    uint8_t playable = shelf_playable(s_manifest, sizeof(s_manifest));
    for (uint8_t e = 0; e < SAT_EDITIONS; e++) {
        if (problem != NULL || h->bins[EXEC_TARGET_SOR1 + shelf_game_of(e)].fad == 0u) {
            playable &= (uint8_t)~(1u << e);
        }
    }
    d->shelf_playable = playable;
    shelf_init(&s_shelf, &s_save, playable, returning ? h->last_shelf_cursor : s_save.last_shelf_cursor);
#ifdef LAUNCHER_GATE
    const bool text_shelf = true;
#else
    if (problem == NULL) {
        ui_shelf_during_load(song_sound_on);
        problem = ui_shelf_init(&s_shelf);
    }
    const bool text_shelf = problem != NULL;
#endif
    if (text_shelf) {
        sat_video_text_init();
        sat_video_backdrop(0x8000u | (2u << 10) | (2u << 5) | 6u);
    }

    unsigned cursor = h->last_shelf_cursor < 3u ? h->last_shelf_cursor : 0u;
    const char *shelf_msg = NULL;
    sat_pad_state_t pad;
    memset(&pad, 0, sizeof(pad));
    /* Buttons already down at boot (L+R+Start from a game) are not presses. */
    pad.raw[0] = pad.raw[1] = 0xFFFFu;
    bool script_was_on = false;
    bool song_due = true;
    sat_heap_stats_t heap;
    if (!returning) {
        /* The walker must see an allocation, or a 0 B high-water proves nothing. */
        void *probe = malloc(4096u);
        sat_heap_sample(&heap);
        d->heap_probe_ok = probe != NULL && heap.used >= 4096u;
        free(probe);
        d->heap_high_water = 0u; /* the probe is not the program's use */
        d->heap_used_max = 0u;
    }
    sat_heap_sample(&heap);

    for (uint32_t frame = 0;; frame++) {
        scu_ihr_guard();
        sat_pad_script_cursor_t cur = { d->script_line, d->script_used, d->script_tick };
        sat_pad_poll(&pad, &cur, h->pad_profile, h->btn_map);
        d->script_line = cur.line;
        d->script_used = cur.used;
        d->script_tick = cur.tick;
        if (pad.scripted) {
            script_was_on = true;
        } else if (script_was_on && d->verdict == 0u) {
            /* The script has run out: the flow it drove is complete. */
            d->verdict = SAT_DIAG_PASS;
            d->verdict_tick = d->script_tick;
        }

        const uint16_t pressed = (uint16_t)(pad.pressed[0] | pad.pressed[1]);
        if (s_shelf.screen == SHELF_SOUND) {
            if ((frame & 15u) == 0u) {
                sat_heap_sample(&heap);
            }
            if (ui_jukebox_frame(pressed, pad.soft_return)) {
                s_shelf.screen = SHELF_TABS;
                ui_shelf_redraw();
            }
            continue;
        }
        if (!text_shelf) {
            const uint8_t music_off = s_save.menu_music_off;
            const uint8_t edition = shelf_step(&s_shelf, &s_save, pressed);
            if (s_save.menu_music_off != music_off) {
                song_toggled();
            }
            if (edition != SHELF_NONE) {
                ui_loading_show(edition, SAT_BAR_PROGRAM(h->bins[EXEC_TARGET_SOR1 + shelf_game_of(edition)].byte_size));
                song_end();
                s_shelf.message = launch(edition, false); /* still on the shelf (§3.1) */
                ui_loading_hide();
                song_due = true;
                (void)ui_shelf_reload(); /* the staging area held covers (SoR3's: all); the launch's message stays */
            }
            if (s_shelf.screen == SHELF_SOUND) {
                s_shelf.screen = SHELF_TABS;
                ui_shelf_frame(&s_shelf, &s_save, "LOADING", NULL);
                song_end();
                s_shelf.message = ui_jukebox_open(s_manifest, sizeof(s_manifest));
                song_due = true;
                if (s_shelf.message == NULL) {
                    s_shelf.screen = SHELF_SOUND;
                    continue;
                }
            }
            if ((frame & 15u) == 0u) {
                sat_heap_sample(&heap);
            }
            ui_shelf_frame(&s_shelf, &s_save, NULL,
                bup_status != SAT_BUP_OK ? "BACKUP RAM FULL OR ABSENT: NOT SAVING" : NULL);
            if (song_due) { /* the shelf is up again */
                song_due = false;
                song_start();
            }
            song_frame();
            continue;
        }

        if (pressed & SAT_BTN_LEFT) {
            cursor = (cursor + 2u) % 3u;
        }
        if (pressed & SAT_BTN_RIGHT) {
            cursor = (cursor + 1u) % 3u;
        }
        if ((pressed & (SAT_BTN_A | SAT_BTN_C | SAT_BTN_START)) != 0u && problem == NULL) {
            shelf_msg = h->bins[EXEC_TARGET_SOR1 + cursor].fad == 0u ? "not on this disc"
                                                                     : launch(k_editions[cursor], true);
        }

        if ((frame & 15u) == 0u) {
            sat_heap_sample(&heap);
        }
        sat_video_text_clear();
        sat_video_text_puts("\n  SoR Collection - M0 stub shelf\n\n");
        if (problem != NULL) {
            sat_video_text_printf("  DISC PROBLEM: %s\n", problem);
            sat_video_text_puts(sat_cd_fault_text());
        }
        for (unsigned i = 0; i < 3u; i++) {
            const bool present = h->bins[EXEC_TARGET_SOR1 + i].fad != 0u;
            sat_video_text_printf("  %c %-18s %s\n", i == cursor ? '>' : ' ', k_titles[i],
                present ? "" : "(absent)");
        }
        sat_video_text_printf("\n  %s\n", shelf_msg != NULL ? shelf_msg : "");
        if (bup_status != SAT_BUP_OK) {
            sat_video_text_puts("  Backup RAM: no room or not ready -\n  playing without saving\n");
        }
        sat_video_text_printf("\n  boots %lu  switches %lu  sessions %lu\n",
            (unsigned long)d->boots_launcher, (unsigned long)d->switches,
            (unsigned long)s_save.sessions);
        sat_video_text_printf("  SNDON tries %lu  cart %02lX  RAM %lu MiB\n",
            (unsigned long)d->sound_tries, (unsigned long)d->cart_id,
            (unsigned long)s_hw.extram_mb);
        sat_video_text_printf("  BUP %ld blk %lu/%lu  rec %lu blk\n",
            (long)bup.stat_rc, (unsigned long)bup.free_blocks,
            (unsigned long)bup.total_blocks, (unsigned long)d->bup_record_blocks);
        sat_video_text_printf("  crc %lu/%lu fail  retry %lu  stage %lu vbl\n",
            (unsigned long)d->crc_fails, (unsigned long)d->crc_checks,
            (unsigned long)d->retry_screens, (unsigned long)d->stage_vblanks_last);
        sat_video_text_printf("  heap %lu B  tick %lu%s\n", (unsigned long)d->heap_high_water,
            (unsigned long)d->script_tick, d->verdict == SAT_DIAG_PASS ? "  DONE" : "");
        sat_video_commit(NULL, 0);
    }
}
