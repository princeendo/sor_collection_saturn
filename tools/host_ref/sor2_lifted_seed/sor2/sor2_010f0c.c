/*
 * $010F0C: move an object by its speed (EXP-0045).
 *
 * Input: A2 the object. For each axis, X then Y, with 16.16 longs:
 *   +$20 += +$40 (this frame's push, then cleared);
 *   position (+$02 for X, +$06 for Y) = +$20 + +$5A (+$24 + +$5E for Y),
 * where +$20/+$24 is the object's own position and +$5A/+$5E an offset
 * added to it (the names are guesses from use). Called for each of the six
 * objects at $FFF700 by the loop at $010B42.
 *
 * Registers left as the original leaves them: D0 = the Y position written.
 *
 * Condition codes: Z set, N V C clear (CLR.L), X the carry of the last
 * ADD.L (Y + offset).
 *
 * Cycles: 216.
 */
#include "../native.h"
#include "sor2.h"

/* One axis: base += push; push = 0; position = base + offset. Returns the
 * position; *carry the last addition's carry. */
static uint32_t move_axis(m68k_t *cpu, uint32_t obj, uint32_t base_at, uint32_t push_at,
                          uint32_t offset_at, uint32_t position_at, bool *carry) {
    const uint32_t base = nat_r32(cpu, obj + base_at) + nat_r32(cpu, obj + push_at);
    nat_w32(cpu, obj + base_at, base);
    const uint32_t position = base + nat_r32(cpu, obj + offset_at);
    *carry = position < base;
    nat_w32(cpu, obj + position_at, position);
    nat_w32(cpu, obj + push_at, 0u);
    return position;
}

uint32_t sor2_010f0c_move_by_speed(m68k_t *cpu) {
    const uint32_t obj = cpu->a[2];
    bool carry = false;
    (void)move_axis(cpu, obj, 0x20u, 0x40u, 0x5Au, 0x02u, &carry);
    cpu->d[0] = move_axis(cpu, obj, 0x24u, 0x44u, 0x5Eu, 0x06u, &carry);
    nat_set_ccr(cpu, (carry ? NAT_X : 0u) | NAT_Z);
    return 2u * (16u + 18u + 16u + 18u + 16u + 24u);
}
