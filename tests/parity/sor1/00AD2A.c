/*
 * $00AD2A sor1_ground_here: the object A0; the kind D7, its height D6.
 *
 * @sweep FFFF00 0 0 --setreg A0 FFFFB900 --set8 FFB910 00 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 10 --set8 FFB918 00 --set8 FFB919 B0 --set8 FFE02E 00 --set8 FFE02F 10 --set8 FFA021 10 --set8 FFA031 00 --set8 FFFC34 00 --set8 FFFC35 01 --set8 FFFC36 9C --set8 FFFC37 18 --set8 FFFC38 00 --set8 FFFC39 01 --set8 FFFC3A 9C --set8 FFFC3B 1A
 * @sweep FFFF00 0 0 --setreg A0 FFFFB900 --set8 FFB910 00 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 10 --set8 FFB918 00 --set8 FFB919 10 --set8 FFE02E 00 --set8 FFE02F 10 --set8 FFA021 10 --set8 FFA031 00 --set8 FFFC34 00 --set8 FFFC35 01 --set8 FFFC36 9C --set8 FFFC37 18 --set8 FFFC38 00 --set8 FFFC39 01 --set8 FFFC3A 9C --set8 FFFC3B 1A
 * @mutant s/object, 0u, 0u, 0u, height/object, 8u, 0u, 0u, height/
 * @mutant s/object, 0u, 0u, 0u, height/object, 0u, 8u, 0u, height/
 * @mutant s/object, 0u, 0u, 0u, height/object, 0u, 0u, 0x100u, height/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t height;
    const uint8_t kind = sor1_ground_here(in->a[0], &height);
    return kind == (ref->end.d[7] & 0xFFFFu) && height == (ref->end.d[6] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x00AD2Au, call, "sor1_ground_here", 0u)
