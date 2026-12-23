/*
 * $00C114 sor1_story_82: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 01 --set8 FFD967 01 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 09 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFD959 00 --set8 FFD95E 00 --set8 FFD95F 03 --set8 FFD960 F2 --set8 FFD961 EA --set8 FFD968 09 --set8 FFD969 09 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFD959 01 --set8 FFD95E 00 --set8 FFD95F 03 --set8 FFD960 F2 --set8 FFD961 EA --set8 FFD968 09 --set8 FFD969 09 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD958 00 --set8 FFD968 06 --set8 FFD969 00 --set8 FFF400 02 --set8 FFF401 22 --set8 FFF402 02 --set8 FFF403 22 --set8 FFF480 06 --set8 FFF481 66 --set8 FFF482 06 --set8 FFF483 66 --set8 FFF420 04 --set8 FFF421 44 --set8 FFF422 04 --set8 FFF423 44 --set8 FFF4A0 0E --set8 FFF4A1 EE --set8 FFF4A2 0E --set8 FFF4A3 EE --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD958 01 --set8 FFD968 06 --set8 FFD969 01 --set8 FFF400 02 --set8 FFF401 22 --set8 FFF402 02 --set8 FFF403 22 --set8 FFF480 06 --set8 FFF481 66 --set8 FFF482 06 --set8 FFF483 66 --set8 FFF420 04 --set8 FFF421 44 --set8 FFF422 04 --set8 FFF423 44 --set8 FFF4A0 0E --set8 FFF4A1 EE --set8 FFF4A2 0E --set8 FFF4A3 EE --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD958 01 --set8 FFD968 06 --set8 FFD969 02 --set8 FFF400 02 --set8 FFF401 22 --set8 FFF402 02 --set8 FFF403 22 --set8 FFF480 06 --set8 FFF481 66 --set8 FFF482 06 --set8 FFF483 66 --set8 FFF420 04 --set8 FFF421 44 --set8 FFF422 04 --set8 FFF423 44 --set8 FFF4A0 0E --set8 FFF4A1 EE --set8 FFF4A2 0E --set8 FFF4A3 EE --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 02 --set8 FFD958 00 --set8 FFD968 06 --set8 FFD969 00 --set8 FFF400 02 --set8 FFF401 22 --set8 FFF402 02 --set8 FFF403 22 --set8 FFF480 06 --set8 FFF481 66 --set8 FFF482 06 --set8 FFF483 66 --set8 FFF420 04 --set8 FFF421 44 --set8 FFF422 04 --set8 FFF423 44 --set8 FFF4A0 0E --set8 FFF4A1 EE --set8 FFF4A2 0E --set8 FFF4A3 EE --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 02 --set8 FFD958 01 --set8 FFD968 06 --set8 FFD969 01 --set8 FFF400 02 --set8 FFF401 22 --set8 FFF402 02 --set8 FFF403 22 --set8 FFF480 06 --set8 FFF481 66 --set8 FFF482 06 --set8 FFF483 66 --set8 FFF420 04 --set8 FFF421 44 --set8 FFF422 04 --set8 FFF423 44 --set8 FFF4A0 0E --set8 FFF4A1 EE --set8 FFF4A2 0E --set8 FFF4A3 EE --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 02 --set8 FFD958 01 --set8 FFD968 06 --set8 FFD969 02 --set8 FFF400 02 --set8 FFF401 22 --set8 FFF402 02 --set8 FFF403 22 --set8 FFF480 06 --set8 FFF481 66 --set8 FFF482 06 --set8 FFF483 66 --set8 FFF420 04 --set8 FFF421 44 --set8 FFF422 04 --set8 FFF423 44 --set8 FFF4A0 0E --set8 FFF4A1 EE --set8 FFF4A2 0E --set8 FFF4A3 EE --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/x59u) != 0u;/x59u) == 0u;/
 * @mutant s/te <= 2u/te < 2u/
 * @mutant s/state == 1u ? /state != 1u ? /
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/!= 0u;/!= 1u;/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/x68u, 6u);/x68u, 7u);/
 * @mutant s/ ? 2u : / ? 3u : /
 * @mutant s/ : 1u);/ : 2u);/
 * @mutant s/x69u, 6u);/x69u, 7u);/
 * @mutant s/== 1u ? /== 2u ? /
 * @mutant s/1, 0u);/1, 1u);/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/^        sor1_w8(object + 0x68u, 6u);$//
 * @mutant s/^            sor1_w8(object + 0x69u, 6u);$//
 * @mutant s/^            sor1_story_fade(object, sor1_r32(object + 0x5Eu));$//
 * @mutant s/^        sor1_story_level(object, sor1_r8(object + 0x58u), state == 1u ? 1 : -1, 0u);$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ + 0x59u) !/ + 0x5Bu) !/
 * @mutant s/ + 0x68u, 6/ + 0x6Au, 6/
 * @mutant s/ + 0x69u, 6/ + 0x6Bu, 6/
 * @mutant s/ + 0x5Eu));/ + 0x60u));/
 * @mutant s/ + 0x58u), / + 0x5Au), /
 * @mutant s/ + 0x66u)) / + 0x68u)) /
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_82(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C114u, call, "sor1_story_82", 0u)
