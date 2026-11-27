/*
 * $00E21A-$00E2FC: the section's object script, the part that waits for the
 * camera (task 11, EXP-0050 batch 5). Called once a frame from $00DE6A
 * with A4 = the script position ($FFFCCA).
 *
 * The script is a list of 18-byte records; byte +1 is the section a record
 * belongs to. For each record from A4: one for a later section than
 * $FFFC44 ends the routine; one for an earlier section is skipped; for the
 * current section the record's X (+$0A) plus the camera $FFFC22 is
 * compared with the screen: below -$20 the record is skipped, above $168
 * the routine ends (it waits), else the record places an object
 * ($00E246: never in the native code; that part, with the rest of the
 * loop, runs as 68000 code from there, nat_tail).
 *
 * Registers left as the original leaves them: A4 = the first record not
 * done, D0.W = the section or the record's screen X.
 *
 * Condition codes: from the last CMP.B (a later section) or CMPI.W #$168
 * (waiting), X from the last ADD.W of a screen X, else as on entry.
 *
 * Cycles: the original's per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    PLACE = 0x0000E246u, /* the record is on screen: places an object */
    SECTION = 0xFFFFFC44u,
    CAMERA_X = 0xFFFFFC22u,
    RECORD = 18u,
};

/* CMP.B a - b: N Z V C, X untouched. */
static unsigned ccr_cmp8(uint8_t a, uint8_t b) {
    const uint8_t r = (uint8_t)(a - b);
    return nat_ccr_nz8(r) | ((((a ^ b) & (a ^ r)) & 0x80u) ? NAT_V : 0u) | (b > a ? NAT_C : 0u);
}

uint32_t sor2_00e21a_place_script(m68k_t *cpu) {
    unsigned x = nat_ccr(cpu) & NAT_X;
    uint32_t cycles = 0u;
    for (;;) {
        const uint32_t rec = cpu->a[4];
        const uint16_t section = nat_r16(cpu, SECTION);
        const uint8_t rec_section = nat_r8(cpu, rec + 1u);
        cpu->d[0] = nat_with_w(cpu->d[0], section);
        unsigned ccr = x | ccr_cmp8((uint8_t)section, rec_section);
        cycles += 12u + 12u; /* MOVE.W, CMP.B */
        if ((uint8_t)section != rec_section) {
            cycles += 8u; /* BEQ not taken */
            if ((uint8_t)section < rec_section) {
                nat_set_ccr(cpu, ccr);
                return cycles + 8u; /* BHI not taken; RTS */
            }
            cycles += 10u; /* BHI */
        } else {
            const uint16_t camera = nat_r16(cpu, CAMERA_X);
            const uint16_t at = nat_r16(cpu, rec + 0x0Au);
            const uint16_t screen_x = (uint16_t)(camera + at);
            cpu->d[0] = nat_with_w(cpu->d[0], screen_x);
            x = nat_ccr_add16(camera, at) & NAT_X;
            cycles += 10u + 12u + 12u + 8u; /* BEQ, MOVE.W, ADD.W, CMPI.W */
            if ((int16_t)screen_x >= -0x20) {
                cycles += 12u + 8u; /* BLT.W not taken, CMPI.W */
                ccr = x | nat_ccr_cmp16(screen_x, 0x168u);
                if ((int16_t)screen_x > 0x168) {
                    nat_set_ccr(cpu, ccr);
                    return cycles + 10u; /* BGT.W; RTS */
                }
                cycles += 12u; /* BGT.W not taken */
                nat_set_ccr(cpu, ccr);
                nat_tail(cpu, PLACE, &cycles);
                return cpu->faulted ? 0u : cycles;
            }
            cycles += 10u; /* BLT.W */
        }
        cpu->a[4] = rec + RECORD;
        cycles += 8u + 10u; /* LEA, BRA */
    }
}
