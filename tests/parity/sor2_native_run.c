/*
 * The host whole-game native run of SoR2's lifted slice (M2.2b): the
 * lifted C from the reset ($000208, sor2_reset) through the main loop
 * ($00046A) and every routine they reach, run tick by tick beside the
 * lag-free reference (run_mdrt --lag-free --timing exact, included below
 * with the MDRT_WHOLE_RUN hooks) on the same pad script, and compared
 * after every tick. Host only.
 *
 * Usage: sor2_native_run [--hold-life] [--start-stage N] [--ticks N] [--wram-at TICK FILE]
 *                        [--native-script FILE] [--resync] [--d3-census]
 *                        [--must-run PC]... ROM PACK_DIR SCRIPT OUT_DIR
 *   PACK_DIR  the folder holding CORE_US.PAK and the other packs
 *   --ticks   only the script's first N ticks (default: all of it)
 *   --wram-at the native side's 64 KiB work RAM at that tick's comparison
 *             point, in the format sor2_m22b.py p2-join takes as CANDIDATE
 *   --native-script  the native side's pads from another script (a
 *             failure case: tests/parity/sor2_native_run.sh)
 *   --resync  bisecting: after a differing tick, take the reference's
 *             bytes and go on, to list every differing tick (still a fail)
 *   --must-run PC  (up to 8) the reference must run the instruction at this
 *             USA address, or the run fails: a route that stops reaching
 *             what it is kept for does not pass
 *   --d3-census  list each enemy handler call whose D3.B on the 68000 is
 *             not the one the lifted pass gives (docs/known_unknowns.md)
 * NR_BREAK=PC[,PC...] [NR_BREAK_FRAME=F] and NR_WATCH=OFFSET show the
 * reference's registers at a PC and the instructions that change a work RAM
 * byte. NR_VINT=FIRST,LAST lists the reference's VBlank handler entries and
 * interrupt mask changes in those frames; NR_GFX=1 each stage graphics DMA
 * the handler starts ($0006D4); NR_NO_RULE=1 runs the native logic on
 * every tick, ignoring the lost-tick rule; NR_DRIFT=1 goes on after a differing
 * tick without taking the reference's bytes (all bisecting only: a run
 * with any of the last two set cannot pass). Prints a summary line; exit 0
 * only when no byte differed on any tick (tests/parity/sor2_native_run.sh
 * runs the gate's set).
 *
 * The native side, with no 68000 code but the sound driver:
 *   - sor2_reset() on a host fiber (sor_fiber_host.c); the main loop never
 *     returns. sor2_wait_vblank yields as the Saturn scheduler's does
 *     (src/sor2/saturn/sor2_sat_main.c): once a frame, again while $FFFC10
 *     is set.
 *   - Each frame, as the Saturn scheduler: the frame's pads (from the same
 *     script, through the Saturn I/O shim src/sor2/saturn/sor2_sat_io.c,
 *     six-button protocol on), sor2_vblank_interrupt(), then the logic to
 *     its frame wait. The reference's first frame has no VBlank interrupt
 *     (md_bus.c arms it after the first), so neither does this. The native
 *     frame runs once the reference's step for it is over.
 *   - Device accesses: the Saturn I/O shim; its VDP writes go to the port
 *     decoder (src/sor2/render/sor2_vdp_port.c) with a shadow sink
 *     (tools/host_ref/mdrt/vdp_port_shadow.h), DMA sources through the
 *     Saturn build's sor2_vdp_port_source.c and the packs.
 *   - The sound driver's entries ($040000, $040004, $040008, $04000C) run
 *     the cartridge's 68000 driver on the interpreter over g_wram, as
 *     tests/parity/sor2_boundary.c does; its stack pushes (below $FFFFF0)
 *     are put back after each call, its writes to sound hardware dropped,
 *     and its device reads get the reference driver's answers (drv_read).
 *   - The lost tick (D-107, the AGENTS.md exception): when the native
 *     handler's stage graphics DMA ($0006D4, $FFFC54 bit 0) is long and the
 *     display on (sor2_vblank_tick_lost, a data rule on its word count and
 *     the display bit), the native logic does not run that tick, as the
 *     Saturn scheduler does. The reference lags there: its handler runs past
 *     the next frame's start and returns to the poll with $FFFC10 clear, the
 *     logic not having run. Every tick the rule loses must be a reference
 *     lag tick ($FFFC10 clear at the comparison point) and every lag tick a
 *     lost one; an extra or a missing one fails the run (each listed).
 *   - --hold-life: md_sor2_hold_life on g_wram after each tick's logic, as
 *     run_mdrt applies it after each frame's step.
 *
 * The comparison point of tick T: the logic's frame wait after tick T's
 * VBlank interrupt (the poll at $001A4E or $001A6C), before tick T + 1's
 * VBlank. Tick 0 is the reset's run to its first wait. On the reference
 * that is the start of frame T + 1's step once md_system_finish_logic has
 * run the 68000 to its poll; when the logic fits in its frame it is also
 * where frame T's step ended (run_mdrt --wram-final after T ticks).
 * Compared there:
 *   - work RAM, every byte below the stack floor: the lowest A7 the
 *     reference's 68000 has reached so far (the trace hook watches every
 *     instruction start). The 68000's stack grows down from $FFFFFF (the
 *     reset's A7 is 0); the native side has no 68000 stack, so the bytes
 *     from the floor up are its return addresses, saved registers and dead
 *     pushes. The native side must leave every one of those bytes zero (as
 *     the reset cleared them): a lifted routine that stored data there
 *     would fail the run.
 *   - the VDP: VRAM, CRAM, VSRAM and the 24 registers, the decoder's shadow
 *     against md_vdp (vdp_shadow_diff).
 * The reference must be at one of the two frame waits at every comparison
 * point, and the native side must have made no read outside the packs, no
 * device access the shim does not answer and no call outside the slice.
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

#include <unistd.h>

#include "sor_fiber.h"
#include "sor2_residency.h"
#include "sor2_game.h"
#include "sor2_sat.h"
#include "sor2_snd.h"
#include "vdp_port_shadow.h"

/* --- options and inputs --- */

static bool s_hold_life;
static unsigned s_start_stage; /* --start-stage N: $FFFD0E = N - 1 after tick 1 (M2.3-user) */
static bool s_resync; /* --resync: after a divergence, take the reference's state and go on */
static unsigned long s_resynced;
static bool s_d3_census; /* --d3-census: show the first handlers whose D3 differs */
static uint8_t s_d3_model;
static unsigned long s_d3_calls, s_d3_differ;
static long s_wram_at = -1;
static const char *s_wram_at_path;
static uint8_t *s_rom;
static uint32_t s_rom_size;

/* The script, read again here: the native side takes its own pads. */
static pad_span_t *s_spans;
static size_t s_span_n;
static size_t s_span_i;
static unsigned s_span_used;

/* --- run state --- */

static md_system_t *s_ref;
static uint32_t s_ref_insn_pc; /* the reference 68000's instruction */
static struct { uint32_t us, pc; bool ran; } s_must[8]; /* --must-run: pc as the reference has it */
static size_t s_must_n;
static uint32_t s_floor = 0x10000u; /* work RAM offset: the reference's lowest A7 */
static sor_fiber_t s_fiber;
static vdp_shadow_t s_shadow;
static bool s_failed;
static bool s_residency; /* --residency */
static unsigned long s_ticks;     /* ticks compared */
static unsigned long long s_bytes; /* bytes compared */
static unsigned long s_waits, s_vblanks, s_vblank_vint_off, s_sound_calls;
static unsigned long s_faults, s_outside;
static uint32_t s_fault_addr, s_outside_pc;
static unsigned long s_drv_unanswered;
static unsigned long s_lost_ticks, s_first_lost; /* ticks the lost-tick rule took */
/* --region e: the native side reads a PAL export version byte ($E0, Europe
 * at 50 Hz, M2.3-user) and passes the lock itself; the reference stays an
 * NTSC export console on the lock-passed copy. */
