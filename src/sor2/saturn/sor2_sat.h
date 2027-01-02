#ifndef SOR2_SAT_H
#define SOR2_SAT_H

/*
 * SoR2's Saturn platform layer (M2.2b slice): what the lifted game logic
 * (src/sor2/game) reaches through its platform boundary (sor2_game.h).
 *
 *   sor2_sat_io.c     the I/O shim: sor2_dev_read / sor2_dev_write (VDP
 *                     ports to the decoder, pads, version, Z80 bus)
 *   sor2_sat_sound.c  sor2_sound_request / sor2_sound_driver to sat_audio
 *   sor2_sat_main.c   boot, packs, the frame scheduler (sor2_wait_vblank),
 *                     sor2_outside_slice and the status screen
 *   sor2_fault.c      the halt for a read no pack holds, or a device access
 *                     the shim does not answer
 *
 * The I/O shim has no Yaul dependency: the host test
 * (tests/c/test_sor2_sat_io.c) runs the lifted pad readers on it and on the
 * reference bus (tools/host_ref/mdrt/md_bus.c).
 */

#include <stdbool.h>
#include <stdint.h>

#include "sat_audio.h"
#include "sat_bup.h"
#include "sat_sound_provider.h"
#include "sor2_vdp_port.h"

/* --- I/O shim (sor2_sat_io.c) --- */

/*
 * Genesis pad buttons, active high: the bit order of md_bus.h's MD_BTN_*
 * for the three-button set, then the six-button pad's extra buttons.
 */
#define SOR2_PAD_UP    0x0001u
#define SOR2_PAD_DOWN  0x0002u
#define SOR2_PAD_LEFT  0x0004u
#define SOR2_PAD_RIGHT 0x0008u
#define SOR2_PAD_A     0x0010u
#define SOR2_PAD_B     0x0020u
#define SOR2_PAD_C     0x0040u
#define SOR2_PAD_START 0x0080u
#define SOR2_PAD_X     0x0100u
#define SOR2_PAD_Y     0x0200u
#define SOR2_PAD_Z     0x0400u
#define SOR2_PAD_MODE  0x0800u

/*
 * The slice's pad mapping, from sat_pad's game actions (SAT_ACT_*) under
 * the Classic profile: Saturn A, B, C, X, Y, Z and Start are Genesis A, B,
 * C, X, Y, Z and Start; the D-pad is the D-pad; L and R are Mode. The
 * launcher's QoL and custom profiles arrive with M2.3 (§6.2).
 */
uint16_t sor2_sat_pad_from_actions(uint16_t actions);

/* Power-on state: data and control ports 0, both pads released, six-button
 * protocol on. */
void sor2_sat_io_reset(void);

/*
 * The buttons each pad holds from now on (ports 1 and 2), and the start of
 * a new frame's reads: each six-button pad's TH count restarts, as the pad
 * does once TH has stayed put for about 1.5 ms (it always has between two
 * VBlank handlers).
 */
void sor2_sat_io_set_pads(const uint16_t buttons[2]);

/* Six-button (true) or three-button (false) pads. A reader that makes one
 * TH cycle a frame, as SoR2's does, gets the same bytes from either. */
void sor2_sat_io_set_six_button(bool six);

/* The device read and write behind sor2_dev_read / sor2_dev_write. */
uint32_t sor2_sat_io_read(uint32_t addr, uint8_t size);
void sor2_sat_io_write(uint32_t addr, uint32_t value, uint8_t size);

typedef struct {
    uint32_t vdp_writes;    /* to the decoder */
    uint32_t vdp_status;    /* control port reads */
    uint32_t pad_reads;     /* data port reads, ports 1-3 */
    uint32_t version_reads;
    uint32_t z80_requests;  /* $A11100 writes */
    uint32_t z80_resets;    /* $A11200 writes */
    uint32_t psg_writes;    /* $C00011 (VDP area offsets $10-$17): counted only */
    uint32_t tmss_writes;   /* $A14000-$A14003: accepted, nothing to unlock */
    uint32_t faults;        /* accesses the shim does not answer */
    uint32_t last_fault;    /* their last address */
    uint32_t vdp_ticks;     /* clock ticks spent in the decoder (and the
                             * renderer's event handlers behind it); not
                             * for word writes to $C00000 itself (below) */
} sor2_sat_io_stats_t;

