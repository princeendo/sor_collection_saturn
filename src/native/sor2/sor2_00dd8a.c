/*
 * $00DD8A: run the six objects at $FFF100 ($100 apart) for one frame
 * (EXP-0045).
 *
 * When the byte $FFFC4D is nonzero (once on the route) the original clears
 * it and calls $00E526 first; the routine then hands itself back to the
 * 68000 code before anything changes (nat_decline), as it does when an
 * object with a handler would take one of the two paths below that never
 * ran (checked for all six at entry), and when $00DE6A would hand itself
 * back (the section changed while scripts run: the new section's header
 * may wait for the next frame, which 68000 code run inside this call
 * cannot do; EXP-0059 found it in the lounge after Jack, where it stopped
 * the CPU). Otherwise it calls $00DE6A (its
 * native routine, as C), then for each object (A2), with its loop counter D0.W
 * saved on the stack:
 *  - the object's +$0C & $0FFE selects a handler table: the long at
 *    $00DDF0 + 2 * that (A0);
 *  - when its +$00 & $0FFE is nonzero, the handler is the long at
 *    A0 + 2 * that - 4; the word +$A8 counts down toward +$80 when it is
 *    above it, and the handler is called (JSR (A0): natively when it is a
 *    native routine, else as 68000 code: nat_jsr);
 *  - bit 4 of +$DE is cleared; when it was clear, $00EDDC runs (its native
 *    routine, called as C).
 * Handlers may change any register; the loop goes on from A2 and the saved
 * D0 as the original does. A handler that is not native, called from the
 * hook or translated code, is not run inside this call: the rest of the
 * routine is handed off at its JSR (A0) at $00DDE6 (EXP-0060, nat_rest), so
 * the handler and the objects after it run as ordinary 68000 code, which can
 * wait for a frame (the one-frame hit-stop at $00E6A2 and $00E816 stopped
 * the CPU in the boss fight otherwise).
 *
 * Two paths never ran on the route: a nonzero +$50 (counted down first)
 * and +$80 above +$A8 (counted up by 2). Seen at entry, the routine hands
 * itself back; met later (a handler changed a later object), the rest of
 * the routine runs as 68000 code with the stack as the original has it
 * there (nat_rest: handed off, or inside the call when called from C).
 *
 * Stack: as the original's frame below its return address slot (A7 - 4 at
 * the hook): D0.W saved at A7 - 6 while an object runs, so 68000 callees
 * run at the original's depth.
 *
 * Registers left as the original leaves them: A2 = $FFFFF700 unless a
 * handler moved it, D0.W = $FFFF, the rest as the last callee left them.
 *
 * Condition codes: from MOVE.W (A7)+,D0 of the last object (Z set, N V C
 * clear), X as the callees and the arithmetic before left it.
 *
 * Cycles: the original's instruction times summed per path, callees
 * included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x0000DD8Au,
    START_FLAG = 0xFFFFFC4Du,
    SCRIPTS_PAUSED = 0xFFFFFC4Au, /* $00DE6A's tests */
    SECTION = 0xFFFFFC44u,
    LAST_SECTION = 0xFFFFFCCEu,
    HANDLER_SETS = 0x0000DDF0u, /* the long table the 68000 reads PC-relative */
    GROUP = 0xFFFFF100u,
    COUNT_DOWN = 0x0000DDC6u,   /* +$50 nonzero: never ran */
    AFTER_COUNT = 0x0000DDCAu,
    COUNT_UP = 0x0000DDDAu,     /* +$80 above +$A8: never ran */
    CALL_HANDLER = 0x0000DDE6u, /* JSR (A0) */
};

/* The rest as 68000 code from `pc`; `cycles` so far. */
static uint32_t rest_from(m68k_t *cpu, bool top, uint32_t pc, uint32_t sp, uint32_t cycles,
                          unsigned ccr) {
    nat_set_ccr(cpu, ccr);
    cycles = nat_rest(cpu, top, pc, sp, cycles);
    return cpu->faulted ? 0u : cycles;
}

/* Would an object with a handler take a path that never ran? */
static bool never_ran_path(m68k_t *cpu) {
    for (uint32_t obj = GROUP; obj < GROUP + 6u * 0x100u; obj += 0x100u) {
        if ((nat_r16(cpu, obj) & 0x0FFEu) == 0u) continue;
        if (nat_r16(cpu, obj + 0x50u) != 0u ||
            (int16_t)nat_r16(cpu, obj + 0x80u) > (int16_t)nat_r16(cpu, obj + 0xA8u)) {
            return true;
        }
    }
    return false;
}

/* Would $00DE6A hand itself back (scripts running, the section changed)? */
static bool new_section(m68k_t *cpu) {
    return nat_r8(cpu, SCRIPTS_PAUSED) == 0u && nat_r16(cpu, SECTION) != nat_r16(cpu, LAST_SECTION);
}

