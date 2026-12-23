/*
 * $006372 sor1_bursts_make: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 03 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 04 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 05 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 06 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 07 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 02 --set8 FFD958 00 --set8 FFD959 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 00 --set8 FFD958 00 --set8 FFD959 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD080 01 --set8 FFD000 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 01 --set8 FFD958 00 --set8 FFD959 01 --set8 FFD080 01 --set8 FFD000 01 --set8 FFCF80 01 --set8 FFCF00 01 --set8 FFCE80 01 --set8 FFCE00 01 --set8 FFCD80 01 --set8 FFCD00 01 --set8 FFCC80 01 --set8 FFCC00 01 --set8 FFCB80 01 --set8 FFCB00 01 --set8 FFCA80 01 --set8 FFCA00 01 --set8 FFC980 01 --set8 FFC900 01 --set8 FFC880 01 --set8 FFC800 01 --set8 FFC780 01 --set8 FFC700 01 --set8 FFC680 01 --set8 FFC600 01 --set8 FFC580 01 --set8 FFC500 01 --set8 FFC480 01 --set8 FFC400 01 --set8 FFC380 01 --set8 FFC300 01 --set8 FFC280 01 --setreg A0 FFFFD900
 * @mutant s/object + 0x56u, 0xFFu/object + 0x56u, 0xFEu/
 * @mutant s/0x56u, 2u/0x56u, 3u/
 * @mutant s/count \* 4u/count * 2u/
 * @mutant s/made, 0x0Cu/made, 0x0Du/
 * @mutant s/sor1_be16(from + 2)/sor1_be16(from)/
 * @mutant s/made + 8u, 6u/made + 8u, 4u/
 * @mutant s/count >= 7u/count >= 6u/
 * @mutant s/count >= 7u/count > 7u/
 * @mutant s/count + 1u/count + 2u/
 * @mutant s/made + 0x14u, sor1_r16(object + 0x14u)/made + 0x14u, sor1_r16(object + 0x10u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_bursts_make(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006372u, call, "sor1_bursts_make", 0u)
