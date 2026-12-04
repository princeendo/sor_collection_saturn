/*
 * $0018D0 sor2_fade_palette: the colours at A6, the buffer offset D6.W,
 * the level D5.W and the count D7.W. Its callers read none of the
 * registers it leaves (A3, A6 past the colours, D0-D7); work RAM is
 * compared.
 *
 * @every 5
 * @sweep FFFC22 0 0 --setreg D5 0
 * @sweep FFFC22 0 0 --setreg D5 3
 * @sweep FFFC22 0 0 --setreg D5 7
 * @sweep FFFC22 0 0 --setreg D5 F
 * @mutant s/(level \& 7u) << 1/(level \& 7u)/
 * @mutant s/c < step ? 0u/c < step ? c/
 * @mutant s/(uint16_t)(step << 4)/(uint16_t)(step << 3)/
 * @mutant s/BLUE = 0x0E00u/BLUE = 0x0600u/
 * @mutant s/while (count-- != 0u)/while (--count != 0u)/
 * @mutant s/sor2_w8(PALETTE_DIRTY, 0xFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_fade_palette(in->a[6], (uint16_t)in->d[6], (uint16_t)in->d[5], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x0018D0u, call, "sor2_fade_palette", 6u)