uint32_t sor2_00dd8a_run_group(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const bool top = nat_top_level(cpu, ENTRY) && !SOR2_FORCE;
    if (nat_r8(cpu, START_FLAG) != 0u || new_section(cpu) ||
        (!SOR2_FORCE && never_ran_path(cpu))) {
        return nat_decline(cpu, ENTRY);
    }
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | NAT_Z); /* TST.B of zero */
    uint32_t cycles = 12u + 10u + 18u;                 /* TST, BEQ, BSR */
    cpu->a[7] = sp - 4u;                               /* the return address slot */
    /* $00DE6A, its time and ours passed to the bus first, in case it runs 68000 code */
    nat_spend(cpu, cycles);
    cycles = sor2_00de6a_run_scripts(cpu) + 16u; /* and its RTS */
    if (cpu->faulted) return 0u;
    cpu->a[2] = GROUP;
    cpu->d[0] = 5u;
    unsigned ccr = nat_ccr(cpu) & NAT_X; /* MOVEQ #5 */
    cycles += 8u + 4u;
    for (;;) {
        const uint32_t obj = cpu->a[2];
        const uint16_t count = nat_dw(cpu, 0u);
        cpu->a[7] -= 2u;
        nat_w16(cpu, cpu->a[7], count);
        const uint16_t set = (uint16_t)(nat_r16(cpu, obj + 0x0Cu) & 0x0FFEu);
        const uint16_t set2 = (uint16_t)(set * 2u);
        cpu->a[0] = nat_r32(cpu, HANDLER_SETS + nat_sx16(set2));
        const uint16_t state = (uint16_t)(nat_r16(cpu, obj) & 0x0FFEu);
        cpu->d[0] = nat_with_w(cpu->d[0], state);
        ccr = (nat_ccr_add16(set, set) & NAT_X) | nat_ccr_nz16(state);
        cycles += 8u + 12u + 8u + 4u + 18u + 12u + 8u;
        if (state == 0u) {
            cycles += 10u; /* BEQ: no handler */
        } else {
            const uint16_t state2 = (uint16_t)(state * 2u);
            cpu->d[0] = nat_with_w(cpu->d[0], state2);
            const uint16_t delay = nat_r16(cpu, obj + 0x50u);
            ccr = (nat_ccr_add16(state, state) & NAT_X) | nat_ccr_nz16(delay);
            cycles += 8u + 4u + 12u;
            if (delay != 0u) {
                return rest_from(cpu, top, COUNT_DOWN, sp, cycles + 8u, ccr);
            }
            if (SOR2_FORCE) {
                return rest_from(cpu, top, AFTER_COUNT, sp, cycles + 10u, ccr);
            }
            cpu->a[0] = nat_r32(cpu, cpu->a[0] + nat_sx16(state2) - 4u);
            const uint16_t target = nat_r16(cpu, obj + 0x80u);
            const uint16_t level = nat_r16(cpu, obj + 0xA8u);
            cpu->d[0] = nat_with_w(cpu->d[0], target);
            ccr = (ccr & NAT_X) | nat_ccr_cmp16(target, level);
            cycles += 10u + 18u + 12u + 12u;
            if (target == level) {
                cycles += 10u;
            } else if ((int16_t)target < (int16_t)level) {
                nat_w16(cpu, obj + 0xA8u, (uint16_t)(level - 1u));
                ccr = nat_ccr_sub16(level, 1u);
                cycles += 8u + 10u + 16u;
            } else {
                return rest_from(cpu, top, COUNT_UP, sp, cycles + 8u + 8u, ccr);
            }
            if (top && m68k_native_at(cpu, cpu->a[0]) == 0) {
                return rest_from(cpu, top, CALL_HANDLER, sp, cycles, ccr);
            }
            nat_set_ccr(cpu, ccr);
            cycles += 16u; /* JSR (A0) */
            nat_jsr(cpu, cpu->a[0], &cycles);
            if (cpu->faulted) return 0u;
            ccr = nat_ccr(cpu);
        }
        const uint32_t self = cpu->a[2];
        const uint8_t flags = nat_r8(cpu, self + 0xDEu);
        nat_w8(cpu, self + 0xDEu, (uint8_t)(flags & ~0x10u));
        cycles += 20u;
        if ((flags & 0x10u) != 0u) {
            ccr &= ~NAT_Z;
            cycles += 10u;
        } else {
            nat_set_ccr(cpu, ccr | NAT_Z);
            /* BEQ, BSR; the time so far to the bus first, in case it hands back */
            nat_spend(cpu, cycles + 8u + 18u);
            cycles = sor2_00eddc_move_in_area(cpu) + 16u; /* and its RTS */
            if (cpu->faulted) return 0u;
            ccr = nat_ccr(cpu);
        }
        const uint16_t saved = nat_r16(cpu, cpu->a[7]);
        cpu->a[7] += 2u;
        ccr = (ccr & NAT_X) | nat_ccr_nz16(saved);
        cpu->a[2] += 0x100u;
        cpu->d[0] = nat_with_w(cpu->d[0], (uint16_t)(saved - 1u));
        cycles += 8u + 8u;
        if (saved == 0u) {
            cycles += 14u;
            break;
        }
        cycles += 10u;
    }
    nat_set_ccr(cpu, ccr);
    cpu->a[7] = sp;
    return cycles;
}
