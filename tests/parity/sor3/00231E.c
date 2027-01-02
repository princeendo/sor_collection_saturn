/*
 * @mutant sor3_w16(0xFF88E8, 2u) => sor3_w8(0xFF88E8, 2u)
 * @mutant 0xFFFF21 => 0xFFFF20
 * @mutant sor3_w8(0xFF88F0, 0u); =>
 * @mutant (sor3_edition != SOR3_JP) { => (true) {
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(00231E) {
    sor3_game_reset();
    return true;
}
