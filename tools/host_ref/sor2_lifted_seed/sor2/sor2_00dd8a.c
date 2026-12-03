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
 * D0 as the original does. A handler that is not native and may wait for a
 * frame, called from the hook or translated code, is not run inside this
 * call: the rest of the routine is handed off at its JSR (A0) at $00DDE6
 * (EXP-0060, nat_rest), so the handler and the objects after it run as
 * ordinary 68000 code, which can wait for a frame (the one-frame hit-stop at
 * $00E6A2 and $00E816 stopped the CPU in the boss fight otherwise). Since
 * EXP-0092 handlers proven never to wait (WAITLESS), and the two hit
 * handlers when their wait test is false (may_wait), run inside.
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

/*
 * EXP-0092: handlers that can never wait for a frame, run inside this call
 * even from the hook or translated code. Every long in the handler tables
 * ($00DDF0 + 2 * set, sets with at least two plausible entries) was checked
 * with tools/host_ref/m68k/frame_wait_reach.py; these 253 reached no frame wait,
 * no indirect jump and no unresolved jump table. 25 of them jump through
 * a table indexed by the object's +$CE (MOVE.W $CE(A2),D4; ADD.W D4,D4;
 * LEA 6(PC,D4.W),A1; ADDA.W (A1),A1; JMP (A1)): each such table was taken
 * as its self-relative words up to the nearest code they point at, which
 * covers every real entry (EXP-0092, frame_wait_reach.py --table). The rest
 * (some reach the hit-stop's wait $001A5E, some jump other ways) are still
 * handed off. Sorted.
 */
