/*
 * $019800 sor1_cells_send: the queues A4 and A3; A0 the control port, D2-D5 constants.
 *
 * @sweep FFEC40 0 0 --set8 FFEC40 6F --set8 FFEC41 80 --set8 FFEC42 00 --set8 FFEC43 01 --set8 FFEC4C 00 --set8 FFEC4D 00 --set8 FFEA00 00 --set8 FFEA01 00
 * @sweep FFEA00 0 0 --set8 FFEA00 40 --set8 FFEA01 7C --set8 FFEA02 00 --set8 FFEA03 01 --set8 FFEA8C 41 --set8 FFEA8D 00 --set8 FFEA8E 00 --set8 FFEA8F 01 --set8 FFEB18 00 --set8 FFEB19 00
 * @sweep FFEC40 0 0 --set8 FFEC40 6F --set8 FFEC41 80 --set8 FFEC42 00 --set8 FFEC43 01 --set8 FFEC4C 00 --set8 FFEC4D 00 --set8 FFEA00 40 --set8 FFEA01 7C --set8 FFEA02 00 --set8 FFEA03 01 --set8 FFEA44 22 --set8 FFEA84 11 --set8 FFEA8C 41 --set8 FFEA8D 00 --set8 FFEA8E 00 --set8 FFEA8F 01 --set8 FFEB18 00 --set8 FFEB19 00 --setreg A3 FFFFEA00 --setreg A4 FFFFEC40
 * @mutant s/place + 0x80u) \& 0xEFFFu/place + 0x80u) \& 0xFFFFu/
 * @mutant s/uint32_t below = blocks + 0x80u/uint32_t below = blocks + 0x40u/
 * @mutant s/place + 4u) \& 0xFF7Fu/place + 4u) \& 0xFFFFu/
 * @mutant s/        blocks = below;/        blocks = below + 2u;/
 * @mutant s/        sor1_w16(rows, 0u);/        ;/
 * @mutant s/        sor1_w16(blocks, 0u);/        ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_cells_send(in->a[4], in->a[3]);
    return true;
}

SOR1_PARITY_ENTRY(0x019800u, call, "sor1_cells_send", 0u)
