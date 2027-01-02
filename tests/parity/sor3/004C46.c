/*
 * @mutant 0x0Eu => 0x0Cu
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(004C46) {
    sor3_letter_wait(in->a[0]);
    return true;
}
