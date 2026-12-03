/*
 * $00F342: an enemy picks the player it goes for, stricter rules
 * (EXP-0046).
 *
 * As $00F234 (sor2_00f234.c, which holds the shared code), except that the
 * kept target must also not be in state $0A, $06 or $08, and a player is
 * only a candidate when bit 7 of its +$49 is set (tested before $00E610 or
 * $00E624). What those states and the bit mean is not established. The
 * return addresses left below A7 are this routine's own.
 *
 * Only one player was in play on EXP-0042's route; the other paths were
 * checked by replay with the players' state words and flags changed in the
 * captures (EXP-0046).
 */
#include "../native.h"
#include "sor2.h"

uint32_t sor2_00f342_pick_target_strict(m68k_t *cpu) {
    return sor2_nearest_player(cpu, true);
}