static bool s_pal;
static unsigned long s_pal_v30; /* --region e: ticks compared with V30 set natively */
static unsigned long s_lag_ticks;                /* reference lag ticks */
static unsigned long s_lag_mismatch;             /* ticks where the two disagree */
static uint32_t s_drv_unanswered_addr;

/* The reference's stack floor: every instruction start of its 68000. */
void mdrt_trace_insn(const m68k_t *cpu);

static m68k_t s_drv;      /* the sound driver's 68000 (native side) */
static uint32_t s_drv_low; /* its lowest A7 in the current call */

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    const uint32_t a7 = cpu->a[7] & 0xFFFFFFu;
    if (cpu == &s_drv) {
        if (a7 < s_drv_low) s_drv_low = a7;
        return;
    }
    if (s_ref == NULL || cpu != &s_ref->cpu) return;
    s_ref_insn_pc = cpu->pc & 0xFFFFFFu;
    for (size_t k = 0; k < s_must_n; k++) s_must[k].ran |= s_ref_insn_pc == s_must[k].pc;
    /* Bisecting: NR_BREAK=PC shows the reference's registers and stack
     * there; NR_WATCH=OFFSET each instruction that changes that work RAM
     * byte (shown at the next instruction start). */
    static long brk = -2, watch = -2, brk_frame = -1;
    static long brks[16];
    static unsigned nbrk;
    static uint8_t watched;
    static uint32_t last_pc;
    if (brk == -2) {
        brk = -1;
        for (const char *p = getenv("NR_BREAK"); p != NULL && *p != '\0' && nbrk < 16u;) {
            char *end;
            brks[nbrk++] = strtol(p, &end, 16);
            p = *end == ',' ? end + 1 : end;
        }
        if (getenv("NR_BREAK_FRAME") != NULL) brk_frame = strtol(getenv("NR_BREAK_FRAME"), NULL, 10);
        watch = getenv("NR_WATCH") != NULL ? strtol(getenv("NR_WATCH"), NULL, 16) & 0xFFFF : -1;
        if (watch >= 0) watched = s_ref->wram[watch];
    }
    if (watch >= 0 && s_ref->wram[watch] != watched) {
        printf("ref $FF%04X %02X -> %02X by pc %06X (frame %u)\n", (unsigned)watch, watched,
               s_ref->wram[watch], (unsigned)last_pc, (unsigned)s_ref->frame_count + 1u);
        watched = s_ref->wram[watch];
    }
    last_pc = s_ref_insn_pc;
    for (unsigned k = 0; k < nbrk; k++) {
        if ((long)s_ref_insn_pc != brks[k] || (brk_frame >= 0 && (long)s_ref->frame_count + 1 != brk_frame)) continue;
        brk = brks[k];
        printf("ref at %06X frame %u:", (unsigned)brk, (unsigned)s_ref->frame_count + 1u);
        for (unsigned r = 0; r < 8u; r++) printf(" d%u=%08X", r, cpu->d[r]);
        for (unsigned r = 0; r < 8u; r++) printf(" a%u=%08X", r, cpu->a[r]);
        printf("\n  stack:");
        for (unsigned j = 0; j < 16u; j++) {
            const uint32_t at = (cpu->a[7] + 4u * j) & 0xFFFFu;
            printf(" %02X%02X%02X%02X", s_ref->wram[at], s_ref->wram[(at + 1u) & 0xFFFFu],
                   s_ref->wram[(at + 2u) & 0xFFFFu], s_ref->wram[(at + 3u) & 0xFFFFu]);
        }
        printf("\n");
    }
    /* NR_VINT=FIRST,LAST: in those frames, each VBlank handler entry and
     * exit and each change of the interrupt mask, with the frame clock. */
    static long vint_first = -2, vint_last = -1;
    static unsigned last_mask = 0xFFu;
    if (vint_first == -2) {
        vint_first = -1;
        const char *p = getenv("NR_VINT");
        if (p != NULL) {
            char *end;
            vint_first = strtol(p, &end, 10);
            vint_last = *end == ',' ? strtol(end + 1, NULL, 10) : vint_first;
        }
    }
    const long vf = (long)s_ref->frame_count + 1;
    static int gfx_census = -1;
    if (gfx_census < 0) gfx_census = getenv("NR_GFX") != NULL;
    if (gfx_census && s_ref_insn_pc == 0x0006D4u) {
        const uint8_t *w = s_ref->wram;
        printf("gfx frame %ld mclk %lld: length regs %02X%02X%02X%02X (%u words) command %02X%02X%02X%02X mode2 %02X\n",
               vf, (long long)md_system_frame_mclk(s_ref), w[0xFC5A], w[0xFC5B], w[0xFC5C], w[0xFC5D],
               (unsigned)(w[0xFC5B] << 8 | w[0xFC5D]), w[0xFC56], w[0xFC57], w[0xFC58], w[0xFC59],
               s_ref->vdp.reg[1]);
    }
    if (vint_first >= 0 && vf >= vint_first && vf <= vint_last) {
        const unsigned mask = (cpu->sr >> 8) & 7u;
        const long long clk = (long long)md_system_frame_mclk(s_ref);
        if (mask != last_mask) {
            printf("vint frame %ld mclk %lld: mask %u -> %u at pc %06X (prev pc %06X) FC10=%02X FC4B=%02X\n", vf, clk,
                   last_mask, mask, (unsigned)s_ref_insn_pc, (unsigned)last_pc, s_ref->wram[0xFC10],
                   s_ref->wram[0xFC4B]);
            last_mask = mask;
        }
        if (s_ref_insn_pc == 0x00049Au) {
            printf("vint frame %ld mclk %lld: handler entry, return to %02X%02X%02X%02X FC10=%02X FC4B=%02X\n", vf, clk,
                   s_ref->wram[(cpu->a[7] + 2u) & 0xFFFFu], s_ref->wram[(cpu->a[7] + 3u) & 0xFFFFu],
                   s_ref->wram[(cpu->a[7] + 4u) & 0xFFFFu], s_ref->wram[(cpu->a[7] + 5u) & 0xFFFFu],
                   s_ref->wram[0xFC10], s_ref->wram[0xFC4B]);
        }
    }
    /* The D3 census (docs/known_unknowns.md): the lifted enemy pass gives
     * each handler the D3.B it was entered with, or the one $00EDDC left
     * after the last move; the 68000 gives what the previous handler left. */
    const uint8_t d3 = (uint8_t)cpu->d[3];
    if (s_ref_insn_pc == 0x00DD76u || s_ref_insn_pc == 0x00DD8Au || s_ref_insn_pc == 0x00DDF4u) {
        s_d3_model = d3;
    } else if (s_ref_insn_pc == 0x00DDE6u) {
        s_d3_calls++;
        if (d3 != s_d3_model && s_d3_differ++ < 100000u && s_d3_census) {
            printf("D3 census: frame %u handler $%06X gets D3.B %02X on the 68000, %02X lifted\n",
                   (unsigned)s_ref->frame_count + 1u, (unsigned)(cpu->a[0] & 0xFFFFFFu), d3, s_d3_model);
        }
    }
    if (a7 >= 0xFF0000u && (a7 & 0xFFFFu) < s_floor) s_floor = a7 & 0xFFFFu;
}

/* --- the platform boundary (sor2_game.h), native side --- */

static const uint8_t k_zeros[0x10000];

const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    (void)len;
    if (s_faults++ == 0u) s_fault_addr = addr;
    return k_zeros;
}

