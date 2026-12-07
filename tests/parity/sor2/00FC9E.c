/*
 * $00FC9E sor2_options_draw: no arguments; its callers read no register
 * it leaves. Work RAM and the VDP port writes are compared.
 *
 * @route options
 * @from 1450
 * @every 1
 * @sweep FFA900 0 6
 * @sweep FFA902 0 0 --set8 FFA902 00 --set8 FFA903 00
 * @sweep FFA902 0 0 --set8 FFA903 01
 * @sweep FFFD04 0 1
 * @mutant s/ATTR_DIM = 0xA760u/ATTR_DIM = 0xA780u/
 * @mutant s/if (\*count != 0u)/if (*count == 0u)/
 * @mutant s/(sor2_r16(OPT_CURSOR) + 1u)/(sor2_r16(OPT_CURSOR) + 2u)/
 * @mutant s/(sor2_r16(OPT_LEVEL) << 3)/(sor2_r16(OPT_LEVEL) << 2)/
 * @mutant s/(sor2_r16(OPT_ITEM1) + 1u)/sor2_r16(OPT_ITEM1)/
 * @mutant s/(uint16_t)(v << 2)/(uint16_t)(v << 3)/
 * @mutant s/if (sor2_r16(OPT_EXTRA) != 0u)/if (sor2_r16(OPT_EXTRA) == 0u)/
 * @mutant s/draw_value(0x00FE92u/draw_value(0x00FE96u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_options_draw();
    return true;
}

SOR2_PARITY_ENTRY(0x00FC9Eu, call, "sor2_options_draw", 2u)
