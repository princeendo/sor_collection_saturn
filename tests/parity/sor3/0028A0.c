/*
 * @try FFFB09.b=80..81 FFFB04.w=0..7 FF88F1.b=0..1
 * @try FFFB09.b=1 FFFB04.w=0..3 FFFB02.w=0..7
 * @try FFFB09.b=0 FFFB04.w=4..7 FFFB02.w=0..7
 * @try FFFB09.b=0 FFFB04.w=4 FFFB02.w=1..7 FFFB08.b=0..4
 * @try FFFB09.b=0 FFFB04.w=5 FFFB02.w=0 FF88E3.b=0..9 FFFF1C.b=0..1
 * @try FFFB09.b=0 FFFB04.w=5 FFFB02.w=0 FF88E3.b=3 FFFF1C.b=FE..FF
 * @unreached 002936-00293C the last part of level 4 is 6 in all editions' tables, so 7 has ended the level before
 * @unreached 002954>002936 the same
 * @mutant next >= 6u => next > 6u
 * @mutant == 0u) next = 7u => != 0u) next = 7u
 * @mutant level, 1u) < part => level, 1u) <= part
 * @mutant part == 7u => part == 6u
 * @mutant at++, 1u) => ++at, 1u)
 * @mutant ending == 9u => ending == 8u
 * @mutant been ^ 1u => been & 0xFEu
 * @mutant (2u * level) => (level)
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(0028A0) {
    sor3_level_next();
    return true;
}