void sor2_outside_slice(uint32_t pc) {
    if (s_outside++ == 0u) s_outside_pc = pc;
    for (;;) sor_yield_frame(); /* the run stops at the next comparison */
}

/* The Saturn scheduler's wait (sor2_sat_main.c). */
void sor2_wait_vblank(void) {
    s_waits++;
    do {
        sor_yield_frame();
    } while (sor2_r8(0xFFFFFC10u) != 0u);
}

/*
 * The sound driver's device reads (the Z80 bus grant, Z80 RAM such as the
 * DAC program's $A01FF6, the YM2612's status) are inputs from sound
 * hardware that no lifted code models. The reference's answers to its
 * driver's reads are queued as they happen and given to the native
 * driver's reads in the same order, as the parity replays give both runs
 * the same answers (@device-reads). The reference runs ahead: its frame's
 * step, VBlank included, is over before the native side's VBlank of that
 * frame. A read whose address or size is not the next queued one fails
 * the run.
 */
enum { READ_QUEUE = 1u << 16 };
static struct {
    uint32_t addr, value;
    uint8_t size;
} s_reads[READ_QUEUE];
static uint32_t s_read_head, s_read_tail;
static unsigned long s_drv_reads;
static m68k_bus_t s_ref_bus;    /* the reference's own bus callbacks */

static uint32_t ref_record(uint32_t addr, uint8_t size, uint32_t value) {
    if (s_ref_insn_pc >= 0x040000u && s_ref_insn_pc < 0x400000u) { /* the sound driver's code */
        if (s_read_tail - s_read_head == READ_QUEUE) {
            fputs("sound driver read queue full\n", stderr);
            s_failed = true;
        } else {
            s_reads[s_read_tail++ % READ_QUEUE].addr = addr & 0xFFFFFFu;
            s_reads[(s_read_tail - 1u) % READ_QUEUE].value = value;
            s_reads[(s_read_tail - 1u) % READ_QUEUE].size = size;
        }
    }
    return value;
}
static uint8_t ref_read8(void *ctx, uint32_t addr) {
    return (uint8_t)ref_record(addr, 1u, s_ref_bus.read8(ctx, addr));
}
static uint16_t ref_read16(void *ctx, uint32_t addr) {
    return (uint16_t)ref_record(addr, 2u, s_ref_bus.read16(ctx, addr));
}
static uint32_t ref_read32(void *ctx, uint32_t addr) {
    return ref_record(addr, 4u, s_ref_bus.read32(ctx, addr));
}

static uint32_t drv_read(void *ctx, uint32_t addr, uint8_t size) {
    (void)ctx;
    const uint32_t a = addr & 0xFFFFFFu;
    s_drv_reads++;
    if (s_read_head != s_read_tail && s_reads[s_read_head % READ_QUEUE].addr == a &&
        s_reads[s_read_head % READ_QUEUE].size == size) {
        return s_reads[s_read_head++ % READ_QUEUE].value;
    }
    if (s_drv_unanswered++ == 0u) s_drv_unanswered_addr = a;
    return 0u;
}
static uint8_t drv_read8(void *ctx, uint32_t addr) { return (uint8_t)drv_read(ctx, addr, 1u); }
static uint16_t drv_read16(void *ctx, uint32_t addr) { return (uint16_t)drv_read(ctx, addr, 2u); }
static uint32_t drv_read32(void *ctx, uint32_t addr) { return drv_read(ctx, addr, 4u); }

/*
 * The native driver A/B (M2.3-audio step 2, NR_SND_NATIVE=040000,040004,
 * 040008,04000C or "all"): each enabled call runs the cartridge's driver
 * on the 68000 above, then the native C (src/sor2/sound) from the same
 * work RAM with the same device reads, and compares the work RAM (outside
 * the 68000's stack) and the device writes. Writes: YM2612 (port 0-3),
 * PSG, Z80 RAM, in order; the native side's YM status polls and Z80 bus
 * requests are not made, so the 68000's reads of those are skipped.
 */
enum { SND_LOG = 4096 };
typedef struct { uint8_t kind, port; uint16_t addr; uint8_t value; } snd_ev_t; /* kind 1 YM, 2 PSG, 3 Z80 */
static snd_ev_t s_snd_log[2][SND_LOG];
static unsigned s_snd_n[2];
static int s_snd_side = -1; /* the log being written, -1 none */
/* The 68000's next Z80 program byte ($040D80's copy), which the log skips
 * when CORE does not pack the program and the native side makes no copy. */
static uint32_t s_z80_copy;
static unsigned long s_snd_ab_calls, s_snd_ab_fail;
static void snd_log(uint8_t kind, uint8_t port, uint16_t addr, uint8_t v) {
    if (s_snd_side < 0) return;
    if (s_snd_n[s_snd_side] < SND_LOG) s_snd_log[s_snd_side][s_snd_n[s_snd_side]] = (snd_ev_t){ kind, port, addr, v };
    s_snd_n[s_snd_side]++;
}
static void nat_ym(void *ctx, uint8_t port, uint8_t v) { (void)ctx; snd_log(1u, port, 0u, v); }
static void nat_psg(void *ctx, uint8_t v) { (void)ctx; snd_log(2u, 0u, 0u, v); }
static void nat_z80_w8(void *ctx, uint16_t addr, uint8_t v) { (void)ctx; snd_log(3u, 0u, addr, v); }
static uint8_t nat_z80_r8(void *ctx, uint16_t addr) {
    (void)ctx;
    const uint32_t want = 0xA00000u + addr;
    while (s_read_head != s_read_tail) { /* skip the 68000's YM status and bus request reads */
        const uint32_t a = s_reads[s_read_head % READ_QUEUE].addr;
        if (a >= 0xA00000u && a < 0xA02000u) break;
        s_read_head++;
    }
    if (s_read_head != s_read_tail && s_reads[s_read_head % READ_QUEUE].addr == want &&
        s_reads[s_read_head % READ_QUEUE].size == 1u) {
        return (uint8_t)s_reads[s_read_head++ % READ_QUEUE].value;
    }
    if (s_drv_unanswered++ == 0u) s_drv_unanswered_addr = want;
    return 0u;
}

/* Its writes go to sound hardware: none here (the Saturn answers with sat_audio). */
static void drv_write(uint32_t addr, uint32_t value, uint8_t size) {
    const uint32_t a = addr & 0xFFFFFFu;
    if (a >= 0xA04000u && a < 0xA06000u && size == 1u) {
        snd_log(1u, (uint8_t)(a & 3u), 0u, (uint8_t)value);
        return;
    }
    if (a >= 0xA00000u && a < 0xA02000u && size == 1u) {
        if ((a & 0x1FFFu) == s_z80_copy && sor2_data_or_null(0x0559C2u, 0x2000u) == NULL) {
            s_z80_copy++;
            return;
        }
        snd_log(3u, 0u, (uint16_t)(a & 0x1FFFu), (uint8_t)value);
        return;
    }
    if ((a & 0xE700E0u) == 0xC00000u && (a & 0x1Fu) >= 0x10u && size == 1u) {
        snd_log(2u, 0u, 0u, (uint8_t)value);
        return;
    }
    if (a >= 0xA00000u && a <= 0xA0FFFFu) return;                    /* Z80 RAM, YM2612 */
    if ((a & ~1u) == 0xA11100u || (a & ~1u) == 0xA11200u) return;   /* the Z80's bus and reset */
    if ((a & 0xE700E0u) == 0xC00000u && (a & 0x1Fu) >= 0x10u) return; /* the PSG */
    if (s_drv_unanswered++ == 0u) s_drv_unanswered_addr = a | 0x80000000u;
}
static void drv_write8(void *ctx, uint32_t addr, uint8_t v) { (void)ctx; drv_write(addr, v, 1u); }
static void drv_write16(void *ctx, uint32_t addr, uint16_t v) { (void)ctx; drv_write(addr, v, 2u); }
static void drv_write32(void *ctx, uint32_t addr, uint32_t v) { (void)ctx; drv_write(addr, v, 4u); }

