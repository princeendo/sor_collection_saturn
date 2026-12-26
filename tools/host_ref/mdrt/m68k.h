#ifndef MDRT_M68K_H
#define MDRT_M68K_H

#include <stdbool.h>
#include <stdint.h>

typedef uint8_t (*m68k_read8_fn)(void *ctx, uint32_t addr);
typedef uint16_t (*m68k_read16_fn)(void *ctx, uint32_t addr);
typedef uint32_t (*m68k_read32_fn)(void *ctx, uint32_t addr);
typedef void (*m68k_write8_fn)(void *ctx, uint32_t addr, uint8_t val);
typedef void (*m68k_write16_fn)(void *ctx, uint32_t addr, uint16_t val);
typedef void (*m68k_write32_fn)(void *ctx, uint32_t addr, uint32_t val);
/*
 * Optional short path for a 16-bit MMIO write from translated code. `now` is
 * the low 32 bits of the absolute cycle at which the instruction started.
 * Returns true when it did the whole write and nothing else changed: no
 * wait state, halt, interrupt request or slice break. Otherwise it must
 * leave everything untouched and the caller uses write16 (EXP-0025).
 */
typedef bool (*m68k_quick_write16_fn)(void *ctx, uint32_t addr, uint16_t val, uint32_t now);
typedef void (*m68k_irq_ack_fn)(void *ctx, uint8_t level);
/* Extra cycles beyond 44 for an interrupt acknowledged at absolute cycle `at`. */
typedef uint32_t (*m68k_irq_wait_fn)(void *ctx, uint64_t at);

typedef struct {
    m68k_read8_fn read8;
    m68k_read16_fn read16;
    m68k_read32_fn read32;
    m68k_write8_fn write8;
    m68k_write16_fn write16;
    m68k_write32_fn write32;
    m68k_irq_ack_fn irq_ack;
    m68k_irq_wait_fn irq_wait;
    m68k_quick_write16_fn quick_write16;
    void *bus_ctx;
    const uint8_t *fast_rom;
    uint32_t fast_rom_size;
    uint8_t *fast_wram;
    /* Optional direct device paths for translated Mega Drive code. */
    struct md_system_t *fast_md;
} m68k_bus_t;

/*
 * Timing modes (EXP-0035). Exact charges the Mega Drive bus refresh at its
 * deadlines. Bulk and transfer are relaxed modes: refresh_period is 0 and
 * the refresh is charged in bulk instead, 2 cycles per M68K_BULK_PERIOD
 * cycles of instruction time (see m68k_bulk_settle). A bulk run ends at the
 * first instruction boundary where the settled time reaches its target. A
 * transfer run ends at the first test point at or after that boundary, and
 * a bus request to end the run (run_break) or to sample interrupts
 * (irq_event), or an unmasked interrupt without irq_on_run_only, also waits
 * for a test point: the boundary after an instruction for which
 * m68k_is_test_point is true, or after an interrupt is taken, or before an
 * instruction listed by m68k_set_test_points. A stopped CPU
 * and a fault end a run at once. Set the mode once, after init and before
 * the first run. The Mega Drive bus model also leaves out the VDP write
 * FIFO's slot timing in the relaxed modes (md_bus.c, EXP-0050).
 */
typedef enum { M68K_TIMING_EXACT = 0, M68K_TIMING_BULK = 1, M68K_TIMING_TRANSFER = 2 } m68k_timing_t;
/*
 * The CPU's timing mode. A build that defines MDRT_TIMING (the Saturn port,
 * which runs only the mode its translated code was made for) folds it to that
 * constant, so the other modes' code compiles away; other builds read the
 * field m68k_set_timing sets (EXP-0035).
 */
#ifdef MDRT_TIMING
#define M68K_TIMING_OF(cpu) ((m68k_timing_t)(MDRT_TIMING))
#else
#define M68K_TIMING_OF(cpu) ((m68k_timing_t)(cpu)->timing)
#endif
enum { M68K_BULK_PERIOD = 128 }; /* instruction cycles per 2-cycle delay; Task 5 may retune */

typedef struct m68k_s m68k_t;
typedef uint32_t (*m68k_aot_run_fn)(m68k_t *cpu, uint32_t max_cycles);

