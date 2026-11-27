/*
 * $001AFC (and its second entry $001AF2): write a text string to the VDP
 * (EXP-0045).
 *
 * $001AFC: input A0 a zero-terminated string of bytes, A1 the port to write
 * (the VDP data port $C00000 on the route). For each byte, writes the byte
 * plus the word at $FFFC12 (the tile base of the font) to (A1) as a word;
 * stops at the zero byte.
 *
 * $001AF2: A1 = $C00000, then the long at A0 (a VDP address command) is
 * written to $C00004 and A0 moves past it, then as $001AFC.
 *
 * $001AFC is also entered by a JMP from $00B558 (the start prompt), which
 * is native too and calls it as a C function; a JMP from elsewhere, or the
 * loop branching back to its head, stays on the interpreter.
 *
 * Writes go through the bus in order, one word per byte, as the original's.
 *
 * Registers left as the original leaves them: A0 past the zero byte,
 * D0 = 0, and for $001AF2 A1 = $C00000.
 *
 * Condition codes: Z set, N V C clear (MOVE.B of the zero byte); X from the
 * last ADD.W (the carry of byte + base), or as on entry for an empty string.
 *
 * Cycles: 50 per byte written and 22 for the zero byte; $001AF2 adds 36.
 * The time up to each VDP write is passed to the bus first (nat_spend), so
 * the VDP sees each write when the original makes it; the rest is returned.
 */
#include "../native.h"
#include "sor2.h"

enum {
    FONT_BASE = 0xFFFFFC12u,
    VDP_DATA = 0x00C00000u,
    VDP_CONTROL = 0x00C00004u,
};

uint32_t sor2_001afc_draw_text(m68k_t *cpu) {
    uint32_t src = cpu->a[0];
    const uint32_t port = cpu->a[1];
    unsigned x = nat_ccr(cpu) & NAT_X;
    uint32_t written = 0u;
    for (;;) {
        const uint8_t c = nat_r8(cpu, src);
        src++;
        if (c == 0u) break;
        const uint16_t base = nat_r16(cpu, FONT_BASE);
        x = ((uint32_t)c + base > 0xFFFFu) ? NAT_X : 0u;
        /* The write starts after MOVEQ, MOVE.B, BEQ, ADD.W (and the last MOVE.W, BRA). */
        nat_spend(cpu, written == 0u ? 4u + 8u + 8u + 12u : 8u + 10u + 4u + 8u + 8u + 12u);
        nat_w16(cpu, port, (uint16_t)(c + base));
        written++;
    }
    cpu->a[0] = src;
    cpu->d[0] = 0u;
    nat_set_ccr(cpu, x | NAT_Z);
    if (written == 0u) return 4u + 8u + 10u;
    /* Spent: 32 + 50 per later byte. Left: the last MOVE.W and BRA, then the zero byte. */
    return 8u + 10u + 4u + 8u + 10u;
}

uint32_t sor2_001af2_draw_text_at(m68k_t *cpu) {
    cpu->a[1] = VDP_DATA;
    const uint32_t command = nat_r32(cpu, cpu->a[0]);
    nat_spend(cpu, 12u); /* LEA; the MOVE.L's write follows */
    nat_w32(cpu, VDP_CONTROL, command);
    cpu->a[0] += 4u;
    return 24u + sor2_001afc_draw_text(cpu);
}
