/*
 * $00813C sor1_pad_read: the data port A1, the pad's state A0, the demo's place A2.
 * The caller reads nothing back but A0, which it moves on by a fixed step.
 *
 * @sweep FFFF2A 0 0 --set8 FFFF2A 00
 * @sweep FFFF2A 0 0 --set8 FFFF2A 01 --set8 FFFF2C 00 --set8 FFFF2D 01 --set8 FFFF2E 05 --set8 FFFF2F B8 --set8 FFFF30 00 --set8 FFFF31 01 --set8 FFFF32 05 --set8 FFFF33 C0
 * @sweep FFFC04 0 0 --set8 FFFC04 00 --set8 FFFC08 00
 * @sweep FFFC04 0 0 --set8 FFFC04 FF --set8 FFFC08 FF
 * @sweep FFFF2A 0 0 --set8 FFFF2A 01 --set8 FFFF2C 00 --set8 FFFF2D 01 --set8 FFFF2E 05 --set8 FFFF2F BC --set8 FFFF30 00 --set8 FFFF31 01 --set8 FFFF32 05 --set8 FFFF33 BC
 * @mutant s/(low << 2) \& 0xC0u/(low << 1) \& 0xC0u/
 * @mutant s/port, 1u) \& 0x3Fu/port, 1u) \& 0x7Fu/
 * @mutant s/held \& 0x80u) | step/held \& 0xC0u) | step/
 * @mutant s/changed \& 0x80u) | step\[1\]/changed \& 0x80u) | step[0]/
 * @mutant s/at + 2u/at + 1u/
 * @mutant s/changed \& held/changed/
 * @mutant s/low == high/low != high/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_pad_read(in->a[1], in->a[0], in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x00813Cu, call, "sor1_pad_read", 0u)