/*
 * Native routines (EXP-0043, the native rewrite). A native routine replaces
 * the 68000 routine at `pc`: it reads its arguments from the registers in
 * `cpu`, works on the game's memory, leaves D0-D7 and A0-A6 exactly as the
 * original does on every path, and returns the emulated cycles to charge
 * for the routine body (without the call and the RTS). It also leaves the
 * condition codes as the original does: tools/host_ref/m68k/ccr_use.py could not
 * show that every caller writes them before reading them.
 *
 * When the interpreter executes a BSR or JSR whose target is in the table,
 * it does not push a return address or branch: it calls the routine and
 * continues at the instruction after the call, charging the call
 * instruction's cycles, the routine's cycles and an RTS (16). A routine
 * called this way may instead hand itself back before it changes anything
 * (native_declined, task 7): the interpreter then makes the call as the
 * 68000 does (push, branch) and charges the call instruction only. Or it
 * may hand the rest of itself to the 68000 code part way (native_handoff_pc,
 * EXP-0060): the interpreter then writes the return address into the slot
 * below A7 at the call and continues at that point, charging the call and
 * the routine's time so far (no RTS: the 68000 code runs it). In exact
 * timing the bus refreshes due inside the routine body are charged as well
 * (2 cycles each, as if each fell on an instruction start), each before the
 * first device access after it (nat_spend) or after the routine (EXP-0063;
 * m68k_native_refresh). The original takes each at the first instruction
 * start at or after its deadline and counts the next deadline from there,
 * so the native routine's refreshes can come a few cycles early and its
 * time differ from the original's by a few delays. Entries reached
 * any other way (JMP, a branch, falling through, an RTS) run on the
 * interpreter as before. Translated code does not consult the table: code
 * generated with the translator's --natives calls the routines of its list
 * directly at static BSR/JSR targets, the same way (m68k_aot.h, EXP-0047).
 *
 * Interrupts. The call is one step: no interrupt is taken inside a native
 * routine, so one that falls due there is taken after it, up to the
 * routine's whole time late. Interrupts that are raised and dropped again
 * inside that time (several horizontal interrupts in a long routine) fold
 * into one acknowledge or are lost. Native routines are not handled while
 * line interrupts are enabled; the second game keeps them off on the
 * measured route (VDP register 0 = $04 after the first 17 instructions,
 * $00 before: IE1 clear throughout, EXP-0042 and EXP-0043).
 */
typedef uint32_t (*m68k_native_fn)(m68k_t *cpu);
typedef struct {
    uint32_t pc;
    m68k_native_fn fn;
} m68k_native_entry_t;
/*
 * A resume point of a native routine (EXP-0100): translated code reaching
 * the block at `pc` (inside the 68000 routine at `entry`) first calls fn,
 * which may run the rest of the routine natively (aot_native_resume in
 * m68k_aot.h). The translator reads these from the native list
 * (tools.host_ref.m68k.native_list); the interpreter runs the 68000 code there.
 */
typedef struct {
    uint32_t pc;
    m68k_native_fn fn;
    uint32_t entry;
} m68k_native_resume_t;

