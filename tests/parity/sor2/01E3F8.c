/*
 * $01E3F8 sor2_kind2c_held_front_state: the enemy in A2. The dispatcher reads no register it leaves.
 *
 * @route 2p-ms-air
 * @from 112900
 * @every 1
 * @sweep FFFC22 0 0 --set8 48 00 --set8 4A 00 --set8 C8 00 --set8 FFEF00 00 --set8 FFEF01 1A --or8 FFEF49 20 --set8 FFF000 00 --set8 FFF001 1A --or8 FFF049 20 --set8 82 00 --set8 83 01
 * @sweep FFFC22 0 0 --set8 48 00 --set8 4A 00 --set8 C8 00 --set8 FFEF00 00 --set8 FFEF01 1A --or8 FFEF49 20 --set8 FFF000 00 --set8 FFF001 1A --or8 FFF049 20 --set8 82 00 --set8 83 00 --set8 80 00 --set8 81 10
 * @sweep FFFC22 0 0 --or8 48 80 --set8 FFEF0C 00 --set8 FFEF0D 04 --set8 FFEF0E 00 --set8 FFEF0F 4E --set8 FFF00C 00 --set8 FFF00D 04 --set8 FFF00E 00 --set8 FFF00F 4E
 * @mutant s/STATE_HELD_FRONT = 0x10u/STATE_HELD_FRONT = 0x14u/
 * @mutant s/>= 0x4Eu) anim = 0x2Au/>= 0x4Fu) anim = 0x2Au/
 * @mutant s/HOLDER_KNEE = 0x1Au/HOLDER_KNEE = 0x18u/
 * @mutant s/FRONT_ANIMS = 0x01E44Au/FRONT_ANIMS = 0x01E4A0u/
 * @mutant s/<= 0x10u) {/< 0x10u) {/
 * @mutant s/ANIM_BROKE_FREE = 0x38u/ANIM_BROKE_FREE = 0x3Au/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_held_front_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E3F8u, call, "sor2_kind2c_held_front_state", 2u)
