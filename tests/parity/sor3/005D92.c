/*
 * @try A0+0.w=0..A/2
 * @mutant case 4u => case 3u
 * @mutant case 5u => case 6u
 * @mutant case 0u => case 7u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(005D92) {
    sor3_battle_cursor_005d92(in->a[0]);
    return true;
}
