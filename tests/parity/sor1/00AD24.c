/*
 * $00AD24 sor1_ground_under: the object A0, the step D3; the kind D7, its height D6.
 *
 * @sweep FFFF00 0 0  --setreg D3 8000
 * @sweep FFFF00 0 0  --setreg D3 0
 * @sweep FFFF00 0 0  --setreg D3 40
 * @sweep FFFF00 0 0 --set8 FFE02E 00 --set8 FFE02F 40 --set8 FFA090 00 --set8 FFA094 11 --set8 FFA190 22 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 C0 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A C0 --set8 FFFC3B 10 --set8 FFC000 01 --set8 FFC001 02 --set8 FFC002 03 --set8 FFC010 00 --set8 FFC011 00 --set8 FFC012 00 --set8 FFC013 10 --set8 FFC014 00 --set8 FFC015 20 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 10 --set8 FFD918 00 --set8 FFD919 40 --setreg A0 FFD900 --setreg D3 0
 * @mutant s/object, 0u, 0u, dy, height/object, 0x40u, 0u, dy, height/
 * @mutant s/object, 0u, 0u, dy, height/object, 0u, 0x20u, dy, height/
 * @mutant s/object, 0u, 0u, dy, height/object, 0u, 0u, 0u, height/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t height;
    const uint8_t kind = sor1_ground_under(in->a[0], (uint16_t)in->d[3], &height);
    return kind == (ref->end.d[7] & 0xFFFFu) && height == (ref->end.d[6] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x00AD24u, call, "sor1_ground_under", 0u)