static const uint32_t WAITLESS[] = {
    0x0008F8u, 0x00E63Eu, 0x00E908u, 0x00E964u, 0x00EBB0u, 0x00EC54u,
    0x00EC9Eu, 0x00ED46u, 0x00F03Au, 0x011E0Cu, 0x01201Au, 0x01236Au,
    0x0123EEu, 0x012462u, 0x0124A2u, 0x012560u, 0x0125AAu, 0x0127ECu,
    0x01288Au, 0x0128BEu, 0x0128E6u, 0x0129B0u, 0x0129DAu, 0x012C00u,
    0x013180u, 0x013400u, 0x01342Au, 0x0134CCu, 0x0135BAu, 0x0137A4u,
    0x013826u, 0x0138C0u, 0x0138F6u, 0x013954u, 0x0139AAu, 0x0139D2u,
    0x013AB2u, 0x01409Au, 0x014194u, 0x0141E2u, 0x0142E8u, 0x014336u,
    0x01438Eu, 0x0143B4u, 0x0143DCu, 0x01446Au, 0x014A42u, 0x014AD6u,
    0x014B28u, 0x014C98u, 0x014CF0u, 0x014E16u, 0x015058u, 0x01543Au,
    0x01543Cu, 0x015458u, 0x0154A8u, 0x01562Au, 0x015682u, 0x0156DCu,
    0x01572Eu, 0x0157CAu, 0x015826u, 0x015882u, 0x0158AAu, 0x015950u,
    0x015B04u, 0x015E32u, 0x015E72u, 0x015FA6u, 0x015FEEu, 0x01603Eu,
    0x0160E4u, 0x01622Au, 0x01623Eu, 0x01624Au, 0x0162E0u, 0x016306u,
    0x01639Cu, 0x0165B2u, 0x016958u, 0x0169B0u, 0x0169F2u, 0x016A4Cu,
    0x016A9Cu, 0x016B20u, 0x016BBEu, 0x016DD6u, 0x0170F4u, 0x017132u,
    0x01722Au, 0x0172EAu, 0x0173DCu, 0x01744Au, 0x017470u, 0x0174BAu,
    0x017BACu, 0x017BF2u, 0x017C4Au, 0x017E30u, 0x017E7Cu, 0x017F10u,
    0x017FC4u, 0x018040u, 0x01804Au, 0x018116u, 0x01812Eu, 0x0181A2u,
    0x0181D4u, 0x01823Eu, 0x01830Eu, 0x018364u, 0x0183A4u, 0x0183C6u,
    0x0183D8u, 0x01845Au, 0x01847Au, 0x0184C6u, 0x01851Eu, 0x018752u,
    0x018A54u, 0x018B44u, 0x018B7Cu, 0x018BCEu, 0x018BF4u, 0x018DC2u,
    0x018DF8u, 0x018E74u, 0x018E90u, 0x018E96u, 0x0190D6u, 0x01930Au,
    0x01968Eu, 0x0197F6u, 0x019866u, 0x0198BEu, 0x019924u, 0x01994Au,
    0x019972u, 0x019A2Cu, 0x019CE8u, 0x01A0C6u, 0x01A26Eu, 0x01A314u,
    0x01A376u, 0x01A3FEu, 0x01A420u, 0x01A45Cu, 0x01A4A8u, 0x01A4FAu,
    0x01A5CEu, 0x01A624u, 0x01A65Eu, 0x01A722u, 0x01A77Eu, 0x01A798u,
    0x01A86Eu, 0x01A8CCu, 0x01A904u, 0x01AA0Eu, 0x01AD20u, 0x01BA28u,
    0x01BA82u, 0x01BAD4u, 0x01BBD0u, 0x01BC46u, 0x01BC86u, 0x01BCB6u,
    0x01BCE6u, 0x01BD34u, 0x01BDA6u, 0x01BDBEu, 0x01BE08u, 0x01BF84u,
    0x01BFD6u, 0x01C004u, 0x01C07Au, 0x01C2EAu, 0x01C5CAu, 0x01CB80u,
    0x01CBDAu, 0x01CC2Cu, 0x01CCEEu, 0x01CD88u, 0x01CE98u, 0x01CEE0u,
    0x01CF2Eu, 0x01CFECu, 0x01D004u, 0x01D0E8u, 0x01D206u, 0x01D276u,
    0x01D30Eu, 0x01D436u, 0x01D49Au, 0x01D4C2u, 0x01D5DEu, 0x01D812u,
    0x01DD7Eu, 0x01DDBCu, 0x01DF60u, 0x01E050u, 0x01E08Au, 0x01E100u,
    0x01E230u, 0x01E3F8u, 0x01E476u, 0x01E540u, 0x01E576u, 0x01E59Cu,
    0x01E5C4u, 0x01E6CCu, 0x01E8BCu, 0x01EBC0u, 0x01EC54u, 0x01EC96u,
    0x01ED60u, 0x01EE8Cu, 0x01EEF6u, 0x01EF74u, 0x01EFCAu, 0x01F03Cu,
    0x01F0BEu, 0x01F340u, 0x01F49Cu, 0x01F69Au, 0x01F800u, 0x01FCBCu,
    0x01FCFCu, 0x01FD6Eu, 0x01FDFCu, 0x01FE38u, 0x01FF0Cu, 0x01FF3Cu,
    0x020174u, 0x0201DAu, 0x020258u, 0x0202D8u, 0x02034Eu, 0x0203F4u,
    0x020442u, 0x0204D0u, 0x02051Eu, 0x02063Au, 0x020672u, 0x02076Au,
    0x0207E6u, 0x020822u, 0x020934u, 0x02099Cu, 0x020A7Au, 0x020B16u,
    0x020B94u,
};

static bool waitless(uint32_t handler) {
    unsigned lo = 0u, hi = sizeof WAITLESS / sizeof WAITLESS[0];
    while (lo < hi) {
        const unsigned mid = (lo + hi) / 2u;
        if (WAITLESS[mid] == handler) return true;
        if (WAITLESS[mid] < handler) lo = mid + 1u; else hi = mid;
    }
    return false;
}

/*
 * Could the handler wait for a frame this call? The two hit handlers wait
 * only behind one test each (EXP-0092, frame_wait_reach.py with the wait
 * calls pruned, and from the branch past them, finds no other way): $00E692
 * calls the wait at $00E6A2 when bit 2 of +$DE is set; $00E7E0 calls it at
 * $00E816 when +$0C is $32 or that bit is set. Nothing before the tests
 * changes what they read.
 */
static bool may_wait(m68k_t *cpu, uint32_t handler, uint32_t obj) {
    if (waitless(handler)) return false;
    const bool held = (nat_r8(cpu, obj + 0xDEu) & 0x04u) != 0u;
    if (handler == 0x00E692u) return held;
    if (handler == 0x00E7E0u) return held || nat_r16(cpu, obj + 0x0Cu) == 0x32u;
    return true;
}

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
            if (top && m68k_native_at(cpu, cpu->a[0]) == 0 && may_wait(cpu, cpu->a[0] & NAT_ADDR_MASK, obj)) {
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
