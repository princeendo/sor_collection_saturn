/*
 * Callers read: $00089A. No route ran it.
 * @try from 000BDE x1
 * @mutant 16u) => 15u)
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(0008E4) {
    sor3_logo_palette();
    return true;
}
