/*
 * $00B558: the blinking start prompt for the second player (EXP-0045).
 *
 * Input: A2 the prompt's object. Counts the object's word +$3A up by one
 * and, while bits 4-5 of it are not both clear, writes the text at $00B5C0
 * (the prompt), else the blank text at $00B5D0, so the prompt blinks. The
 * text goes to the VDP name table address made from the object's long +$74
 * plus $007E0000 (written to the VDP control port as a command), through
 * $001AFC (a JMP there; its RTS returns for this routine).
 *
 * When the byte $FFFC6D is nonzero, or bit 7 of D7 is set, the original
 * takes other paths that never ran on the route; the routine then runs on
 * the interpreter (nat_call) from its entry, before anything has changed.
 *
 * Registers left as the original leaves them: D0 = 0, A0 past the text's
 * zero byte, A1 = $C00000.
 *
 * Condition codes: as $001AFC leaves them, with X from the ADDI.L when the
 * text is empty (it never is).
 *
 * Cycles: the original's instruction times summed per path; the time up to
 * each VDP write is passed to the bus first (nat_spend) and the rest
 * returned.
 */
#include "../native.h"
#include "sor2.h"

enum {
    OTHER_MODE = 0xFFFFFC6Du,
    PROMPT_TEXT = 0x0000B5C0u,
    BLANK_TEXT = 0x0000B5D0u,
    VDP_DATA = 0x00C00000u,
    VDP_CONTROL = 0x00C00004u,
    ENTRY = 0x0000B558u,
};

uint32_t sor2_00b558_start_prompt(m68k_t *cpu) {
    if (SOR2_FORCE || nat_r8(cpu, OTHER_MODE) != 0u || (cpu->d[7] & 0x80u) != 0u) {
        const uint32_t cycles = nat_call(cpu, ENTRY);
        return cpu->faulted ? 0u : cycles - 16u; /* the hook charges the RTS */
    }
    const uint32_t obj = cpu->a[2];
    const uint16_t phase = (uint16_t)(nat_r16(cpu, obj + 0x3Au) + 1u);
    nat_w16(cpu, obj + 0x3Au, phase);
    uint32_t cycles = 12u + 10u + 10u + 10u + 8u + 16u + 12u + 8u;
    if ((phase & 0x30u) != 0u) {
        cpu->a[0] = PROMPT_TEXT;
        cycles += 10u;
    } else {
        cpu->a[0] = BLANK_TEXT;
        cycles += 8u + 8u;
    }
    cpu->a[1] = VDP_DATA;
    const uint32_t where = nat_r32(cpu, obj + 0x74u);
    const uint32_t command = where + 0x007E0000u;
    /* ADDI.L sets X (the carry); MOVE.L leaves it */
    nat_set_ccr(cpu, (command < where ? NAT_X : 0u) | nat_ccr_nz32(command));
    nat_spend(cpu, cycles + 12u + 16u + 16u); /* up to the MOVE.L's write */
    nat_w32(cpu, VDP_CONTROL, command);
    return 16u + 12u + sor2_001afc_draw_text(cpu); /* MOVE.L, JMP */
}
