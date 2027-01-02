/*
 * $0016C2 sor2_vdp_fill_words: the command in D5, the word in D6.W, the
 * count in D7.W. Its one caller reads no register it leaves; the port
 * writes are compared. The boot calls it once, at tick 1.
 *
 * @from 1
 * @every 1
 * @mutant s/left = (uint32_t)count + 1u;/left = count;/
 * @mutant s/= (uint8_t)word;/= (uint8_t)(word + 1u);/
 * @mutant s/sor2_vdp_ctrl32(cmd);/sor2_vdp_ctrl32(cmd + 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_vdp_fill_words(in->d[5], (uint16_t)in->d[6], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x0016C2u, call, "sor2_vdp_fill_words", 0u)
