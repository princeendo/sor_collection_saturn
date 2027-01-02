/*
 * Callers read: JP $013592, nothing.
 * @mutant 0xFFFA60u => 0xFFFA80u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP013C0A) {
    sor3_jp_colours_13c0a();
    return true;
}
