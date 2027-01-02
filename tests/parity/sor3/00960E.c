/*
 * A route ran it in Japan only; the tries are from $00958C, where a player falls too.
 * @try from 00958C A0+6F.b=0 A0+3C.l=FFFFC000..FFFFC002/1 A0+4C.l=3FFF..4001
 * @try from 00958C A0+6F.b=FB A0+3C.l=10000 A0+4C.l=FFFFBFFF..FFFFC001 A0+54.l=12345
 * @try from 00958C A0+6F.b=0 A0+3C.l=10000 A0+4C.l=FFFFB333..FFFFB335 A0+E.w=FFFF
 * @try from 00958C A0+6F.b=0 A0+3C.l=7FFFFFFF A0+4C.l=1
 * @try from 00958C A0+6F.b=0 A0+3C.l=0 A0+4C.l=7FFFC000
 * @try from 00958C A0+6F.b=4..FF/FB A0+1E.b=0..3 A0+E.w=1E..1F A0+58.b=0..FF/FF A0+5B.b=0..FF/FF
 * @mutant (next | height) => (next)
 * @mutant (next | height) => (speed | height)
 * @mutant show(object, 0x1Eu) => show(object, 0x1Cu)
 * @mutant sor3_sound_queue(0x342u) => sor3_sound_queue(0x343u)
 * @mutant sor3_w16(object, 2u) => sor3_w16(object, 4u)
 * @mutant & 1u) == 0u) return; => & 2u) == 0u) return;
 * @mutant show(object, 0u) => show(object, 2u)
 * @mutant clear_bits(object + 0x6Fu, 0x04u) => clear_bits(object + 0x6Fu, 0x05u)
 * @mutant set_bits(object + 0x58u, 0x80u) => set_bits(object + 0x58u, 0xC0u)
 * @mutant set_bits(object + 0x6Fu, 0x04u) => set_bits(object + 0x6Fu, 0x05u)
 * @mutant clear_bits(object + 0x58u, 0x80u) => clear_bits(object + 0x58u, 0xC0u)
 * @mutant 0x5Bu, 0x20u => 0x5Bu, 0x60u
 * @mutant sor3_w32(object + 0x50u, 0u) => sor3_w32(object + 0x54u, 0u)
 * @mutant 0x6Fu) & 0x04u => 0x6Fu) & 0x06u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(00960E) {
    sor3_player_00960e(in->a[0]);
    return true;
}
