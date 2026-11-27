/*
 * The second game's native routines by 68000 entry address (EXP-0043), for
 * m68k_set_natives. Sorted by address. The scratch masks (bit n: Dn, An)
 * are the registers each routine leaves with values other than the
 * original's; see each routine's file.
 */
#include "sor2.h"

#define D(n) (1u << (n))
#define A(n) (1u << (n))

const m68k_native_entry_t sor2_natives[] = {
    { 0x020D0Eu, sor2_020d0e_build_sprites,
      D(0) | D(1) | D(2) | D(3) | D(4) | D(5) | D(7), A(0) | A(1) | A(2) | A(3) },
    { 0x020DF4u, sor2_020df4_animate, D(0) | D(1), A(1) | A(6) },
    { 0x021DD8u, sor2_021dd8_marker_sprite, D(0) | D(1) | D(2) | D(3), A(0) | A(3) },
    { 0x021E98u, sor2_021e98_effect_sprite, D(0) | D(1) | D(2) | D(3) | D(4) | D(7), A(3) },
    { 0x021F6Au, sor2_021f6a_sort_draw_order, D(0) | D(4) | D(5) | D(6),
      A(1) | A(2) | A(3) | A(4) | A(5) },
};

const uint32_t sor2_native_count = sizeof(sor2_natives) / sizeof(sor2_natives[0]);
