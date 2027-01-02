/*
 * Callers read: nothing. It and the ten after it are ends of JP $013EFE (row $013960), which returns.
 * @mutant 0x13u, 0x23u => 0x12u, 0x23u
 * @mutant 0x11111111u => 0x11111110u
 * @mutant 0x40200000u => 0x40000000u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP013F2E) {
    sor3_jp_picture_13f2e();
    return true;
}
