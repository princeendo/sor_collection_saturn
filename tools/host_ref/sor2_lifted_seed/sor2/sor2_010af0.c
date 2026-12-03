/*
 * $010AF0: run the six objects at $FFF700 ($80 apart) for one frame
 * (task 10, EXP-0050 batch 4).
 *
 * For each object (A2), with the loop counter D0 (a long) saved on the
 * stack:
 *  - D0 = (+$0C & $FFFE) * 2 selects a handler table: the long at
 *    $010ADA + D0.W (A0), for D0.W of $78 or more;
 *  - when +$00 & $0FFE is nonzero, the handler is the long at
 *    A0 + 2 * that - 4, called with JSR (A0): natively when it is a native
 *    routine, inside the call when it is proven never to wait (WAITLESS,
 *    EXP-0093); else, called from the hook or translated code, the rest of
 *    the routine is handed off at that JSR at $010B1E (EXP-0060, nat_rest),
 *    so the handler runs as ordinary 68000 code that can wait for a frame
 *    (inside the call from C: nat_jsr);
 *  - then $010F0C moves the object by its speed (its native routine, as C).
 * Handlers may change any register; the loop goes on from A2 and the saved
 * counter as the original does.
 *
 * Never ran on the route: D0.W below $78 (tables near $00DE00 instead,
 * $010B24). The routine also leaves to the 68000 code an object whose
 * tables are not in the cartridge or work RAM (the original would read
 * whatever is there). Seen at entry for all six, it hands itself back
 * (nat_decline); met later (a handler changed a later object), the rest
 * runs as 68000 code from $010AF8, after that object's counter push
 * (nat_rest), with the stack as the original has it there.
 *
 * Stack: the original's frame below its return address slot (A7 - 4 at
 * the hook): the counter long at A7 - 8 while an object runs, so 68000
 * handlers run at the original's depth.
 *
 * Registers left as the original leaves them: A2 = $FFFFFA00 unless a
 * handler moved it, D0 = the first object's saved counter with its low
 * word $FFFF ($0000FFFF unless a handler changed the slot), A0 the last
 * table or handler address, the rest as the last callee left them.
 *
 * Condition codes: from MOVE.L (A7)+,D0 of the last object (Z set for a
 * zero counter, N V C clear), X from $010F0C.
 *
 * Cycles: the original's instruction times summed per path, callees
 * included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00010AF0u,
    AFTER_PUSH = 0x00010AF8u, /* the loop body after MOVE.L D0,-(A7) */
    CALL_HANDLER = 0x00010B1Eu, /* JSR (A0) */
    TABLES = 0x00010ADAu,     /* MOVEA.L $CE(PC,D0.W),A0 at $010B0A */
    GROUP = 0xFFFFF700u,
    STRIDE = 0x80u,
    LOW_SETS = 0x78u,         /* below: the path at $010B24 (never ran) */
};

/*
 * EXP-0093: handlers that can never wait for a frame, run inside this call
 * even from the hook or translated code. Every long in the handler tables
 * ($010ADA + D0.W for D0.W of $78 or more, tables of at least two plausible
 * entries) was checked with tools/host_ref/m68k/frame_wait_reach.py (+$CE jump
 * tables resolved as in $00DD8A's list): these 21 reach no frame wait
 * and jump nowhere unknown. The others found are not handlers (their
 * "tables" are code). Sorted.
 */
