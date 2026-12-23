/*
 * $0127BA sor1_scores_sort: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF4A 00 --set8 FFFF4B 10 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 00 --set8 FFFF50 01 --set8 FFFF51 02 --set8 FFFF52 03 --set8 FFFF53 04 --set8 FFFF54 00 --set8 FFFF55 00 --set8 FFFF56 00 --set8 FFFF57 10 --set8 FFFF58 00 --set8 FFFF59 01 --set8 FFFF5A 00 --set8 FFFF5B 00 --set8 FFFF5C 01 --set8 FFFF5D 02 --set8 FFFF5E 03 --set8 FFFF5F 04 --set8 FFFF60 00 --set8 FFFF61 00
 * @sweep FFFF00 0 0 --set8 FFFF4A 80 --set8 FFFF4B 10 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 00 --set8 FFFF50 01 --set8 FFFF51 02 --set8 FFFF52 03 --set8 FFFF53 04 --set8 FFFF54 00 --set8 FFFF55 00 --set8 FFFF56 40 --set8 FFFF57 10 --set8 FFFF58 00 --set8 FFFF59 01 --set8 FFFF5A 00 --set8 FFFF5B 00 --set8 FFFF5C 01 --set8 FFFF5D 02 --set8 FFFF5E 03 --set8 FFFF5F 04 --set8 FFFF60 00 --set8 FFFF61 00
 * @sweep FFFF00 0 0 --set8 FFFF4A 40 --set8 FFFF4B 10 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 03 --set8 FFFF50 01 --set8 FFFF51 02 --set8 FFFF52 03 --set8 FFFF53 04 --set8 FFFF54 00 --set8 FFFF55 02 --set8 FFFF56 80 --set8 FFFF57 10 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 01 --set8 FFFF5C 01 --set8 FFFF5D 02 --set8 FFFF5E 03 --set8 FFFF5F 04 --set8 FFFF60 00 --set8 FFFF61 05
 * @sweep FFFF00 0 0 --set8 FFFF4A 00 --set8 FFFF4B 10 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 03 --set8 FFFF50 01 --set8 FFFF51 02 --set8 FFFF52 03 --set8 FFFF53 04 --set8 FFFF54 00 --set8 FFFF55 02 --set8 FFFF56 00 --set8 FFFF57 10 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 04 --set8 FFFF5C 01 --set8 FFFF5D 02 --set8 FFFF5E 03 --set8 FFFF5F 04 --set8 FFFF60 00 --set8 FFFF61 02
 * @sweep FFFF00 0 0 --set8 FFFF4A 00 --set8 FFFF4B 10 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 03 --set8 FFFF50 01 --set8 FFFF51 02 --set8 FFFF52 03 --set8 FFFF53 04 --set8 FFFF54 00 --set8 FFFF55 02 --set8 FFFF56 00 --set8 FFFF57 10 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 03 --set8 FFFF5C 05 --set8 FFFF5D 06 --set8 FFFF5E 07 --set8 FFFF5F 08 --set8 FFFF60 00 --set8 FFFF61 02
 * @sweep FFFF00 0 0 --set8 FFFF4A 00 --set8 FFFF4B 10 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 04 --set8 FFFF50 01 --set8 FFFF51 02 --set8 FFFF52 03 --set8 FFFF53 04 --set8 FFFF54 00 --set8 FFFF55 02 --set8 FFFF56 00 --set8 FFFF57 10 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 03 --set8 FFFF5C 01 --set8 FFFF5D 02 --set8 FFFF5E 03 --set8 FFFF5F 04 --set8 FFFF60 00 --set8 FFFF61 02
 * @sweep FFFF00 0 0 --set8 FFFF4A 00 --set8 FFFF4B 10 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 01 --set8 FFFF50 01 --set8 FFFF51 02 --set8 FFFF52 03 --set8 FFFF53 04 --set8 FFFF54 80 --set8 FFFF55 00 --set8 FFFF56 00 --set8 FFFF57 10 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 03 --set8 FFFF5C 01 --set8 FFFF5D 02 --set8 FFFF5E 03 --set8 FFFF5F 04 --set8 FFFF60 00 --set8 FFFF61 02
 * @sweep FFFF00 0 0 --set8 FFFF4A 00 --set8 FFFF4B 10 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 80 --set8 FFFF4F 01 --set8 FFFF50 01 --set8 FFFF51 02 --set8 FFFF52 03 --set8 FFFF53 04 --set8 FFFF54 00 --set8 FFFF55 02 --set8 FFFF56 00 --set8 FFFF57 10 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 03 --set8 FFFF5C 01 --set8 FFFF5D 02 --set8 FFFF5E 03 --set8 FFFF5F 04 --set8 FFFF60 00 --set8 FFFF61 02
 * @sweep FFFF00 0 0 --set8 FFFFAA 00 --set8 FFFFAB 00 --set8 FFFFAC 00 --set8 FFFFAD 00 --set8 FFFFAE 00 --set8 FFFFAF 03 --set8 FFFFB0 01 --set8 FFFFB1 02 --set8 FFFFB2 03 --set8 FFFFB3 04 --set8 FFFFB4 00 --set8 FFFFB5 02 --set8 FFFFB6 00 --set8 FFFFB7 20 --set8 FFFFB8 00 --set8 FFFFB9 00 --set8 FFFFBA 00 --set8 FFFFBB 04 --set8 FFFFBC 01 --set8 FFFFBD 02 --set8 FFFFBE 03 --set8 FFFFBF 04 --set8 FFFFC0 00 --set8 FFFFC1 02
 * @sweep FFFF00 0 0 --set8 FFFFAA 00 --set8 FFFFAB 00 --set8 FFFFAC 00 --set8 FFFFAD 01 --set8 FFFFAE 00 --set8 FFFFAF 01 --set8 FFFFB0 01 --set8 FFFFB1 02 --set8 FFFFB2 03 --set8 FFFFB3 04 --set8 FFFFB4 00 --set8 FFFFB5 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 00 --set8 FFFFB9 02 --set8 FFFFBA 00 --set8 FFFFBB 02 --set8 FFFFBC 01 --set8 FFFFBD 02 --set8 FFFFBE 03 --set8 FFFFBF 04 --set8 FFFFC0 00 --set8 FFFFC1 00
 * @mutant s/sor1_r32(a) \& 0x3FFFFFFFu/sor1_r32(a) \& 0x7FFFFFFFu/
 * @mutant s/score_a > score_b/score_a < score_b/
 * @mutant s/second_a > second_b/second_a < second_b/
 * @mutant s/sor1_r16(a + 4u) > /sor1_r16(a + 4u) >= /
 * @mutant s/SCORE_COUNT = 10/SCORE_COUNT = 9/
 * @mutant s/i < SCORE_BYTES/i < 8u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_scores_sort();
    return true;
}

SOR1_PARITY_ENTRY(0x0127BAu, call, "sor1_scores_sort", 0u)
