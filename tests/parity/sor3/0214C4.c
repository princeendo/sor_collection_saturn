/*
 * @try FFF644.w=0..2 FFF650.l=? FFF654.l=? FFF658.w=? FFF65A.l=?
 * @try FFF644.w=8000 FFF650.l=? FFF654.l=? FFF658.w=? FFF65A.l=?
 * @mutant COMMANDS + 10 => COMMANDS + 8
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(0214C4) {
    sor3_strip_send_214c4();
    return true;
}
