/*
 * Callers read: $007076 and $007184 set D0 and A1 anew before each call.
 * @try A1.l=FFFF8000 FF8000.w=? FF8002.w=7FFF FF8004.w=1234 FF8006.w=8000 x4
 * @try D0.w=FF80
 * @mutant & 0x8000u) != 0u => & 0xFFFFu) == 0xFFFFu
 * @mutant letter << 2 => letter << 1
 * @mutant | attributes => + attributes
 * @mutant left + 2u => left + 1u
 * @mutant text + 2u, attributes, 0x310u => text + 2u, attributes, 0x312u
 * @mutant text + 2u, attributes, 0x311u => text + 2u, attributes, 0x313u
 * @mutant vram + 0x80u => vram + 0x82u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(007332) {
    sor3_big_text_007332((uint16_t)in->d[0], in->a[1]);
    return true;
}
