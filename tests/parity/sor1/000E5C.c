/*
 * $000E5C sor1_stage_script_start: no argument, no result.
 *
 * @sweep FFFF02 0 7 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA32 00 --set8 FFFF38 03 --set8 FFFF18 02 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFFC6 12 --set8 FFFFC7 34 --set8 FFFB14 00 --set8 FFFB15 00 --set8 FFFA05 00
 * @sweep FFFF02 0 7 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA32 01 --set8 FFFF38 03 --set8 FFFF18 02 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFFC6 12 --set8 FFFFC7 34 --set8 FFFB14 00 --set8 FFFB15 00 --set8 FFFA05 00
 * @sweep FFFF02 0 7 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA32 00 --set8 FFFF38 01 --set8 FFFF18 02 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFFC6 12 --set8 FFFFC7 34 --set8 FFFB14 00 --set8 FFFB15 00 --set8 FFFA05 00
 * @sweep FFFF02 0 7 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA32 00 --set8 FFFF38 02 --set8 FFFF18 02 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFFFC6 12 --set8 FFFFC7 34 --set8 FFFB14 00 --set8 FFFB15 00 --set8 FFFA05 00
 * @unreplayable
 * @dead $FFF600 $FFF7FF
 * @mutant s/A32u) != 0u ? /A32u) == 0u ? /
 * @mutant s/ge == 2u/ge != 2u/
 * @mutant s/    if (stage == 6u) {/    if (stage != 6u) {/
 * @mutant s/ i < 4u/ i <= 4u/
 * @mutant s/ i < 3u/ i <= 3u/
 * @mutant s/om(0x01B036u, s/om(0x1B037u, s/
 * @mutant s/age \* 2u), 0xF/age * 3u), 0xF/
 * @mutant s/u) != 0u ? 1u /u) != 1u ? 1u /
 * @mutant s/ 0u ? 1u : sor/ 0u ? 2u : sor/
 * @mutant s/ta(0x01C1BCu + /ta(0x1C1BDu + /
 * @mutant s/== 2u) {/== 3u) {/
 * @mutant s/        sor1_w8(object, 0x4Eu);/        sor1_w8(object, 0x4Fu);/
 * @mutant s/u, 0x288u);/u, 0x289u);/
 * @mutant s/u, 0x2B8u);/u, 0x2B9u);/
 * @mutant s/    if (stage == 6u) {/    if (stage == 7u) {/
 * @mutant s/32_t i = 0u; i < 4u;/32_t i = 1u; i < 4u;/
 * @mutant s/ < 4u; i/ < 5u; i/
 * @mutant s/t)(0x53u - /t)(0x54u - /
 * @mutant s/E, 0x0412u);/E, 0x413u);/
 * @mutant s/32_t i = 0u; i < 3u;/32_t i = 1u; i < 3u;/
 * @mutant s/ < 3u; i/ < 4u; i/
 * @mutant s/om(0x01C1C4u, s/om(0x1C1C5u, s/
 * @mutant s/GE) \* 2u), (ui/GE) * 3u), (ui/
 * @mutant s/BCu + sor/BCu - sor/
 * @mutant s/ata + 4),/ata - 4),/
 * @mutant s/eet + 2))/eet - 2))/
 * @mutant s/art + 6u,/art - 6u,/
 * @mutant s/BJECTS + i \* OB/BJECTS - i * OB/
 * @mutant s/53u - i))/53u + i))/
 * @mutant s/ble + (ui/ble - (ui/
 * @mutant s/ble + off/ble - off/
 * @mutant s/^    sor1_nemesis(word_from(0x01B036u, stage \* 2u), 0xFF6800u);$//
 * @mutant s/^    sor1_w16(0xFFFB5Au, sor1_r8(0xFFFA32u) != 0u ? 1u : sor1_r16(0xFFFFC6u));$//
 * @mutant s/^    sor1_w32(ROWS, sor1_be32(data));$//
 * @mutant s/^    sor1_w16(0xFFFB20u, sor1_be16(street));$//
 * @mutant s/^    sor1_w16(0xFFFB12u, sor1_be16(street + 2));$//
 * @mutant s/^    sor1_stage_palettes(part + 6u, 0xFFF480u);$//
 * @mutant s/^        sor1_w16(object + 0x10u, 0x288u);$//
 * @mutant s/^        sor1_w16(object + 0x10u, 0x2B8u);$//
 * @mutant s/^    sor1_w16(STATE, 0x0412u);$//
 * @mutant s/^        sor1_script_place();$//
 * @mutant s/), 0xFF6800u);/), 0xFF6802u);/
 * @mutant s/16(0xFFFB5Au, s/16(0xFFFB5Cu, s/
 * @mutant s/r8(0xFFFA32u) !/r8(0xFFFA34u) !/
 * @mutant s/16(0xFFFFC6u));/16(0xFFFFC8u));/
 * @mutant s/16(0xFFFB20u, s/16(0xFFFB22u, s/
 * @mutant s/16(0xFFFB12u, s/16(0xFFFB14u, s/
 * @mutant s/ + 6u, 0/ + 8u, 0/
 * @mutant s/u, 0xFFF480u);/u, 0xFFF482u);/
 * @mutant s/ect + 0x10u, 0x28/ect + 0x12u, 0x28/
 * @mutant s/ect + 0x10u, 0x2B/ect + 0x12u, 0x2B/
 * @mutant s/d8(0xFFFB12u, s/d8(0xFFFB14u, s/
 * @mutant s/r8(0xFFFB21u));/r8(0xFFFB23u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_stage_script_start();
    return true;
}

SOR1_PARITY_ENTRY(0x000E5Cu, call, "sor1_stage_script_start", 0u)
