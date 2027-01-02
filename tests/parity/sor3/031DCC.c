/*
 * @try FF88EE.b=0..1 FFFB04.w=0..7 FFFB02.w=0
 * @try FF88EE.b=0..1 FFFB04.w=0 FFFB02.w=0..2 FF881B.b=0..3
 * @try FFFB04.w=8000 FFFB02.w=1000 FF881B.b=1
 * @try FFFB04.w=0 FFFB02.w=FFFF FF881B.b=8..A
 * @try FF88EE.b=80
 * @mutant == 0xFFFFu => != 0xFFFFu
 * @mutant << 4) => << 3)
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031DCC) {
    sor3_stage_step_word();
    return true;
}
