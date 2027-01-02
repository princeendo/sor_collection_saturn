/*
 * @unreplayable us-1p-axel, frame 182,316: health $26 over a maximum of $20, 65,534 cells; a replay logs 32,768
 * @try A5+0.w=57..59
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E100 FFE100.w=2 FFE11F.b=1 A5+58.b=0 A5+5B.b=0 A5+A2.l=FFFFE100 FFE16C.b=10 FFE16D.b=20 FFE16E.b=F..11 A5+77.b=0..1 A5+76.b=0..2
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E100 FFE100.w=2 FFE11F.b=1 A5+58.b=0 A5+5B.b=0 A5+A2.l=FFFFE100 FFE16C.b=10 FFE16E.b=10 A5+77.b=FF A5+76.b=1..2 A5+58.b=0..30/10 A5+5B.b=0..1 A5+70.w=E200
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E100 FFE100.w=2 FFE11F.b=1 A5+58.b=0 A5+5B.b=0 A5+A2.l=0 FFE16C.b=33..35 FFE16D.b=32..36 FFE16E.b=36 FFE18A.w=0..1
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E100 FFE100.w=2 FFE11F.b=1 A5+58.b=0 A5+5B.b=0 A5+A2.l=0 FFE16C.b=67..69 FFE16D.b=6A FFE16E.b=6A FFE18A.w=0..1
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E100 FFE100.w=2 FFE11F.b=1 A5+58.b=0 A5+5B.b=0 A5+A2.l=0 FFE16C.b=1..4 FFE16D.b=1..5 FFE16E.b=5 FFE18A.w=0
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E100 FFE100.w=2 FFE11F.b=1 A5+58.b=0 A5+5B.b=0 A5+A2.l=0 FFE16C.b=7F..80 FFE16D.b=40 FFE16E.b=80 FFE18A.w=9 FF8819.b=0..1
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E100 FFE100.w=2 FFE11F.b=1 A5+58.b=0 A5+5B.b=0 A5+A2.l=0 FFE11F.b=0 A5+77.b=0..1
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E100 FFE100.w=2 FFE11F.b=1 A5+58.b=0 A5+5B.b=0 FFE100.w=0 A5+77.b=0..1 A5+5B.b=0..1 A5+70.w=E200 FFE202.w=2
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=DFFF..E000 A5+60.w=E100 A5+77.b=0..1 A5+5B.b=0
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=0 A5+60.w=E100 FFE100.w=2 FFE11F.b=1 A5+5B.b=0 A5+A2.l=0
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=0 A5+60.w=0 A5+77.b=0..1 A5+5B.b=0 D2.w=8206 FF8819.b=0..1
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E600..E700/100 A5+5B.b=0 A5+A2.l=0 FFE600.w=2 FFE61F.b=1 FFE66C.b=40 FFE66D.b=40 FFE66E.b=40 FFE68A.w=1 FFE700.w=2 FFE71F.b=1 FFE76C.b=40 FFE76D.b=40 FFE76E.b=40 FFE78A.w=1
 * @try A5+0.w=2 FF881A.b=0 A5+5E.w=E600..E700/100 A5+5B.b=0 A5+A2.l=0 FFE600.w=2 FFE61F.b=1 FFE66C.b=20 FFE66D.b=40 FFE66E.b=20 FFE68A.w=1 FFE700.w=2 FFE71F.b=1 FFE76C.b=20 FFE76D.b=40 FFE76E.b=20 FFE78A.w=1
 * @try A5+0.w=2 FF881A.b=3..5 FFF000.w=2 FFF01F.b=1 FFF06C.b=10 FFF06D.b=20 FFF06E.b=10 A5+77.b=0..1 A5+5B.b=0 A5+A2.l=FFFFF000
 * @mutant > 0x58u => >= 0x58u
 * @mutant (shown > most) => (false)
 * @mutant shown > health) shown-- => shown >= health) shown--
 * @mutant + 3u) >> 2 => + 4u) >> 2
 * @mutant shown > 4u * CELLS => shown >= 4u * CELLS
 * @mutant shown > 8u * CELLS => shown > 9u * CELLS
 * @mutant second && foe => second
 * @mutant spaces--; =>
 * @mutant 60u : 180u => 180u : 60u
 * @mutant target < 0xFFFFE700u => target <= 0xFFFFE700u
 * @mutant target > 0xFFFFE000u => target >= 0xFFFFE000u
 * @mutant WIDTH + 1) => WIDTH)
 * @mutant == 4u) { => >= 4u) {
 * @mutant 0x30u) != 0u) goto => 0x10u) != 0u) goto
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(003E62) {
    sor3_foe_bar(in->a[5], (uint16_t)in->d[2]);
    return true;
}