enum { DRV_SP = 0xFFFFFFF0u, DRV_STACK = 0x1000u };

static void drv_init(void) {
    m68k_bus_t b = { 0 };
    b.read8 = drv_read8;
    b.read16 = drv_read16;
    b.read32 = drv_read32;
    b.write8 = drv_write8;
    b.write16 = drv_write16;
    b.write32 = drv_write32;
    b.fast_rom = s_rom;
    b.fast_rom_size = s_rom_size;
    b.fast_wram = g_wram;
    m68k_init(&s_drv, &b);
    s_drv.sr = 0x2700u;
}

/* The cartridge's driver at `entry` with D0 = d0, on g_wram. */
static void drv_call(uint32_t entry, uint32_t d0) {
    static uint8_t saved[DRV_STACK];
    const uint32_t lo = (DRV_SP - DRV_STACK) & 0xFFFFu;
    memcpy(saved, &g_wram[lo], DRV_STACK);
    s_sound_calls++;
    memset(s_drv.d, 0, sizeof(s_drv.d));
    memset(s_drv.a, 0, sizeof(s_drv.a));
    s_drv.d[0] = d0;
    s_drv.a[7] = DRV_SP;
    s_drv.ssp = DRV_SP;
    s_drv.sr = 0x2700u;
    s_drv_low = DRV_SP & 0xFFFFFFu;
    (void)m68k_call(&s_drv, entry);
    if (s_drv.faulted || s_drv_low < ((DRV_SP - DRV_STACK) & 0xFFFFFFu) + 4u) {
        fprintf(stderr, "sound driver $%06X: %s at pc %06X\n", (unsigned)entry,
                s_drv.faulted ? "fault" : "stack overflow", (unsigned)(s_drv.fault_pc & 0xFFFFFFu));
        s_failed = true;
        s_drv.faulted = false;
    }
    /* Its pushes are dead after it returns (the Saturn build has no 68000 stack). */
    memcpy(&g_wram[lo], saved, DRV_STACK);
}

static bool snd_native_on(uint32_t entry) {
    const char *e = getenv("NR_SND_NATIVE");
    if (e == NULL) return false;
    if (strcmp(e, "all") == 0) return true;
    char hex[8];
    snprintf(hex, sizeof(hex), "%06X", (unsigned)entry);
    return strstr(e, hex) != NULL;
}

static void snd_ab(uint32_t entry, uint16_t d0) {
    static uint8_t pre[0x10000], post[0x10000];
    static const sor2_snd_io_t io = { nat_ym, nat_psg, nat_z80_w8, nat_z80_r8, NULL };
    memcpy(pre, g_wram, sizeof(pre));
    const uint32_t head = s_read_head;
    s_snd_n[0] = s_snd_n[1] = 0u;
    s_z80_copy = 0u;
    s_snd_side = 0;
    drv_call(entry, d0);
    s_snd_side = -1;
    memcpy(post, g_wram, sizeof(post));
    const uint32_t head_after = s_read_head;
    memcpy(g_wram, pre, sizeof(pre));
    s_read_head = head;
    sor2_snd_set_io(&io);
    s_snd_side = 1;
    switch (entry) {
    case 0x040000u: sor2_snd_frame(); break;
    case 0x040004u: sor2_snd_effects(); break;
    case 0x040008u: sor2_snd_request(d0); break;
    default: sor2_snd_reset(); break;
    }
    s_snd_side = -1;
    s_read_head = head_after; /* the 68000's reads are the authority */
    s_snd_ab_calls++;
    const uint32_t lo = (DRV_SP - DRV_STACK) & 0xFFFFu;
    long ram_diff = -1;
    for (uint32_t i = 0u; i < 0x10000u; i++) {
        if (i >= lo && i < lo + DRV_STACK) continue;
        if (g_wram[i] != post[i]) { ram_diff = (long)i; break; }
    }
    long ev_diff = -1;
    const unsigned n = s_snd_n[0] < s_snd_n[1] ? s_snd_n[0] : s_snd_n[1];
    for (unsigned i = 0u; i < n && i < SND_LOG; i++) {
        const snd_ev_t *a = &s_snd_log[0][i], *b = &s_snd_log[1][i];
        if (a->kind != b->kind || a->port != b->port || a->addr != b->addr || a->value != b->value) { ev_diff = (long)i; break; }
    }
    if (ev_diff < 0 && s_snd_n[0] != s_snd_n[1]) ev_diff = (long)n;
    if (ram_diff >= 0 || ev_diff >= 0) {
        if (s_snd_ab_fail++ < 8u) {
            printf("tick %lu: native sound $%06X (D0 %04X) differs:", s_ticks, (unsigned)entry, (unsigned)d0);
            if (ram_diff >= 0) printf(" RAM $FF%04lX 68000 %02X native %02X", ram_diff, post[ram_diff], g_wram[ram_diff]);
            if (ev_diff >= 0) {
                printf(" write %ld of %u/%u", ev_diff, s_snd_n[0], s_snd_n[1]);
                if ((unsigned)ev_diff < n) {
                    const snd_ev_t *a = &s_snd_log[0][ev_diff], *b = &s_snd_log[1][ev_diff];
                    printf(" (68000 %u:%u:%04X=%02X native %u:%u:%04X=%02X)", a->kind, a->port, a->addr, a->value,
                           b->kind, b->port, b->addr, b->value);
                }
            }
            printf("\n");
        }
        s_failed = true;
        memcpy(g_wram, post, sizeof(post)); /* go on from the 68000's result */
    }
}

static void snd_call(uint32_t entry, uint16_t d0) {
    if (snd_native_on(entry)) snd_ab(entry, d0);
    else drv_call(entry, d0);
}

void sor2_sound_request(uint16_t request) {
    if (getenv("NR_SND") != NULL) printf("snd %lu %04X\n", s_ticks, (unsigned)request); /* M2.3-audio request ticks */
    snd_call(0x040008u, request);
}

void sor2_sound_driver(uint32_t entry) { snd_call(entry, 0u); }

/*
 * The request soak (NR_SND_SOAK=TICK, with $040008 in NR_SND_NATIVE): from
 * that tick, before each tick's work, SOAK_PER_TICK requests through the
 * A/B, stepping once through $0000-$07FF, the frame and effects calls
 * still emulated. Sound table indexes $80-$FF are skipped for the classes
 * that read the table ($01, $03, $04, $06, $07): those longs at $0429CE
 * are data, not offsets, and point outside the cartridge's sound data.
 * The driver's reads get no answer (0) on both sides. The reference never
 * saw the requests, so from then on the tick comparison and the driver's
 * read checks are off; the game's work RAM outside the driver's
 * $FFA000-$FFA833 is put back after the injected calls (the $00E0+
 * requests write past it), so the game runs on as the script plays it.
 */
enum { SOAK_PER_TICK = 4u, SOAK_LAST = 0x07FFu };
static long s_soak_tick = -1;
static uint32_t s_soak_next;
static unsigned long s_soak_calls, s_soak_fail;
static bool soak_on(unsigned long tick) { return s_soak_tick >= 0 && tick >= (unsigned long)s_soak_tick; }
static void soak_inject(void) {
    static uint8_t game[0x10000];
    if (s_soak_next > SOAK_LAST) return;
    s_read_head = s_read_tail; /* the reference's reads are not the injected calls' */
    memcpy(game, g_wram, sizeof game);
    for (unsigned k = 0u; k < SOAK_PER_TICK && s_soak_next <= SOAK_LAST; k++) {
        const uint32_t r = s_soak_next++, cls = r >> 8;
        if ((r & 0x80u) != 0u && cls != 0u && cls != 2u && cls != 5u) continue;
        const unsigned long fail = s_snd_ab_fail;
        snd_ab(0x040008u, (uint16_t)r);
        s_soak_calls++;
        s_soak_fail += s_snd_ab_fail != fail;
    }
    memcpy(&game[0xA000], &g_wram[0xA000], 0x834u);
    memcpy(g_wram, game, sizeof game);
}