const sor2_sat_io_stats_t *sor2_sat_io_stats(void);

/*
 * A free-running 16-bit clock (the SH-2 FRT on the Saturn) to time each VDP
 * port access into vdp_ticks; NULL (the default, and the host test) times
 * nothing. A tick count is rounded to whole ticks at both ends, so short
 * accesses add 0 or 1: the sum over a frame is right on average. Word
 * writes to the data port's own address ($C00000, sor2_vdp_data) are not
 * timed: two FRT reads cost a word about 117 cycles in Mednafen, more than
 * the word's own work (M2.2b); their time stays in the logic's.
 */
void sor2_sat_io_set_clock(uint16_t (*clock)(void));

/* The version register: an export (US) NTSC console with no expansion
 * unit, as the reference answers for a non-Japanese cartridge (md_bus.c),
 * and the Japanese console's byte (INV-002 §1). Bit 6 (PAL) comes with
 * the 50 Hz pacer (M2.3-user). */
#define SOR2_SAT_VERSION    0xA0u
#define SOR2_SAT_VERSION_JP 0x20u
/* The byte for boot_handoff_t.edition_id: Japanese for ED_SOR2_JP, export
 * otherwise. sor2_sat_io_reset keeps it. */
uint8_t sor2_sat_version_for(uint8_t edition_id);

/* SOR_COLL_01's SoR2 part (sor2_sat_save.c, M2.3-user). `rows_in` puts a
 * saved table over the cartridge's (all zero: none saved); `rows_out` and
 * `track_stage` copy changes out and say whether there were any;
 * `in_play`: the stage or duel frame runs (no save writes then). */
bool sor2_save_in_play(void);
void sor2_save_rows_in(const uint8_t rows[SAT_SAVE_SOR2_ROWS]);
bool sor2_save_rows_out(uint8_t rows[SAT_SAVE_SOR2_ROWS]);
bool sor2_save_track_stage(uint8_t highest[8]);

/* The pause menu over SoR2's own pause (sor2_sat_pause.c, M2.3-user).
 * `flag`: the game stands in its paused frame ($007802). After each tick,
 * `after` has the menu up while it does. Both games clear their flag in the
 * tick that gets the resume's Start, so the menu does not come back.
 * Before each tick, `input` takes the frame's actions (SAT_ACT bits) and
 * leaves the game's: zero while the menu is up, a Start to resume.
 * `lines`: the rows to draw (0 when closed). */
enum { SOR2_PAUSE_PLAY, SOR2_PAUSE_HOLD, SOR2_PAUSE_RESUME, SOR2_PAUSE_RETURN, SOR2_PAUSE_AUDIO /* SoR1's */ };
enum { SOR2_PAUSE_ROWS = 6 }; /* the most */
typedef struct {
    bool up, open;
    uint8_t row;
    uint16_t prev[2], mask;
} sor2_pause_t;
bool sor2_pause_flag(void);
void sor2_pause_after(sor2_pause_t *p, bool flag);
int sor2_pause_input(sor2_pause_t *p, uint16_t actions[2], uint8_t profile[2]);
unsigned sor2_pause_lines(const sor2_pause_t *p, const uint8_t profile[2], const char *lines[]);
void sor2_sat_io_set_version(uint8_t version);

/* --- sound (sor2_sat_sound.c) --- */

typedef struct {
    uint32_t requests;     /* sor2_sound_request calls */
    uint32_t music;        /* $01xx requests whose stream started playing ($0100 is S2_00) */
    uint32_t music_missing; /* $01xx requests whose stream did not start */
    uint32_t stops;        /* $0000 (pause) and $0001 (fade) requests */
    uint32_t effects;      /* other requests: no Streamed effects path yet */
    uint32_t voices;       /* $02xx requests keyed on the voice slot */
    uint32_t driver_frames; /* sor2_sound_driver($040000 / $040004) calls */
    uint16_t last_request;
    uint16_t playing;      /* the request whose stream plays, 0 if none */
    /* Mode switches (sor2_sat_sound_switch): how many, how many failed
     * (no 0x5351 handshake, or a Streamed bank whose CRC is not SFX.PAK's),
     * and the last one's handshake tries and the two CRCs. */
    uint32_t switches;
    uint32_t switch_failures;
    uint32_t switch_tries;
    uint32_t switch_bank_crc;
    uint32_t switch_pak_crc;
} sor2_sat_sound_stats_t;

