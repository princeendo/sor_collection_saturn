/*
 * $008188-$0081D8: a timer at $FFFA40 that plays a sound as it runs out
 * (task 11, EXP-0050 batch 5). Called once a frame from $0076AC.
 *
 * While the word $FFFA40 is nonzero the original counts it down and, at
 * some counts, requests a sound (a jump to the sound driver's $040008);
 * when the byte $FFFC4A is nonzero it goes on to further work. Both cases
 * (224 and 1 calls on the route) are handed back at entry (nat_decline),
 * before anything changes, so the original runs as a real call. Otherwise
 * it clears bit 4 of $FFFA5E and returns.
 *
 * Condition codes: from TST.B $FFFC4A (Z set, N V C clear), X as on entry.
 *
 * Cycles: TST.W 12, BEQ.S 10, BCLR 20, TST.B 12, BEQ.S 10.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00008188u,
    TIMER = 0xFFFFFA40u,
    FLAGS = 0xFFFFFA5Eu,
    SECTION_DONE = 0xFFFFFC4Au,
};

uint32_t sor2_008188_sound_timer(m68k_t *cpu) {
    if (nat_r16(cpu, TIMER) != 0u || nat_r8(cpu, SECTION_DONE) != 0u) return nat_decline(cpu, ENTRY);
    nat_w8(cpu, FLAGS, (uint8_t)(nat_r8(cpu, FLAGS) & ~0x10u));
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | NAT_Z);
    return 12u + 10u + 20u + 12u + 10u;
}
