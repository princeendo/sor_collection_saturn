/*
 * $000C60 sor1_enemy_put: the record A2, the object A1; the next record A2.
 *
 * @sweep FFFF00 0 0 --set8 FFD820 A1 --set8 FFD821 C3 --set8 FFD822 05 --set8 FFD823 07 --set8 FFD824 04 --set8 FFD825 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 01 --set8 FFD811 23 --set8 FFA000 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 02 --set8 FFE003 00 --set8 FFD901 00 --setreg A2 FFFFD820 --setreg A1 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD820 A1 --set8 FFD821 C3 --set8 FFD822 05 --set8 FFD823 07 --set8 FFD824 04 --set8 FFD825 01 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 01 --set8 FFD811 23 --set8 FFA000 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFE002 02 --set8 FFE003 00 --set8 FFD901 00 --setreg A2 FFFFD820 --setreg A1 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD820 A1 --set8 FFD821 C3 --set8 FFD822 05 --set8 FFD823 07 --set8 FFD824 04 --set8 FFD825 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 01 --set8 FFD811 23 --set8 FFA000 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFE002 02 --set8 FFE003 00 --set8 FFD901 00 --setreg A2 FFFFD820 --setreg A1 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD820 A1 --set8 FFD821 C3 --set8 FFD822 05 --set8 FFD823 07 --set8 FFD824 04 --set8 FFD825 FF --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 01 --set8 FFD811 23 --set8 FFA000 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFE002 02 --set8 FFE003 00 --set8 FFD901 00 --setreg A2 FFFFD820 --setreg A1 FFFFD900
 * @mutant s/0x88u;/0x89u;/
 * @mutant s/data\[0\] \& 0x7Fu/data[0]/
 * @mutant s/stage == 4u/stage == 5u/
 * @mutant s/stage != 6u/stage != 7u/
 * @mutant s/camera - 8u/camera - 9u/
 * @mutant s/camera + 0x148u/camera + 0x140u/
 * @mutant s/data\[5\] != 0u/data[5] == 0u/
 * @mutant s/0xFFFB1Eu) + 1u/0xFFFB1Eu) + 2u/
 * @mutant s/return record + 6u/return record + 5u/
 * @mutant s/0x49u, data\[3\]/0x49u, data[2]/
 * @mutant s/0x41u, data\[2\]/0x41u, data[1]/
 * @mutant s/0x40u, data\[1\]/0x40u, data[0]/
 * @mutant s/0x15u, data\[4\]/0x15u, data[3]/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_enemy_put(in->a[2], in->a[1]) & 0xFFFFFFu) == (ref->end.a[2] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x000C60u, call, "sor1_enemy_put", 0u)
