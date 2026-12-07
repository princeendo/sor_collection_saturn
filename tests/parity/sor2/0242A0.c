/*
 * $0242A0 sor2_story_put_string: the string in A0, the VRAM address in
 * D0.W. Its callers return at once; work RAM and the VDP port writes
 * are compared.
 *
 * @every 1
 * @from 140800
 * @mutant s/vram = (uint16_t)(vram + 2u);/vram = (uint16_t)(vram + 4u);/
 * @mutant s/if (c == 0u) return;/if (c == 0x20u) return;/
 * @mutant s/sor2_story_put_char(c, vram);/sor2_story_put_char((uint16_t)(c + 1u), vram);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_put_string(in->a[0], (uint16_t)in->d[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x0242A0u, call, "sor2_story_put_string", 0u)
