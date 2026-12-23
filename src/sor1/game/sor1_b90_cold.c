/* Batch 90: the first screen's frame. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { WAIT = 0xFFFB06, STEP = 0xFFFB0A };

/* @routine $008F44
 * The first screen ($FFFB0A): its colours slide in (a start button ends that once $FFFC06 is
 * 0), a wait of $40 frames, then the fade to black and mode 4. */
void sor1_first_screen_mode(void) {
    switch (sor1_r16(STEP)) {
    case 0u:
        if (sor1_palette_slide() == 0u) {
            sor1_w16(WAIT, 0x40u);
            sor1_w16(STEP, 2u);
        } else if (sor1_r8(0xFFFC06u) == 0u && ((sor1_r8(0xFFFC05u) | sor1_r8(0xFFFC09u)) & 0x80u) != 0u) {
            sor1_w16(STEP, 4u);
        }
        return;
    case 2u:
        if (sor1_r16(WAIT) == 0u) sor1_w16(STEP, 4u);
        return;
    case 4u:
        if (sor1_fade_out() == 0u) sor1_w16(0xFFFF00u, 4u);
        return;
    default:
        return; /* no step: past the table */
    }
}