struct m68k_s {
    uint32_t d[8];
    uint32_t a[8];
    uint32_t pc;
    uint32_t usp;
    uint32_t ssp;
    uint16_t sr;
    uint8_t irq_level;
    bool stopped;
    bool faulted;
    uint16_t fault_opcode;
    uint32_t fault_pc;
    uint64_t cycles;
    uint64_t instructions;
    /*
     * Mega Drive bus refresh: when an instruction starts at or after
     * refresh_at, it is delayed 2 cycles and refresh_at moves to
     * refresh_period cycles later. A zero period disables the delay.
     */
    uint32_t refresh_period;
    uint64_t refresh_at;
    /*
     * Bus timing hooks. The current time is cycles + io_cycles: io_cycles
     * holds time not yet folded into cycles (inside an AOT block). Bus code
     * may move the time forward with m68k_halt_until (a DMA halt). Halts can
     * end between cycles; subcycle_units sub-cycles make one cycle and the
     * refresh deadline keeps its sub-cycle position (see m68k_refresh_shift).
     */
    uint32_t io_cycles;
    bool io_in_block;
    /*
     * Results of a translated-code memory access that left the inline work
     * RAM path (EXP-0025): the block's elapsed cycles after the access, and
     * whether the block must end before its next instruction.
     */
    bool aot_brk;
    uint32_t aot_cyc;
    uint32_t io_refresh_shift;
    uint32_t subcycle_units;
    uint32_t refresh_slack;
    uint64_t refresh_adjusted_at;
    /*
     * Interrupt sampling. By default an unmasked interrupt is taken before
     * any instruction. With irq_on_run_only, it is taken only when m68k_run
     * starts, after an instruction writes SR, or after a request from bus
     * code (m68k_irq_check_now, m68k_set_irq_delayed), as the reference
     * emulator does (EXP-0019).
     */
    bool irq_on_run_only;
    /* Bus requests: end the current m68k_run after this instruction (in
     * transfer mode, at the next test point), and skip the interrupt sample
     * at the start of the next run (EXP-0023). */
    bool run_break;
    bool skip_entry_sample;
    uint8_t irq_event;
    uint8_t irq_delay_level;
    bool irq_in_delay;
    bool io_long_move;
    uint64_t irq_event_at;
    m68k_bus_t bus;
    m68k_aot_run_fn aot_run;
    /*
     * Fields added since EXP-0034 (timing modes and diagnostics, EXP-0035)
     * come after the earlier ones, which keep their offsets: the SH-2 reaches
     * small offsets with shorter code, in translated code above all.
     */
    /* The part of io_cycles the interpreter's current instruction spent halted. */
    uint32_t io_halt_cycles;
    /* Bulk timing: the time translated code's last bus access ended (m68k_aot.h). */
    uint64_t aot_bulk_at;
    /*
     * Timing mode (m68k_timing_t). In a relaxed mode, bulk_base is the time
     * up to which the delay is settled (halted and stopped time move it
     * forward) and bulk_carry the instruction cycles not yet charged.
     * delay_cycles_total counts the refresh delays the interpreter charges
     * in any mode, insn_cycles_total the cycles of the instructions it runs
     * or skips as idle and of the interrupts it takes, without halted or
     * stopped time. Translated code updates neither, except that its bulk
     * settles (m68k_bulk_settle) add to delay_cycles_total. In a relaxed mode,
     * delay_cycles_total is 2 * floor(insn_cycles_total / M68K_BULK_PERIOD)
     * at every settle when no translated code runs.
     */
    uint8_t timing;
    uint64_t bulk_base;
    uint32_t bulk_carry;
    uint64_t delay_cycles_total;
    uint64_t insn_cycles_total;
    /*
     * Transfer mode: true while the CPU is not at a test point. Kept by the
     * interpreter and set by translated code when it leaves a block.
     */
    bool between_test_points;
    /*
     * Transfer mode: static test points (m68k_set_test_points), ascending
     * 68000 addresses, or NULL. Kept by m68k_reset.
     */
    const uint32_t *test_points;
    uint32_t test_point_count;
    /*
     * Transfer mode, interpreter only: the most cycles a run went on running
     * past the first instruction boundary at or after its target (where a
     * bulk run would end): instruction cycles, with their wait states and
     * interrupt acknowledges, and the bulk delay settled on them, as counted
     * in insn_cycles_total and delay_cycles_total. Halted and stopped time
     * do not count. Translated code hides the boundaries inside it.
     */
    uint32_t lateness_max;
    /*
     * Transfer mode: instructions the interpreter stepped to hold at a test
     * point after translated code had run in the same m68k_run call. Counts
     * only in a build with translated code.
     */
    uint64_t held_insns_total;
    /*
     * Transfer mode: interrupt requests from bus code (m68k_irq_check_now,
     * m68k_set_irq_delayed) that waited for a test point and took no
     * interrupt there, although honouring them after their own instruction
     * would have taken one. A check samples the level and mask of its
     * request; a delayed request samples its level after one more
     * instruction, against the mask that instruction leaves (only a test
     * point, where the request is then served, can change the mask).
     * For the pending request: whether one was noted, the instructions run
     * before the one that raised it, and its verdict against the mask of
     * that time.
     */
    uint64_t irq_deferred_lost_total;
    uint64_t irq_request_insns;
    bool irq_request_noted;
    bool irq_would_take;
    /*
     * Transfer timing: instructions translated code has run in the current
     * region call before the one making an out-of-line bus access. Set on
     * those paths only, so bus requests know their instruction; 0 elsewhere.
     * Translated code keeps it only when built with MDRT_IRQ_LOST (host
     * builds; m68k_aot.h); without it, irq_deferred_lost_total misjudges
     * requests raised in translated code and may be incomplete.
     */
    uint32_t aot_insn_index;
    /* Idle-loop fast-forwards the interpreter has taken (not in trace builds). */
    uint64_t idle_skips_total;
    /*
     * Native routines (m68k_set_natives), ascending by pc, or NULL. Kept by
     * m68k_reset. native_calls_total counts the calls the interpreter made.
     */
    const m68k_native_entry_t *natives;
    uint32_t native_count;
    uint64_t native_calls_total;
    /*
     * Native routines handing themselves back (task 7, nat_decline in
     * native.h): the entry the interpreter's hook is calling now, 0 at any
     * other time (translated code's direct calls, nat_jsr, C calls, and
     * once 68000 code has run inside the routine); set by a routine that
     * hands itself back before changing anything; and how many did.
     */
    uint32_t native_decline_pc;
    bool native_declined;
    uint64_t native_declines_total;
    /*
     * A routine the hook or translated code is calling (nat_top_level in
     * native.h, read at its entry) may hand the rest of itself to the 68000
     * code part way (EXP-0060, nat_rest): it leaves the registers, SR, A7
     * and the stack below its return address slot as the original has them
     * at native_handoff_pc, sets that and returns its time so far. The
     * caller writes the return address into the slot (A7 at the call - 4)
     * and continues there as 68000 code, which can take interrupts and wait
     * for a frame. 0: none. Counted in native_handoffs_total.
     */
    uint32_t native_handoff_pc;
    uint64_t native_handoffs_total;
    /*
     * Diagnostics (EXP-0062): the entry of the native routine the hook or
     * translated code is running now (0: none), and at a fault, the one
     * whose call the fault happened in (0: none), so a fault report can
     * name it.
     */
    uint32_t native_active;
    uint32_t fault_native;
    /*
     * Instructions 68000 code run from native routines (m68k_call,
     * m68k_resume) ran on the interpreter and as translated code, each
     * counted once however the calls nest (task 7, a diagnostic).
     */
    uint64_t call_interp_insns_total;
    uint64_t call_aot_insns_total;
    /*
     * Exact timing, native routines (EXP-0063): halts so far
     * (m68k_halt_until), and the count a native routine's refresh accounting
     * last saw (m68k_native_refresh).
     */
    uint32_t halts_total;
    uint32_t native_halts_seen;
    /*
     * EXP-0076: the translated code found no block at the PC (set by
     * m68k_aot_run when its lookup fails; the run loop clears it first), and
     * the last two PCs where it did, as PC | 1 (0: none), for aot_miss_fn.
     * Translation is fixed, so the run loop skips the call there.
     */
    bool aot_missed;
    uint8_t aot_miss_next;
    uint32_t aot_miss_pc[2];
    m68k_aot_run_fn aot_miss_fn;
    /*
     * EXP-0100: the absolute cycle the current m68k_run runs to (where the
     * caller raises its next interrupt or event), and the call instruction's
     * own time while a native routine runs (its body starts that much later
     * than cycles). A long native routine stops before the run's end and
     * hands the rest to the 68000 code (nat_body_budget in native.h), so an
     * interrupt there is taken where the original takes it.
     */
    uint64_t run_end;
    uint32_t native_call_cyc;
};

