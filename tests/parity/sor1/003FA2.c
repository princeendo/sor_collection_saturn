/*
 * $003FA2 sor1_ground_flag: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFA000 10 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 A0 --set8 FFFC37 20 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A A0 --set8 FFFC3B 30 --set8 FFA021 01 --set8 FFA032 10 --set8 FFA033 00 --set8 10 00 --set8 11 00 --set8 14 00 --set8 15 00 --set8 18 00 --set8 19 60 --set8 1 00 --set8 4B FE
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFA000 10 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 A0 --set8 FFFC37 20 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A A0 --set8 FFFC3B 30 --set8 FFA021 01 --set8 FFA032 10 --set8 FFA033 00 --set8 10 00 --set8 11 00 --set8 14 00 --set8 15 00 --set8 18 00 --set8 19 60 --set8 1 FF --set8 4B 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFA000 10 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 A0 --set8 FFFC37 20 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A A0 --set8 FFFC3B 30 --set8 FFA021 01 --set8 FFA032 0F --set8 FFA033 FF --set8 10 00 --set8 11 00 --set8 14 00 --set8 15 00 --set8 18 00 --set8 19 60 --set8 1 FF --set8 4B 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFA000 10 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 A0 --set8 FFFC37 20 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A A0 --set8 FFFC3B 30 --set8 FFA021 01 --set8 FFA032 10 --set8 FFA033 01 --set8 10 00 --set8 11 00 --set8 14 00 --set8 15 00 --set8 18 00 --set8 19 60 --set8 1 FF --set8 4B 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFA000 10 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 A0 --set8 FFFC37 20 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A A0 --set8 FFFC3B 30 --set8 FFA021 01 --set8 FFA032 10 --set8 FFA033 00 --set8 10 00 --set8 11 00 --set8 14 00 --set8 15 00 --set8 18 00 --set8 19 60 --set8 1 EF --set8 4B 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFA000 10 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 A0 --set8 FFFC37 20 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A A0 --set8 FFFC3B 30 --set8 FFA021 01 --set8 FFA032 00 --set8 FFA033 00 --set8 10 00 --set8 11 00 --set8 14 00 --set8 15 00 --set8 18 00 --set8 19 60 --set8 1 FF --set8 4B 00
 * @mutant s/!= 6u) return;/!= 5u) return;/
 * @mutant s/& 0xEFu/\& 0xFFu/
 * @mutant s/0x4Bu) & 1u/0x4Bu) \& 3u/
 * @mutant s/height == 0x1000u/height >= 0x1000u/
 * @mutant s/height == 0x1000u/height <= 0x1000u/
 * @mutant s/flags | 0x10u/flags | 0x20u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_ground_flag(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003FA2u, call, "sor1_ground_flag", 0u)
