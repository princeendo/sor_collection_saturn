/*
 * $005B1C sor2_title_cycle: no inputs; its caller ($005A88) reads no
 * register it leaves. Work RAM and the version reads are compared. It
 * runs on the title screen, before Stage 1; the synthetic version byte
 * picks the overseas colours on some captures and the Japanese ones on
 * others. The sweeps make the cycle step this frame from each of its
 * eight records.
 *
 * @from 900
 * @every 1
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FFFC06 00 --set8 FFFC07 00
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FFFC06 00 --set8 FFFC07 04
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FFFC06 00 --set8 FFFC07 08
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FFFC06 00 --set8 FFFC07 0C
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FFFC06 00 --set8 FFFC07 10
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FFFC06 00 --set8 FFFC07 14
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FFFC06 00 --set8 FFFC07 18
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FFFC06 00 --set8 FFFC07 1C
 * @mutant s/if (wait != 0u) return;/if (wait > 1u) return;/
 * @mutant s/if (pos == 0x0020u) pos = 0u;/if (pos == 0x001Cu) pos = 0u;/
 * @mutant s/(sor2_r16(CYCLE_POS) + 4u)/(sor2_r16(CYCLE_POS) + 2u)/
 * @mutant s/rec\[1\] \& 0x0Cu/rec[1] \& 0x08u/
 * @mutant s/rec\[3\] \& 0x0Cu/rec[3] \& 0x04u/
 * @mutant s/sor2_w8(CYCLE_WAIT, rec\[0\])/sor2_w8(CYCLE_WAIT, rec[1])/
 * @mutant s/\& 0x80u) != 0u ? CYCLE_COLOURS :/\& 0x40u) != 0u ? CYCLE_COLOURS :/
 * @mutant s/CYCLE_DST + 0x14u/CYCLE_DST + 0x16u/
 * @mutant s/colours + pick\[i\] + 2u/colours + pick[i]/
 * @mutant s/    sor2_w8(PALETTE_DIRTY, 0xFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_title_cycle();
    return true;
}

SOR2_PARITY_ENTRY(0x005B1Cu, call, "sor2_title_cycle", 0u)