/* --- the native scheduler --- */

static void logic(void *arg) {
    (void)arg;
    sor2_reset(); /* never returns: the main loop */
}

/* The script's pads for the next frame, as SOR2_PAD_* bits. */
static void next_pads(uint16_t out[2]) {
    while (s_span_i < s_span_n && s_span_used == s_spans[s_span_i].ticks) {
        s_span_i++;
        s_span_used = 0u;
    }
    out[0] = out[1] = 0u;
    if (s_span_i == s_span_n) return;
    static const struct { uint16_t letter, pad; } k_map[] = {
        { PAD_S, SOR2_PAD_START }, { PAD_A, SOR2_PAD_A }, { PAD_B, SOR2_PAD_B }, { PAD_C, SOR2_PAD_C },
        { PAD_U, SOR2_PAD_UP }, { PAD_D, SOR2_PAD_DOWN }, { PAD_L, SOR2_PAD_LEFT }, { PAD_R, SOR2_PAD_RIGHT },
    };
    for (unsigned p = 0; p < 2u; p++) {
        for (size_t k = 0; k < sizeof(k_map) / sizeof(k_map[0]); k++) {
            if ((s_spans[s_span_i].pad[p] & k_map[k].letter) != 0u) out[p] |= k_map[k].pad;
        }
    }
    s_span_used++;
}

static uint32_t us_to_jp(uint32_t a);

static bool at_frame_wait(uint32_t pc) {
    pc &= 0xFFFFFFu; /* a JP/EU reference's wait is where the USA one moved to */
    return pc == us_to_jp(0x001A4Eu) || pc == us_to_jp(0x001A52u) || pc == us_to_jp(0x001A6Cu) ||
           pc == us_to_jp(0x001A70u);
}

/* --jpeu MAP: the reference runs the JP/EU cartridge and the native side
 * its packs in USA addresses (tools/pack/sor2_jp_image.py). The map gives
 * each USA address's JP/EU shift. A reference value that is the JP/EU
 * address of the native side's USA one compares equal: a 32-bit ROM
 * address in work RAM, and the VDP's DMA source. */
static struct { uint32_t at; int32_t shift; } *s_map;
static size_t s_map_n;

static bool load_map(const char *path) {
    FILE *f = fopen(path, "r");
    if (f == NULL) return false;
    unsigned at;
    int shift;
    size_t cap = 0u;
    while (fscanf(f, "%x %d", &at, &shift) == 2) {
        if (s_map_n == cap) {
            cap = cap ? cap * 2u : 4096u;
            s_map = realloc(s_map, cap * sizeof *s_map);
            if (s_map == NULL) abort();
        }
        s_map[s_map_n].at = at;
        s_map[s_map_n].shift = shift;
        s_map_n++;
    }
    fclose(f);
    return s_map_n != 0u;
}

static uint32_t us_to_jp(uint32_t a) {
    size_t lo = 0u, hi = s_map_n;
    while (hi - lo > 1u) {
        const size_t mid = (lo + hi) / 2u;
        if (s_map[mid].at <= a) lo = mid; else hi = mid;
    }
    return s_map_n != 0u && s_map[lo].at <= a ? (uint32_t)((int32_t)a + s_map[lo].shift) : a;
}

/* Whether the reference's long `r` is the JP/EU address of the native `n`. */
static bool same_address(uint32_t n, uint32_t r) {
    return s_map_n != 0u && n != r && (n >> 24) == (r >> 24) && (n & 0xFFFFFFu) < 0x200000u &&
           us_to_jp(n & 0xFFFFFFu) == (r & 0xFFFFFFu);
}

