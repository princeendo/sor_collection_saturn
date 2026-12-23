/*
 * $00565C sor1_player_lives_start: the player A0, the byte A1 of its caller. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF35 00 --set8 FFFFCA 00 --set8 FFFFCB 00 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB800 --setreg A1 FFFFFF26
 * @sweep FFFF00 0 0 --set8 FFFF35 00 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB800 --setreg A1 FFFFFF26
 * @sweep FFFF00 0 0 --set8 FFFF35 01 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB800 --setreg A1 FFFFFF26
 * @sweep FFFF00 0 0 --set8 FFFF35 02 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB800 --setreg A1 FFFFFF26
 * @sweep FFFF00 0 0 --set8 FFFF35 03 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB800 --setreg A1 FFFFFF26
 * @sweep FFFF00 0 0 --set8 FFFF35 04 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB800 --setreg A1 FFFFFF26
 * @sweep FFFF00 0 0 --set8 FFFF35 05 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB800 --setreg A1 FFFFFF26
 * @sweep FFFF00 0 0 --set8 FFFF35 00 --set8 FFFFCA 00 --set8 FFFFCB 00 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB880 --setreg A1 FFFFFF27
 * @sweep FFFF00 0 0 --set8 FFFF35 00 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB880 --setreg A1 FFFFFF27
 * @sweep FFFF00 0 0 --set8 FFFF35 01 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB880 --setreg A1 FFFFFF27
 * @sweep FFFF00 0 0 --set8 FFFF35 02 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB880 --setreg A1 FFFFFF27
 * @sweep FFFF00 0 0 --set8 FFFF35 03 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB880 --setreg A1 FFFFFF27
 * @sweep FFFF00 0 0 --set8 FFFF35 04 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB880 --setreg A1 FFFFFF27
 * @sweep FFFF00 0 0 --set8 FFFF35 05 --set8 FFFFCA 00 --set8 FFFFCB 01 --set8 FFFF08 11 --set8 FFFF09 22 --set8 FFFF0A 33 --set8 FFFF0B 44 --set8 FFFF10 55 --set8 FFFF11 66 --set8 FFFF12 77 --set8 FFFF13 88 --set8 FFFF20 99 --set8 FFFF23 98 --set8 FFFF26 00 --set8 FFFF27 00 --setreg A0 FFFFB880 --setreg A1 FFFFFF27
 * @mutant s/0xB800u;/0xB880u;/
 * @mutant s/0xFFFF08u : 0xFFFF10u/0xFFFF08u : 0xFFFF08u/
 * @mutant s/choice != 0u/choice == 0u/
 * @mutant s/0x005970u + choice/0x005970u/
 * @mutant s/0xFFFF20u : 0xFFFF23u/0xFFFF20u : 0xFFFF20u/
 * @mutant s/2u + 1u/2u + 2u/
 * @mutant s/sor1_w8(cell,/sor1_w8(0xFFFF20u,/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_lives_start(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00565Cu, call, "sor1_player_lives_start", 0u)
