/*
 * $013F9A sor1_hurt_by: the object A0, the player A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB834 0F --set8 32 00 --set8 33 10 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB834 10 --set8 32 00 --set8 33 10 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB834 11 --set8 32 00 --set8 33 10 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB834 FF --set8 32 01 --set8 33 00 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg A1 FFFFB800
 * @mutant s/left > 0) return false/left >= 0) return false/
 * @mutant s/by + 0x34u), 0x0Eu/by + 0x34u), 0x0Fu/
 * @mutant s/by + 0x34u)/by + 0x33u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_hurt_by(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x013F9Au, call, "sor1_hurt_by", 0u)