static uint32_t be32_at(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

/* The reference's work RAM with each mapped address replaced by the
 * native side's value (a copy, the reference untouched). */
static const uint8_t *ref_wram_mapped(const uint8_t *ref, uint32_t floor) {
    static uint8_t out[0x10000];
    memcpy(out, ref, sizeof out);
    if (s_map_n == 0u) return out;
    for (uint32_t p = 0; p + 4u <= floor; p += 2u) {
        if (same_address(be32_at(g_wram + p), be32_at(out + p))) memcpy(out + p, g_wram + p, 4u);
    }
    /* One address outlives its own high half: the ending's first text pointer
     * ($FF9164, a long) keeps its low word at $FF9166 when a story fade writes
     * its colours' address to $FF9162. Nothing reads the word; the two sides'
     * are the halves of the last pair of pointers that compared equal here. */
    static uint32_t text_n, text_r;
    const uint32_t n = be32_at(g_wram + 0x9164u), r = be32_at(ref + 0x9164u);
    if (same_address(n, r)) {
        text_n = n;
        text_r = r;
    } else if ((n & 0xFFFFu) == (text_n & 0xFFFFu) && (r & 0xFFFFu) == (text_r & 0xFFFFu)) {
        memcpy(out + 0x9166u, g_wram + 0x9166u, 2u);
    }
    return out;
}

static void show_wram_diff(unsigned long tick) {
    const uint8_t *ref = ref_wram_mapped(s_ref->wram, s_floor);
    unsigned shown = 0u;
    uint32_t n = 0u;
    for (uint32_t i = 0; i < 0x10000u; i++) {
        const bool differs = i < s_floor ? g_wram[i] != ref[i] : g_wram[i] != 0u;
        if (!differs) continue;
        n++;
        if (shown++ < (getenv("NR_DIFF_ALL") != NULL ? 0x10000u : 24u)) {
            printf("  tick %lu $FF%04X reference %02X native %02X%s\n", tick, (unsigned)i, ref[i], g_wram[i],
                   i < s_floor ? "" : " (native wrote the stack area)");
        }
    }
    printf("  tick %lu: %u work RAM bytes differ (stack floor $FF%04X)\n", tick, (unsigned)n,
           (unsigned)s_floor);
}

static void show_vdp_diff(unsigned long tick) {
    const md_vdp_t *v = &s_ref->vdp;
    unsigned shown = 0u;
    for (uint32_t i = 0; i < MD_VRAM_SIZE && shown < 16u; i++) {
        if (s_shadow.vram[i] != v->vram[i]) {
            printf("  tick %lu VRAM %04X reference %02X native %02X\n", tick, (unsigned)i, v->vram[i],
                   s_shadow.vram[i]);
            shown++;
        }
    }
    for (uint32_t i = 0; i < 64u; i++) {
        if (s_shadow.cram[i] != v->cram[i]) {
            printf("  tick %lu CRAM %02X reference %04X native %04X\n", tick, (unsigned)i, v->cram[i],
                   s_shadow.cram[i]);
        }
    }
    for (uint32_t i = 0; i < 40u; i++) {
        if (s_shadow.vsram[i] != v->vsram[i]) {
            printf("  tick %lu VSRAM %02X reference %04X native %04X\n", tick, (unsigned)i, v->vsram[i],
                   s_shadow.vsram[i]);
        }
    }
    for (uint32_t i = 0; i < 24u; i++) {
        if (s_shadow.reg[i] != v->reg[i]) {
            printf("  tick %lu reg %u reference %02X native %02X\n", tick, (unsigned)i, v->reg[i],
                   s_shadow.reg[i]);
        }
    }
}

/* Both sides to tick `tick`'s comparison point, then the comparison. */
static bool logic_and_compare(md_system_t *sys, unsigned long tick) {
    md_system_finish_logic(sys);
    if (!at_frame_wait(sys->cpu.pc)) {
        printf("tick %lu: the reference is not at a frame wait (pc %06X)\n", tick,
               (unsigned)(sys->cpu.pc & 0xFFFFFFu));
        return false;
    }
    /* Frame `tick`'s pads and VBlank interrupt, the reference's being over
     * (its first frame has none: md_bus.c arms the interrupt after it). */
    if (tick >= 1u) {
        uint16_t pads[2];
        next_pads(pads);
        sor2_sat_io_set_pads(pads);
    }
    bool lost = false;
    if (tick >= 2u) {
        if ((sor2_vdp_port_state()->reg[1] & 0x20u) == 0u) s_vblank_vint_off++;
        sor2_vblank_interrupt();
        s_vblanks++;
        lost = sor2_vblank_tick_lost() && getenv("NR_NO_RULE") == NULL;
    }
    /* The reference lags here when its handler ran past the next frame's
     * start: it has just returned to the poll, whose flag it cleared, and
     * the logic has not run since. */
    const bool ref_lag = sys->wram[0xFC10u] == 0u;
    if (ref_lag) s_lag_ticks++;
    bool lag_ok = true;
    if (lost) {
        if (s_lost_ticks++ == 0u) s_first_lost = tick;
        printf("tick %lu: lost tick (the stage DMA rule)%s\n", tick,
               ref_lag ? ", the reference lags too" : "");
    }
    if (lost != ref_lag) {
        s_lag_mismatch++;
        lag_ok = false;
        printf("tick %lu: lost-tick mismatch: %s\n", tick,
               lost ? "the rule loses a tick the reference does not lag"
                    : "the reference lags a tick the rule does not lose");
    }
    if (s_residency) {
        /* Where the Saturn has it: after the handler and its commit, before the
         * next logic. The handler's DMAs see the packs of the tick before. */
        (void)sor2_res_update();
        (void)sor2_res_slot_step(); /* every tick: the host has no frame budget */
    }
    const bool soak = soak_on(tick);
    if (soak) soak_inject();
    if (!lost && !sor_fiber_resume(&s_fiber)) {
        printf("tick %lu: the native logic returned\n", tick);
        return false;
    }
    if (s_residency) {
        static uint32_t misses;
        if (sor2_res_stats()->misses != misses && getenv("NR_RES_TRACE") != NULL) {
            printf("tick %lu: residency miss (mode %02X stage %04X section %04X, dark %d)\n", tick,
                   g_wram[0xFC03] & 0x7Cu, (unsigned)(g_wram[0xFC42] << 8 | g_wram[0xFC43]),
                   (unsigned)(g_wram[0xFC44] << 8 | g_wram[0xFC45]), 0);
        }
        misses = sor2_res_stats()->misses;
    }
    if (tick >= 1u && s_hold_life) md_sor2_hold_life(g_wram);
    if (tick == 1u && s_start_stage >= 1u && s_start_stage <= 8u) sor2_w16(0xFFFFFD0Eu, (uint16_t)(s_start_stage - 1u));
    bool ok = !s_failed && lag_ok;
    if (s_outside != 0u) {
        printf("tick %lu: native code outside the slice at $%06X\n", tick, (unsigned)s_outside_pc);
        ok = false;
    }
    if (s_faults != 0u) {
        printf("tick %lu: %lu reads outside the packs or unanswered device accesses, first $%06X\n", tick,
               s_faults, (unsigned)s_fault_addr);
        ok = false;
    }
    if (soak) { /* the driver has left the reference: its reads have no answers */
        s_drv_unanswered = 0u;
        s_read_head = s_read_tail;
    }
    if (s_pal) { /* the PAL driver frames have no reference reads to answer */
        s_drv_unanswered = 0u;
        s_read_head = s_read_tail;
    }
    if (s_drv_unanswered != 0u) {
        printf("tick %lu: the sound driver made %lu device accesses with no answer, first $%08X\n", tick,
               s_drv_unanswered, (unsigned)s_drv_unanswered_addr);
        ok = false;
    }
    if (s_read_head != s_read_tail) {
        printf("tick %lu: the reference's sound driver made %u device reads more, next $%06X\n", tick,
               (unsigned)(s_read_tail - s_read_head), (unsigned)s_reads[s_read_head % READ_QUEUE].addr);
        ok = false;
    }
    if (soak) {
        if (ok) s_ticks++;
        return ok;
    }
    /* --region e: a PAL console takes two branches the NTSC reference
     * cannot: $0015F4 sets mode register 2's 30-row bit (V30, bit 3, kept
     * at $FFFDF7), and $00049A counts $FFFCFF and runs the sound driver a
     * second time every fifth frame (its own RAM, $FFA000-$FFA833, and its
     * device reads, which the reference cannot answer). Those take the
     * native side's values for the comparison; every other byte must
     * match. */
    static uint8_t pal_sound[0x834];
    const uint8_t pal_saved[3] = { sys->wram[0xFDF7u], sys->vdp.reg[1], sys->wram[0xFCFFu] };
    if (s_pal) {
        memcpy(pal_sound, &sys->wram[0xA000u], sizeof pal_sound);
        memcpy(&sys->wram[0xA000u], &g_wram[0xA000u], sizeof pal_sound);
        sys->wram[0xFCFFu] = g_wram[0xFCFFu];
        sys->wram[0xFDF7u] = (uint8_t)((sys->wram[0xFDF7u] & ~0x08u) | (g_wram[0xFDF7u] & 0x08u));
        sys->vdp.reg[1] = (uint8_t)((sys->vdp.reg[1] & ~0x08u) | (s_shadow.reg[1] & 0x08u));
        if ((g_wram[0xFDF7u] & 0x08u) != 0u) s_pal_v30++;
    }
    bool wram_ok = memcmp(g_wram, sys->wram, s_floor) == 0 ||
                   (s_map_n != 0u && memcmp(g_wram, ref_wram_mapped(sys->wram, s_floor), s_floor) == 0);
    for (uint32_t i = s_floor; wram_ok && i < 0x10000u; i++) wram_ok = g_wram[i] == 0u;
    /* The DMA source (registers 21-23, in words) as a mapped address. */
    uint8_t dma_saved[3];
    memcpy(dma_saved, &sys->vdp.reg[21], 3u);
    if (s_map_n != 0u) {
        const uint8_t *nr = &s_shadow.reg[21], *rr = &sys->vdp.reg[21];
        const uint32_t n = ((uint32_t)(nr[2] & 0x7Fu) << 17 | (uint32_t)nr[1] << 9 | (uint32_t)nr[0] << 1);
        const uint32_t r = ((uint32_t)(rr[2] & 0x7Fu) << 17 | (uint32_t)rr[1] << 9 | (uint32_t)rr[0] << 1);
        if ((nr[2] & 0x80u) == (rr[2] & 0x80u) && us_to_jp(n) == r) memcpy(&sys->vdp.reg[21], nr, 3u);
    }
    const uint32_t vdp = vdp_shadow_diff(&s_shadow, &sys->vdp);
    s_bytes += s_floor + VDP_SHADOW_BYTES;
    if (!wram_ok) show_wram_diff(tick);
    if (vdp != 0u) {
        printf("  tick %lu: %u VDP bytes differ\n", tick, (unsigned)vdp);
        show_vdp_diff(tick);
    }
    memcpy(&sys->vdp.reg[21], dma_saved, 3u);
    sys->wram[0xFDF7u] = pal_saved[0];
    sys->vdp.reg[1] = pal_saved[1];
    if (s_pal) {
        sys->wram[0xFCFFu] = pal_saved[2];
        memcpy(&sys->wram[0xA000u], pal_sound, sizeof pal_sound);
    }
    if (!wram_ok || vdp != 0u) {
        printf("tick %lu: the native run differs from the reference (mode %04X)\n", tick,
               (unsigned)sor2_r16(0xFFFFFC02u));
        ok = false;
        if (s_resync) {
            /* Bisecting only: take the reference's bytes and go on, to find
             * the next divergence. The run still fails. */
            s_resynced++;
            memcpy(g_wram, sys->wram, s_floor);
            memcpy(s_shadow.vram, sys->vdp.vram, sizeof s_shadow.vram);
            memcpy(s_shadow.cram, sys->vdp.cram, sizeof s_shadow.cram);
            memcpy(s_shadow.vsram, sys->vdp.vsram, sizeof s_shadow.vsram);
            memcpy(s_shadow.reg, sys->vdp.reg, sizeof s_shadow.reg);
            ok = true;
        } else if (getenv("NR_DRIFT") != NULL) {
            /* Bisecting only: let both sides drift apart and go on. */
            s_resynced++;
            ok = true;
        }
    }
    if ((long)tick == s_wram_at && s_wram_at_path != NULL) {
        FILE *f = fopen(s_wram_at_path, "wb");
        if (f == NULL || fwrite(g_wram, 1u, 0x10000u, f) != 0x10000u || fclose(f) != 0) {
            perror(s_wram_at_path);
            ok = false;
        }
    }
    if (ok) s_ticks++;
    return ok;
}

bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    if (frame == 1u) {
        s_ref = sys;
        s_ref_bus = sys->cpu.bus;
        sys->cpu.bus.read8 = ref_read8;
        sys->cpu.bus.read16 = ref_read16;
        sys->cpu.bus.read32 = ref_read32;
    }
    return logic_and_compare(sys, frame - 1u);
}

