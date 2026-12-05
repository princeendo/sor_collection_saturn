/*
 * $023564 sor2_story_vblank: no register inputs; its caller (the VBlank
 * handler, JSR (A1) at $00054A) reads no register. Work RAM, the port
 * writes and the Z80 bus writes and reads, in order, are compared.
 *
 * @every 18
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FF913E 03 --set8 FF913F 41
 * @sweep FFFC22 0 0 --set8 FF9151 02 --set8 FF9158 00 --set8 FF9159 06 --set8 FF9162 00 --set8 FF9163 00 --set8 FF9164 A5 --set8 FF9165 E2 --set8 FF9160 00 --set8 FF9161 0E --set8 FF915E 00 --set8 FF915F 42 --set8 FF915C 00 --set8 FF915D 01
 * @sweep FFFC22 0 0 --set8 FF9151 01 --set8 FF9158 00 --set8 FF9159 00 --set8 FF9162 00 --set8 FF9163 00 --set8 FF9164 A5 --set8 FF9165 E2 --set8 FF9160 00 --set8 FF9161 0E --set8 FF915E 00 --set8 FF915F 42 --set8 FF915C 00 --set8 FF915D 01
 * @sweep FFFC22 0 0 --set8 FFFC40 FF --set8 FFFC41 FF
 * @sweep FFFC1A 1 1 --set8 FFFC55 FF --poke FFFC22 2 --poke FFFC1E 3 --poke FFFC26 4
 * @sweep FFFC22 0 0 --set8 FFFC16 02 --set8 FF910C 00 --set8 FF9102 00 --set8 FF9103 00
 * @sweep FFFC22 0 0 --set8 FFFC16 01 --set8 FF910C 00 --set8 FF9102 00 --set8 FF9103 01
 * @sweep FFFC22 0 0 --set8 FFFC16 00 --set8 FF910C 00 --set8 FF9102 00 --set8 FF9103 00
 * @mutant s/if ((t \& 0x80u) != 0u) {/if ((t \& 0x40u) != 0u) {/
 * @mutant s/if (level >= FADE_LEVELS) sor2_w8/if (level >= 7u) sor2_w8/
 * @mutant s/mode = (uint16_t)(mode + SCROLL_MODE_LINES);//
 * @mutant s/if (t >= 2u) return;/if (t >= 3u) return;/
 * @mutant s/0x94009302u, 0x96F595D8u/0x94009301u, 0x96F595D8u/
 * @mutant s/if (sor2_r8(FADE_MODE) == 1u) {/if (sor2_r8(FADE_MODE) == 2u) {/
 * @mutant s/i < 3u; i++, entry += 2u)/i < 2u; i++, entry += 2u)/
 * @mutant s/sor2_vdp_data(sor2_r16(HSCROLL_B));/sor2_vdp_data(sor2_r16(HSCROLL_A));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_vblank();
    return true;
}

SOR2_PARITY_ENTRY(0x023564u, call, "sor2_story_vblank", 0u)
