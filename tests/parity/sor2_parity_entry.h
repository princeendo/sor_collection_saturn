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
#include "sor2_game.h"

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
#define SOR2_VBLANK_WAIT_PC 0x001A4Eu
/* $001A5E's wait ($FFFC10 = 2): the same boundary, sor2_wait_vblank(). */
#define SOR2_VBLANK_WAIT2_PC 0x001A6Cu
/* --through-waits: sor2_wait_vblank clears $FFFC10 and returns, counted. */
extern bool g_sor2_wait_through;
extern uint32_t g_sor2_waits;
extern jmp_buf g_sor2_vblank_jmp;
extern bool g_sor2_vblank_armed;

#define SOR2_PARITY_ENTRY(entry, fn, name, obj_reg)                                  \
    __attribute__((constructor)) static void sor2_parity_entry_register(void) {      \
        sor2_parity_register((entry), (fn), (name), (obj_reg));                       \
    }

#endif