void m68k_init(m68k_t *cpu, const m68k_bus_t *bus);
void m68k_reset(m68k_t *cpu);
void m68k_set_irq(m68k_t *cpu, uint8_t level);
void m68k_set_aot(m68k_t *cpu, m68k_aot_run_fn fn);
uint32_t m68k_step(m68k_t *cpu);
uint32_t m68k_run(m68k_t *cpu, uint32_t target_cycles);
/*
 * True when the CPU is in a work RAM poll loop, `TST.x abs; BNE` back to
 * the TST, at either instruction: the shape of a game's frame wait (Streets
 * of Rage 2's `$001A4E`/`$001A6C`) that the idle skip recognises (M2.2a's
 * parity reference that does not lag).
 */
bool m68k_at_idle_poll(const m68k_t *cpu);
/* True in such a loop when the value it reads in work RAM already ends it. */
bool m68k_idle_poll_done(const m68k_t *cpu);

/*
 * Select the timing mode; a relaxed mode also sets refresh_period to 0. In a
 * build that defines MDRT_TIMING, any other mode faults the CPU instead.
 */
void m68k_set_timing(m68k_t *cpu, m68k_timing_t mode);
/*
 * Charge the delay owed for instruction cycles run up to absolute cycle
 * `now`; returns it. The caller adds the result to its time.
 */
uint32_t m68k_bulk_settle(m68k_t *cpu, uint64_t now);
/*
 * Instruction-cycle budget for a settled CPU that must reach `remaining`
 * cycles of settled time: the least n with
 * n + 2 * floor((n + bulk_carry) / M68K_BULK_PERIOD) >= remaining.
 * Code that runs to this budget, then settles, ends on the same instruction
 * boundary as the interpreter.
 */