bool mdrt_whole_end(md_system_t *sys, unsigned frame) { return logic_and_compare(sys, frame); }

/* --- setup --- */

static uint8_t *nr_read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        perror(path);
        exit(2);
    }
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc((size_t)n + 1u);
    if (buf == NULL || fread(buf, 1u, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "%s: read failed\n", path);
        exit(2);
    }
    fclose(f);
    *size = (size_t)n;
    return buf;
}

/* --residency: the packs are resident as on the Saturn (sor2_residency.c),
 * read from these files. */
static uint8_t *s_res_blob[SOR2_RES_PACKS];
static bool s_japan; /* --region j: a Japanese console on both sides */

static uint8_t s_res_region[508u * 1024u], s_res_area[2][160u * 1024u];

bool sor2_res_platform_read(unsigned pack, void *dst, uint32_t size) {
    if (s_res_blob[pack] == NULL) return false;
    memcpy(dst, s_res_blob[pack], size);
    return true;
}
void sor2_res_platform_sync(void) {}
/* A read over frames ends after NR_RES_DELAY polls (one a tick; 60). */
static struct {
    int left;
    unsigned pack;
    void *dst;
    uint32_t size;
} s_res_req;
bool sor2_res_platform_request(unsigned pack, void *dst, uint32_t size) {
    const char *d = getenv("NR_RES_DELAY");
    s_res_req.left = d != NULL ? atoi(d) : 60;
    s_res_req.pack = pack;
    s_res_req.dst = dst;
    s_res_req.size = size;
    return true;
}
int sor2_res_platform_poll(void) {
    if (s_res_req.left > 0 && --s_res_req.left == 0) {
        return sor2_res_platform_read(s_res_req.pack, s_res_req.dst, s_res_req.size) ? 0 : -1;
    }
    return s_res_req.left > 0 ? 1 : 0;
}
bool sor2_res_platform_wait(void) {
    s_res_req.left = 0;
    return sor2_res_platform_read(s_res_req.pack, s_res_req.dst, s_res_req.size);
}
void sor2_res_platform_cancel(void) { s_res_req.left = 0; }

static void open_packs(const char *dir) {
    char path[4096];
    snprintf(path, sizeof path, "%s/CORE_US.PAK", dir);
    size_t size;
    uint8_t *core = nr_read_file(path, &size);
    if (size > SOR_GAME_CORE_PAK_SIZE) {
        fprintf(stderr, "%s: %zu bytes, more than g_core_pak\n", path, size);
        exit(2);
    }
    memcpy(g_core_pak, core, size);
    free(core);
    if (sor2_open_core(g_core_pak, (uint32_t)size) != SAT_SPAK_OK) {
        fprintf(stderr, "%s: not a valid SPAK\n", path);
        exit(2);
    }
    /* Every pack of the campaign at once: the menu, the eight stages, the
     * common pack, the seven sections' object packs, the four player packs
     * (the join script's player 2 may pick any) and the ending. The build
     * raises sor2_data's limit (SOR2_MAX_PACKS); the Saturn loader opens
     * only the current stage's (M2.3-load). These hold the same cartridge
     * bytes, so the order only decides which copy is read. */
    if (s_residency) {
        uint32_t sizes[SOR2_RES_PACKS];
        for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
            snprintf(path, sizeof path, "%s/%s", dir, g_sor2_res_names[p]);
            s_res_blob[p] = nr_read_file(path, &size);
            sizes[p] = (uint32_t)size;
        }
        sor2_res_init(sizes, s_res_region, s_res_area[0], s_res_area[1]);
        sor2_close_packs();
        (void)sor2_res_update();
        return;
    }
    static const char *const k_packs[] = { "MENU.PAK", "STG1.PAK", "COMMON.PAK", "OBJ1.PAK", "OBJ2.PAK",
                                           "P_AXEL.PAK", "P_BLAZE.PAK", "P_MAX.PAK", "P_SKATE.PAK",
                                           "ENDING.PAK", "STG2.PAK", "STG3.PAK", "STG4.PAK", "STG5.PAK",
                                           "STG6.PAK", "STG7.PAK", "STG8.PAK", "OBJ3.PAK", "OBJ4.PAK",
                                           "OBJ5.PAK", "OBJ6.PAK", "OBJ7.PAK" };
    for (size_t i = 0; i < sizeof k_packs / sizeof k_packs[0]; i++) {
        snprintf(path, sizeof path, "%s/%s", dir, k_packs[i]);
        uint8_t *blob = nr_read_file(path, &size); /* kept: the pack is read in place */
        if (sor2_open_pack(blob, (uint32_t)size) != SAT_SPAK_OK) {
            fprintf(stderr, "%s: not a valid SPAK\n", path);
            exit(2);
        }
    }
}

/* The script's first `ticks` ticks (all of it for 0), one span a line, for
 * the reference; the native side's copy is cut to the same length. */
static bool write_script(const char *path, unsigned long ticks) {
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        perror(path);
        return false;
    }
    unsigned long left = ticks;
    size_t kept = 0u;
    for (; kept < s_span_n && (ticks == 0u || left != 0u); kept++) {
        pad_span_t *span = &s_spans[kept];
        if (ticks != 0u) {
            if (span->ticks > left) span->ticks = (unsigned)left;
            left -= span->ticks;
        }
        fprintf(f, "%u:", span->ticks);
        for (unsigned p = 0; p < 2u; p++) {
            if (p == 1u) fputc('/', f);
            if (span->pad[p] == 0u) fputc('-', f);
            for (unsigned b = 0; b < 12u; b++) {
                if ((span->pad[p] & (1u << b)) != 0u) fputc(PAD_SCRIPT_LETTERS[b], f);
            }
        }
        fputc('\n', f);
    }
    s_span_n = kept;
    if (fclose(f) != 0) return false;
    if (ticks != 0u && left != 0u) {
        fprintf(stderr, "the script has fewer than %lu ticks\n", ticks);
        return false;
    }
    return true;
}