/* The frame's sound work, run by the scheduler outside the logic fiber:
 * the last music request of the frame starts its stream (or the music
 * stops), then sat_audio_update moves the stream's sectors. */
void sor2_sat_sound_frame(void);
const sor2_sat_sound_stats_t *sor2_sat_sound_stats(void);
/* Switch the audio mode at the next sor2_sat_sound_frame (master plan §3.2
 * full reset, 0x5351 handshake): the driver restarts and the music playing
 * carries over, from its start, into the new mode. */
void sor2_sat_sound_switch(sat_audio_mode_t mode);
/* Point the native driver's device writes at sat_audio (the Sound Room's
 * Synthesized audition, sor2_sat_provider.c). */
void sor2_sat_sound_use_driver(void);
/* SoR2's Sound Room provider (sat_sound_provider.h). */
extern const sat_sound_provider_t g_sor2_sound_provider;

/* --- stops (sor2_sat_main.c) --- */

typedef enum {
    SOR2_SAT_RUNNING = 0,
    SOR2_SAT_OUTSIDE_SLICE, /* sor2_outside_slice(pc): code the slice has not lifted */
    SOR2_SAT_NO_PACK,       /* sor2_fault: a read no loaded pack holds */
    SOR2_SAT_DEVICE,        /* sor2_fault: a device access the I/O shim does not answer */
    SOR2_SAT_LOGIC_ENDED,   /* the logic fiber returned */
    SOR2_SAT_BOOT,          /* a pack did not load or open (addr: the step) */
} sor2_sat_stop_t;

/*
 * Stop the game with the reason on screen (master plan §1.2 rule 2: a
 * failure report, never a fallback). From the logic fiber it records the
 * reason and yields for good; the scheduler then shows the halt screen.
 * Never returns.
 */
__attribute__((noreturn)) void sor2_sat_stop(sor2_sat_stop_t why, uint32_t addr, uint32_t len);

/* --- the frame log and the probe (sor2_sat_main.c) --- */

/*
 * One frame of the scheduler, in FRT/128 ticks (3,507 a frame; a tick is
 * 128 SH-2 cycles), all big-endian 16-bit words. t0 is the return of the
 * previous commit, just after VBlank-in V(n):
 *
 *   pad_at     the pad step's end, after t0: the newest SMPC results read
 *              and the VBlank handler's pad reads ($0019AE) and pad frame
 *              ($0007C8), held back from the last frame's handler, run
 *   logic      the logic fiber, from pad_at to its frame wait
 *   dec_logic  of which in the VDP port decoder and the renderer's event
 *              handlers (port writes the logic makes itself; word writes
 *              to $C00000 are not timed and count as logic)
 *   vblank     the VBlank handler ($00049A) without its pad step and
 *              without dec_vbl
 *   dec_vbl    the decoder and the renderer's event handlers during the
 *              VBlank handler (its DMAs and register writes)
 *   sound      the frame's music request and sat_audio_update
 *   build      sor2_rnd_build: the VDP1 list and VDP2 queue
 *   flags      SOR2_FL_*; bits 8-15 the game mode ($FFFC03)
 *   smpc       the SMPC results the pad step read: bits 0-9 VDP2 VCNT at
 *              their interrupt (sat_hw_smpc_mark), bits 12-14 the System
 *              Manager interrupts since the last frame's pad step (0: no
 *              new results; at most 7)
 *   v1_end     the end of this frame's VDP1 list's first plot: bits 0-9
 *              VCNT at the sprite draw end interrupt, bits 12-14 the
 *              VBlank-ins between the commit's start and it (0: before
 *              V(n+1)); $FFFF none seen
 *
 * Busy time is pad_at + logic + vblank + dec_vbl + sound + build, all
 * back to back from t0; the commit then waits for V(n+1).
 */
