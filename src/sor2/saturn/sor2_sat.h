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
                             * renderer's event handlers behind it) */
} sor2_sat_io_stats_t;

const sor2_sat_io_stats_t *sor2_sat_io_stats(void);

/*
 * A free-running 16-bit clock (the SH-2 FRT on the Saturn) to time each VDP
 * port access into vdp_ticks; NULL (the default, and the host test) times
 * nothing. A tick count is rounded to whole ticks at both ends, so short
 * accesses add 0 or 1: the sum over a frame is right on average.
 */
void sor2_sat_io_set_clock(uint16_t (*clock)(void));

/* The version register: an export (US) NTSC console with no expansion
 * unit, as the reference answers for a non-Japanese cartridge (md_bus.c). */
#define SOR2_SAT_VERSION 0xA0u

/* --- sound (sor2_sat_sound.c) --- */

typedef struct {
    uint32_t requests;     /* sor2_sound_request calls */
    uint32_t music;        /* $01xx requests with a stream started ($0100 is S2_00) */
    uint32_t music_missing; /* $01xx requests whose stream did not start */
    uint32_t stops;        /* requests that stop the music ($0000, $0001) */
    uint32_t effects;      /* other requests: no Streamed effects path yet */
    uint32_t driver_frames; /* sor2_sound_driver($040000 / $040004) calls */
    uint16_t last_request;
    uint16_t playing;      /* the request whose stream plays, 0 if none */
} sor2_sat_sound_stats_t;

/* The frame's sound work, run by the scheduler outside the logic fiber:
 * the last music request of the frame starts its stream (or the music
 * stops), then sat_audio_update moves the stream's sectors. */
void sor2_sat_sound_frame(void);
const sor2_sat_sound_stats_t *sor2_sat_sound_stats(void);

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
 *   logic      the logic fiber, t0 to its frame wait
 *   dec_logic  of which in the VDP port decoder and the renderer's event
 *              handlers (port writes the logic makes itself)
 *   pad_at     when the pads were read, after t0 (the wait for the INTBACK
 *              issued at VBlank-out ends PAD_READY_TICKS after t0, or at
 *              the end of the logic if that is later)
 *   vblank     the VBlank handler ($00049A) and the pad read, without
 *              dec_vbl
 *   dec_vbl    the decoder and the renderer's event handlers during the
 *              VBlank handler (its DMAs and register writes)
 *   sound      the frame's music request (a start reads the stream's head
 *              from the CD at once) and sat_audio_update
 *   build      sor2_rnd_build: the VDP1 list and VDP2 queue
 *   flags      SOR2_FL_*; bits 8-15 the game mode ($FFFC03)
 *
 * Busy time is logic + vblank + dec_vbl + sound + build; the work ends at
 * pad_at - (pad read) + vblank + dec_vbl + sound + build after t0, roughly
 * pad_at + vblank + dec_vbl + sound + build. The commit then waits for
 * V(n+1).
 */
typedef struct {
    uint16_t logic, dec_logic, pad_at, vblank, dec_vbl, sound, build, flags;
} sor2_frame_rec_t;

#define SOR2_FL_LATE       0x0001u /* the commit missed V(n+1): a frame lost */
#define SOR2_FL_MUSIC      0x0002u /* a stream started (its head was read) */
#define SOR2_FL_V1_DONE_T0 0x0004u /* VDP1 EDSR.CEF at t0: the last field's plot had ended */
#define SOR2_FL_V1_DONE_T3 0x0008u /* VDP1 EDSR.CEF after build, before the commit */
#define SOR2_FL_WAITS      0x0010u /* the logic yielded inside a frame wait that saw $FFFC10 still set */

#define SOR2_FRAME_RING 2048u  /* records kept (the last ones; frame f, from 1, at (f - 1) % SOR2_FRAME_RING) */
#define SOR2_LOAD_FRAMES 20480u /* per-frame busy share kept for the first frames */

/*
 * The probe: what a script reads from Mednafen's save state
 * (tools/saturn/sor2_slice_probe.py). Big-endian words, in High WRAM
 * (.bss), found by its magic "S2PROBE1". Addresses are SH-2 addresses.
 */
typedef struct {
    uint32_t magic[2];      /* "S2PR", "OBE1" */
    uint32_t version;       /* 1 */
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
    uint32_t pad_ready_ticks;
    uint32_t self;          /* this block's own address (checks the state's address map) */
} sor2_probe_t;

#endif
