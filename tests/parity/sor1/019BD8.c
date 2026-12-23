/*
 * $019BD8 sor1_ground_start: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 05
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07
 * @mutant s/stage \* 2u/stage * 0u/
 * @mutant s/0x019C04u + sor1_be16/0x019C06u + sor1_be16/
 * @mutant s/ground + sor1_be16(offsets));/ground + sor1_be16(offsets + 2));/
 * @mutant s/ground + sor1_be16(offsets + 2)/ground + sor1_be16(offsets)/
 * @mutant s/        sor1_sea_start();//
 * @mutant s/0xFFFC18u, 0x4000u/0xFFFC18u, 0x4001u/
 * @mutant s/0x20000u/0x20001u/
 * @mutant s/0x00100010u/0x00100011u/
 * @mutant s/i < 32u/i < 31u/
 * @mutant s/0xFFE0B2u, 1u/0xFFE0B2u, 2u/
 * @mutant s/0x0101u/0x0100u/
 * @mutant s/0xFFFB50u, 0x20u/0xFFFB50u, 0x21u/
 * @mutant s/0xFFFFF800u/0xFFFFF801u/
 * @mutant s/0x1428u/0x1429u/
 * @mutant s/0xFFE1AEu, 0u/0xFFE1AEu, 1u/
 * @mutant s/case 6u:/case 9u:/
 * @mutant s/sor1_strips_start(0xFFE000u)/sor1_strips_start(0xFFE100u)/
 * @mutant s/sor1_strips_start(0xFFE100u)/sor1_strips_start(0xFFE000u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    (void)ref;
    sor1_ground_start();
    return true;
}

SOR1_PARITY_ENTRY(0x019BD8u, call, "sor1_ground_start", 0u)
