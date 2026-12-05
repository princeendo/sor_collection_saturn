/*
 * $02422A sor2_story_text_indent: the line in A0; its callers read D0
 * (as a byte or a word), whose word is compared. The version read is
 * compared; its synthetic value takes both regions over the captures.
 *
 * @every 1
 * @device-reads
 * @mutant s/EXPORT_INDENT = 5u/EXPORT_INDENT = 4u/
 * @mutant s/JAPANESE_WIDTH = 0x28u/JAPANESE_WIDTH = 0x26u/
 * @mutant s/if ((d \& 1u) != 0u)/if ((d \& 2u) != 0u)/
 * @mutant s/while (sor2_be16(sor2_data(end, 2u)) != 0u) end += 2u;/while (*sor2_data(end, 1u) != 0u) end += 1u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_story_text_indent(in->a[0]) == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x02422Au, call, "sor2_story_text_indent", 0u)