uint32_t m68k_bulk_budget(const m68k_t *cpu, uint32_t remaining);
/* True when the budget is tested after this opcode in transfer mode. */
bool m68k_is_test_point(uint16_t op);
/*
 * Static test points for transfer mode (EXP-0035): `points` holds `count`
 * ascending 68000 addresses (tools/host_ref/m68k/test_points.py) and must outlive the
 * CPU. The boundary before the instruction at a listed address is a test
 * point: a run past its target ends there, and a bus request waiting for a
 * test point is served there. The interpreter looks the PC up only while it
 * holds for a test point. Exact and bulk modes ignore the table. NULL or a
 * zero count: none.
 */
void m68k_set_test_points(m68k_t *cpu, const uint32_t *points, uint32_t count);
/*
 * Install native routines: `table` holds `count` entries sorted by ascending
 * pc (24-bit addresses) and must outlive the CPU. NULL or a zero count
 * removes them. With none installed, behaviour and timing are unchanged.
 */
void m68k_set_natives(m68k_t *cpu, const m68k_native_entry_t *table, uint32_t count);
/* The native routine for a 68000 entry address, or NULL. */
m68k_native_fn m68k_native_at(const m68k_t *cpu, uint32_t pc);

/*
 * Run a 68000 subroutine from a native routine (EXP-0045, task 7): push
 * M68K_CALL_SENTINEL as the return address, run from `entry` until the
 * code returns to the sentinel with A7 back at its value before the push,
 * then put PC back. Registers, SR and memory are as the subroutine left
 * them; the sentinel stays in the dead stack below A7. A BSR or JSR inside
 * it to a native routine runs that routine through the hook (or translated
 * code's direct call), as anywhere else.
 *
 * Execution. With a translated runner installed (aot_run), the code runs as
 * m68k_run runs it: translated blocks where they exist, the interpreter
 * one instruction at a time elsewhere. Without one, on the interpreter.
 *
 * Time moves only forward. Bus time the native routine has added so far
 * (io_cycles: wait states, halts) is folded into cycles first (nat_spend's
 * time is there already), then the subroutine runs from that present, and
 * the CPU's time stays where it ended: the next bus access, call or
 * nat_spend of the native routine sees a later time. So the native routine
 * must not count the subroutine's time again (native.h's nat_call passes
 * the routine's own time first and counts nothing after). A step that
 * makes a native call therefore returns less than the time it took
 * (m68k_step's value is only tested against zero). Returns the cycles the subroutine took, its RTS
 * included and the push not, for information. In exact timing the bus
 * refresh is charged inside as m68k_run charges it, at the instruction
 * starts (EXP-0063; before, it was off there and the containing native
 * call charged it as if each fell on an instruction start). Instruction cycles the interpreter runs count in
 * insn_cycles_total, halted time does not, and relaxed timing settles its
 * delay before each translated run, as m68k_run does, so the totals the
 * relaxed modes keep stay consistent (delay_cycles_total,
 * insn_cycles_total, bulk_base).
 *
 * Interrupts. None is taken inside the call, as for the rest of a native
 * routine: a request raised by bus code in it stays pending and is served
 * after the native call (translated code stops at such a request, and the
 * interpreter runs the rest of the call).
 *
 * Not returning (task 7). Code that waits for an interrupt (a STOP, or a
 * loop on a flag an interrupt handler sets) cannot return here, and code
 * that unwinds the native routine's frame (drops its return address and
 * returns further up) cannot go back into the native routine's C code. The
 * call stops and leaves the CPU faulted (fault_pc where it stopped,
 * fault_opcode 0, or the opcode if the interpreter faulted on one) as soon
 * as it sees it: on STOP, when A7 rises above the return address slot
 * before the return (checked between instructions on the interpreter and
 * between translated runs), when it reaches the sentinel with A7 elsewhere,
 * or after M68K_CALL_MAX_INSNS instructions. A native routine checks
 * cpu->faulted after the call and returns at once. To avoid this, a native
 * routine hands itself back to the 68000 code before it changes anything
 * when it can see at its entry that it would take a path it leaves to the
 * 68000 code (native.h's nat_decline), so that code runs with a real
 * return address and interrupts.
 */
