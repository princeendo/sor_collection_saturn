/*
 * SoR2 native game logic: helpers the enemy handlers call (M2.2b): the
 * free effect slot count, an object rebuilt from its record, move kind 6
 * and the search for an object to ride.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    EFFECTS = 0xFFFFFA60u,  /* thirteen effect slots, $20 apart */
    RIDES = 0xFFFFF700u,    /* six objects, $80 apart */
    RECORDS = 0x001F0CEEu,  /* $12-byte object records, by +$33 */
};

/*
 * @routine $00E390
 *
 * The number of free effect slots (state word 0) of the thirteen at
 * $FFFA60. Its callers ($0154E4 and others) read D0.W; it restores D2
 * and leaves A0 for no reader.
 */
uint16_t sor2_count_free_effects(void) {
    uint16_t n = 0u;
    for (uint32_t slot = EFFECTS; slot < EFFECTS + 13u * 0x20u; slot += 0x20u) {
        if (sor2_r16(slot) == 0u) n++;
    }
    return n;
}

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }

/*
 * @routine $00E45E
 *
 * `self` (A2) is rebuilt from the record +$33 at $1F0CEE ($12 bytes; the
 * tail of $010D0C, which jumps here): link +$10 = $FFFF, speeds +$40,
 * +$44, offsets +$5A, +$5E, +$48, +$49, +$32, +$1F cleared; the record's
 * flags word sets +$49 bit 7 (its bit 0), +$32 bit 6 (bit 1) and bit 7
 * (bit 2); then kind +$0C, a word rotated right 3 into +$0A's low bits,
 * animation +$0E, state +$00, +$66, +$68, +$6A, and +$0A = (the last
 * word & $9FFF) | the rotated word. +$1E = $1C, +$33 = $FF, +$72 = 3.
 * $010D0C's callers read no register it leaves.
 */
void sor2_object_from_record(uint32_t self) {
    sor2_w16(self + 0x10u, 0xFFFFu);
    sor2_w32(self + 0x40u, 0u);
    sor2_w32(self + 0x44u, 0u);
    sor2_w32(self + 0x5Au, 0u);
    sor2_w32(self + 0x5Eu, 0u);
    sor2_w8(self + 0x49u, 0u);
    sor2_w8(self + 0x48u, 0u);
    sor2_w8(self + 0x32u, 0u);
    sor2_w8(self + 0x1Fu, 0u);
    sor2_w16(self + 0x72u, 3u);
    const uint32_t rec = RECORDS + (uint32_t)(int32_t)(int16_t)(uint16_t)(sor2_r8(self + 0x33u) * 0x12u);
    const uint8_t *r = sor2_data(rec, 0x12u);
    const uint16_t flags = sor2_be16(r);
    if ((flags & 1u) != 0u) or8(self + 0x49u, 0x80u);
    if ((flags & 2u) != 0u) or8(self + 0x32u, 0x40u);
    if ((flags & 4u) != 0u) or8(self + 0x32u, 0x80u);
    sor2_w16(self + 0x0Cu, sor2_be16(r + 2));
    const uint16_t w = sor2_be16(r + 4);
    const uint16_t rot = (uint16_t)((w >> 3) | (w << 13));
    sor2_w16(self + 0x0Eu, sor2_be16(r + 6));
    sor2_w16(self + 0x00u, sor2_be16(r + 8));
    sor2_w16(self + 0x66u, sor2_be16(r + 10));
    sor2_w16(self + 0x68u, sor2_be16(r + 12));
    sor2_w16(self + 0x6Au, sor2_be16(r + 14));
    sor2_w16(self + 0x0Au, (uint16_t)((sor2_be16(r + 16) & 0x9FFFu) | rot));
    sor2_w8(self + 0x1Eu, 0x1Cu);
    sor2_w32(self + 0x5Au, 0u);
    sor2_w32(self + 0x5Eu, 0u);
    sor2_w8(self + 0x33u, 0xFFu);
    sor2_w16(self + 0x72u, 3u);
}

/*
 * @routine $00F212
 *
 * Move kind 6 for `self` (A2): +$CE = 6, +$D6 = $18, +$D0 = $1E, +$D4 a
 * random number below 3 ($00F6A0) less 1. It clears C (the tail $00F114);
 * its callers jump here from enemy handlers, whose dispatcher reads no
 * register or flag it leaves.
 */
void sor2_enemy_move6(uint32_t self) {
    sor2_w16(self + 0xCEu, 6u);
    sor2_w16(self + 0xD6u, 0x18u);
    sor2_w16(self + 0xD0u, 0x1Eu);
    sor2_w16(self + 0xD4u, (uint16_t)(sor2_random_below(3u) - 1u));
}

/*
 * @routine $00F800
 *
 * Whether `obj` (A3) is within `self`'s (A2) depth reach: with each
 * one's half depth +$6A, d = (self's Y +$24 + its half) - (obj's Y -
 * its half); a negative d is out (C clear), else $00F81A decides (true:
 * the original's C set). Its caller $00F75C reads C alone.
 */
bool sor2_depth_test(uint32_t self, uint32_t obj) {
    const uint16_t half_self = sor2_r16(self + 0x6Au);
    const uint16_t half_obj = sor2_r16(obj + 0x6Au);
    const uint16_t d = (uint16_t)((uint16_t)(half_self + sor2_r16(self + 0x24u)) -
                                  (uint16_t)(sor2_r16(obj + 0x24u) - half_obj));
    if ((int16_t)d < 0) return false;
    return sor2_depth_within(d, half_obj, half_self);
}

/*
 * @routine $00F736
 *
 * The first of the six objects at $FFF700 ($80 apart) that `self` (A2)
 * can ride: +$32 bit 7 set and bit 0 clear, +$49 bit 7 set, within depth
 * ($00F800), and in X: with each one's half width +$66, d = (obj's X +$02
 * + its half) - (self's X - its half) not negative and below twice the
 * two halves (signed), and its kind +$0C below $8C. Found: the object (A3)
 * and true (C set). Its callers ($0148C6, $0149FC, $01AF62, $01C83E) read
 * C and A3, then pass A3 to $00F7AC.
 */
sor2_slot_t sor2_find_ride(uint32_t self) {
    sor2_slot_t r = {false, RIDES};
    for (uint32_t obj = RIDES; obj < RIDES + 6u * 0x80u; obj += 0x80u) {
        if ((sor2_r8(obj + 0x32u) & 0x80u) == 0u) continue;
        if ((sor2_r8(obj + 0x32u) & 0x01u) != 0u) continue;
        if ((sor2_r8(obj + 0x49u) & 0x80u) == 0u) continue;
        if (!sor2_depth_test(self, obj)) continue;
        const uint16_t half_self = sor2_r16(self + 0x66u);
        const uint16_t half_obj = sor2_r16(obj + 0x66u);
        const uint16_t d = (uint16_t)((uint16_t)(sor2_r16(obj + 0x02u) + half_obj) -
                                      (uint16_t)(sor2_r16(self + 0x02u) - half_self));
        if ((int16_t)d < 0) continue;
        const uint16_t limit = (uint16_t)(half_self * 2u + half_obj * 2u);
        if ((int16_t)(uint16_t)(d - limit) >= 0) continue;
        if (sor2_r16(obj + 0x0Cu) >= 0x8Cu) continue;
        r.found = true;
        r.obj = obj;
        return r;
    }
    r.obj = RIDES + 6u * 0x80u;
    return r;
}
