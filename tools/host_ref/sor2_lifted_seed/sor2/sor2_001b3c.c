/*
 * $001B3C-$001B46: is a player's score display to be redrawn? (task 11,
 * EXP-0050 batch 5). Called from the player's handler ($00B518, $00B47C)
 * and $00809C with A2 the player.
 *
 * A0 = A2 + $96. When the byte +$99 is nonzero the original clears it and
 * writes the digits at +$96 to the VDP (46 calls on the route): that case
 * is handed back at entry (nat_decline), before anything changes, so the
 * original runs as a real call. Otherwise it returns.
 *
 * Registers left: A0 = A2 + $96. Condition codes: from TST.B (Z set, N V C
 * clear), X as on entry.
 *
 * Cycles: LEA 8, TST.B 12, BNE.S not taken 8.
 */
#include "../native.h"
#include "sor2.h"

enum { ENTRY = 0x00001B3Cu };

uint32_t sor2_001b3c_score_check(m68k_t *cpu) {
    const uint32_t digits = cpu->a[2] + 0x96u;
    if (nat_r8(cpu, digits + 3u) != 0u) return nat_decline(cpu, ENTRY);
    cpu->a[0] = digits;
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | NAT_Z);
    return 8u + 12u + 8u;
}
