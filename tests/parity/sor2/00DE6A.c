/*
 * $00DE6A sor2_section_scripts: D3.B in. Its callers ($00DD7C, $00DD9A)
 * hand the D3.B it leaves to the first enemy handler and read no other
 * register; work RAM and D3.B are compared.
 *
 * A replay whose header loads graphics ($00F6D0) ends at that routine's
 * first frame wait; the header commands before it are compared. The
 * sweeps force: $FFFC4A set; a new section ($FFFCCE not the section: the
 * header runs); no enemy in use (the six states cleared) over camera X
 * values around the section-end records; stage $0C section $10 with
 * $FFFC1E around $0100; stage 0 section 2, whose record has +6 = 1, with
 * the camera Y around its +4 ($0100). Camera X $8000 passes every
 * record's first word. (A command 4 that steps 10 bytes instead of 12
 * is equivalent on the cartridge's headers: it reads the object script
 * address's low word as a command, which is never 0-4, and skips it; the
 * mutant steps 14.)
 *
 * @every 225
 * @sweep FFFC22 0 0 --set8 FFFC4A 01
 * @sweep FFFC22 0 0 --set8 FFFCCE 7F
 * @sweep FFFC22 -1024 1024 --step 128 --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00
 * @sweep FFFC1E -1 1 --set8 FFFC1E 01 --set8 FFFC1F 00 --set8 FFFC42 00 --set8 FFFC43 0C --set8 FFFC44 00 --set8 FFFC45 10 --set8 FFFCCE 00 --set8 FFFCCF 10 --set8 FFFC22 80 --set8 FFFC23 00 --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00
 * @sweep FFFC26 -1 1 --set8 FFFC26 01 --set8 FFFC27 00 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 02 --set8 FFFCCE 00 --set8 FFFCCF 02 --set8 FFFC22 80 --set8 FFFC23 00 --set8 FFF100 00 --set8 FFF101 00 --set8 FFF200 00 --set8 FFF201 00 --set8 FFF300 00 --set8 FFF301 00 --set8 FFF400 00 --set8 FFF401 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF600 00 --set8 FFF601 00
 * @mutant s/if (sor2_r8(SCRIPTS_PAUSED) != 0u) return d3;//
 * @mutant s/sor2_w16(LAST_SECTION, section);//
 * @mutant s/if (cmd == 1u) {/if (cmd == 5u) {/
 * @mutant s/at += 12u;/at += 14u;/
 * @mutant s/sor2_w32(PLACE_AT, rom32(at + 8u));/sor2_w32(PLACE_AT, rom32(at + 4u));/
 * @mutant s/const uint32_t colours = rom32(at);/const uint32_t colours = rom32(at + 2u);/
 * @mutant s/at = sext_add(at, sor2_r16(SECTION));/at = sext_add(at, sor2_r16(STAGE));/
 * @mutant s/if (sor2_count_enemies() != 0u) return d3;/if (sor2_count_enemies() > 1u) return d3;/
 * @mutant s/if (low == \*sor2_data(sor2_r32(ENEMY_B_AT) + 1u, 1u)) return d3;//
 * @mutant s/if (low == \*sor2_data(sor2_r32(ENEMY_A_AT) + 1u, 1u)) return d3;//
 * @mutant s/(int16_t)rom16(rec) < (int16_t)sor2_r16(CAMERA_X)/(int16_t)rom16(rec) <= (int16_t)sor2_r16(CAMERA_X)/
 * @mutant s/(uint16_t)(sor2_r16(SECTION) << 2)/(uint16_t)(sor2_r16(SECTION) << 1)/
 * @mutant s/== 0x10u) {/== 0x0Eu) {/
 * @mutant s/!= 0x0100u) return d3;/!= 0x0101u) return d3;/
 * @mutant s/rom16(rec + 6u) == 1u/rom16(rec + 6u) == 0u/
 * @mutant s/rom16(rec + 4u) != sor2_r16(CAMERA_Y)/rom16(rec + 4u) == sor2_r16(CAMERA_Y)/
 * @mutant s/sor2_w8(SCRIPTS_PAUSED, 0xFFu);/sor2_w8(SCRIPTS_PAUSED, 0x01u);/
 * @mutant s/sor2_enemy_script(sor2_r32(ENEMY_B_AT), \&d3)/sor2_enemy_script(sor2_r32(ENEMY_B_AT), \&(uint8_t){0})/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_section_scripts((uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x00DE6Au, call, "sor2_section_scripts", 2u)
