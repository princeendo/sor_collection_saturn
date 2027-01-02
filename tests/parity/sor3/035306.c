/*
 * @try FF8880.w=3FF..408
 * @try FF8880.w=4FF..508
 * @try FF8880.w=5FF..608
 * @try FF8880.w=8400..8600/100
 * @mutant case 0xC0u => case 0xC1u
 * @mutant 0x0A46u => 0x0A44u
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(035306) {
    sor3_colours_35306();
    return true;
}
