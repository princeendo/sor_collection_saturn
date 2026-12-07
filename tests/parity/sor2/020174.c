/*
 * $020174 sor2_kind50_slide: the enemy in A2. The dispatcher reads no
 * register it leaves; work RAM is compared.
 *
 * The sweeps: hit (+$49 bit 2) and not, and bit 6 set; the count +$D0
 * at its end and on; the speed's high word moved about the slowing; both
 * facings.
 *
 * @route 2p-ms-air
 * @every 1
 * @from 125300
 * @sweep FFFC22 0 0 --or8 49 04
 * @sweep FFFC22 0 0 --set8 49 00
 * @sweep FFFC22 0 0 --or8 49 40
 * @sweep FFFC22 0 0 --or8 49 44
 * @sweep D0 -2 2 --set8 49 00
 * @sweep 2A -2 2 --set8 49 00 --set8 0F 00
 * @sweep 2A -2 2 --set8 49 00 --or8 0F 01
 * @mutant s/SLIDE_SPEED = 0x00030000u/SLIDE_SPEED = 0x00020000u/
 * @mutant s/SLIDE_SLOWING = 0x00004000u/SLIDE_SLOWING = 0x00003000u/
 * @mutant s/+ 0x0Au));/+ 0x0Bu));/
 * @mutant s/f = (uint8_t)(f \& ~0x40u);//
 * @mutant s/(speed \& 0x80000000u) != 0u ? 0u : speed/speed/
 * @mutant s/sor2_w16(self + OBJ_CE, 7u);/sor2_w16(self + OBJ_CE, 6u);/
 * @mutant s/if ((n \& 0x8000u) == 0u) return;/if (n != 0u) return;/
 * @mutant s/\& ~0x01u));/\& ~0x02u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind50_slide(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020174u, call, "sor2_kind50_slide", 2u)