static const uint32_t WAITLESS[] = {
    0x003100u, 0x005000u, 0x005200u, 0x005300u, 0x005400u, 0x00F000u,
    0x010C06u, 0x010C08u, 0x010C28u, 0x010D0Cu, 0x010DB8u, 0x010DFEu,
    0x010E2Eu, 0x010E7Eu, 0x011BECu, 0x011C62u, 0x011C7Au, 0x011CA6u,
    0x011CF8u, 0x011D86u, 0x023C3Cu,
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

/* D0.W after MOVE.W $C(A2),D0; ANDI.L #$FFFE,D0; ADD.W D0,D0. */
static uint16_t set_index(m68k_t *cpu, uint32_t obj) {
    return (uint16_t)((nat_r16(cpu, obj + 0x0Cu) & 0xFFFEu) * 2u);
}

/* Does the object take only the paths written here, reading only the
 * cartridge or work RAM? */
static bool ordinary(m68k_t *cpu, uint32_t obj) {
    const uint16_t set2 = set_index(cpu, obj);
    if (set2 < LOW_SETS) return false;
    const uint32_t table_at = TABLES + nat_sx16(set2);
    const uint16_t state = (uint16_t)(nat_r16(cpu, obj) & 0x0FFEu);
    if (state == 0u) return nat_host(cpu, table_at, 4u) != 0;
    if (nat_host(cpu, table_at, 4u) == 0) return false;
    const uint32_t handler_at = nat_r32(cpu, table_at) + nat_sx16((uint16_t)(state * 2u)) - 4u;
    return nat_host(cpu, handler_at, 4u) != 0;
}

uint32_t sor2_010af0_run_group_f700(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const bool top = nat_top_level(cpu, ENTRY) && !SOR2_FORCE;
    if (!SOR2_FORCE) {
        for (uint32_t obj = GROUP; obj < GROUP + 6u * STRIDE; obj += STRIDE) {
            if (!ordinary(cpu, obj)) return nat_decline(cpu, ENTRY);
        }
    }
    cpu->a[2] = GROUP;
    unsigned ccr = nat_ccr(cpu) & NAT_X;
    uint32_t cycles = 8u + 4u; /* LEA, MOVEQ */
    cpu->d[0] = 5u;            /* MOVEQ #5,D0 */
    cpu->a[7] = sp - 8u; /* return address slot, then the counter */
    for (;;) {
        const uint32_t obj = cpu->a[2];
        nat_w32(cpu, sp - 8u, cpu->d[0]); /* MOVE.L D0,-(A7) */
        ccr = (ccr & NAT_X) | nat_ccr_nz32(cpu->d[0]);
        cycles += 12u;
        if (!ordinary(cpu, obj) || (SOR2_FORCE && (uint16_t)cpu->d[0] == 0u)) {
            nat_set_ccr(cpu, ccr);
            cycles = nat_rest(cpu, top, AFTER_PUSH, sp, cycles);
            return cpu->faulted ? 0u : cycles;
        }
        const uint16_t set = (uint16_t)(nat_r16(cpu, obj + 0x0Cu) & 0xFFFEu);
        const uint16_t set2 = (uint16_t)(set * 2u);
        cpu->a[0] = nat_r32(cpu, TABLES + nat_sx16(set2));
        const uint16_t state = (uint16_t)(nat_r16(cpu, obj) & 0x0FFEu);
        ccr = (nat_ccr_add16(set, set) & NAT_X) | nat_ccr_nz16(state);
        /* MOVE.W, ANDI.L, ADD.W, CMPI.W, BCS, MOVEA.L, MOVE.W, ANDI.W */
        cycles += 12u + 16u + 4u + 8u + 8u + 18u + 12u + 8u;
        if (state == 0u) {
            cpu->d[0] = 0u; /* the ANDI.L cleared the high word, ANDI.W the low */
            cycles += 10u;  /* BEQ */
        } else {
            const uint16_t state2 = (uint16_t)(state * 2u);
            cpu->d[0] = state2;
            cpu->a[0] = nat_r32(cpu, cpu->a[0] + nat_sx16(state2) - 4u);
            ccr = nat_ccr_add16(state, state);
            nat_set_ccr(cpu, ccr);
            cycles += 8u + 4u + 18u; /* BEQ, ADD.W, MOVEA.L */
            if (top && m68k_native_at(cpu, cpu->a[0]) == 0 && !waitless(cpu->a[0] & NAT_ADDR_MASK)) {
                /* Not native: the rest as ordinary 68000 code (EXP-0060). */
                cycles = nat_rest(cpu, top, CALL_HANDLER, sp, cycles);
                return cpu->faulted ? 0u : cycles;
            }
            cycles += 16u; /* JSR (A0) */
            nat_jsr(cpu, cpu->a[0], &cycles);
            if (cpu->faulted) return 0u;
            cycles += 10u; /* BRA */
        }
        cycles += 18u; /* BSR $010F0C, then its body and RTS */
        cycles += sor2_010f0c_move_by_speed(cpu) + 16u;
        ccr = nat_ccr(cpu);
        cpu->d[0] = nat_r32(cpu, sp - 8u); /* MOVE.L (A7)+,D0 */
        ccr = (ccr & NAT_X) | nat_ccr_nz32(cpu->d[0]);
        cpu->a[2] += STRIDE;
        const uint16_t left = (uint16_t)((uint16_t)cpu->d[0] - 1u);
        cpu->d[0] = nat_with_w(cpu->d[0], left);
        cycles += 12u + 8u;
        if (left == 0xFFFFu) {
            cycles += 14u; /* DBF falls through */
            break;
        }
        cycles += 10u;
    }
    nat_set_ccr(cpu, ccr);
    cpu->a[7] = sp;
    return cycles;
}
