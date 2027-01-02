/*
 * Callers read: $002534, $003158 and $005AEE, nothing; D4 is masked at $002106.
 * @try FFFB04.w=5..7 FFFB02.w=1..4 FFF678.w=0..1
 * @try FFFB04.w=6 FFFB02.w=3 FFF678.w=0 FF8850.w=100 FFDF00.w=2 FFDF58.b=80 FFDF5C.w=0 FFDF44.w=90 FFDF40.w=70..90/10
 * @try FFFB04.w=6 FFFB02.w=3 FFF678.w=0 FF8850.w=100 FFE000.w=2 FFE058.b=80 FFE05C.w=0 FFE044.w=90 FFE040.w=70..90/10
 * @try FFFB04.w=6 FFFB02.w=3 FFF678.w=0 FF8850.w=100 FFE700.w=2 FFE758.b=80 FFE75C.w=0 FFE744.w=90 FFE740.w=70..90/10
 * @try FFFB04.w=6 FFFB02.w=3 FFF678.w=0 FF8850.w=100 FFE980.w=2 FFE9D8.b=80 FFE9DC.w=0 FFE9C4.w=90 FFE9C0.w=70..90/10
 * @mutant != 6u => < 6u
 * @mutant part != 2u => part > 2u
 * @mutant part != 3u => part < 3u
 * @mutant wait != 0u => wait == 0u
 * @mutant wait - 1u => wait - 2u
 * @mutant sor3_floor_edge(0xFFFFDF00u); =>
 * @mutant sor3_floor_edge(0xFFFFE000u); =>
 * @mutant slot < 0xFFFFEA00u => slot < 0xFFFFE980u
 * @mutant slot = 0xFFFFE700u => slot = 0xFFFFE780u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(002706) {
    sor3_floor_edges_002706();
    return true;
}
