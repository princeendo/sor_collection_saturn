/*
 * $024456 sor2_story_put_char: the character in D0, the VRAM address in
 * D1.W. Its callers read none of D0, D1, D3 or D4 afterwards. The port
 * writes are compared.
 *
 * @every 1
 * @sweep FFFC22 0 0 --setreg D1 F123 --setreg D0 1FF
 * @sweep FFFC22 0 0 --setreg D1 7FFE --setreg D0 12345
 * @mutant s/(vram \& 0x3FFFu)/(vram \& 0x1FFFu)/
 * @mutant s/(vram >> 14)/(vram >> 13)/
 * @mutant s/((c \& 0xFFu) +/(c +/
 * @mutant s/ + sor2_r16(TEXT_TILES))/)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_put_char((uint16_t)in->d[0], (uint16_t)in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x024456u, call, "sor2_story_put_char", 0u)