typedef struct {
    uint16_t logic, dec_logic, pad_at, vblank, dec_vbl, sound, build, flags, smpc, v1_end;
} sor2_frame_rec_t;

#define SOR2_FL_LATE       0x0001u /* the commit missed V(n+1): a frame lost */
#define SOR2_FL_MUSIC      0x0002u /* a stream started playing (the last step of its start) */
#define SOR2_FL_V1_DONE_T0 0x0004u /* VDP1 EDSR.CEF at t0: the last field's plot had ended */
#define SOR2_FL_V1_DONE_T3 0x0008u /* VDP1 EDSR.CEF after build, before the commit */
#define SOR2_FL_WAITS      0x0010u /* the logic yielded inside a frame wait that saw $FFFC10 still set */
#define SOR2_FL_V1_DROP    0x0020u /* the VDP1 list was not plotted: the last plot had not ended by V(n) (sat_video v1_dropped) */
#define SOR2_FL_LOST       0x0040u /* no logic this frame: the last handler's stage DMA lost the tick (D-107) */

#define SOR2_FRAME_RING 512u   /* records kept (the last ones; frame f, from 1, at (f - 1) % SOR2_FRAME_RING) */
#define SOR2_LOAD_FRAMES 12288u /* per-frame busy share and plot slack kept for the first frames */
#define SOR2_LATE_LIST 64u      /* late frames listed */
#define SOR2_MUSIC_LIST 8u      /* music starts listed */
#define SOR2_HEAVY_LIST 64u     /* heavy frames kept whole (version 6) */
#define SOR2_STAGE_SLOTS 10u    /* version 7: stages 1-8, 8 the ending ($FFFC42 = $10), 9 any other */
#define SOR2_HEAVY_TICKS 2630u  /* busy from 75% of a frame makes a frame heavy */
#define SOR2_HEAVY_COMMIT 260u  /* so does a VBlank-in copy from half the VBlank */
#ifndef SOR2_HEAVY_FROM
#define SOR2_HEAVY_FROM 1770u   /* heavy frames are kept from this frame on (Stage 1's play) */
#endif

/* A heavy frame's record, kept outside the ring (version 6): from frame
 * SOR2_HEAVY_FROM, late, lost, busy for SOR2_HEAVY_TICKS or more, or with a
 * VBlank-in copy of SOR2_HEAVY_COMMIT ticks or more. */
typedef struct {
    uint32_t frame;
    sor2_frame_rec_t rec;
    uint16_t tiles;  /* of build, build_tiles: the VDP2 queue entries and VDP1 store copies */
    uint16_t commit; /* the VBlank-in copy of this frame's VDP2 queue (sat_video commit_ticks) */
    uint16_t maps;   /* of build, build_maps (map cells, whole map rebuilds) */
    uint16_t data;   /* VDP data port words the frame wrote (logic and handler; low 16 bits) */
    uint16_t fills;  /* VRAM fills (bits 8-15) and copies (bits 0-7) the frame started */
    uint16_t dma;    /* 68000 DMA source bytes the frame moved, / 16 */
    uint16_t spin;   /* timed INTBACK issues that waited for the last one (sat_hw spins) */
    uint16_t events; /* VRAM events the decoder sent the renderer (runs and single words) */
} sor2_heavy_rec_t;

/*
 * The probe: what a script reads from Mednafen's save state
 * (tools/saturn/sor2_slice_probe.py). Big-endian words, in High WRAM
 * (.bss), found by its magic "S2PROBE1". Addresses are SH-2 addresses.
 */
