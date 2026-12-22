#ifndef SOR2_PARITY_ENTRY_H
#define SOR2_PARITY_ENTRY_H

/*
 * One lifted entry's parity spec (tests/parity/sor2/XXXXXX.c, named by the
 * entry's address). The file holds, together:
 *   - in its first comment, one directive a line, read by sor2_parity.sh:
 *       @every N      capture every Nth call on the route (about 512 in all)
 *       @sweep ARGS   a sor2_parity --sweep (OFFSET FROM TO [options])
 *       @mutant EXPR  a sed expression on the entry's source in
 *                     src/sor2/game/ that must make some replay fail
 *       @unreplayable allow captures the reference cannot replay (a
 *                     device read inside the sound driver), as long as
 *                     the rest pass and are at least half
 *       @through-dma  with @through-waits: each wait also clears the
 *                     pending DMA bit 0 of $FFFC54, as VBlank does
 *       @through-tiles with @through-waits: each wait also clears bit 5
 *                     (tiles to send) of +$1E of $FFEF00, $FFF000 and
 *                     $FFF100 and bit 6 (colours) of the first two, as
 *                     VBlank does: a player's animation stops at a new
 *                     frame until its tiles are sent
 *       @capture-at XXXXXX  capture at that sibling entry (same caller,
 *                     same object register) and replay from this one,
 *                     for a handler no route runs; sweeps set its state
 *       @dead FROM TO leave work RAM bytes FROM..TO ($FFxxxx) out of the
 *                     compare; only bytes no code reads (say why)
 *   - the adapter: calls the lifted C on g_wram with what the 68000 callers
 *     pass, and compares any value its callers read with the reference's
 *     registers at the return (say why in the comment);
 *   - SOR2_PARITY_ENTRY(entry, adapter, name, object register).
 * A worker adding an entry touches only its own spec file, its lifted
 * source and the prototype in sor2_game.h.
 */
#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>

#include "replay.h"
#ifndef PARITY_GAME_H /* SoR1's build sets these first: sor1_parity_names.h */
#define PARITY_GAME_H "sor2_game.h"
#define PARITY_WAIT_FLAG 0xFFFC10u
#define PARITY_SOUND_FRAME(entry) ((entry) == 0x040000u || (entry) == 0x040004u || (entry) == 0x04000Cu)
/* Every LZ stream pack: the routes pass through the menus and several stages. */
#define PARITY_PACKS "STG1.PAK", "STG2.PAK", "STG3.PAK", "STG4.PAK", "STG5.PAK", "STG6.PAK", \
                     "STG7.PAK", "STG8.PAK", "COMMON.PAK", "MENU.PAK", "ENDING.PAK"
#define SOR2_VBLANK_WAIT_PC 0x001A4Eu
/* $001A5E's wait ($FFFC10 = 2): the same boundary, sor2_wait_vblank(). */
#define SOR2_VBLANK_WAIT2_PC 0x001A6Cu
#endif
#include PARITY_GAME_H

typedef bool (*sor2_adapter_fn)(const replay_state_t *in, const replay_result_t *ref);

void sor2_parity_register(uint32_t entry, sor2_adapter_fn fn, const char *name, unsigned obj_reg);

/* The platform boundary on the host (sor2_boundary.c): set before each
 * candidate run; failures are calls the driver did not return from, or
 * that wrote a device. */
void sor2_parity_boundary_set(const uint8_t *rom, uint32_t rom_size, uint32_t entry_a7);
unsigned long sor2_parity_boundary_failures(void);
void sor2_parity_boundary_at(uint32_t driver_a7);
/* The candidate's device writes (sor2_dev_write) equal the reference's. */
bool sor2_parity_dev_matches(const replay_result_t *ref);
/* The frame wait (sor2_wait_vblank): check() arms it around the adapter;
 * the candidate's call jumps back there, as the reference stops at
 * SOR2_VBLANK_WAIT_PC. Disarmed, a call counts as a boundary failure. */
/* --through-waits: sor2_wait_vblank clears $FFFC10 and returns, counted. */
extern bool g_sor2_wait_through;
/* --through-dma: each wait also clears the pending DMA bit 0 of $FFFC54. */
extern bool g_sor2_wait_dma;
/* --through-tiles: each wait also sends the players' tiles and colours
 * (clears bits 5 and 6 of +$1E, sor2_parity_tiles_sent). */
extern bool g_sor2_wait_tiles;
void sor2_parity_tiles_sent(uint8_t *wram);
extern uint32_t g_sor2_waits;
extern jmp_buf g_sor2_vblank_jmp;
extern bool g_sor2_vblank_armed;

/* The registers a sor2_left_t carries as the capture has them at entry,
 * and whether the returned ones are the reference's at the return:
 * `which` is a mask of SOR2_LEFT_D3, _D6, _D7, _A6, _D2 (all 32 bits). */
enum {
    SOR2_LEFT_D3 = 1u,
    SOR2_LEFT_D6 = 2u,
    SOR2_LEFT_D7 = 4u,
    SOR2_LEFT_A6 = 8u,
    SOR2_LEFT_D2 = 16u,
    SOR2_LEFT_ALL = 31u
};
#ifndef PARITY_SOR1
static inline sor2_left_t sor2_left_in(const replay_state_t *in) {
    const sor2_left_t r = {(uint8_t)in->d[3], (uint16_t)in->d[6], (uint16_t)in->d[7], in->a[6], in->d[2], 0u};
    return r;
}
static inline bool sor2_left_matches(sor2_left_t r, const replay_result_t *ref, unsigned which) {
    return ((which & SOR2_LEFT_D3) == 0u || r.d3 == (uint8_t)ref->end.d[3]) &&
           ((which & SOR2_LEFT_D6) == 0u || r.d6 == (uint16_t)ref->end.d[6]) &&
           ((which & SOR2_LEFT_D7) == 0u || r.d7 == (uint16_t)ref->end.d[7]) &&
           ((which & SOR2_LEFT_A6) == 0u || r.a6 == ref->end.a[6]) &&
           ((which & SOR2_LEFT_D2) == 0u || r.d2 == ref->end.d[2]);
}
#endif
#define SOR2_PARITY_ENTRY(entry, fn, name, obj_reg)                                  \
    __attribute__((constructor)) static void sor2_parity_entry_register(void) {      \
        sor2_parity_register((entry), (fn), (name), (obj_reg));                       \
    }

#endif
