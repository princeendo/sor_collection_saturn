/*
 * @try FFFB02.l=30003..30005 FFFB08.b=0..5
 * @try FFFB02.l=10000..10002 FFF511.b=5
 * @try FFFB02.l=20004 FFFB08.b=1
 * @mutant 3u << 16 | 4u => 3u << 16 | 5u
 * @mutant 1u << 16 | 1u => 1u << 16 | 2u
 * @mutant scene == 1u || => scene <= 1u ||
 * @mutant scene == 4u => scene >= 4u
 * @mutant 0xFFF511, 1u => 0xFFF511, 2u
 * @mutant 0xFFF50D, 1u => 0xFFF50D, 2u
 * @mutant 0xFFF50D, 0u => 0xFFF50D, 3u
 * @mutant SOR3_ED(k_colours_007ae8) => SOR3_ED(k_colours_007ac4)
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(007AC0) {
    sor3_stage_colours_007ac0();
    return true;
}
