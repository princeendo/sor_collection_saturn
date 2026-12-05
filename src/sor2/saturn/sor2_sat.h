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
    uint32_t faults;        /* accesses the shim does not answer */
    uint32_t last_fault;    /* their last address */
} sor2_sat_io_stats_t;

const sor2_sat_io_stats_t *sor2_sat_io_stats(void);

/* The version register: an export (US) NTSC console with no expansion
 * unit, as the reference answers for a non-Japanese cartridge (md_bus.c). */
#define SOR2_SAT_VERSION 0xA0u

/* --- sound (sor2_sat_sound.c) --- */

typedef struct {
    uint32_t requests;     /* sor2_sound_request calls */
    uint32_t music;        /* $01xx requests with a stream started */
    uint32_t music_missing; /* $01xx requests whose stream did not start */
    uint32_t stops;        /* requests that stop the music ($0000, $0001, $0100) */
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

/* --- renderer hooks (provided by src/sor2/render, weak defaults here) --- */

/*
 * The renderer (src/sor2/render/sor2_rnd_*) defines these; until it lands,
 * sor2_sat_main.c's weak defaults give the decoder a sink that only counts
 * events and commit the text console.
 *
 *   sor2_render_init   once at boot, before the logic's first frame
 *   sor2_render_sink   the decoder's sink (sor2_vdp_port.h), set once
 *   sor2_render_frame  after the frame's VBlank handler (every port write
 *                      of the frame is in the sink): build the VDP1 command
 *                      list and queue the VDP2 writes (sat_video_queue),
 *                      then sat_video_commit, which returns at the VBlank-in
 *                      that latches them
 */
void sor2_render_init(void);
const sor2_vdp_sink_t *sor2_render_sink(void);
void sor2_render_frame(void);

#endif
