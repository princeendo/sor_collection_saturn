/*
 * $00049A sor2_vblank_interrupt: the VBlank interrupt (the replay's frame
 * is SR and the return address). No inputs and no caller; work RAM, the
 * version, grant and pad reads and the bus and VDP port writes, in order,
 * are compared, with the sound driver's frame run on the interpreter.
 * The sweeps take the pending-frame skip, the tile and colour flags, the
 * mode table's idle and in-game entries, the sprite and graphics DMAs and
 * the PAL count. The story screens' entry ($023564) has no sweep: from
 * in-game captures its reference does not return (unsupported).
 *
 * @every 272
 * @interrupt
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFFC4B FF
 * @sweep FFFC22 0 0 --set8 FFFC4B 00 --or8 FFEF1E 60 --or8 FFF01E 60
 * @sweep FFFC22 0 0 --set8 FFFC4B 00 --or8 FFF11E 20
 * @sweep FFFC22 0 0 --set8 FFFC4B 00 --or8 FFFC10 03 --set8 FFFC02 80 --set8 FFFC03 00
 * @sweep FFFC22 0 0 --set8 FFFC4B 00 --or8 FFFC10 02 --set8 FFFC02 80 --set8 FFFC03 88
 * @sweep FFFC22 0 0 --set8 FFFC4B 00 --or8 FFFC10 02 --set8 FFFC02 80 --set8 FFFC03 8C
 * @sweep FFFC22 0 0 --set8 FFFC4B 00 --or8 FFFC10 02 --set8 FFFC02 00 --set8 FFFC03 08
 * @sweep FFFC22 0 0 --set8 FFFC4B 00 --or8 FFFC54 01
 * @sweep FFFC22 0 0 --set8 FFFCFF 03
 * @sweep FFFC22 0 0 --set8 FFFCFF 04
 * @mutant s/if (sor2_r8(IN_VBLANK) == 0u) {/if (sor2_r8(IN_VBLANK) != 0u) {/
 * @mutant s/        sor2_w8(IN_VBLANK, 0xFFu);//
 * @mutant s/Z80_BUSREQ, 1u) \& 0x01u/Z80_BUSREQ, 1u) \& 0x02u/
 * @mutant s/MODE2_COPY) | DMA_ENABLE/MODE2_COPY) | 0x0020u/
 * @mutant s/object_tiles(PLAYER1, 0x0080u/object_tiles(PLAYER1, 0x0081u/
 * @mutant s/FLAGS) \& 0x20u) == 0u/FLAGS) \& 0x10u) == 0u/
 * @mutant s/r\[5\] << 16/r[4] << 16/
 * @mutant s/) \* 2u;/) * 1u;/
 * @mutant s/sor2_be16(r + 4)/sor2_be16(r + 2)/
 * @mutant s/FLAGS) \& ~0x20u/FLAGS) \& ~0x00u/
 * @mutant s/(flags \& 0x02u) != 0u \&\& //
 * @mutant s/\& 0x8000u) != 0u) mode_work/\& 0x8000u) == 0u) mode_work/
 * @mutant s/\& 0x7Cu/\& 0x78u/
 * @mutant s/case 0x00093Eu: sor2_vblank_game();/case 0x00093Eu: sor2_vblank_idle();/
 * @mutant s/(uint8_t)(flags \& ~0x02u)/flags/
 * @mutant s/object_tiles(OBJECT3, 0x0082u/object_tiles(OBJECT3, 0x0080u/
 * @mutant s/0x7A000000u/0x78000000u/
 * @mutant s/0x96F69540u/0x96F69541u/
 * @mutant s/            sor2_w32(SPRITES, 0u);//
 * @mutant s/VBLANK_FLAGS) \& ~0x01u/VBLANK_FLAGS) \& ~0x00u/
 * @mutant s/| 0x0080u;/| 0x0040u;/
 * @mutant s/0x96D49580u/0x96D49581u/
 * @mutant s/GFX_PENDING) \& ~0x01u/GFX_PENDING) \& ~0x00u/
 * @mutant s/object_colours(PLAYER1, 0x7F000003u)/object_colours(PLAYER1, 0x7F400003u)/
 * @mutant s/i < 64u/i < 63u/
 * @mutant s/FLAGS) \& ~0x40u/FLAGS) \& ~0x00u/
 * @mutant s/FLAGS) \& 0x40u) == 0u/FLAGS) \& 0x20u) == 0u/
 * @mutant s/FRAME_COUNT) + 1u/FRAME_COUNT) + 2u/
 * @mutant s/1u) \& 0x40u) == 0u/1u) \& 0x80u) == 0u/
 * @mutant s/PAL_COUNT) + 1u/PAL_COUNT) + 2u/
 * @mutant s/< 5u) return;/< 4u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_vblank_interrupt();
    return true;
}

SOR2_PARITY_ENTRY(0x00049Au, call, "sor2_vblank_interrupt", 0u)
