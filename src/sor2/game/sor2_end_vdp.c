/*
 * A run of one word through the VDP data port (M2.2b), as the boot code's
 * screen set-up writes it. Port writes go out in the original's order and
 * sizes.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

/*
 * @routine $0016C2
 *
 * The VDP write command `cmd` (D5, a long to the control port), then the
 * word `word` (D6.W) `count` + 1 times (D7.W, a DBF count) to the data
 * port. Its one caller ($022A6A, with $40000003, $E1A8 and $06FF) restores
 * SR and reads none of the registers it leaves (D7.W = $FFFF).
 */
void sor2_vdp_fill_words(uint32_t cmd, uint16_t word, uint16_t count) {
    sor2_vdp_ctrl32(cmd);
    do {
        sor2_vdp_data(word);
    } while (count-- != 0u);
}
