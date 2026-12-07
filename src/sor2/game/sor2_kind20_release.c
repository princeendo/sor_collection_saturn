/*
 * Enemy kind $14 (the state table at $01C110), M2.2c: its state $16.
 * The enemy pass ($00DD8A) calls it through the table (JSR (A0)) with
 * the object in A2 and reads no register or flag it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 4 cleared here */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7, can be grabbed */
};

/*
 * @routine $01CB72
 *
 * Kind $14, state $16: clear bit 4 of +$1E and bit 7 of +$49 (it can no
 * longer be grabbed), and nothing else.
 */
void sor2_kind20_release(uint32_t self) {
    sor2_w8(self + OBJ_FRAME_END, (uint8_t)(sor2_r8(self + OBJ_FRAME_END) & ~0x10u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
}
