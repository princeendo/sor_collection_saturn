/*
 * $013244 sor2_kind38_grab_holding: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM is compared.
 *
 * No recorded route runs it (M2.2c-coverage): only grab_any ($01302E)
 * enters state $24 holding, and only with $FFFC6A below 4; it is 4 on
 * every route (research/m2.2c-a3-contract.md). The captures are kind
 * $26's state $24 itself ($01323A, the same dispatcher and A2; 1p-air,
 * ticks 86667 and 87749) replayed from $013244 (@capture-at). There A3
 * is $FFFA00 on both sides, the A3 the C uses at step 0 (D-122). Every
 * sweep sets +$49 bit 5 (holding) and clears +$1E bit 0 unless it says.
 * The sweeps: step 0 with +$C3 $16, +$DE 0 and $FFFA49 $80 (the BCLR on
 * A3 shows); step 0 with the target to the right (X 0) and to the left
 * (X $7FFF); step 0 with no player in play (+$DC 0, both players' state
 * 0: D1 = $0F); the countdown's end (+$C3 1, +$86 the first player, its
 * +$48 0 and +$49 bit 7 set) at step 0 and at step 1; +$C3 0; step 1 at
 * frame 3 (facing set) and frame 2; step 2 at frame 3 (facing clear);
 * step 3 at frame 3; hit (+$49 bit 2: $00541A taken); the animation's
 * end (+$1E bit 0: let go, $0132DA).
 *
 * @capture-at 01323A
 * @route 1p-air
 * @every 1
 * @from 86600
 * @sweep FFFC22 0 0 --set8 49 A0 --set8 1E 00 --set8 C3 16 --set8 CE 00 --set8 CF 00 --set8 DE 00 --set8 FFFA49 80
 * @sweep FFFC22 0 0 --set8 49 A0 --set8 1E 00 --set8 C3 16 --set8 CE 00 --set8 CF 00 --set8 20 00 --set8 21 00
 * @sweep FFFC22 0 0 --set8 49 A0 --set8 1E 00 --set8 C3 16 --set8 CE 00 --set8 CF 00 --set8 20 7F --set8 21 FF
 * @sweep FFFC22 0 0 --set8 49 A0 --set8 1E 00 --set8 C3 16 --set8 CE 00 --set8 CF 00 --set8 DC 00 --set8 DD 00 --set8 20 7F --set8 21 FF --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00
 * @sweep FFFC22 0 0 --set8 49 A0 --set8 1E 00 --set8 C3 01 --set8 CE 00 --set8 CF 00 --set8 86 FF --set8 87 FF --set8 88 EF --set8 89 00 --set8 FFEF48 00 --or8 FFEF49 80 --set8 FFFA49 80
 * @sweep FFFC22 0 0 --set8 49 A0 --set8 1E 00 --set8 C3 01 --set8 CE 00 --set8 CF 01 --set8 86 FF --set8 87 FF --set8 88 EF --set8 89 00 --set8 FFEF48 00 --set8 18 00 --set8 19 02
 * @sweep FFFC22 0 0 --set8 49 A0 --set8 1E 00 --set8 C3 00 --set8 CE 00 --set8 CF 00
 * @sweep FFFC22 0 0 --set8 49 20 --set8 1E 00 --set8 C3 05 --set8 CE 00 --set8 CF 01 --set8 18 00 --set8 19 03 --set8 0F 31
 * @sweep FFFC22 0 0 --set8 49 20 --set8 1E 00 --set8 C3 05 --set8 CE 00 --set8 CF 01 --set8 18 00 --set8 19 02 --set8 0F 31
 * @sweep FFFC22 0 0 --set8 49 20 --set8 1E 00 --set8 C3 05 --set8 CE 00 --set8 CF 02 --set8 18 00 --set8 19 03 --set8 0F 30
 * @sweep FFFC22 0 0 --set8 49 20 --set8 1E 00 --set8 C3 05 --set8 CE 00 --set8 CF 03 --set8 18 00 --set8 19 03 --set8 0F 30
 * @sweep FFFC22 0 0 --set8 49 A4 --set8 1E 00 --set8 C3 16 --set8 CE 00 --set8 CF 00
 * @sweep FFFC22 0 0 --set8 49 A0 --set8 1E 01 --set8 C3 16 --set8 CE 00 --set8 CF 01
 * @mutant s/    if (sor2_hit_reaction(self)) return;//
 * @mutant s/OBJ_ANIM_END) \& 0x01u) != 0u/OBJ_ANIM_END) \& 0x02u) != 0u/
 * @mutant s/if (count != 0u) {/if (true) {/
 * @mutant s/if (count == 1u) {/if (count == 2u) {/
 * @mutant s/            a3 = sor2_r32(self + OBJ_HELD);//
 * @mutant s/OBJ_FLAGS_48) | 0x80u/OBJ_FLAGS_48) | 0x40u/
 * @mutant s/? 1u : 2u/? 2u : 1u/
 * @mutant s/t.dirs : 0x0Fu/t.dirs : 0x0Eu/
 * @mutant s/OBJ_FLAGS_DE) | 0x01u/OBJ_FLAGS_DE) | 0x02u/
 * @mutant s/(sor2_r8(self + OBJ_FLAGS_49) \& ~0x80u)/(sor2_r8(self + OBJ_FLAGS_49) \& ~0x40u)/
 * @mutant s/        sor2_w8(a3 + OBJ_FLAGS_49, (uint8_t)(sor2_r8(a3 + OBJ_FLAGS_49) \& ~0x80u));//
 * @mutant s/SCAN_LEFT_A3 = 0xFFFFFA00u/SCAN_LEFT_A3 = 0xFFFFFA80u/
 * @mutant /case 1u:/,/break;/s/== 3u/== 2u/
 * @mutant /case 1u:/,/break;/s/\& ~0x01u/\& ~0x02u/
 * @mutant /case 1u:/,/break;/s/OBJ_CE, 3u/OBJ_CE, 2u/
 * @mutant /case 2u:/,/break;/s/== 3u/== 2u/
 * @mutant /case 2u:/,/break;/s/| 0x01u/| 0x02u/
 * @mutant /case 2u:/,/break;/s/OBJ_CE, 3u/OBJ_CE, 1u/
 * @mutant s/    case 2u:/    case 2u: case 3u:/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_grab_holding(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x013244u, call, "sor2_kind38_grab_holding", 2u)