#define M68K_CALL_SENTINEL 0x00FFFFFFu /* odd: no 68000 code returns there */
#define M68K_CALL_MAX_INSNS 1000000u
uint32_t m68k_call(m68k_t *cpu, uint32_t entry);
/*
 * The rest of a native routine as 68000 code (EXP-0045), for a path its C
 * code does not cover that starts where the routine's own data is on the
 * stack. `ret_sp` is A7 at the native routine's entry (where the hook left
 * it: no return address pushed); the native routine has put A7 and the
 * stack below ret_sp - 4 as the original has them at `pc`. Writes the
 * sentinel into the return address slot at ret_sp - 4 and runs from `pc`
 * until the routine's RTS returns to it with A7 == ret_sp. As m68k_call
 * otherwise. The final RTS is the native routine's own, which the hook
 * charges again: the native routine returns 16 less (modulo 2^32; native.h's
 * nat_tail). Time is never set back, which in a relaxed mode would leave it
 * behind the settled time (bulk_base).
 */
uint32_t m68k_resume(m68k_t *cpu, uint32_t pc, uint32_t ret_sp);

static inline uint64_t m68k_now(const m68k_t *cpu) {
    return cpu->cycles + cpu->io_cycles;
}

/*
 * Exact timing: the bus refresh delays due in a native routine's time
 * (EXP-0063). The interpreter delays an instruction 2 cycles when it starts
 * at or after refresh_at and moves refresh_at to that start plus
 * refresh_period; a native routine knows the original's instruction starts
 * only where it passes time to the bus. So, with the time passed up to now:
 * after a halt (a DMA or FIFO wait) since the last call, the deadlines
 * before the halt's end fold into one delay, as at the first instruction
 * after it; then each deadline at or before now + `ahead` (before it when
 * `at_end`: the next instruction's own check takes that one) is charged as
 * if it fell on an instruction start. Called before each device access
 * (nat_spend) and at the end of the call with the time not yet passed.
 * Does nothing with refresh off (relaxed timing, and inside 68000 code a
 * native routine runs, whose time the containing call charges).
 */
static inline void m68k_native_refresh(m68k_t *cpu, uint32_t ahead, bool at_end) {
    if (cpu->refresh_period == 0u) return;
    uint64_t end = cpu->cycles + cpu->io_cycles;
    if (cpu->halts_total != cpu->native_halts_seen) {
        cpu->native_halts_seen = cpu->halts_total;
        if (cpu->refresh_at <= end) {
            cpu->refresh_at = end + cpu->refresh_period;
            cpu->cycles += 2u;
            cpu->delay_cycles_total += 2u;
            end += 2u;
        }
    }
    end += ahead;
    while (at_end ? cpu->refresh_at < end : cpu->refresh_at <= end) {
        cpu->refresh_at += cpu->refresh_period;
        cpu->cycles += 2u;
        cpu->delay_cycles_total += 2u;
        end += 2u;
    }
}

/*
 * Move the current time forward to new_now. shift is the number of sub-cycles
 * the true end time lies before new_now (0 when it falls on a cycle).
 */
void m68k_halt_until(m68k_t *cpu, uint64_t new_now, uint32_t shift);

/*
 * Bus requests while an instruction runs: take an unmasked interrupt as of
 * now once the instruction ends, or raise `level` after one more instruction
 * (immediately if the current instruction is MOVE.L, whose second write is
 * still pending).
 */
void m68k_irq_check_now(m68k_t *cpu);
void m68k_set_irq_delayed(m68k_t *cpu, uint8_t level);
/* Service a pending request; m68k_run and m68k_step call this. */
void m68k_service_irq_event(m68k_t *cpu);

/* Add bus wait states to the current instruction. */
static inline void m68k_add_wait(m68k_t *cpu, uint32_t cycles) {
    cpu->io_cycles += cycles;
}

#ifdef MDRT_TRACE_HOOK
/* Supplied by a debug driver; called before each interpreted instruction. */
void mdrt_trace_insn(const m68k_t *cpu);
/*
 * Cartridge census hooks (M2.1a), NULL when unused: every interpreted data
 * read and every instruction fetch that the cartridge fast path serves,
 * with the 24-bit address and size in bytes. Translated and native code
 * bypass them.
 */
extern void (*mdrt_trace_rom_read)(const m68k_t *cpu, uint32_t addr, uint32_t size);
extern void (*mdrt_trace_rom_fetch)(uint32_t addr, uint32_t size);
/* A native routine at `entry` is about to run (done = false) or has run to
 * its RTS (done = true; not called when it declined or handed off). */
extern void (*mdrt_trace_native)(const m68k_t *cpu, uint32_t entry, bool done);
#endif
void m68k_refresh_shift(m68k_t *cpu, uint64_t *deadline, uint32_t shift);

#endif
