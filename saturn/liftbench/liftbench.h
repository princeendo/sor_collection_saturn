/*
 * LIFTBENCH (M2.2b): the calls of one route frame (CALLS.BIN,
 * saturn/natbench/natbench_format.h) run on the lifted SoR2 routines in
 * src/sor2/game/, as the Saturn build compiles them. Shared by the Saturn
 * program (main.c) and the host tool that writes its expectations
 * (tools/host_ref/mdrt/liftbench_expect.c), so both call the same way.
 *
 * EXPECT.BIN, written on the host: big-endian 32-bit words
 *   LB_MAGIC, the call count, then per call the FNV-1a checksum
 *   (natbench_format.h's) of work RAM after the lifted routine returns.
 * The host tool writes it only when the lifted result equals the 68000
 * interpreter's for every call (all of work RAM but the reference's dead
 * stack, the rule of tests/parity/sor2_parity.c). CALLS.BIN's own
 * checksum is the interpreter's, stack pushes included, which the lifted
 * code does not make. EXPECT.BIN is derived from the cartridge: keep it
 * out of version control.
 */
#ifndef LIFTBENCH_H
#define LIFTBENCH_H

#include <stdbool.h>
#include <stdint.h>

#include "sor2_game.h"

#define LB_MAGIC 0x4C423031u /* "LB01" */
#define LB_MAX_CALLS 256u

/* Run the lifted routine for the 68000 entry `pc` with the entry address
 * registers `a`, as its 68000 callers pass them (tests/parity/sor2_parity.c's
 * adapters). False, having run nothing, for an entry not lifted. */
static inline bool lift_call(uint32_t pc, const uint32_t a[8]) {
    switch (pc & 0x00FFFFFFu) {
    case 0x020D0Eu: sor2_build_sprites(a[5]); return true;
    case 0x021F6Au: sor2_sort_draw_order(); return true;
    case 0x020DF4u: sor2_animate(a[5]); return true;
    case 0x021E98u: sor2_effect_sprite(a[5]); return true;
    case 0x021DD8u: sor2_marker_sprite(a[5]); return true;
    case 0x010F0Cu: (void)sor2_move_by_speed(a[2]); return true;
    default: return false;
    }
}

static inline uint32_t lb_be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* natbench_format.h's checksum over 64 KiB of work RAM, byte by byte so
 * that it needs no alignment and gives the same value on either host. */
static inline uint32_t lb_checksum(const uint8_t *wram) {
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < 0x10000u; i += 4u) {
        h = (h ^ lb_be32(wram + i)) * 16777619u;
    }
    return h;
}

#endif
