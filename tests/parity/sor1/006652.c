/*
 * $006652 sor1_side_object: the object A0, the side D2. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 00 --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 1
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 00 --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 FF
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 04 --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 1
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 04 --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 FF
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 05 --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 1
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 05 --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 FF
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 09 --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 1
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 09 --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 FF
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 0D --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 1
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 0D --set8 FFD100 00 --setreg A0 FFFFB900 --setreg D2 FF
 * @sweep FFFF00 0 0 --set8 FFB956 00 --set8 FFB957 00 --set8 FFD100 01 --set8 FFD180 01 --set8 FFD200 01 --set8 FFD280 01 --set8 FFD300 01 --set8 FFD380 01 --set8 FFD400 01 --set8 FFD480 01 --set8 FFD500 01 --set8 FFD580 01 --set8 FFD600 01 --set8 FFD680 01 --set8 FFD700 01 --set8 FFD780 01 --set8 FFD800 01 --set8 FFD880 01 --set8 FFD900 01 --set8 FFD980 01 --setreg A0 FFFFB900 --setreg D2 1
 * @mutant s/0x56u) + 1u)/0x56u) + 2u)/
 * @mutant s/side \& 0x80u) != 0u ?/side \& 0x80u) == 0u ?/
 * @mutant s/0x0066B4u/0x0066B5u/
 * @mutant s/0x0066A5u/0x0066A6u/
 * @mutant s/0x50u, 1u)/0x50u, 0u)/
 * @mutant s/0x30u, sor1_r8(object + 0x30u) - 1u/0x30u, sor1_r8(object + 0x30u)/
 * @mutant s/made, 0x0Eu/made, 0x0Fu/
 * @mutant s/made + 0x0Bu, side/made + 0x0Bu, 1u/
 * @mutant s/return (uint16_t)(int16_t)(int8_t)sor1/return (uint16_t)sor1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_side_object(in->a[0], (uint8_t)in->d[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x006652u, call, "sor1_side_object", 0u)
