/*
 * The $20-byte slots at $FFFA00, chained through +$1F (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    SLOT_BASE = 0xFFFFFA00u, /* slot n (signed byte) at SLOT_BASE + n * $20 */
    SLOT_USED = 0x00u,       /* word: cleared when freed */
    SLOT_1E = 0x1Eu,         /* byte: cleared when freed */
    LINK = 0x1Fu,            /* byte: the next slot's number; 0 or negative ends the chain */
};

/*
 * @routine $005736
 *
 * Free slot `n` (D0.B, sign-extended): its +$00 word and +$1E byte are
 * cleared. Returns the slot (the original's A0), which its only caller,
 * $00570A, reads; the D0.W it leaves is restored there.
 */
uint32_t sor2_free_slot(uint8_t n) {
    const uint32_t slot = SLOT_BASE + (uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(int16_t)(int8_t)n << 5);
    sor2_w16(slot + SLOT_USED, 0u);
    sor2_w8(slot + SLOT_1E, 0u);
    return slot;
}

/*
 * @routine $00570A
 *
 * Free the chain of slots that `self` (A2) links to through +$1F: while
 * the link (a signed byte) is above 0, free that slot ($005736), clear the
 * link it was read from and follow the slot's own +$1F. Ends with self's
 * +$1F cleared. The original keeps D0 and A0, so its callers read nothing.
 */
void sor2_free_slot_chain(uint32_t self) {
    int8_t next = (int8_t)sor2_r8(self + LINK);
    if (next > 0) {
        uint32_t slot = sor2_free_slot((uint8_t)next);
        for (;;) {
            next = (int8_t)sor2_r8(slot + LINK);
            sor2_w8(slot + LINK, 0u);
            if (next <= 0) break;
            slot = sor2_free_slot((uint8_t)next);
        }
    }
    sor2_w8(self + LINK, 0u);
}
