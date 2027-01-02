/*
 * Callers read: +$58 and +$60 only. D2 and D3, read at $01DE98 and $01DEA4, are set by $021A64 before.
 * @try FFDF5C.w=0 FFDF58.b=80 FFDF44.w=100 A0+44.w=100 FFF710.w=0 A0+40.w=80 FFDF20.w=100 FFDF22.w=120 A0+28.w=11F..121 A0+2A.w=130 FFDF24.w=90 FFDF26.w=B0 A0+2C.w=90 A0+2E.w=B0 A0+F.b=0..1
 * @try FFDF5C.w=0 FFDF58.b=80 FFDF44.w=100 A0+44.w=100 FFF710.w=0 A0+40.w=80 FFDF20.w=100 FFDF22.w=120 A0+28.w=F0 A0+2A.w=FF..101 FFDF24.w=90 FFDF26.w=B0 A0+2C.w=90 A0+2E.w=B0 A0+F.b=FE..FF
 * @try FFDF5C.w=0 FFDF58.b=80 FFDF44.w=100 A0+44.w=100 FFF710.w=0 A0+40.w=80 FFDF20.w=100 FFDF22.w=120 A0+28.w=100 A0+2A.w=120 FFDF24.w=90 FFDF26.w=B0 A0+2C.w=AF..B1 A0+2E.w=B8
 * @try FFDF5C.w=0 FFDF58.b=80 FFDF44.w=100 A0+44.w=100 FFF710.w=0 A0+40.w=80 FFDF20.w=100 FFDF22.w=120 A0+28.w=100 A0+2A.w=120 FFDF24.w=90 FFDF26.w=B0 A0+2C.w=80 A0+2E.w=8F..91
 * @try FFE05C.w=0 FFE058.b=80 FFE044.w=100 A0+44.w=100 FFF710.w=0 A0+40.w=80 FFE020.w=100 FFE022.w=120 A0+28.w=100 A0+2A.w=120 FFE024.w=90 FFE026.w=B0 A0+2C.w=90 A0+2E.w=B0 A0+F.b=0..1 FFDF58.b=0
 * @try FFDF5C.w=0..1 FFDF58.b=7F..80 FFDF44.w=100 A0+44.w=100 FFF710.w=0 A0+40.w=80 FFDF20.w=0..1 FFDF22.w=120 A0+28.w=100 A0+2A.w=120 FFDF24.w=90 FFDF26.w=B0 A0+2C.w=90 A0+2E.w=B0
 * @try FFDF5C.w=0 FFDF58.b=80 FFDF44.w=100 A0+44.w=100 FFF710.w=0 A0+40.w=80 FFDF20.w=8001 FFDF22.w=7000 A0+28.w=0 A0+2A.w=0 FFDF24.w=8001 FFDF26.w=7000 A0+2C.w=0 A0+2E.w=0
 * @try FFDF5C.w=0 FFDF58.b=80 FFDF44.w=100..180/20 A0+44.w=100 FFF710.w=0 A0+40.w=140..141 FFDF20.w=100 FFDF22.w=120 A0+28.w=100 A0+2A.w=120 FFDF24.w=90 FFDF26.w=B0 A0+2C.w=90 A0+2E.w=B0
 * @mutant - other_low) & 0x8000u) == 0u => - other_low) & 0x8000u) != 0x8000u && high != other_low
 * @mutant low - other_high) & 0x8000u) != 0u => low - other_high - 1u) & 0x8000u) != 0u
 * @mutant player + 0x26u))) => player + 0x24u)))
 * @mutant 0x303u => 0x302u
 * @mutant ? right : left => ? left : left
 * @mutant if (left == 0u) continue; =>
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021278) {
    sor3_reach_players_21278(in->a[0]);
    return true;
}