typedef struct {
    uint32_t magic[2];      /* "S2PR", "OBE1" */
    uint32_t version;       /* 6: the heavy list; 5: ten-word records, the fields after self, music_at, audio, lost */
    uint32_t frames;        /* scheduler frames run (records written) */
    uint32_t route_ticks;   /* route ticks consumed (the reference's tick of the last frame's pads) */
    uint32_t stop_tick;     /* SOR2_STOP_TICK, 0 if none */
    uint32_t stopped_at;    /* the frame the stop tick was reached (logic held from then on), 0 if not */
    uint32_t wram_addr;     /* g_wram: the 64 KiB Genesis work RAM, $FF0000 at offset 0 */
    uint32_t ring_addr;     /* sor2_frame_rec_t[SOR2_FRAME_RING] */
    uint32_t ring_size;
    uint32_t load_addr;     /* uint8_t[SOR2_LOAD_FRAMES]: busy % of each frame (255 = 255% or more) */
    uint32_t load_size;
    uint32_t stop_why;      /* sor2_sat_stop_t */
    uint32_t stop_addr;
    uint32_t late;          /* frames whose commit missed its VBlank */
    uint32_t late_first[16]; /* the first 16 such frames */
    uint32_t busy_max, busy_max_frame;
    uint32_t music_starts;
    uint32_t vblank_in;     /* sat_video's VBlank-in count */
    uint32_t pad_ready_ticks; /* 0: the pad step waits for nothing */
    uint32_t self;          /* this block's own address (checks the state's address map) */
    /* version 2 and later */
    uint32_t v1_addr;       /* int8_t[SOR2_LOAD_FRAMES]: each frame's plot end in lines from
                             * V(n+1), halved (negative: before it); -128 none seen */
    uint32_t vin_vcnt;      /* VCNT read in the last VBlank-in callback (calibrates VCNT) */
    uint32_t smpc_irqs;     /* System Manager interrupts */
    uint32_t v1_ends;       /* VDP1 sprite draw ends */
    uint32_t late_list[SOR2_LATE_LIST]; /* the first 64 late frames */
    uint32_t music_at[SOR2_MUSIC_LIST]; /* the first 8 frames whose music request was handled (a start or a miss) */
    uint32_t v1_dropped;    /* VDP1 lists not plotted (sat_video_stats) */
    uint32_t drop_list[SOR2_LATE_LIST]; /* the first 64 frames whose list was dropped */
    /* version 4 */
    sat_audio_status_t audio; /* sat_audio_status, every 16 frames */
    /* version 5 */
    uint32_t lost;          /* frames whose logic did not run: the lost tick (D-107) */
    uint32_t lost_list[SOR2_LATE_LIST]; /* the first 64 such frames */
    /* version 6 */
    uint32_t heavy;         /* heavy frames seen (late, lost, or busy from SOR2_HEAVY_TICKS) */
    uint32_t heavy_addr;    /* sor2_heavy_rec_t[SOR2_HEAVY_LIST]: the first ones */
    /* version 7: lifetime figures, from every frame (the load and plot
     * arrays above keep only the first SOR2_LOAD_FRAMES) */
    int32_t v1_slack_min;   /* lines from a plot's end to V(n+1), the fewest seen (negative: after it);
                             * 0x7FFFFFFF none seen */
    uint32_t v1_slack_min_frame;
    uint32_t v1_overruns;   /* plots that ended after their V(n+1) */
    uint32_t late_display_on; /* late commits with a lit picture (display on, a colour not black) */
    uint32_t stage_busy_max[SOR2_STAGE_SLOTS];   /* busiest frame's busy ticks by $FFFC42 / 2 */
    uint32_t stage_busy_frame[SOR2_STAGE_SLOTS]; /* and its frame */
    /* version 8: pack residency (M2.3-load, sor2_residency.h), every frame */
    uint32_t res_loads, res_copies, res_bytes, res_misses, res_failures, res_last_fail, res_requests, res_waits;
    uint32_t pak_buffer_min; /* least stream ring + FIFO bytes during a pack read (0xFFFFFFFF none) */
    uint32_t res_slot_hits;  /* streams unpacked from the map-block slot */
    uint32_t cache_packs;     /* packs in the 4 MiB cart cache (0: no cart) */
    uint32_t cache_hits;      /* loads copied from it */
    uint32_t cache_fallbacks; /* cart copies whose CRC did not match: read from the CD */
    uint32_t heap_high_water; /* the malloc pool's high-water mark (bytes from __end), every 1,024 frames */
} sor2_probe_t;

#endif
