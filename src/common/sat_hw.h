#ifndef SAT_HW_H
#define SAT_HW_H

/*
 * Saturn hardware invariants (master plan §1.2 rule 6): the BIOS SCU
 * MACH/MACL guard, SNDOFF -> DSP clear -> program -> SNDON (0x5351) before
 * the VBlank-out INTBACK, SSHOFF, the optional RAM cartridge probe, and the
 * reverse teardown before an executable switch (§3.1 steps 3-4).
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SAT_SOUND_STATUS     0x0F06u /* Sound RAM word the 68EC000 program sets */
#define SAT_SOUND_MAGIC      0x5351u
#define SAT_SOUND_ORIGIN     0x0400u
#define SAT_SOUND_START_TRIES 4u

typedef struct {
    uint32_t sound_tries; /* SNDON attempts until the handshake; 0 = never */
    uint32_t cart_id;     /* 0x5A 1 MiB, 0x5C 4 MiB, else none */
    uint32_t extram_mb;   /* 0, 1 or 4 */
    uint32_t cart_rw_ok;  /* the cartridge's first and last words read back */
} sat_hw_info_t;

/* Wrap every BIOS-dispatched SCU handler (0x06000900 table) so MACH/MACL
 * survive; call after registering handlers and once a frame (EXP-0034). */
void scu_ihr_guard(void);

/* The last System Manager (SMPC) interrupt, which delivers the results of
 * the INTBACK issued at VBlank-out: VDP2 VCNT at it (the scanline) and a
 * count. For the frame timeline: how old a pad sample is. */
typedef struct {
    uint32_t count;
    uint16_t vcnt;
    uint32_t spins; /* timed INTBACK issues that found the last one still busy (SF set) and waited */
} sat_hw_smpc_mark_t;
const volatile sat_hw_smpc_mark_t *sat_hw_smpc_mark(void);

/*
 * The per-VBlank INTBACK with acquisition time optimisation (IREG1 OPE 0):
 * the SMPC delays the peripheral read so it ends just before the next
 * VBlank-in, instead of soon after VBlank-out. A game that reads its pads
 * at the frame's start, after VBlank-in, then gets a sample a few lines
 * old, not most of a frame. Still issued at VBlank-out, after the sound
 * CPU start. Off by default.
 */
void sat_hw_intback_timed(bool on);

/*
 * From user_init: CD block reset (`cd_block_init`; if it reports failure,
 * Abort File, End Data Transfer and Reset Selector 0xFC, repeated until the
 * block takes the reset;
 * then Init CD System with standby 0 until the block takes it), guard, SSHOFF, sound CPU start with `prog` (a 68EC000
 * image placed at SAT_SOUND_ORIGIN; NULL loads an idle program that only
 * signs the handshake), cartridge probe, then the VBlank-out INTBACK.
 * Boot marks 1-4 (SAT_BOOT_TRACE) fall along the way.
 */
void sat_hw_init(sat_hw_info_t *info, const uint8_t *prog, size_t prog_size);

/* Full sound reset with another program (§3.2 mode change). Pauses INTBACK. */
uint32_t sat_hw_sound_start(const uint8_t *prog, size_t prog_size);
/*
 * The same reset with a loader: SNDOFF, slots silent, DSP MPRO cleared,
 * then `load` writes the mode's vectors, program and Sound RAM regions
 * (68EC000 held), then SNDON and the 0x5351 handshake, up to
 * SAT_SOUND_START_TRIES times. Returns the tries it took, 0 if none.
 */
typedef void (*sat_hw_sound_loader_t)(void *ctx);
uint32_t sat_hw_sound_start_with(sat_hw_sound_loader_t load, void *ctx);
/* Vectors (SSP 0x0F00, entry SAT_SOUND_ORIGIN, others to the last word)
 * and a program at SAT_SOUND_ORIGIN; for loaders. */
void sat_hw_sound_load_program(const uint8_t *prog, size_t prog_size);

/* The free-running timer, its two bytes read with interrupts masked. The VBlank handler
 * reads the timer too: inside another read it spoils the low byte, and a wait that then
 * sees time go back ends at once. For every wait an interrupt can fall into. */
uint16_t sat_hw_frt(void);

/* §3.1 steps 3-4: INTBACK off, SNDOFF, slots silent, SSHOFF, every CPU and
 * SCU interrupt masked, BIOS SCU vectors unwrapped. Does not return to a
 * state where Yaul's interrupts work: the caller jumps away. */
void sat_hw_teardown(void);

/*
 * Console diagnosis (test build SAT_BOOT_TRACE, EXTRA_CFLAGS_ALL): paints
 * boot stage 1-8 as the VDP2 back screen colour through the registers
 * themselves, so a hang shows where it stopped, before or after video init.
 * 1 red: program entered; 2 orange: CD block reset; 3 yellow: sound CPU;
 * 4 green: cartridge and pads; 5 cyan: Backup RAM; 6 blue: video and text
 * (grey instead when CR1's low nibble, the play repeat count, is non-zero:
 * EXP-0101 H6); 7 magenta: CD directory; 8 white: MANIFEST.BIN read, shelf
 * next.
 */
#ifdef SAT_BOOT_TRACE
void sat_hw_boot_mark(unsigned stage);
#else
#define sat_hw_boot_mark(stage) ((void)(stage))
#endif

#endif
