/*
 * $00AD1E sor1_ground_z: the object A0, the step D2; the kind D7, its height D6.
 *
 * @sweep FFFF00 0 0  --setreg D2 8000
 * @sweep FFFF00 0 0  --setreg D2 18
 * @sweep FFFF00 0 0  --setreg D2 FFE8
 * @sweep FFFF00 0 0  --setreg D2 FFF8
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 00 --set8 FFD917 00 --set8 FFD918 00 --set8 FFD919 00 --setreg A0 FFFFD900 --setreg D2 8
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 00 --set8 FFD917 00 --set8 FFD918 00 --set8 FFD919 A0 --setreg A0 FFFFD900 --setreg D2 8
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD918 00 --set8 FFD919 00 --set8 FFE02E 00 --set8 FFE02F 10 --set8 FFA000 00 --set8 FFA010 11 --set8 FFA011 22 --set8 FFFC34 00 --set8 FFFC35 01 --set8 FFFC36 9C --set8 FFFC37 22 --set8 FFFC38 00 --set8 FFFC39 01 --set8 FFFC3A 9C --set8 FFFC3B 28 --setreg A0 FFFFD900 --setreg D2 8
 * @mutant s/(object, 0u, dz, 0u, height); }/(object, 0u, 0u, 0u, height); }/
 * @mutant s/(object, 0u, dz, 0u, height); }/(object, 16u, dz, 0u, height); }/
 * @mutant s/(object, 0u, dz, 0u, height); }/(object, 0u, dz, 0x4000u, height); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t height;
    const uint8_t kind = sor1_ground_z(in->a[0], (uint16_t)in->d[2], &height);
    return kind == (ref->end.d[7] & 0xFFFFu) && height == (ref->end.d[6] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x00AD1Eu, call, "sor1_ground_z", 0u)
