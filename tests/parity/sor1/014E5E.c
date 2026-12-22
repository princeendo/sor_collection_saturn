/*
 * $014E5E sor1_throw_step: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD95A 00 --set8 FFD958 00 --set8 FFD959 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD95A 00 --set8 FFD958 FF --set8 FFD959 FF --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD95A 01 --set8 FFD958 00 --set8 FFD959 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD95A 01 --set8 FFD958 FF --set8 FFD959 FF --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD95A 02 --set8 FFD958 00 --set8 FFD959 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD95A 02 --set8 FFD958 FF --set8 FFD959 FF --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD95A 03 --set8 FFD958 00 --set8 FFD959 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD95A 03 --set8 FFD958 FF --set8 FFD959 FF --setreg A0 FFD900
 * @mutant s/back ? x : 0u - x/back ? 0u - x : x/
 * @mutant s/0x014E92u + step \* 2u/0x014E92u/
 * @mutant s/0x014E9Au + step \* 2u/0x014E9Au/
 * @mutant s/0x014E8Eu + step/0x014E8Eu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_throw_step(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x014E5Eu, call, "sor1_throw_step", 0u)