int main(int argc, char **argv) {
    unsigned long ticks = 0u;
    const char *native_script = NULL;
    int i = 1;
    for (; i < argc && argv[i][0] == '-'; i++) {
        if (strcmp(argv[i], "--hold-life") == 0) {
            s_hold_life = true;
        } else if (strcmp(argv[i], "--start-stage") == 0 && i + 1 < argc) {
            s_start_stage = (unsigned)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--d3-census") == 0) {
            s_d3_census = true;
        } else if (strcmp(argv[i], "--residency") == 0) {
            s_residency = true;
        } else if (strcmp(argv[i], "--resync") == 0) {
            s_resync = true;
        } else if (strcmp(argv[i], "--jpeu") == 0 && i + 1 < argc) {
            if (!load_map(argv[++i])) {
                fprintf(stderr, "%s: no shift table\n", argv[i]);
                return 2;
            }
            g_sor2_jpeu = true;
        } else if (strcmp(argv[i], "--region") == 0 && i + 1 < argc) {
            ++i;
            s_japan = strcmp(argv[i], "j") == 0;
            s_pal = strcmp(argv[i], "e") == 0;
        } else if (strcmp(argv[i], "--must-run") == 0 && i + 1 < argc && s_must_n < 8u) {
            s_must[s_must_n++].us = (uint32_t)strtoul(argv[++i], NULL, 16);
        } else if (strcmp(argv[i], "--ticks") == 0 && i + 1 < argc) {
            ticks = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--native-script") == 0 && i + 1 < argc) {
            native_script = argv[++i];
        } else if (strcmp(argv[i], "--wram-at") == 0 && i + 2 < argc) {
            s_wram_at = strtol(argv[i + 1], NULL, 10);
            s_wram_at_path = argv[i + 2];
            i += 2;
        } else {
            break;
        }
    }
    if (argc - i != 4) {
        fprintf(stderr, "Usage: %s [--hold-life] [--region j|u|e] [--jpeu MAP] [--ticks N] [--wram-at TICK FILE] [--native-script FILE] [--resync] "
                "[--must-run PC]... ROM PACK_DIR SCRIPT OUT_DIR\n",
                argv[0]);
        return 2;
    }
    for (size_t k = 0; k < s_must_n; k++) s_must[k].pc = us_to_jp(s_must[k].us); /* the map, if any, is read */
    const char *rom_path = argv[i], *pack_dir = argv[i + 1], *script = argv[i + 2], *out = argv[i + 3];
    size_t rom_size;
    s_rom = nr_read_file(rom_path, &rom_size);
    s_rom_size = (uint32_t)rom_size;
    open_packs(pack_dir);
    size_t cap = 0u;
    if (!pad_script_load(script, &s_spans, &s_span_n, &cap)) return 2;

    char cut[4096], run_dir[4096];
    snprintf(cut, sizeof cut, "%s/native-run-script.txt", out);
    snprintf(run_dir, sizeof run_dir, "%s/native-run-mdrt", out);
    if (!write_script(cut, ticks)) return 2;
    if (native_script != NULL) {
        /* The failure case: the native side's pads from another script. */
        unsigned long total = 0u;
        for (size_t k = 0; k < s_span_n; k++) total += s_spans[k].ticks;
        free(s_spans);
        s_spans = NULL;
        s_span_n = cap = 0u;
        if (!pad_script_load(native_script, &s_spans, &s_span_n, &cap)) return 2;
        snprintf(cut, sizeof cut, "%s/native-run-script2.txt", out);
        if (!write_script(cut, total)) return 2;
        (void)remove(cut);
        snprintf(cut, sizeof cut, "%s/native-run-script.txt", out);
    }

    if (getenv("NR_SND_SOAK") != NULL) s_soak_tick = strtol(getenv("NR_SND_SOAK"), NULL, 10);
    memset(g_wram, 0, sizeof g_wram);
    sor2_sat_io_reset();
    sor2_sat_io_set_version(s_japan ? SOR2_SAT_VERSION_JP : (uint8_t)(SOR2_SAT_VERSION | (s_pal ? 0x40u : 0u)));
    /* JP/EU on an export console is Europe at 60 Hz: the native side passes
     * the region lock (D-132); its reference is a lock-passed copy
     * (tools/host_ref/sor2_eu_lockpass.py). */
    g_sor2_lock_bypass = g_sor2_jpeu && !s_japan && !s_pal;
    const sor2_vdp_sink_t sink = vdp_shadow_sink(&s_shadow);
    sor2_vdp_port_init(&sink);
    drv_init();
    static uint8_t stack[1u << 20];
    sor_fiber_init(&s_fiber, stack, sizeof stack, logic, NULL);

    char *args[16];
    int n = 0;
    args[n++] = argv[0];
    args[n++] = "--no-ppm";
    args[n++] = "--lag-free";
    args[n++] = "--timing";
    args[n++] = "exact";
    if (s_hold_life) args[n++] = "--hold-life";
    static char stage_arg[4];
    if (s_start_stage != 0u) {
        snprintf(stage_arg, sizeof(stage_arg), "%u", s_start_stage);
        args[n++] = "--start-stage";
        args[n++] = stage_arg;
    }
    args[n++] = "--script";
    args[n++] = cut;
    args[n++] = s_japan ? "ntsc-j" : "ntsc-u";
    args[n++] = (char *)rom_path;
    args[n++] = run_dir;
    args[n] = NULL;
    const int rc = run_mdrt_main(n, args);
    (void)rmdir(run_dir);
    (void)remove(cut);
    if (s_residency) {
        const sor2_res_stats_t *const r = sor2_res_stats();
        printf("residency: %u loads (%u bytes), %u copies, %u read over frames (%u finished by a miss), "
               "%u misses, %u failures (last %04X), %u from the map-block slot\n",
               (unsigned)r->loads, (unsigned)r->bytes, (unsigned)r->copies, (unsigned)r->requests,
               (unsigned)r->waits, (unsigned)r->misses, (unsigned)r->failures, (unsigned)r->last_fail,
               (unsigned)r->slot_hits);
        if (r->failures != 0u) s_failed = true;
    }
    if (s_soak_tick >= 0) printf("soak: %lu requests compared, %lu differ\n", s_soak_calls, s_soak_fail);
    if (s_snd_ab_calls != 0u) {
        printf("native sound: %lu calls compared, %lu differ\n", s_snd_ab_calls, s_snd_ab_fail);
    }
    if (s_pal) printf("pal: %lu ticks compared with the native V30 bit set\n", s_pal_v30);
    for (size_t k = 0; k < s_must_n; k++) {
        if (s_must[k].ran) continue;
        printf("the reference never ran $%06X\n", (unsigned)s_must[k].us);
        s_failed = true;
    }
    const bool pass = rc == 0 && !s_failed && s_resynced == 0u && s_lag_mismatch == 0u;
    printf("native run %s: %lu ticks compared (0-%lu), %llu bytes, stack floor $FF%04X, "
           "%lu frame waits, %lu VBlank interrupts (%lu with VInt off), %lu sound driver calls, "
           "%lu driver device reads, %lu ticks lost by the rule (first %lu), %lu reference lag ticks, "
           "%lu lost-tick mismatches, %lu ticks differed; "
           "enemy handler calls %lu, with another D3.B on the 68000 %lu\n",
           pass ? "pass" : "FAIL", s_ticks, s_ticks != 0u ? s_ticks - 1u : 0u, s_bytes, (unsigned)s_floor,
           s_waits, s_vblanks, s_vblank_vint_off, s_sound_calls, s_drv_reads, s_lost_ticks, s_first_lost, s_lag_ticks,
           s_lag_mismatch, s_resynced, s_d3_calls, s_d3_differ);
    return pass ? 0 : 1;
}
