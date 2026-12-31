#ifndef SAT_DIAG_H
#define SAT_DIAG_H

/*
 * Run evidence in Low WRAM (SAT_LOW_DIAG_ADDR, cache-through), kept across
 * executable switches for unattended gates. Every executable writes it; a
 * gate reads it from a Mednafen save state (tools/saturn/exec_gate.py, which
 * takes the field list from this file, so every field is a uint32_t on its
 * own line between the markers). Cold boot clears it.
 */

#include <stdint.h>

#include "boot_handoff.h"

#define SAT_DIAG_MAGIC   0x534A4447u /* "SJDG" */
#define SAT_DIAG_VERSION 1u

typedef struct {
    /* sat_diag fields begin */
    uint32_t magic;
    uint32_t version;
    uint32_t cold_boots;
    uint32_t boots_launcher;
    uint32_t boots_sor1;
    uint32_t boots_sor2;
    uint32_t boots_sor3;
    uint32_t switches;            /* jumps to the copy stub */
    uint32_t last_from;
    uint32_t last_to;
    uint32_t script_line;         /* sat_pad_script_cursor_t, shared by all executables */
    uint32_t script_used;
    uint32_t script_tick;
    uint32_t crc_checks;          /* staged images checked */
    uint32_t crc_fails;           /* of which failed (real or injected) */
    uint32_t crc_injected;        /* failures forced by SAT_EXEC_FAULT_CRC */
    uint32_t read_fails;
    uint32_t stage_rounds;        /* game -> launcher staging rounds (up to 3 tries each) */
    uint32_t retry_screens;       /* "Cannot load LAUNCHER.BIN" screens shown */
    uint32_t shelf_failures;      /* launcher -> game failures reported on the shelf */
    uint32_t stage_vblanks_last;  /* VBlanks spent staging + checking the last switch */
    uint32_t stage_bytes_last;
    uint32_t game_frame_at_stage; /* game frame counter when game -> launcher staging began */
    uint32_t game_frame_at_jump;  /* ... and when the stub was entered: must be equal */
    uint32_t game_frames_total;   /* game frames run in all stubs */
    uint32_t progress_written;    /* the edition's highest stage the game saved before switching */
    uint32_t progress_save_rc;    /* sat_bup_save result for it */
    uint32_t sound_tries;         /* SNDON handshake attempts of the last boot (0: failed) */
    uint32_t cart_id;             /* dram_cart_id_get() of the last boot */
    uint32_t cart_rw_ok;
    uint32_t heap_high_water;     /* max over executables: bytes from the pool start to the end of the highest used block */
    uint32_t heap_used_max;       /* max over executables: bytes in used blocks */
    uint32_t heap_pool_start;
    uint32_t heap_probe_ok;       /* the walker saw a 4 KiB test allocation (launcher, cold boot) */
    uint32_t end_symbol_max;      /* max __end over executables */
    uint32_t bup_init_vector;     /* *(0x06000358) before BUP_Init */
    uint32_t bup_vector_table;    /* *(0x06000354) after BUP_Init */
    uint32_t bup_lib_used;        /* highest byte of the 16 KiB library area written, + 1 */
    uint32_t bup_work_used;       /* ... of the 8 KiB work area */
    uint32_t bup_guard_changed;   /* bytes changed in the 4 KiB after the work area */
    uint32_t bup_stat_rc;
    uint32_t bup_total_size;
    uint32_t bup_total_blocks;
    uint32_t bup_block_size;
    uint32_t bup_free_size;
    uint32_t bup_free_blocks;
    uint32_t bup_fit_count;       /* BUP_Stat datanum for our record size */
    uint32_t bup_found;           /* SOR_COLL_01 present at boot */
    uint32_t bup_record_blocks;   /* blocksize the BIOS reports for SOR_COLL_01 */
    uint32_t bup_record_size;
    uint32_t bup_comment_ok;      /* comment read back equal to "SOR JAM" */
    uint32_t bup_load_rc;
    uint32_t bup_save_rc;
    uint32_t bup_verify_rc;
    uint32_t bup_warned;          /* full / unformatted / no device warning shown */
    uint32_t bup_files_before;    /* directory entries at boot (all titles) */
    uint32_t bup_files_after;
    uint32_t bup_sessions;        /* sat_save_t.sessions after the last load */
    uint32_t bup_highest_stage;   /* the edition's highest stage (all characters) after the last load */
    uint32_t verdict;             /* launcher's final check: SAT_DIAG_PASS / FAIL bits */
    uint32_t verdict_tick;
    /* M0.3 audio (stub games; sat_audio.h) */
    uint32_t stage_vblanks_to_game;     /* switch time, launcher -> game staging + check (last) */
    uint32_t stage_vblanks_to_launcher; /* game -> launcher (last) */
    uint32_t audio_boot_tries;    /* handshake tries of the last game-boot mode set (0: failed) */
    uint32_t audio_streamed_loads;
    uint32_t audio_bank_mismatch; /* Streamed loads whose Sound RAM bank CRC != SFX.PAK's */
    uint32_t audio_bank_crc;      /* last load */
    uint32_t audio_pak_crc;
    uint32_t audio_bank_bytes;
    uint32_t audio_bgm_plays;
    uint32_t audio_bgm_fails;
    uint32_t audio_guard_changed; /* bytes of the FIFO's first 64 (0x68000-0x6803F) changed by loop-head loads (sum) */
    uint32_t audio_wraps;         /* loop ends reached, last play */
    uint32_t audio_rejoins;
    uint32_t audio_wraps_total;
    uint32_t audio_starves;       /* all plays */
    uint32_t audio_late;
    uint32_t audio_min_lead;      /* samples, least over plays (0x7FFF: none) */
    uint32_t audio_fifo_min;      /* bytes, least over plays */
    uint32_t audio_cd_restarts;
    uint32_t audio_cd_errors;
    uint32_t audio_max_frame_sectors;
    uint32_t audio_toggles;       /* Y: mode changes */
    uint32_t audio_toggle_fails;  /* mode changes without the 0x5351 handshake */
    uint32_t audio_toggle_tries_max;
    uint32_t audio_synth_entries;
    uint32_t audio_wraps_before_toggle;
    uint32_t audio_sfx_played;
    uint32_t audio_bench_ticks;   /* timer A overflows (256 samples) for audio_bench_samples */
    uint32_t audio_bench_samples;
    uint32_t audio_frames;        /* SOR2 frames with the stream on */
    /* M2.1b packs (stub SOR2.BIN built with PAK_CHECK=1) */
    uint32_t pak_expected;        /* loads in the generated list */
    uint32_t pak_loads;           /* packs found and read */
    uint32_t pak_ok;              /* ... whose header, index, data CRC and every lookup checked */
    uint32_t pak_missing;         /* not on the disc or unreadable */
    uint32_t pak_over;            /* would not fit what is left of its region: not read */
    uint32_t pak_bad;             /* header, CRC, index or lookup failed */
    uint32_t pak_first_bad;       /* list index + 1 of the first failure of any kind */
    uint32_t pak_guard_changed;   /* bytes changed in the 2 KiB after a region's end */
    uint32_t pak_bytes;           /* bytes read (whole sectors) */
    uint32_t pak_window_max;      /* most bytes one stage-region window held */
    uint32_t pak_lookups;         /* entries looked up by address */
    uint32_t pak_vblanks;         /* VBlanks the whole check took */
    /* M1.2 shelf (LAUNCHER.BIN; over every launcher boot) */
    uint32_t shelf_frames;
    uint32_t shelf_ticks_max;     /* FRT/128 ticks: a frame's time, commit return to commit return, less sat_video_stats' wait_ticks */
    uint32_t shelf_ticks_tick;    /* script_tick of that frame */
    uint32_t shelf_late;          /* VBlanks a frame missed (loads and launches left out) */
    uint32_t shelf_v1_dropped;    /* VDP1 lists dropped because the last was still being drawn */
    uint32_t shelf_v1_line_max;   /* latest VDP1 plot end: scanlines after the frame's VBlank-in */
    uint32_t shelf_swaps;         /* covers swapped for another edition's */
    uint32_t shelf_load_vblanks;  /* COVERS.PAK read, checked and shown (last boot) */
    uint32_t shelf_playable;      /* bit e: edition e can be launched */
    /* M1.3-sound, the Sound Room (LAUNCHER.BIN; over every launcher boot) */
    uint32_t room_frames;         /* the six as the shelf's; mode changes and loads left out */
    uint32_t room_ticks_max;
    uint32_t room_ticks_tick;
    uint32_t room_late;
    uint32_t room_v1_dropped;
    uint32_t room_v1_line_max;
    uint32_t room_opens;
    uint32_t room_leaves;
    uint32_t room_songs;          /* songs listed, of all games */
    uint32_t room_starts;         /* songs started: Streamed PLAYING, Synthesized heard (levels_frame, not the sample slot) */
    uint32_t room_heard_sor1;     /* bit n: song n of the list played */
    uint32_t room_heard_sor2;
    uint32_t room_heard_synth;    /* SoR2's, Synthesized; SoR1's: room_heard_synth1 */
    uint32_t room_fails;          /* songs that did not start */
    uint32_t room_start_frames;   /* the most frames a Streamed song took to start */
    uint32_t room_loops_max;      /* the highest loop counter shown */
    uint32_t room_samples;        /* SFX.PAK entries played */
    uint32_t room_switches;       /* full sound resets: the opening, a game change, Y */
    uint32_t room_switch_fails;   /* ... without a handshake, or a bank unlike SFX.PAK */
    uint32_t room_switch_vblanks; /* the longest, without the reading of CORE_*.PAK */
    uint32_t room_bank_crc;       /* the last Streamed bank, read back from Sound RAM */
    uint32_t room_pak_crc;        /* SFX.PAK's own */
    uint32_t room_core_loads;     /* CORE_*.PAK read and checked */
    uint32_t room_level_max_l;    /* meter segments, of 14 */
    uint32_t room_level_max_r;
    uint32_t room_level_moves;    /* frames a meter differed from the frame before */
    uint32_t room_cd_errors;      /* of all songs, as the next two */
    uint32_t room_starves;        /* Synthesized: register writes dropped */
    uint32_t room_slips;          /* Streamed: the slots passed the write position; Synthesized: waits for queue room */
    uint32_t room_faults;         /* reads of a driver that its CORE pack does not hold */
    uint32_t room_heard_synth1;   /* SoR1's songs, Synthesized */
    uint32_t room_effects;        /* effects of the FM and PSG channels asked for */
    /* M1.3-polish: the shelf's song and the loading screen (over every boot) */
    uint32_t menu_starts;         /* the song asked for and on the disc */
    uint32_t menu_plays;          /* ... and heard */
    uint32_t menu_ends;           /* faded out for a launch or the Sound Room */
    uint32_t menu_toggles;        /* Y on the shelf */
    uint32_t menu_busy;           /* a launch or the Sound Room found the stream still on: must be 0 */
    uint32_t menu_cd_errors;
    uint32_t menu_starves;
    uint32_t loading_shown;       /* by the launcher, before a switch */
    uint32_t loading_kept;        /* by a game, after it, with RAMCTL as the picture has it */
    /* M4.2a: a stub game's CRC-32 of its own image in High WRAM, before anything runs in it */
    uint32_t self_sor1;
    uint32_t self_sor2;
    uint32_t self_sor3;
    uint32_t self_bad;            /* ... unlike MANIFEST.BIN's */
    uint32_t self_bytes;          /* of the last */
    uint32_t self_crc;
    /* sat_diag fields end */
} sat_diag_t;

#define SAT_DIAG_PASS 0x50415353u /* "PASS" */

static inline sat_diag_t *
sat_diag(void)
{
    sat_diag_t *d = (sat_diag_t *)SAT_LOW_DIAG_ADDR;
    __asm__("" : "+r"(d)); /* a fixed address, not an object GCC can size */
    return d;
}

#endif
