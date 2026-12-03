#include <yaul.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "md_bus.h"
#include "mdrt_profile.h"
#include "saturn_video.h"
#ifdef PORT_RENDER_NATIVE
#include "sor2_tables.h"
#endif
#ifdef BENCH_VERIFY
/* "VSEQ" "MARK", then the video digest at frames 1,000, 2,000, ... (EXP-0098). */
static volatile uint32_t bench_vseq_marks[202 + 800] = { UINT32_C(0x56534551), UINT32_C(0x4D41524B) };
#endif

/* PORT_SOUND=0 builds without game sound (EXP-0030). */
#ifndef PORT_SOUND
#define PORT_SOUND 1
#endif
#if PORT_SOUND
#include "saturn_sound.h"
#endif

/*
 * Low WRAM holds the guest VRAM copy and, from 0x00280000, the cartridge
 * image read from ROM.BIN on the disc at boot (EXP-0022). Benchmark builds
 * keep their per-frame timing dump between the two (EXP-0032), and the
 * video conversion its VRAM mirror just below the cartridge image
 * (saturn_video.h, EXP-0064). High WRAM keeps
 * the program, translated code, the CPU/VDP state and the 68k RAM buffer,
 * since the CPU state is stored to on almost every instruction (EXP-0023).
 */
#define LOW_WRAM_VRAM_ADDR 0x00200000UL
#define LOW_WRAM_ROM_ADDR 0x00280000UL
#define LOW_WRAM_ROM_MAX 0x00080000UL
#define LOW_WRAM_DUMP_ADDR 0x00210000UL

_Static_assert(MD_VRAM_SIZE <= LOW_WRAM_ROM_ADDR - LOW_WRAM_VRAM_ADDR,
    "Low WRAM VRAM overlaps the cartridge image");
#ifdef PORT_VRAM_HIGH
#ifndef PORT_GAME_SOR2
#error "VRAM_HIGH=1 is for the second game (EXP-0069)"
#endif
_Static_assert(SATURN_VIDEO_SHADOW_ADDR + SATURN_VIDEO_SHADOW_SIZE <= LOW_WRAM_ROM_ADDR,
#else
_Static_assert(LOW_WRAM_VRAM_ADDR + MD_VRAM_SIZE <= SATURN_VIDEO_SHADOW_ADDR &&
        SATURN_VIDEO_SHADOW_ADDR + SATURN_VIDEO_SHADOW_SIZE <= LOW_WRAM_ROM_ADDR,
#endif
    "the video conversion's VRAM mirror overlaps Low WRAM in use");

#ifdef PORT_GAME_SOR2
/*
 * The second game (build.sh GAME=sor2, EXP-0048). Its 2 MiB cartridge does
 * not fit beside the program in work RAM: it is read from ROM.BIN in parts
 * of LOW_WRAM_ROM_MAX through Low WRAM at LOW_WRAM_ROM_ADDR and copied to
 * the 4 MiB extended RAM cartridge (A-bus CS0, 0x02400000-0x027FFFFF, ID
 * byte 0x5C at 0x24FFFFFF: libyaul's dram-cart.h; docs/references.md). The
 * game reads it through the cache; nothing writes it after the copy.
 */
#define CART_RAM_ADDR 0x02400000UL
#define CART_RAM_THROUGH 0x22400000UL
#define CART_RAM_SIZE 0x00400000UL
#ifdef BENCH_FRAMES
/*
 * BENCH_FRAMES=1 (EXP-0067), emulator runs only: every frame's step,
 * conversion and whole-frame FRT/128 ticks (saturating) and the VBlanks
 * since the previous frame, as four big-endian 16-bit words, in the RAM
 * cartridge's upper 2 MiB, which the 2 MiB game image leaves free. After the
 * route a 16-byte header goes in front: "SFR1", the frame count and the final
 * work RAM digest (32-bit each), then 4 bytes of zero. Mednafen's save state
 * (-autosave 1) holds the cartridge's RAM; tools/saturn/frame_records.py
 * reads it.
 */
#define BENCH_FRAMES_ADDR (CART_RAM_THROUGH + 0x00200000UL)
enum { BENCH_FRAMES_HEADER = 16u, BENCH_FRAMES_MAX = (0x00200000u - 16u) / 8u };
#endif
#ifdef PORT_NATIVES
/* The second game's native routines (src/native/sor2, EXP-0043, EXP-0047). */
#include "native/sor2/sor2.h"
#endif
#if defined(BENCH_FRAMES) && defined(PORT_SLAVE_SPRITES)
/* EXP-0081 block, at the end of the frame records' 2 MiB: "SLV1", then
 * 32-bit values as two 16-bit words, high first (tools/saturn/slave_records.py). */
#define SLV_BLOCK_OFF 0x001FF000UL
static inline uint16_t
slv_byte(uint16_t ticks)
{
    if (ticks == 0xFFFFu) {
        return 0xFFu; /* nothing built (or no join) this frame */
    }
    return ticks / 2u > 0xFEu ? 0xFEu : (uint16_t)(ticks / 2u);
}
#endif
#if defined(BENCH_FRAMES) && !defined(PORT_BENCH)
#error "BENCH_FRAMES=1 needs PORT_BENCH=1"
#endif
#if defined(BENCH_HEAVY) || defined(BENCH_DUMP) || defined(BENCH_CARD) || defined(BENCH_CCR_MATRIX)
#error "PORT_GAME_SOR2 takes none of BENCH_HEAVY, BENCH_DUMP, BENCH_CARD and BENCH_CCR_MATRIX"
#endif
#ifdef PORT_NATIVES
#define BENCH_GAME_TAG "SOR2 NAT"
#else
#define BENCH_GAME_TAG "SOR2"
#endif
#else
#if defined(PORT_NATIVES)
#error "PORT_NATIVES needs PORT_GAME_SOR2"
#endif
#define BENCH_GAME_TAG "SOR1"
#endif

static md_system_t s_system __aligned(16);
#if PORT_SOUND
static unsigned s_sound_tries; /* SNDON tries the sound CPU took; 0: never ran */
#endif

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);
/* The timing mode the translated code was generated for (aot_gen.c). */
extern const uint8_t m68k_aot_timing;

/* The 68000 timing mode, an m68k_timing_t (build.sh TIMING, EXP-0035). */
#ifndef MDRT_TIMING
#define MDRT_TIMING 0
#endif
#if MDRT_TIMING == 2
/* Transfer timing's static test points, from tools.m68k.test_points (build.sh). */
extern const uint32_t mdrt_test_points[];
extern const uint32_t mdrt_test_point_count;
#endif

uint8_t port_wram[MD_WRAM_SIZE] __aligned(32); /* natives address it directly (NAT_FIXED_WRAM, EXP-0094) */
#ifdef PORT_SLAVE_CACHE
/* Set by the slave when it runs slave_cache_on, read through the cache-through
 * address (EXP-0055). */
static volatile uint32_t s_slave_ran;
#define SLAVE_RAN (*(volatile uint32_t *)((uintptr_t)&s_slave_ran | 0x20000000UL))
#endif
#ifdef PORT_SLAVE_SPRITES
#if defined(PORT_SSHOFF) || defined(PORT_SLAVE_CACHE)
#error "SLAVE_SPRITES=1 chooses the slave's state at boot: drop PORT_SSHOFF and PORT_SLAVE_CACHE"
#endif
/* EXP-0081: the mode read from MODE.BIN ('A', 'B' or 'C'). */
static uint8_t s_slave_mode;
#endif
static volatile uint32_t g_vblank_count;
static volatile uint32_t g_perf_step_ticks;
static volatile uint32_t g_perf_sync_ticks;
static volatile uint32_t g_perf_frames;

#ifdef PORT_BENCH
static volatile uint32_t g_vblank_ticks;
static volatile uint16_t g_vblank_frt;
#endif

/*
 * BENCH_CCR=n runs the benchmark route under one setting of the master
 * SH-2's cache control register: 0 normal, 1 data replacement disabled (the
 * cache holds code only), 2 instruction replacement disabled (data only),
 * 3 two-way mode (half the cache). BENCH_CCR_MATRIX=1 runs the route four
 * times, settings 0 to 3, restarting the emulated system between runs
 * (EXP-0035, cache.md).
 */
#if defined(BENCH_CCR) || defined(BENCH_CCR_MATRIX)
#if !defined(PORT_BENCH)
#error "BENCH_CCR and BENCH_CCR_MATRIX need PORT_BENCH"
#endif
#if defined(PORT_CPU_ONCHIP) && (defined(BENCH_CCR) || defined(BENCH_CCR_MATRIX))
#error "CPU_ONCHIP sets the cache mode itself: drop BENCH_CCR and BENCH_CCR_MATRIX"
#endif
#ifdef PORT_CPU_ONCHIP
_Static_assert(sizeof(m68k_t) <= 2048u, "the CPU state must fit the 2 KiB of on-chip RAM");
#endif
#if defined(BENCH_CCR) && defined(BENCH_CCR_MATRIX)
#error "BENCH_CCR and BENCH_CCR_MATRIX are exclusive"
#endif
#if defined(BENCH_SAMPLE) || defined(MDRT_PROFILE) || defined(BENCH_DUMP)
#error "BENCH_CCR and BENCH_CCR_MATRIX do not combine with BENCH_SAMPLE, MDRT_PROFILE or BENCH_DUMP"
#endif
#if defined(BENCH_CCR) && (BENCH_CCR < 0 || BENCH_CCR > 3)
#error "BENCH_CCR is 0, 1, 2 or 3"
#endif
#endif
/*
 * BENCH_CHAOS=n, for emulator runs only (EXP-0041). 1: the sampler's FRT
 * interrupt runs through the whole route with a period that changes on every
 * interrupt (5 to 60 ticks, sampler.c), so the route meets interrupts at
 * varying phases. 2: the same, and every wrapper of a BIOS-dispatched SCU
 * handler writes junk to MACH/MACL where the guard would restore them,
 * forcing the fault of EXP-0034. The report says CHAOS n.
 */
#ifdef BENCH_CHAOS
#if BENCH_CHAOS != 1 && BENCH_CHAOS != 2
#error "BENCH_CHAOS is 1 or 2"
#endif
#if !defined(PORT_BENCH) || !defined(BENCH_CHECK)
#error "BENCH_CHAOS needs PORT_BENCH and BENCH_CHECK: the checks are what it tests"
#endif
#if !defined(BENCH_SAMPLE)
#error "BENCH_CHAOS drives the sampler's interrupt: build with BENCH_SAMPLE (build.sh sets it)"
#endif
#endif

#ifdef BENCH_CCR_MATRIX
/* Set while the matrix restarts the sound CPU: SNDOFF and SNDON are SMPC
 * commands, which the per-VBlank INTBACK could collide with (EXP-0034). */
static volatile bool s_intback_paused;
#endif

/*
 * Frame pacing. The default, PORT_PACING=2, steps ahead (EXP-0087, below);
 * PORT_PACING=1 is the earlier pacing (EXP-0025). In PORT_PACING=1 a guest
 * frame is due at the VBlank after the one
 * it started at. A frame that is ready in time is handed to the VDPs and
 * the display is waited for, as before. A late frame is handed over without
 * waiting, so it shows at the next VBlank and the following frame starts at
 * once; when the VDPs still hold the previous hand-over it is dropped
 * instead. The schedule is absolute: late frames run back to back until the
 * game is on time again, by up to PACE_MAX_DEBT refreshes (EXP-0027), so
 * the game keeps its speed through short bursts of slow frames, and when
 * every frame runs over it slows only by the overrun. PORT_PACING=0 waits
 * for the display after every frame.
 *
 * PORT_PACING=2 (EXP-0087, the default since then) steps ahead instead: every frame is handed over
 * and the next frame's 68000 step starts at once, without waiting for the
 * display. Its conversion then waits until the frame before it has been
 * committed at its VBlank (saturn_video_present), so the single set of
 * staged changes is never overwritten, as on the late path above. The
 * time a frame's step leaves before its VBlank goes to the next frame's
 * step, so one slow frame no longer costs a refresh; every frame is shown,
 * none dropped, and the game slows only when frames are slow on average.
 */
#ifndef PORT_PACING
#define PORT_PACING 2
#endif

enum { REFRESH_TICKS = 3507, PACE_SLACK_TICKS = 150, PACE_MAX_DEBT = 6 };

static volatile uint32_t g_vblank_in_count;
static volatile uint16_t g_vblank_in_frt;

typedef struct {
    uint32_t due;        /* VBlank-in count at which the current frame is shown */
    uint32_t handed;     /* VBlank-in count at the last hand-over to the VDPs */
    uint16_t convert;    /* the last conversion's FRT/128 ticks */
} pace_t;

/*
 * The BIOS calls SCU interrupt handlers (vectors 0x40-0x5F, registered with
 * SYS_SETSINT, its table at 0x06000900) saving r0-r7, PR and GBR but not
 * MACH/MACL. Yaul's VBlank and peripheral handlers multiply, so an interrupt
 * between a multiply and the read of its result corrupted it, and with it
 * the emulated game, at random on the console (EXP-0034). Each handler in the
 * table is called through a wrapper that saves them. Call scu_ihr_guard
 * after the handlers are registered, and every frame for later ones.
 */
#define BIOS_SCU_IHR_TABLE 0x06000900UL
#define SCU_VECTOR_FIRST 0x40u
#define SCU_VECTORS 32u
typedef void (*scu_ihr_t)(void);
static volatile scu_ihr_t s_scu_ihr[SCU_VECTORS];

#ifdef BENCH_IRQ_TIME
/*
 * BENCH_IRQ_TIME=1 (EXP-0084): FRT/128 ticks and calls of each SCU
 * interrupt handler (Yaul's, with the port's callbacks inside), and the
 * ticks of the port's own VBlank-in work, so the report can show what
 * Yaul's handlers cost a frame. A nested interrupt counts in both handlers.
 */
static volatile uint32_t s_irq_ticks[SCU_VECTORS];
static volatile uint32_t s_irq_calls[SCU_VECTORS];
static volatile uint32_t s_irq_cb_ticks;
#endif

static inline __attribute__((always_inline)) void
scu_ihr_call(unsigned vector)
{
    uint32_t mach;
    uint32_t macl;
    __asm__ volatile("sts mach,%0\n\tsts macl,%1" : "=r"(mach), "=r"(macl));
#ifdef BENCH_IRQ_TIME
    const uint16_t irq_t0 = cpu_frt_count_get();
    s_scu_ihr[vector]();
    s_irq_ticks[vector] += (uint16_t)(cpu_frt_count_get() - irq_t0);
    s_irq_calls[vector]++;
#else
    s_scu_ihr[vector]();
#endif
#if defined(BENCH_CHAOS) && BENCH_CHAOS == 2
    /* BENCH_CHAOS=2: the fault of EXP-0034, forced (no restore). */
    (void)mach;
    (void)macl;
    __asm__ volatile("lds %0,mach\n\tlds %1,macl"
        : : "r"(UINT32_C(0xDEADBEEF)), "r"(UINT32_C(0x0BADF00D)));
#else
    __asm__ volatile("lds %0,mach\n\tlds %1,macl" : : "r"(mach), "r"(macl));
#endif
}

#define SCU_WRAP(n) static void scu_wrap_##n(void) { scu_ihr_call(n); }
SCU_WRAP(0)
SCU_WRAP(1)
SCU_WRAP(2)
SCU_WRAP(3)
SCU_WRAP(4)
SCU_WRAP(5)
SCU_WRAP(6)
SCU_WRAP(7)
SCU_WRAP(8)
SCU_WRAP(9)
SCU_WRAP(10)
SCU_WRAP(11)
SCU_WRAP(12)
SCU_WRAP(13)
SCU_WRAP(14)
SCU_WRAP(15)
SCU_WRAP(16)
SCU_WRAP(17)
SCU_WRAP(18)
SCU_WRAP(19)
SCU_WRAP(20)
SCU_WRAP(21)
SCU_WRAP(22)
SCU_WRAP(23)
SCU_WRAP(24)
SCU_WRAP(25)
SCU_WRAP(26)
SCU_WRAP(27)
SCU_WRAP(28)
SCU_WRAP(29)
SCU_WRAP(30)
SCU_WRAP(31)
static const scu_ihr_t k_scu_wraps[SCU_VECTORS] = { scu_wrap_0, scu_wrap_1, scu_wrap_2, scu_wrap_3, scu_wrap_4, scu_wrap_5, scu_wrap_6, scu_wrap_7, scu_wrap_8, scu_wrap_9, scu_wrap_10, scu_wrap_11, scu_wrap_12, scu_wrap_13, scu_wrap_14, scu_wrap_15, scu_wrap_16, scu_wrap_17, scu_wrap_18, scu_wrap_19, scu_wrap_20, scu_wrap_21, scu_wrap_22, scu_wrap_23, scu_wrap_24, scu_wrap_25, scu_wrap_26, scu_wrap_27, scu_wrap_28, scu_wrap_29, scu_wrap_30, scu_wrap_31 };

static void
scu_ihr_guard(void)
{
    volatile uint32_t *const table =
        (volatile uint32_t *)(BIOS_SCU_IHR_TABLE + 4u * SCU_VECTOR_FIRST);
    for (unsigned v = 0; v < SCU_VECTORS; v++) {
        const scu_ihr_t handler = (scu_ihr_t)table[v];
        if (handler != k_scu_wraps[v]) {
            s_scu_ihr[v] = handler; /* before the wrapper can be called */
            table[v] = (uint32_t)k_scu_wraps[v];
        }
    }
}

static void
on_vblank_in(void *context)
{
    (void)context;
    g_vblank_in_frt = cpu_frt_count_get();
    g_vblank_in_count++;
#ifdef BENCH_IRQ_TIME
    saturn_video_vblank_in(); /* the conversion's VBlank writes (EXP-0064) */
    s_irq_cb_ticks += (uint16_t)(cpu_frt_count_get() - g_vblank_in_frt);
#else
    saturn_video_vblank_in(); /* the conversion's VBlank writes (EXP-0064) */
#endif
}

static void
pace_init(pace_t *pace)
{
    pace->due = g_vblank_in_count + 1u;
    pace->handed = g_vblank_in_count - 1u;
    pace->convert = 0u;
}

static void
pace_hand_over(pace_t *pace, md_vdp_t *vdp)
{
    const uint16_t start = cpu_frt_count_get();
    saturn_video_present(vdp);
    pace->convert = (uint16_t)(saturn_video_convert_end_frt - start);
    pace->handed = g_vblank_in_count;
}

/*
 * Forget lateness beyond PACE_MAX_DEBT refreshes when the next frame would
 * otherwise be due before `now`. Within the limit, late frames run without
 * waiting and drop their display until the schedule is met again, so short
 * bursts of slow frames do not slow the game (EXP-0027).
 */
static void
pace_limit_debt(pace_t *pace, uint32_t now)
{
    if ((int32_t)(now - pace->due) > (int32_t)PACE_MAX_DEBT) {
        pace->due = now - PACE_MAX_DEBT;
    }
}

/* Show the frame just emulated; returns false when it was dropped. */
static bool
pace_present(pace_t *pace, md_vdp_t *vdp, bool pacing)
{
#if PORT_PACING == 2
    (void)pacing;
    pace_hand_over(pace, vdp);
    return true;
#endif
    uint32_t count;
    uint16_t since;
    do {
        count = g_vblank_in_count;
        since = (uint16_t)(cpu_frt_count_get() - g_vblank_in_frt);
    } while (count != g_vblank_in_count);
    const int32_t behind = (int32_t)(count - pace->due);
    const uint32_t needed = (uint32_t)since + pace->convert + PACE_SLACK_TICKS;
    const bool late = behind >= 0 || (behind == -1 && needed > REFRESH_TICKS);
    const bool held = count == pace->handed;

    if (!pacing) {
        pace_hand_over(pace, vdp);
        saturn_video_wait();
        pace->due = g_vblank_in_count + 1u;
        return true;
    }
    if (!late && !held) {
        /*
         * In time: hand over and wait for the display. The schedule stays
         * absolute (EXP-0027): when the conversion runs past the VBlank the
         * frame was due at, the next frames start late and catch up.
         */
        pace_hand_over(pace, vdp);
        saturn_video_wait();
        pace->due++;
        pace_limit_debt(pace, g_vblank_in_count + 1u);
        return true;
    }
    if (!late) {
        /*
         * Caught up while the VDPs hold a late frame: let that one show and
         * drop this one, so the display does not stay a frame behind.
         */
        saturn_video_wait();
        pace->due = g_vblank_in_count + 1u;
        return false;
    }
    /* Late: never wait, and catch up by up to PACE_MAX_DEBT refreshes. */
    pace->due++;
    pace_limit_debt(pace, count);
    if (held) {
        return false;
    }
    pace_hand_over(pace, vdp);
    return true;
}

static void
on_vblank_out(void *context)
{
    (void)context;
#ifdef PORT_BENCH
    const uint16_t tick = cpu_frt_count_get();
    g_vblank_ticks += (uint16_t)(tick - g_vblank_frt);
    g_vblank_frt = tick;
#endif
    g_vblank_count++;
#ifdef BENCH_CCR_MATRIX
    if (s_intback_paused) {
        return;
    }
#endif
    smpc_peripheral_intback_issue();
}

static uint16_t
read_saturn_pad_as_md(unsigned int port, bool *out_l_held)
{
    smpc_peripheral_digital_t pad = { 0 };
    smpc_peripheral_digital_port(port, &pad);
    if (!pad.connected) {
        if (out_l_held != NULL) {
            *out_l_held = false;
        }
        return 0u;
    }

    if (out_l_held != NULL) {
        *out_l_held = pad.pressed.button.l != 0;
    }

    uint16_t mask = 0u;
    if (pad.pressed.button.up) {
        mask |= MD_BTN_UP;
    }
    if (pad.pressed.button.down) {
        mask |= MD_BTN_DOWN;
    }
    if (pad.pressed.button.left) {
        mask |= MD_BTN_LEFT;
    }
    if (pad.pressed.button.right) {
        mask |= MD_BTN_RIGHT;
    }
    if (pad.pressed.button.a || pad.pressed.button.x) {
        mask |= MD_BTN_A;
    }
    if (pad.pressed.button.b || pad.pressed.button.y) {
        mask |= MD_BTN_B;
    }
    if (pad.pressed.button.c || pad.pressed.button.z) {
        mask |= MD_BTN_C;
    }
    if (pad.pressed.button.start) {
        mask |= MD_BTN_START;
    }
    return mask;
}

#if defined(BENCH_HEAVY) && !defined(BENCH_COMBAT)
#error "BENCH_HEAVY needs BENCH_COMBAT: the heavy route continues the combat route"
#endif
#if defined(BENCH_HEAVY) && defined(BENCH_DUMP)
#error "BENCH_HEAVY's 5,400 records do not fit the backup RAM of BENCH_DUMP"
#endif

#ifdef PORT_BENCH
/*
 * Scripted-route benchmark (EXP-0022): the EXP-0004 route with pad 1 driven
 * from this table, timing each guest frame with the FRT extended by VBlank.
 */
typedef struct {
    uint16_t frames;
    uint16_t mask;
} bench_span_t;

#ifdef PORT_GAME_SOR2
#define BENCH_SIX_ROWS
#if __has_include("bench_route.inc")
#include "bench_route.inc"
#else
/*
 * The second game: EXP-0042's 9,300-frame route (tools/mdrt/sor2_parity.sh)
 * cut at frame 9,000. Boot and menus (1,860 frames), eleven 620-frame blocks
 * of walking right and punching, and the first 320 frames of a twelfth.
 */
#define R_ MD_BTN_RIGHT
#define B_ MD_BTN_B
#define RB_ (MD_BTN_RIGHT | MD_BTN_B)
#define BLOCK_HEAD { 200, R_ }, { 20, RB_ }, { 20, R_ }, { 20, RB_ }, { 20, R_ }, \
    { 20, RB_ }, { 20, R_ },
#define BLOCK BLOCK_HEAD { 20, B_ }, { 20, B_ }, { 20, RB_ }, { 20, R_ }, { 20, RB_ }, \
    { 20, B_ }, { 20, RB_ }, { 20, R_ }, { 20, B_ }, { 20, RB_ }, { 20, B_ }, { 20, RB_ }, \
    { 20, B_ }, { 40, R_ },
static const bench_span_t k_route[] = {
    { 300, 0 }, { 300, 0 }, { 300, 0 }, { 12, MD_BTN_START }, { 200, 0 },
    { 12, MD_BTN_START }, { 200, 0 }, { 12, MD_BTN_START }, { 200, 0 },
    { 12, MD_BTN_START }, { 300, 0 }, { 12, MD_BTN_START },
    BLOCK BLOCK BLOCK BLOCK BLOCK BLOCK BLOCK BLOCK BLOCK BLOCK BLOCK
    BLOCK_HEAD
};
#undef BLOCK
#undef BLOCK_HEAD
#undef RB_
#undef B_
#undef R_
/*
 * Six windows in BENCH_HEAVY's compact rows: boot to the first fights, three
 * or four enemies (EXP-0042's 2401-3000), the walk on, one or two enemies
 * (6001-6600), the walk on, the alley (8401-9000).
 */
static const uint16_t k_window_end[] = { 2400, 3000, 6000, 6600, 8400, 9000 };
#endif
#else
static const bench_span_t k_route[] = {
    { 360, 0 }, { 12, MD_BTN_START }, { 90, 0 }, { 12, MD_BTN_START }, { 90, 0 },
    { 12, MD_BTN_START }, { 90, 0 }, { 12, MD_BTN_START }, { 420, 0 },
    { 60, MD_BTN_RIGHT }, { 60, 0 }, { 12, MD_BTN_START }, { 420, 0 },
    { 60, MD_BTN_RIGHT }, { 60, 0 }, { 90, MD_BTN_RIGHT }, { 60, 0 },
#ifdef BENCH_COMBAT
    { 180, MD_BTN_RIGHT }, { 120, MD_BTN_RIGHT | MD_BTN_B },
#define ATTACK { 30, MD_BTN_RIGHT }, { 30, MD_BTN_RIGHT | MD_BTN_B }
    ATTACK, ATTACK, ATTACK, ATTACK, ATTACK, ATTACK,
#undef ATTACK
#ifdef BENCH_HEAVY
/*
 * BENCH_HEAVY=1: EXP-0038's heavy route cut at frame 5400 (route_parity.sh
 * --heavy). One mash is 80 frames: left, B three times, right, B three times.
 */
#define MASH { 4, MD_BTN_LEFT }, { 6, MD_BTN_B }, { 6, 0 }, { 6, MD_BTN_B }, { 6, 0 }, \
    { 6, MD_BTN_B }, { 6, 0 }, { 4, MD_BTN_RIGHT }, { 6, MD_BTN_B }, { 6, 0 },          \
    { 6, MD_BTN_B }, { 6, 0 }, { 6, MD_BTN_B }, { 6, 0 },
    /* 2581-2980: the first group of enemies; 2981-3220: walk to the bar. */
    MASH MASH MASH MASH MASH
    { 240, MD_BTN_RIGHT },
    /* 3221-4660: waves of punks at the L'Devo bar. */
    MASH MASH MASH MASH MASH MASH MASH MASH MASH
    MASH MASH MASH MASH MASH MASH MASH MASH MASH
    /* 4661-4672: the police special. */
    { 12, MD_BTN_A }, { 48, 0 },
    /* 4721-5400: eight and a half mashes. */
    MASH MASH MASH MASH MASH MASH MASH MASH
    { 4, MD_BTN_LEFT }, { 6, MD_BTN_B }, { 6, 0 }, { 6, MD_BTN_B }, { 6, 0 },
    { 6, MD_BTN_B }, { 6, 0 },
#undef MASH
#endif
#endif
};

/* Boot and opening, title and menus, Stage 1 (frame numbers are 1-based). */
#ifdef BENCH_HEAVY
/*
 * Boot to Stage 1 as one window, combat, the stretch before the fight, the
 * fight at the bar (EXP-0038's 3246-3905), the stretch before the special,
 * the police special (4741-5400).
 */
#define BENCH_SIX_ROWS
static const uint16_t k_window_end[] = { 1920, 2580, 3245, 3905, 4740, 5400 };
#else
static const uint16_t k_window_end[] = { 360, 1100, 1920,
#ifdef BENCH_COMBAT
    2580,
#endif
};
#endif
#endif /* PORT_GAME_SOR2 */
/*
 * One refresh is 3,507 FRT/128 ticks in the 320-pixel mode (26.8 MHz system
 * clock), measured as the time between display syncs (EXP-0025). EXP-0022 to
 * EXP-0024 used 3,729, the figure for the 352-pixel mode's 28.6 MHz clock.
 */
enum { BENCH_WINDOWS = sizeof(k_window_end) / sizeof(k_window_end[0]), BUDGET_TICKS = 3507 };

typedef struct {
    uint32_t frames;
    uint32_t step_ticks;
    uint32_t step_max;
    uint32_t video_ticks;
    uint32_t convert_ticks;
    uint32_t over_budget;
    uint32_t vblanks;
} bench_window_t;

/* VBlank sampling extends the 16-bit FRT across long steps. */
static uint32_t
bench_ticks(void)
{
    uint32_t count;
    uint32_t ticks;
    do {
        count = g_vblank_count;
        const uint32_t base = g_vblank_ticks;
        const uint16_t last = g_vblank_frt;
        ticks = base + (uint16_t)(cpu_frt_count_get() - last);
    } while (count != g_vblank_count);
    return ticks;
}

#ifdef MDRT_PROFILE
uint16_t
mdrt_profile_now(void)
{
    return cpu_frt_count_get();
}
#endif

static uint32_t
bench_hash(uint32_t digest, const uint8_t *data, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        digest = (digest ^ data[i]) * UINT32_C(16777619);
    }
    return digest;
}

/*
 * Stack watermark (EXP-0041), every bench build. Yaul's linker script gives
 * the master stack 0x06002000-0x06004000 (__master_stack_end to
 * __master_stack; IP_MASTER_STACK_ADDR in the Makefile) and puts nothing
 * else there; the slave's stack grows down from 0x06001E00. Early in main
 * the bytes from BENCH_STACK_LOW up to BENCH_STACK_MARGIN below the stack
 * pointer are set to 0x5A; before the report the lowest byte that changed
 * gives the deepest use, interrupt frames included. Use before main (crt0,
 * user_init) is not seen. The fill stops at 0x06003000: the BIOS loads the
 * disc's initial program at 0x06002000, and whether a console still reads
 * it after boot is not established, so it is left alone. A reading of 4096
 * therefore means "4 KiB or more".
 */
#define BENCH_STACK_TOP 0x06004000UL
#define BENCH_STACK_LOW 0x06003000UL
enum { BENCH_STACK_MARGIN = 256 };
static uint32_t s_stack_fill_top;
static uint32_t s_stack_used;

static void __attribute__((noinline))
bench_stack_fill(void)
{
    uint32_t sp;
    __asm__ volatile("mov r15,%0" : "=r"(sp));
    const uint32_t top = (sp - BENCH_STACK_MARGIN) & ~UINT32_C(3);
    for (uint32_t a = BENCH_STACK_LOW; a < top; a += 4u) {
        *(volatile uint32_t *)a = UINT32_C(0x5A5A5A5A);
    }
    s_stack_fill_top = top;
}

/* Bytes from the top of the stack to the lowest byte no longer 0x5A. */
static uint32_t
bench_stack_used(void)
{
    uint32_t a = BENCH_STACK_LOW;
    while (a < s_stack_fill_top && *(const volatile uint8_t *)a == 0x5Au) {
        a++;
    }
    return BENCH_STACK_TOP - a;
}

/* The report's STACK line ends with the chaos setting (EXP-0041). */
#define BENCH_STR_(x) #x
#define BENCH_STR(x) BENCH_STR_(x)
#ifdef BENCH_CHAOS
#define BENCH_CHAOS_TAG "  CHAOS " BENCH_STR(BENCH_CHAOS)
#else
#define BENCH_CHAOS_TAG ""
#endif

#ifdef BENCH_SAMPLE
/*
 * BENCH_SAMPLE=1 samples where the master SH-2 runs during the last window
 * (sampler.h, EXP-0035) and shows the result in place of the profile.
 */
#include "sampler.h"
#if defined(BENCH_DUMP)
#error "BENCH_SAMPLE and BENCH_DUMP both use Low WRAM from 0x00210000"
#endif
#if defined(MDRT_PROFILE)
#error "BENCH_SAMPLE replaces the MDRT_PROFILE report"
#endif
#if defined(BENCH_SAMPLE_SPIKE) && (defined(BENCH_CHAOS) || !defined(BENCH_SAMPLE_FROM))
#error "BENCH_SAMPLE_SPIKE needs BENCH_SAMPLE_FROM and BENCH_SAMPLE_TO and no BENCH_CHAOS"
#endif
#endif

#ifdef BENCH_CARD
/*
 * BENCH_CARD=1 (EXP-0035, Task 12b): once the report has been shown, write it
 * to the Satiator's SD card as SORBnnnn.TXT (saturn/card/card_bench.h has the
 * format), then print one CARD status line under it. Every report line is
 * also kept, as printed, in the file's text buffer in Low WRAM; the per-frame
 * records are kept as BENCH_DUMP keeps them, but never written to backup RAM.
 */
#include <stdarg.h>
#include <stdio.h>

#include "card/card_bench.h"
#include "card/card_write.h"
#if !defined(PORT_BENCH)
#error "BENCH_CARD needs PORT_BENCH"
#endif
#if defined(BENCH_DUMP)
#error "BENCH_CARD and BENCH_DUMP both keep per-frame records at 0x00210000; nothing may write backup RAM"
#endif
/* "<image name> <flags>" from build.sh. */
#ifndef BENCH_CARD_ID
#define BENCH_CARD_ID "bench"
#endif
#define LOW_WRAM_CARD_ADDR 0x00240000UL
/* At most 192 KiB (room for every frame line and the whole histogram),
 * with 4 bytes of slack after the end (card_write.h). */
enum { BENCH_CARD_CAP = 0x30000 - 4 };
_Static_assert(LOW_WRAM_CARD_ADDR + 0x30000UL <= SATURN_VIDEO_SHADOW_ADDR,
    "card text buffer overlaps the cartridge image");

static card_bench_t s_card_text;
static bool s_card_capturing;
static unsigned s_card_frames;

/* The card code runs once, after the route: kept small, out of line. */
#define BENCH_CARD_FN __attribute__((noinline, optimize("Os")))

/* dbgio_printf, also keeping the text for the card file while capturing. */
void bench_tee_printf(const char *format, ...) __printflike(1, 2) BENCH_CARD_FN;
void
bench_tee_printf(const char *format, ...)
{
    char text[512];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (n < 0) {
        return;
    }
    if ((size_t)n >= sizeof(text)) {
        n = (int)sizeof(text) - 1;
    }
    dbgio_puts(text);
    if (s_card_capturing) {
        card_bench_screen(&s_card_text, text, (uint32_t)n);
    }
}
#define dbgio_printf bench_tee_printf
#endif

/* Per-frame records: kept by BENCH_DUMP and BENCH_CARD builds. */
#if defined(BENCH_DUMP) || defined(BENCH_CARD)
#define BENCH_RECORD
#endif

#ifdef BENCH_RECORD
/*
 * Per-frame timing dump (EXP-0025), emulator runs only: after the route the
 * records are written over the internal backup RAM, which Mednafen saves to
 * its .bkr file on exit. tools/saturn/bench_dump.py reads it back. The
 * header carries the final instruction and cycle counts and the two digests
 * of the report, so each dump shows whether the emulation still matches the
 * host. Each record holds big-endian 16-bit FRT/128 ticks (saturating): the
 * 68000 step, the video conversion and the whole frame, then with
 * MDRT_PROFILE the RUN, AOT, IDLE, STEP and VDPW profile slots for that frame.
 * Builds without them ("SBD4", EXP-0027) end each record with the VBlanks
 * counted since the previous frame ended: summed over a window, the refreshes
 * it used. Profiled records leave it out to fit the backup RAM ("SBD3").
 */
enum {
#if defined(BENCH_HEAVY)
    BENCH_DUMP_FRAMES = 5400,
#elif defined(BENCH_COMBAT)
    BENCH_DUMP_FRAMES = 2580,
#else
    BENCH_DUMP_FRAMES = 1920,
#endif
#if defined(MDRT_PROFILE) && !defined(BENCH_COMBAT) && !defined(BENCH_CARD)
#define BENCH_DUMP_PROFILE

    BENCH_DUMP_FIELDS = 8,
#else
#define BENCH_DUMP_VBLANKS
    BENCH_DUMP_FIELDS = 4,
#endif
};
/* In Low WRAM: in High WRAM its 20 KiB pushed the image past its limit. */
static uint16_t (*const s_dump)[BENCH_DUMP_FIELDS] =
    (uint16_t (*)[BENCH_DUMP_FIELDS])LOW_WRAM_DUMP_ADDR;
enum { BENCH_DUMP_BYTES = 2 * BENCH_DUMP_FRAMES * BENCH_DUMP_FIELDS };
#ifndef BENCH_HEAVY /* BENCH_HEAVY refuses BENCH_DUMP; its records stay in Low WRAM */
_Static_assert(BENCH_DUMP_BYTES + 32u <= 32768u, "timing dump exceeds backup RAM");
#endif
_Static_assert(LOW_WRAM_VRAM_ADDR + MD_VRAM_SIZE <= LOW_WRAM_DUMP_ADDR &&
        LOW_WRAM_DUMP_ADDR + BENCH_DUMP_BYTES <= LOW_WRAM_ROM_ADDR,
    "timing dump overlaps Low WRAM data");

static uint16_t
bench_sat16(uint32_t value)
{
    return (value > 0xFFFFu) ? 0xFFFFu : (uint16_t)value;
}

#ifdef BENCH_DUMP
static void
bench_dump_write(unsigned frames, const uint32_t totals[6])
{
    /* Backup RAM is 32 KiB of bytes on the odd addresses from 0x00180001. */
    volatile uint8_t *const bup = (volatile uint8_t *)0x00180001UL;
    uint32_t at = 0u;
#ifdef BENCH_DUMP_VBLANKS
    static const uint8_t k_magic[4] = { 'S', 'B', 'D', '4' };
#else
    static const uint8_t k_magic[4] = { 'S', 'B', 'D', '3' };
#endif
    for (unsigned i = 0; i < 4u; i++) {
        bup[2u * at++] = k_magic[i];
    }
    bup[2u * at++] = (uint8_t)(frames >> 8);
    bup[2u * at++] = (uint8_t)frames;
    bup[2u * at++] = 0u;
    bup[2u * at++] = (uint8_t)BENCH_DUMP_FIELDS;
    /*
     * Instructions, cycles, work RAM digest, VDP2 map digest, tile store
     * mismatches, and the per-frame video digest of BENCH_VERIFY builds.
     */
    for (unsigned i = 0; i < 6u; i++) {
        for (int shift = 24; shift >= 0; shift -= 8) {
            bup[2u * at++] = (uint8_t)(totals[i] >> shift);
        }
    }
    for (unsigned f = 0; f < frames; f++) {
        for (unsigned k = 0; k < (unsigned)BENCH_DUMP_FIELDS; k++) {
            bup[2u * at++] = (uint8_t)(s_dump[f][k] >> 8);
            bup[2u * at++] = (uint8_t)s_dump[f][k];
        }
    }
}
#endif /* BENCH_DUMP */
#endif /* BENCH_RECORD */

#ifdef BENCH_CHECK
/*
 * BENCH_CHECK=1 compares a checksum of the work RAM every BENCH_CHECK_EVERY
 * frames with the host route's (tools/saturn/bench_check.py) and reports the
 * first frame that differs (EXP-0034).
 */
#include "bench_check.inc"

static uint32_t
bench_wram_checksum(const uint8_t *ram)
{
    const uint32_t *const words = (const uint32_t *)(const void *)ram;
    uint32_t s = 0u;
    for (unsigned i = 0; i < MD_WRAM_SIZE / 4u; i++) {
        s = ((s << 1) | (s >> 31)) ^ words[i];
    }
    return s;
}
#endif

/* What one run of the route leaves for the report. */
typedef struct {
    bench_window_t windows[BENCH_WINDOWS];
    unsigned frame;
    uint32_t digest;
    uint32_t video_seq;
#ifdef BENCH_CHECK
    unsigned check_first_bad;
    unsigned check_bad;
    unsigned check_done;
    uint32_t check_got;
#endif
#ifdef BENCH_CCR_MATRIX
    uint32_t insns;
    unsigned sound_tries;
#endif
} bench_result_t;

/* Run the route from the system's current state. */
#if defined(BENCH_FRAMES) && defined(PORT_SLAVE_SPRITES)
static void
slv_block_write(uint32_t rec_off, uint32_t rec_frames)
{
    volatile uint16_t *const b = (volatile uint16_t *)(BENCH_FRAMES_ADDR + SLV_BLOCK_OFF);
    const saturn_video_slave_stats_t *const st = &saturn_video_slave_stats;
    const uint32_t head[5] = { 0x534C5631UL, s_slave_mode, saturn_video_slave_signature(),
        rec_off, rec_frames };
    unsigned w = 0u;
    for (unsigned i = 0u; i < 5u; i++) {
        b[w++] = (uint16_t)(head[i] >> 16);
        b[w++] = (uint16_t)head[i];
    }
    const uint32_t *const v = (const uint32_t *)(const void *)st;
    for (unsigned i = 0u; i < sizeof(*st) / 4u; i++) {
        b[w++] = (uint16_t)(v[i] >> 16);
        b[w++] = (uint16_t)v[i];
    }
}
#endif

static void
bench_route(md_system_t *sys, bench_result_t *res)
{
    bench_window_t *const windows = res->windows;
    memset(windows, 0, sizeof(res->windows));
    unsigned frame = 0;
    unsigned w = 0;
    uint32_t vblank_start = g_vblank_count;
#ifdef BENCH_DUMP_VBLANKS
    uint32_t vblank_mark = g_vblank_in_count;
#endif
#ifdef BENCH_FRAMES
    uint32_t frames_vblank_mark = g_vblank_in_count;
#ifdef PORT_SLAVE_SPRITES
    /* EXP-0081: one word a frame after the frame records (build ticks / 2 and
     * planes or join ticks / 2, a byte each), and a block at the end. */
    uint32_t route_frames = 0u;
    for (size_t span = 0; span < sizeof(k_route) / sizeof(k_route[0]); span++) {
        route_frames += k_route[span].frames;
    }
    const uint32_t slv_rec_off = (BENCH_FRAMES_HEADER + 8u * route_frames + 15u) & ~15UL;
    const uint32_t slv_rec_frames =
        slv_rec_off + 2u * route_frames <= SLV_BLOCK_OFF ? route_frames : 0u;
    volatile uint16_t *const slv_rec = (volatile uint16_t *)(BENCH_FRAMES_ADDR + slv_rec_off);
#endif
#endif
    uint32_t video_seq = UINT32_C(2166136261);
#ifdef BENCH_RECORD
    memset(s_dump, 0, BENCH_DUMP_BYTES);
#endif
#ifdef BENCH_CHECK
    unsigned check_first_bad = 0u;
    unsigned check_bad = 0u;
    unsigned check_done = 0u;
    uint32_t check_got = 0u;
#endif
#ifdef BENCH_PACED
    pace_t pace;
    pace_init(&pace);
#endif
#ifdef BENCH_CHAOS
    sampler_start(); /* jitter through the whole route (EXP-0041) */
#endif
    for (size_t span = 0; span < sizeof(k_route) / sizeof(k_route[0]); span++) {
        scu_ihr_guard();
        md_system_set_pad(sys, 0u, k_route[span].mask);
        for (unsigned i = 0; i < k_route[span].frames; i++) {
            frame++;
#ifdef BENCH_DUMP_PROFILE
            const mdrt_profile_t prof0 = mdrt_profile;
#endif
#ifdef BENCH_SAMPLE_SPIKE
            sampler_spike_reset();
#endif
            const uint32_t t0 = bench_ticks();
            md_system_step_frame(sys);
#ifdef BENCH_HOLD_LIFE
            /*
             * A coverage-bot route (EXP-0062), defined by its route include:
             * player 1's life held at 104 as run_mdrt --hold-life does, at
             * the same point, so the host's checks match.
             */
            if (((port_wram[0xEF00] << 8) | port_wram[0xEF01]) != 0 &&
                ((port_wram[0xEF80] << 8) | port_wram[0xEF81]) >= 1 &&
                ((port_wram[0xEF80] << 8) | port_wram[0xEF81]) < 104) {
                port_wram[0xEF80] = 0u;
                port_wram[0xEF81] = 104u;
            }
#endif
#if PORT_SOUND
            MDRT_PROF_BEGIN(prof_sound);
            saturn_sound_frame(sys);
            MDRT_PROF_END(prof_sound, MDRT_PROF_SOUND);
#endif
            const uint32_t t1 = bench_ticks();
            const uint16_t f1 = cpu_frt_count_get();
#ifdef BENCH_PACED
            /* BENCH_PACED=1 measures speed with frame pacing: a skipped frame
             * records 0xFFFF as its conversion time. */
            const bool shown = pace_present(&pace, &sys->vdp, PORT_PACING != 0);
#else
            const bool shown = true;
            saturn_video_sync(&sys->vdp);
#endif
            const uint32_t t2 = bench_ticks();
#ifdef BENCH_DUMP_VBLANKS
            const uint32_t vblank_now = g_vblank_in_count;
            const uint16_t vblanks = (uint16_t)(vblank_now - vblank_mark);
            vblank_mark = vblank_now;
#endif
#if PORT_PACING == 2
            /* Not the wait for the frame before to be committed. */
            (void)f1;
            const uint16_t convert = shown ? (uint16_t)(saturn_video_convert_end_frt -
                                                        saturn_video_convert_start_frt)
#else
            const uint16_t convert = shown ? (uint16_t)(saturn_video_convert_end_frt - f1)
#endif
                                           : (uint16_t)0xFFFFu;
#ifdef BENCH_VERIFY
            /* BENCH_VERIFY=1 digests every frame's video output; it is slow. */
            video_seq = saturn_video_frame_digest(video_seq);
            /* EXP-0098: the running digest every 1,000 frames, after the
             * marker words, so two runs show where they part. */
            if (frame % 1000u == 0u && frame / 1000u < 200u) {
                bench_vseq_marks[2u + frame / 1000u] = video_seq;
                for (unsigned k = 0u; k < 4u; k++) {
                    bench_vseq_marks[202u + 4u * (frame / 1000u) + k] = saturn_video_frame_parts[k];
                }
            }
#endif
#ifdef BENCH_STOP_FRAME
            /*
             * EXP-0097: hold guest frame BENCH_STOP_FRAME on the display for
             * a picture (EXP-0097/capture.sh): no further steps, the VDPs
             * keep showing what was committed.
             */
            if (frame == (uint32_t)(BENCH_STOP_FRAME)) {
                for (;;) {
                    vdp2_sync_wait();
                }
            }
#endif
            bench_window_t *win = &windows[w];
            const uint32_t step = t1 - t0;
            win->frames++;
            win->step_ticks += step;
            win->video_ticks += t2 - t1;
            win->convert_ticks += shown ? convert : 0u;
            if (step > win->step_max) {
                win->step_max = step;
            }
            if (t2 - t0 > BUDGET_TICKS) {
                win->over_budget++;
            }
#ifdef BENCH_SAMPLE_SPIKE
            /* EXP-0071: keep this frame's samples only if it was slow. */
            if (t2 - t0 > (uint32_t)BENCH_SAMPLE_SPIKE) {
                sampler_spike_keep();
            }
#endif
#ifdef BENCH_FRAMES
            {
                const uint32_t vblank_now = g_vblank_in_count;
                if (frame <= (unsigned)BENCH_FRAMES_MAX) {
                    volatile uint16_t *const rec = (volatile uint16_t *)(BENCH_FRAMES_ADDR +
                        BENCH_FRAMES_HEADER) + 4u * (frame - 1u);
                    rec[0] = (step > 0xFFFFu) ? 0xFFFFu : (uint16_t)step;
                    rec[1] = convert;
                    rec[2] = (t2 - t0 > 0xFFFFu) ? 0xFFFFu : (uint16_t)(t2 - t0);
                    rec[3] = (uint16_t)(vblank_now - frames_vblank_mark);
                }
                frames_vblank_mark = vblank_now;
            }
#ifdef PORT_SLAVE_SPRITES
            if (frame <= slv_rec_frames) {
                slv_rec[frame - 1u] = shown
                    ? (uint16_t)((slv_byte(saturn_video_last_build) << 8) |
                        slv_byte(saturn_video_last_wait))
                    : (uint16_t)0xFFFFu;
            }
#endif
#endif
#ifdef BENCH_RECORD
            if (frame <= (unsigned)BENCH_DUMP_FRAMES) {
                uint16_t *const rec = s_dump[frame - 1u];
                rec[0] = bench_sat16(step);
                rec[1] = convert;
                rec[2] = bench_sat16(t2 - t0);
#ifdef BENCH_DUMP_VBLANKS
                rec[3] = vblanks;
#endif
#ifdef BENCH_DUMP_PROFILE
                static const uint8_t k_slots[5] = { MDRT_PROF_RUN, MDRT_PROF_AOT,
                    MDRT_PROF_IDLE, MDRT_PROF_STEP, MDRT_PROF_VDPW };
                for (unsigned k = 0; k < 5u; k++) {
                    rec[3u + k] = bench_sat16(mdrt_profile.ticks[k_slots[k]] -
                        prof0.ticks[k_slots[k]]);
                }
#endif
            }
#endif
#ifdef BENCH_CHECK
            if (frame % BENCH_CHECK_EVERY == 0u &&
                frame / BENCH_CHECK_EVERY <= BENCH_CHECK_COUNT) {
                const uint32_t sum = bench_wram_checksum(port_wram);
                check_done++;
                if (sum != k_bench_check[frame / BENCH_CHECK_EVERY - 1u]) {
                    if (check_bad++ == 0u) {
                        check_first_bad = frame;
                        check_got = sum;
                    }
                }
            }
#endif
            if (frame == k_window_end[w]) {
                win->vblanks = g_vblank_count - vblank_start;
                vblank_start = g_vblank_count;
                w++;
#ifdef MDRT_PROFILE
                if (w == BENCH_WINDOWS - 1u) {
                    memset(&mdrt_profile, 0, sizeof(mdrt_profile));
                }
#endif
#if defined(BENCH_SAMPLE) && !defined(BENCH_CHAOS) && !defined(BENCH_SAMPLE_FROM)
                if (w == BENCH_WINDOWS - 1u) {
                    sampler_start();
                }
#endif
            }
#if defined(BENCH_SAMPLE_FROM) && defined(BENCH_SAMPLE_TO)
            /* EXP-0067: sample the frames after BENCH_SAMPLE_FROM up to and
             * including BENCH_SAMPLE_TO instead of the last window. */
            if (frame == (unsigned)BENCH_SAMPLE_FROM) {
                sampler_start();
            } else if (frame == (unsigned)BENCH_SAMPLE_TO) {
                sampler_stop();
            }
#endif
            if (MD_CPU(sys)->faulted) {
                break;
            }
        }
    }
#ifdef BENCH_SAMPLE
    sampler_stop();
#endif

#ifdef BENCH_CARD
    s_card_frames = frame; /* the records hold this run's frames */
#endif
    res->frame = frame;
    res->digest = bench_hash(UINT32_C(2166136261), port_wram, MD_WRAM_SIZE);
#ifdef BENCH_FRAMES
    {
        volatile uint16_t *const head = (volatile uint16_t *)BENCH_FRAMES_ADDR;
        const uint32_t kept = (frame < (unsigned)BENCH_FRAMES_MAX) ? frame : BENCH_FRAMES_MAX;
        const uint16_t words[8] = { 0x5346u, 0x5231u, (uint16_t)(kept >> 16), (uint16_t)kept,
            (uint16_t)(res->digest >> 16), (uint16_t)res->digest, 0u, 0u };
        for (unsigned i = 0; i < 8u; i++) {
            head[i] = words[i];
        }
#ifdef PORT_SLAVE_SPRITES
        slv_block_write(slv_rec_off, slv_rec_frames);
#endif
    }
#endif
    res->video_seq = video_seq;
#ifdef BENCH_CHECK
    res->check_first_bad = check_first_bad;
    res->check_bad = check_bad;
    res->check_done = check_done;
    res->check_got = check_got;
#endif
#ifdef BENCH_PACED
    /* Pacing may have dropped the last frames: convert what is pending. */
    saturn_video_wait();
    saturn_video_sync(&sys->vdp);
#endif
#ifndef BENCH_VERIFY
    /*
     * Without BENCH_VERIFY: the digest of the last frame's video output
     * (VFIN). Which frames pacing drops differs between the console and the
     * emulator, so a per-frame sequence is comparable only in unpaced
     * BENCH_VERIFY runs; the last frame is converted in every run (EXP-0064).
     */
    res->video_seq = saturn_video_frame_digest(UINT32_C(2166136261));
#endif
}

/* Clear the screen for a report in the debug font. */
static void
bench_screen_init(void)
{
    vdp1_sync_wait();
    vdp2_scrn_display_clear();
    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL),
        COLOR_RGB1555(1, 0, 4, 16));
    vdp2_tvmd_display_set();
#ifdef BENCH_CARD
    /* From here every report line is also kept for the card file. */
    char *text = (char *)LOW_WRAM_CARD_ADDR;
    __asm__("" : "+r"(text)); /* a fixed address, not an object GCC can size */
    s_card_capturing = card_bench_begin(&s_card_text, text, BENCH_CARD_CAP, BENCH_CARD_ID) != 0;
#endif
}

#ifdef BENCH_CARD
static BENCH_CARD_FN const char *
bench_card_step(int code)
{
    switch (code) {
    case CARD_OPEN:
        return "OPEN";
    case CARD_WRITE:
        return "WRITE";
    case CARD_CLOSE:
        return "CLOSE";
    case CARD_ALIGN:
        return "ALIGN";
    default:
        return "CODE";
    }
}

/*
 * After the report is flushed: show it for two VBlanks, finish the file (F
 * lines from the records, H lines from the sampler's histogram), write it and
 * print one status line. The sound and the sampler's interrupt are already
 * stopped; the library masks interrupts inside each card command.
 */
static BENCH_CARD_FN void
bench_card_write(void)
{
    s_card_capturing = false;
    for (unsigned i = 0; i < 2u; i++) {
        vdp2_sync();
        vdp2_sync_wait();
    }
    _Static_assert(BENCH_DUMP_FIELDS == 4, "records hold step, convert, frame, vblanks");
    _Static_assert(LOW_WRAM_DUMP_ADDR + BENCH_DUMP_BYTES <= 0x00220000UL,
        "per-frame records overlap the sampler's histogram");
    card_bench_t *const t = &s_card_text;
    const unsigned frames = s_card_frames < (unsigned)BENCH_DUMP_FRAMES
        ? s_card_frames : (unsigned)BENCH_DUMP_FRAMES;
    for (unsigned f = 0; f < frames; f++) {
        card_bench_frame(t, f + 1u, s_dump[f][0], s_dump[f][1], s_dump[f][3]);
    }
#ifdef BENCH_SAMPLE
    for (unsigned b = 0; b < (unsigned)SAMPLER_BUCKETS; b++) {
        const uint16_t n = sampler_count(b);
        if (n != 0u) {
            card_bench_bucket(t, (uint32_t)SAMPLER_BASE + ((uint32_t)b << SAMPLER_BUCKET_SHIFT), n);
        }
    }
#endif
    const uint32_t size = card_bench_end(t);
    if (size == 0u) {
        dbgio_printf("  CARD FORMAT\n");
        dbgio_flush();
        return;
    }
    char name[13] = "";
    int detail = 0;
    const int code = card_write_new("SORB", (const void *)LOW_WRAM_CARD_ADDR, size, name, &detail);
    if (code == CARD_OK) {
        dbgio_printf("  CARD %s %lu OK FW%d\n", name, (unsigned long)size, detail);
    } else if (code == CARD_NONE) {
        dbgio_printf("  CARD NONE\n");
    } else {
        dbgio_printf("  CARD %s %d %d\n", bench_card_step(code), code, detail);
    }
    dbgio_flush();
}
#endif

static void
bench_report_hold(void)
{
    dbgio_flush();
#ifdef BENCH_CARD
    bench_card_write();
#endif
    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
}

#ifndef BENCH_CCR_MATRIX
#ifdef BENCH_SIX_ROWS
/* Six windows: one 34-column line each, without VIDEO/F and OVER. */
#define BENCH_ROW_HEADER "  FRAMES STEP/F   MAX CONV/F    VB\n"
#else
#define BENCH_ROW_HEADER "  FRAMES  STEP/F   MAX  CONV/F VIDEO/F OVER  VB\n"
#endif

/* The video digest: per frame with BENCH_VERIFY, else the last frame's. */
#ifdef BENCH_VERIFY
#define BENCH_VSEQ_TAG "VSEQ"
#else
#define BENCH_VSEQ_TAG "VFIN"
#endif

/* Show one run's results; never returns. */
static void
bench_report(md_system_t *sys, const bench_result_t *res)
{
    const bench_window_t *const windows = res->windows;
    const unsigned frame = res->frame;
    const uint32_t digest = res->digest;
    const uint32_t video_seq = res->video_seq;
    const uint32_t video_digest = saturn_video_digest();
    const uint32_t tile_mismatches = saturn_video_tile_mismatches(&sys->vdp);
#ifdef BENCH_DUMP
    const uint32_t totals[6] = { (uint32_t)MD_CPU(sys)->instructions, (uint32_t)MD_CPU(sys)->cycles,
        digest, video_digest, tile_mismatches, video_seq };
    bench_dump_write(frame < (unsigned)BENCH_DUMP_FRAMES ? frame : (unsigned)BENCH_DUMP_FRAMES,
        totals);
#endif
    bench_screen_init();
#ifdef PORT_GAME_SOR2
    /* The final frame's sprites would cover the left columns: hide them. */
    for (unsigned i = 0u; i < 8u; i++) {
        vdp2_sprite_priority_set((vdp2_sprite_register_t)i, 0);
    }
#endif
#ifdef BENCH_CCR
    /* The title line ends with the setting; it fits 40 columns. */
    dbgio_printf("\x1B[H\x1B[2J\n  " BENCH_GAME_TAG " ROUTE BENCH  %u FRAMES  CCR %u\n"
        "  FRT /128 TICKS (BUDGET %u/FRAME)\n  STACK %lu" BENCH_CHAOS_TAG "\n"
        BENCH_ROW_HEADER, frame, (unsigned)BENCH_CCR,
        (unsigned)BUDGET_TICKS, (unsigned long)s_stack_used);
#else
    dbgio_printf("\x1B[H\x1B[2J\n  " BENCH_GAME_TAG " ROUTE BENCHMARK  %u FRAMES\n"
        "  FRT /128 TICKS (BUDGET %u/FRAME)\n  STACK %lu" BENCH_CHAOS_TAG "\n"
        BENCH_ROW_HEADER, frame, (unsigned)BUDGET_TICKS,
        (unsigned long)s_stack_used);
#endif
    for (unsigned i = 0; i < BENCH_WINDOWS; i++) {
        const bench_window_t *win = &windows[i];
        const uint32_t n = win->frames != 0u ? win->frames : 1u;
#ifdef BENCH_SIX_ROWS
        dbgio_printf("  %6lu %6lu %5lu %6lu %5lu\n",
            (unsigned long)win->frames, (unsigned long)(win->step_ticks / n),
            (unsigned long)win->step_max, (unsigned long)(win->convert_ticks / n),
            (unsigned long)win->vblanks);
#else
        dbgio_printf("  %4lu %7lu %5lu %6lu %6lu %4lu %4lu\n",
            (unsigned long)win->frames, (unsigned long)(win->step_ticks / n),
            (unsigned long)win->step_max, (unsigned long)(win->convert_ticks / n),
            (unsigned long)(win->video_ticks / n),
            (unsigned long)win->over_budget, (unsigned long)win->vblanks);
#endif
    }
#ifdef MDRT_PROFILE
    static const char *const k_names[MDRT_PROF_SLOTS] = {
        "FRAME", "RUN  ", "AOT  ", "IDLE ", "STEP ", "IRQ  ", "VDPW ", "SOUND", "SNDW ", "NATIV",
        "VDPD ", "DMA  " };
    /* Profile counters cover the last window only (reset as it starts). */
    const uint32_t stage_frames = windows[BENCH_WINDOWS - 1].frames ? windows[BENCH_WINDOWS - 1].frames : 1u;
    dbgio_printf("  LAST WINDOW TICKS/F CALLS/F\n");
    for (unsigned i = 0; i < MDRT_PROF_VDPD; i++) {
        dbgio_printf("  %s %7lu %7lu\n", k_names[i],
            (unsigned long)(mdrt_profile.ticks[i] / stage_frames),
            (unsigned long)(mdrt_profile.count[i] / stage_frames));
    }
    /* The two parts of VDPW on one line: ticks/calls a frame each. */
    dbgio_printf("  %s%lu/%lu %s%lu/%lu\n", k_names[MDRT_PROF_VDPD],
        (unsigned long)(mdrt_profile.ticks[MDRT_PROF_VDPD] / stage_frames),
        (unsigned long)(mdrt_profile.count[MDRT_PROF_VDPD] / stage_frames),
        k_names[MDRT_PROF_DMA],
        (unsigned long)(mdrt_profile.ticks[MDRT_PROF_DMA] / stage_frames),
        (unsigned long)(mdrt_profile.count[MDRT_PROF_DMA] / stage_frames));
    /*
     * The twelve native routines with the most time in the last window:
     * the entry address's low five digits and ticks per frame (EXP-0050).
     */
    {
        const m68k_t *cpu = MD_CPU(sys);
        const uint32_t n = cpu->native_count < MDRT_PROF_NATIVES
            ? cpu->native_count : (uint32_t)MDRT_PROF_NATIVES;
        uint64_t shown = 0u; /* bit i: entry i printed */
        for (unsigned k = 0u; k < 12u && k < n; k++) {
            uint32_t best = n;
            for (uint32_t i = 0u; i < n; i++) {
                if ((shown >> i & 1u) == 0u && (best == n ||
                        mdrt_profile.native_ticks[i] > mdrt_profile.native_ticks[best])) {
                    best = i;
                }
            }
            shown |= UINT64_C(1) << best;
            dbgio_printf("%s%05lX %4lu", k == 0u ? "  " : (k % 3u) == 0u ? "\n  " : "  ",
                (unsigned long)(cpu->natives[best].pc & 0xFFFFFu),
                (unsigned long)(mdrt_profile.native_ticks[best] / stage_frames));
        }
        if (n != 0u) dbgio_printf("\n");
    }
#endif
#ifdef BENCH_SAMPLE
    sampler_report();
#endif
#if defined(MDRT_PROFILE) || defined(BENCH_SAMPLE)
    /* One line: the profile fills the screen. */
    dbgio_printf("  WRAM %08lX INSNS %lu\n", (unsigned long)bench_hash(UINT32_C(2166136261), port_wram,
        MD_WRAM_SIZE), (unsigned long)MD_CPU(sys)->instructions);
#elif defined(PORT_GAME_SOR2)
    /*
     * The final frame's sprites are hidden, so lines may be long; the video
     * timing counts take four rows (EXP-0064). Up to 27 of the 28 rows.
     */
    dbgio_printf("  INSNS %lu CYC %lu\n  WRAM %08lX %s\n  VDP2 MAPS %08lX\n"
        "  TILES BAD %lu  " BENCH_VSEQ_TAG " %08lX\n",
        (unsigned long)MD_CPU(sys)->instructions, (unsigned long)MD_CPU(sys)->cycles,
        (unsigned long)digest, MD_CPU(sys)->faulted ? "FAULT" : "DONE",
        (unsigned long)video_digest, (unsigned long)tile_mismatches,
        (unsigned long)video_seq);
    {
        const saturn_video_stats_t *const vs = &saturn_video_stats;
        const uint32_t n = vs->presents != 0u ? vs->presents : 1u;
        dbgio_printf("  CONV %lu DISP %lu XVB %lu\n  V1 BUSY %lu WAIT %lu LATE %lu\n"
            "  TILE %lu/%lu MAP %lu/%lu/%lu\n  SPILL %lu LINE UP %lu HO %lu\n",
            (unsigned long)vs->presents, (unsigned long)vs->in_display,
            (unsigned long)vs->crossed, (unsigned long)vs->v1_busy,
            (unsigned long)vs->v1_waits, (unsigned long)vs->late_commits,
            (unsigned long)vs->staged, (unsigned long)vs->stage_over,
            (unsigned long)vs->map_staged, (unsigned long)vs->map_over,
            (unsigned long)vs->map_flips, (unsigned long)vs->commit_spill,
            (unsigned long)(vs->up_lines / n), (unsigned long)(vs->ho_lines / n));
    }
#else
    dbgio_printf("\n  INSNS %lu\n  CYCLES %lu\n  WRAM %08lX %s\n  VDP2 MAPS %08lX\n"
        "  TILES BAD %lu  " BENCH_VSEQ_TAG " %08lX\n",
        (unsigned long)MD_CPU(sys)->instructions, (unsigned long)MD_CPU(sys)->cycles,
        (unsigned long)digest, MD_CPU(sys)->faulted ? "FAULT" : "DONE",
        (unsigned long)video_digest, (unsigned long)tile_mismatches,
        (unsigned long)video_seq);
#endif
#if PORT_SOUND
    {
        uint16_t st[SATURN_SOUND_STATUS_WORDS];
        saturn_sound_status(st);
#if defined(MDRT_PROFILE) || defined(BENCH_SAMPLE)
        /* One line: the profile fills the screen. */
        dbgio_printf("  SOUND %04X TRIES %u\n", st[0], s_sound_tries);
#else
        uint32_t cache_first;
        const uint32_t cache_bad = saturn_sound_cache_check(sys, &cache_first);
#ifdef PORT_GAME_SOR2
        /* Running word/tries, published time and the SH-2's 32-bit count;
         * queues and cache; pacing counts (EXP-0065). */
        saturn_sound_pacing_t pace;
        saturn_sound_pacing(&pace);
        dbgio_printf("  SOUND %04X/%u NOW %04X CLK %08lX\n  RQ %03X/%03X DQ %02X/%02X CACHE %lu",
            st[0], s_sound_tries, st[1], (unsigned long)pace.clock, st[2], st[3], st[4], st[5],
            (unsigned long)cache_bad);
        if (cache_bad != 0u) {
            dbgio_printf(" AT %05lX", (unsigned long)cache_first);
        }
        dbgio_printf("\n  QUEUE WAIT %lu DROP %lu\n  DAC JUMP +%lu -%lu UNDER %lu\n",
            (unsigned long)pace.waits, (unsigned long)pace.dropped,
            (unsigned long)pace.jumps_fwd, (unsigned long)pace.jumps_back,
            (unsigned long)pace.underruns);
#else
        dbgio_printf("  SOUND %04X TRIES %u\n  NOW %04X\n  RQ %03X/%03X\n  DQ %02X/%02X\n"
            "  CACHE BAD %lu AT %05lX\n",
            st[0], s_sound_tries, st[1], st[2], st[3], st[4], st[5],
            (unsigned long)cache_bad, (unsigned long)cache_first);
#endif
#endif
        saturn_sound_stop(); /* the ring would otherwise loop its last 93 ms */
    }
#endif
#if defined(BENCH_CHECK) && (defined(MDRT_PROFILE) || defined(BENCH_SAMPLE))
    /* One line: the profile fills the screen. */
    if (res->check_bad == 0u) {
        dbgio_printf("  CHK %u OK\n", res->check_done);
    } else {
        dbgio_printf("  CHK BAD %u FIRST %u\n", res->check_bad, res->check_first_bad);
    }
#elif defined(BENCH_CHECK)
    /* Short lines: the final frame's sprites cover the right half. */
#ifdef PORT_SLAVE_CACHE
    dbgio_printf("  SLAVE %08lX\n", (unsigned long)SLAVE_RAN);
#endif
#ifdef PORT_SLAVE_SPRITES
    /* One row (EXP-0082): mode, slave signed (S) or not (-), jobs done /
     * lists rebuilt, master ticks waiting for the slave. */
    const char slave_ok = saturn_video_slave_signature() == 0x51A7E001UL ? 'S' : '-';
    if (s_slave_mode == SV_SLAVE_E) {
        /* Empty and 256-slave-tick round trips: counts, then total ticks. */
        dbgio_printf("  SLV E%c R%lu/%lu T%lu/%lu\n", slave_ok,
            (unsigned long)saturn_video_slave_stats.rt0_n,
            (unsigned long)saturn_video_slave_stats.rt1_n,
            (unsigned long)saturn_video_slave_stats.rt0_ticks,
            (unsigned long)saturn_video_slave_stats.rt1_ticks);
    } else {
        dbgio_printf("  SLV %c%c J%lu/%lu W%lu\n", (char)s_slave_mode, slave_ok,
            (unsigned long)saturn_video_slave_stats.jobs_done,
            (unsigned long)saturn_video_slave_stats.rebuilds,
            (unsigned long)saturn_video_slave_stats.join_ticks);
    }
#ifdef BENCH_VERIFY
    dbgio_printf("  V1SEQ %08lX\n", (unsigned long)saturn_video_slave_stats.v1seq);
#endif
#endif
#ifdef BENCH_IRQ_TIME
    {
        /* Calls/ticks of VBlank-in, VBlank-out and the SMPC (system manager)
         * handlers, the port's VBlank-in work, then the rest and which. */
        uint32_t oth_calls = 0u;
        uint32_t oth_ticks = 0u;
        uint32_t oth_mask = 0u;
        for (unsigned v = 0u; v < SCU_VECTORS; v++) {
            if (v != 0u && v != 1u && v != 7u && s_irq_calls[v] != 0u) {
                oth_calls += s_irq_calls[v];
                oth_ticks += s_irq_ticks[v];
                oth_mask |= 1UL << v;
            }
        }
        dbgio_printf("  IRQ0 %lu/%lu IRQ1 %lu/%lu\n",
            (unsigned long)s_irq_calls[0], (unsigned long)s_irq_ticks[0],
            (unsigned long)s_irq_calls[1], (unsigned long)s_irq_ticks[1]);
        dbgio_printf("  IRQ7 %lu/%lu CB %lu\n",
            (unsigned long)s_irq_calls[7], (unsigned long)s_irq_ticks[7],
            (unsigned long)s_irq_cb_ticks);
        dbgio_printf("  IRQO %lu/%lu M %08lX\n", (unsigned long)oth_calls,
            (unsigned long)oth_ticks, (unsigned long)oth_mask);
    }
#endif
#ifdef PORT_GAME_SOR2
    /* One row when all pass: the sound pacing counts took one (EXP-0065). */
    dbgio_printf("  REGION %02X CHECKS %u%s", sys->region_reg, res->check_done,
        res->check_bad == 0u ? " ALL OK\n" : "\n");
    if (res->check_bad != 0u) {
        dbgio_printf("  BAD %u FIRST %u\n  GOT %08lX WANT %08lX\n", res->check_bad,
            res->check_first_bad, (unsigned long)res->check_got,
            (unsigned long)k_bench_check[res->check_first_bad / BENCH_CHECK_EVERY - 1u]);
    }
#else
    dbgio_printf("  REGION %02X\n  CHECKS %u\n", sys->region_reg, res->check_done);
    if (res->check_bad == 0u) {
        dbgio_printf("  ALL OK\n");
    } else {
        dbgio_printf("  BAD %u\n  FIRST %u\n  GOT %08lX\n  WANT %08lX\n", res->check_bad,
            res->check_first_bad, (unsigned long)res->check_got,
            (unsigned long)k_bench_check[res->check_first_bad / BENCH_CHECK_EVERY - 1u]);
    }
#endif
#endif
    bench_report_hold();
}
#endif

#if defined(BENCH_CCR) || defined(BENCH_CCR_MATRIX)
enum { CCR_NORMAL = 0, CCR_OD = 1, CCR_ID = 2, CCR_TW = 3, CCR_SETTINGS = 4 };

/*
 * Set the master's cache control register as saturn/hwcost/rows.c does, and
 * purge the cache. Interrupts are masked meanwhile: the SDK's calls clear
 * the cache enable bit for a moment, and stores made then would leave stale
 * lines until the purge.
 */
static void
bench_ccr_set(unsigned ccr)
{
    const uint8_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    cpu_cache_way_mode_set(ccr == CCR_TW ? CPU_CACHE_MODE_2_WAY : CPU_CACHE_MODE_4_WAY);
    if (ccr == CCR_OD) {
        cpu_cache_repl_disable(CPU_CACHE_TYPE_D);
    } else if (ccr == CCR_ID) {
        cpu_cache_repl_disable(CPU_CACHE_TYPE_I);
    }
    cpu_cache_purge();
    cpu_intc_mask_set(mask);
}
#endif

#ifdef BENCH_CCR_MATRIX
/*
 * Restart the emulated system from the cold state main gives it: the sound
 * CPU, the system, its timing, the translated-code hook, the sound
 * connection and the video conversion state.
 */
static void
bench_matrix_reset(md_system_t *sys)
{
    s_intback_paused = true;
    /* Two VBlanks: any INTBACK issued before the pause has finished. */
    const uint32_t vblank = g_vblank_count;
    while ((uint32_t)(g_vblank_count - vblank) < 2u) {
    }
#if PORT_SOUND
    s_sound_tries = saturn_sound_start();
#endif
    s_intback_paused = false;

    const bool japan_mode = sys->region_reg == 0x20u;
    md_system_init(sys, sys->wram, sys->vdp.vram, sys->rom, sys->rom_size, japan_mode);
#ifdef PORT_RENDER_NATIVE
    /* RENDER=native (EXP-0098): the per-frame tables go to the snapshots. */
    sys->vdp.take = sor2_tables_take;
    sys->vdp.take_ctx = &sys->vdp;
    sor2_tables_reset();
#endif
    md_system_set_timing(sys, (m68k_timing_t)MDRT_TIMING);
#if MDRT_TIMING == 2
    m68k_set_test_points(MD_CPU(sys), mdrt_test_points, mdrt_test_point_count);
#endif
    m68k_set_aot(MD_CPU(sys), m68k_aot_run);
#if PORT_SOUND
    saturn_sound_connect(sys);
#endif
    saturn_video_reset();
}

/* One line per setting: step ticks per frame per window, the work RAM digest
 * and the checks; then each run's instruction count and sound tries. */
static void
bench_matrix_report(const bench_result_t res[CCR_SETTINGS])
{
    bench_screen_init();
    /* The final frame's sprites would cover the right half: hide them. */
    for (unsigned i = 0u; i < 8u; i++) {
        vdp2_sprite_priority_set((vdp2_sprite_register_t)i, 0);
    }
    dbgio_printf("\x1B[H\x1B[2J\n  SOR1 CACHE MATRIX  %u FRAMES\n"
        "  STEP/F: BOOT TITLE STAGE1 COMBAT\n  STACK %lu\n", res[0].frame,
        (unsigned long)s_stack_used);
    for (unsigned c = 0u; c < CCR_SETTINGS; c++) {
        dbgio_printf("  C%u", c);
        for (unsigned i = 0u; i < BENCH_WINDOWS; i++) {
            const bench_window_t *const win = &res[c].windows[i];
            const uint32_t n = win->frames != 0u ? win->frames : 1u;
            dbgio_printf(" %lu", (unsigned long)(win->step_ticks / n));
        }
        dbgio_printf(" %08lX", (unsigned long)res[c].digest);
#ifdef BENCH_CHECK
        if (res[c].check_bad == 0u) {
            dbgio_printf(" OK");
        } else {
            dbgio_printf(" BAD%u", res[c].check_first_bad);
        }
#endif
        dbgio_printf("\n");
    }
    dbgio_printf("\n");
    for (unsigned c = 0u; c < CCR_SETTINGS; c++) {
        dbgio_printf("  C%u INSNS %lu", c, (unsigned long)res[c].insns);
#ifdef BENCH_CHECK
        dbgio_printf(" CHK %u", res[c].check_done);
#endif
#if PORT_SOUND
        dbgio_printf(" SND %u", res[c].sound_tries);
#endif
        dbgio_printf("\n");
    }
#if PORT_SOUND
    saturn_sound_stop(); /* the ring would otherwise loop its last 93 ms */
#endif
    bench_report_hold();
}
#endif

static void
bench_run(md_system_t *sys)
{
#ifdef BENCH_CCR_MATRIX
    bench_result_t res[CCR_SETTINGS];
    for (unsigned c = 0u; c < CCR_SETTINGS; c++) {
        if (c != 0u) {
            bench_matrix_reset(sys);
        }
        res[c].sound_tries = s_sound_tries;
        bench_ccr_set(c);
        bench_route(sys, &res[c]);
        bench_ccr_set(CCR_NORMAL);
        res[c].insns = (uint32_t)MD_CPU(sys)->instructions;
    }
    s_stack_used = bench_stack_used();
    bench_matrix_report(res);
#else
    bench_result_t res;
#ifdef BENCH_CCR
    bench_ccr_set(BENCH_CCR);
#endif
    bench_route(sys, &res);
#ifdef BENCH_CCR
    bench_ccr_set(CCR_NORMAL);
#endif
    s_stack_used = bench_stack_used();
    bench_report(sys, &res);
#endif
}
#endif

/* Read ROM.BIN into Low WRAM; returns its size, or 0 if missing or too large. */
static uint32_t
load_rom(void)
{
    static cdfs_filelist_entry_t entries[16];
    cdfs_filelist_t filelist;
    cdfs_filelist_default_init(&filelist, entries, 16);
    cdfs_filelist_root_read(&filelist);
    for (uint32_t i = 0; i < filelist.entries_count; i++) {
        const cdfs_filelist_entry_t *entry = &filelist.entries[i];
        if (entry->type != CDFS_ENTRY_TYPE_FILE || strcmp(entry->name, "ROM.BIN") != 0) {
            continue;
        }
#ifdef PORT_GAME_SOR2
        /* Through Low WRAM in parts, then to the RAM cartridge (EXP-0048). */
        if (entry->size == 0u || entry->size > CART_RAM_SIZE) {
            return 0u;
        }
#ifdef BENCH_FRAMES
        if (entry->size > BENCH_FRAMES_ADDR - CART_RAM_THROUGH) {
            return 0u; /* the frame records would overwrite the game image */
        }
#endif
        for (uint32_t done = 0u; done < entry->size; done += LOW_WRAM_ROM_MAX) {
            const uint32_t part = entry->size - done < LOW_WRAM_ROM_MAX
                ? entry->size - done : LOW_WRAM_ROM_MAX;
            if (cd_block_sectors_read(entry->starting_fad + done / 2048u,
                    (void *)LOW_WRAM_ROM_ADDR, part) != 0) {
                return 0u;
            }
            const volatile uint16_t *const from = (const volatile uint16_t *)LOW_WRAM_ROM_ADDR;
            volatile uint16_t *const to = (volatile uint16_t *)(CART_RAM_THROUGH + done);
            for (uint32_t i = 0u; i < (part + 1u) / 2u; i++) {
                to[i] = from[i];
            }
        }
        cpu_cache_purge(); /* nothing of the cartridge's range stays cached */
#else
        if (entry->size == 0u || entry->size > LOW_WRAM_ROM_MAX) {
            return 0u;
        }
        if (cd_block_sectors_read(entry->starting_fad, (void *)LOW_WRAM_ROM_ADDR,
                entry->size) != 0) {
            return 0u;
        }
#endif
        return (uint32_t)entry->size;
    }
    return 0u;
}

#ifdef PORT_SLAVE_SPRITES
/* EXP-0081: the mode byte of MODE.BIN ("SLVMODE=" then 'A', 'B' or 'C'),
 * read through the ROM staging area before the cartridge image; 0 if the
 * file is missing or malformed. */
static uint8_t
load_slave_mode(void)
{
    static cdfs_filelist_entry_t entries[16];
    cdfs_filelist_t filelist;
    cdfs_filelist_default_init(&filelist, entries, 16);
    cdfs_filelist_root_read(&filelist);
    for (uint32_t i = 0; i < filelist.entries_count; i++) {
        const cdfs_filelist_entry_t *entry = &filelist.entries[i];
        if (entry->type != CDFS_ENTRY_TYPE_FILE || strcmp(entry->name, "MODE.BIN") != 0) {
            continue;
        }
        const uint8_t *const buf = (const uint8_t *)LOW_WRAM_ROM_ADDR;
        if (entry->size != 2048u || cd_block_sectors_read(entry->starting_fad,
                (void *)LOW_WRAM_ROM_ADDR, 2048u) != 0 ||
            memcmp(buf, "SLVMODE=", 8u) != 0) {
            return 0u;
        }
        cpu_cache_purge();
        const uint8_t mode = buf[8];
        return (mode == SV_SLAVE_A || mode == SV_SLAVE_B || mode == SV_SLAVE_C ||
            mode == SV_SLAVE_E) ? mode : 0u;
    }
    return 0u;
}
#endif

#ifdef AOT_COLD_SPLIT
/*
 * Cold translated code (EXP-0066): the regions tools/m68k/aot_recomp.py
 * marked AOT_COLD are linked at AOT_COLD_ADDR in Low WRAM (aot_cold.x) and
 * stored on the disc as COLD.BIN. Read it there after the cartridge image
 * (the second game stages that through Low WRAM from 0x00280000) and check
 * its size and the tags at both ends against this build's aot_cold_tag.
 */
extern uint8_t aot_cold_start[] __asm__("__aot_cold_start");
extern uint8_t aot_cold_end[] __asm__("__aot_cold_end");
extern uint8_t aot_cold_tail_at[] __asm__("__aot_cold_tail_at");
extern const uint32_t aot_cold_tag;

#ifdef PORT_VRAM_HIGH
/* The guest VRAM is in High WRAM; the mirror sits at the bottom (EXP-0069). */
_Static_assert(AOT_COLD_ADDR >= SATURN_VIDEO_SHADOW_ADDR + SATURN_VIDEO_SHADOW_SIZE &&
        AOT_COLD_LIMIT <= 0x00300000UL,
    "cold translated code overlaps Low WRAM in use");
#else
_Static_assert(AOT_COLD_ADDR >= LOW_WRAM_VRAM_ADDR + MD_VRAM_SIZE && AOT_COLD_LIMIT <= 0x00300000UL &&
        (AOT_COLD_LIMIT <= SATURN_VIDEO_SHADOW_ADDR || AOT_COLD_ADDR >= SATURN_VIDEO_SHADOW_ADDR +
            SATURN_VIDEO_SHADOW_SIZE),
    "cold translated code overlaps Low WRAM in use");
#endif
#if defined(PORT_GAME_SOR2) && !defined(PORT_VRAM_HIGH)
_Static_assert(AOT_COLD_LIMIT <= SATURN_VIDEO_SHADOW_ADDR || AOT_COLD_ADDR >= LOW_WRAM_ROM_ADDR,
    "cold translated code overlaps Low WRAM in use");
#elif defined(PORT_GAME_SOR2)
/* COLD.BIN is read after the cartridge image has been staged through
 * 0x00280000 and copied to the RAM cartridge, so the two may share it. */
#else
_Static_assert(AOT_COLD_LIMIT <= SATURN_VIDEO_SHADOW_ADDR,
    "cold translated code overlaps the cartridge image");
#endif
#if defined(BENCH_DUMP) || defined(BENCH_CARD)
/* Per-frame records at 0x00210000-0x00220000, card text from 0x00240000. */
_Static_assert(AOT_COLD_ADDR >= 0x00220000UL && AOT_COLD_LIMIT <= 0x00240000UL,
    "cold translated code overlaps the benchmark's records");
#endif
#ifdef BENCH_SAMPLE
_Static_assert(AOT_COLD_ADDR >= SAMPLER_LOW_END || AOT_COLD_LIMIT <= SAMPLER_HIST_ADDR,
    "cold translated code overlaps the sampler's histogram or region totals");
#endif

static bool
load_aot_cold(void)
{
    const uint32_t size = (uint32_t)(aot_cold_end - aot_cold_start);
    if ((uintptr_t)aot_cold_start != AOT_COLD_ADDR || size < 16u) {
        return false;
    }
    static cdfs_filelist_entry_t entries[16];
    cdfs_filelist_t filelist;
    cdfs_filelist_default_init(&filelist, entries, 16);
    cdfs_filelist_root_read(&filelist);
    for (uint32_t i = 0; i < filelist.entries_count; i++) {
        const cdfs_filelist_entry_t *entry = &filelist.entries[i];
        if (entry->type != CDFS_ENTRY_TYPE_FILE || strcmp(entry->name, "COLD.BIN") != 0) {
            continue;
        }
        if (entry->size != size ||
            cd_block_sectors_read(entry->starting_fad, aot_cold_start, size) != 0) {
            return false;
        }
        cpu_cache_purge(); /* no stale line of the code's range stays cached */
        const volatile uint32_t *const head = (const volatile uint32_t *)aot_cold_start;
        const volatile uint32_t *const tail = (const volatile uint32_t *)aot_cold_tail_at;
        return head[0] == 0x434F4C44UL && head[1] == aot_cold_tag &&
            tail[0] == 0x454E4421UL && tail[1] == aot_cold_tag;
    }
    return false;
}
#endif

/* Mega Drive header checksum: 16-bit sum of the words from 0x200 to the end. */
static bool
rom_checksum_ok(const uint8_t *rom, uint32_t size)
{
    if (size < 0x200u) {
        return false;
    }
    uint16_t sum = 0u;
    for (uint32_t a = 0x200u; a + 1u < size; a += 2u) {
        sum = (uint16_t)(sum + (((uint16_t)rom[a] << 8) | rom[a + 1u]));
    }
    return sum == (uint16_t)(((uint16_t)rom[0x18Eu] << 8) | rom[0x18Fu]);
}

static void
halt_with_color(color_rgb1555_t color)
{
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL), color);
    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
}

/*
 * The guest CPU stopped in free play (an illegal instruction, or a native
 * routine meeting a case it does not handle): show where on a red screen
 * so a console hang can be read (EXP-0059). Never returns.
 */
static void
play_fault_report(const md_system_t *sys)
{
    vdp1_sync_wait();
    vdp2_scrn_display_clear();
    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL),
        COLOR_RGB1555(1, 16, 0, 0));
    vdp2_tvmd_display_set();
    dbgio_printf("\x1B[H\x1B[2J\n  GUEST CPU FAULT\n  PC %06lX OP %04X SR %04X\n"
        "  FRAME %lu\n  A7 %08lX\n  NATIVE %06lX\n",
        (unsigned long)(MD_CPU(sys)->fault_pc & 0xFFFFFFu), (unsigned)MD_CPU(sys)->fault_opcode,
        (unsigned)MD_CPU(sys)->sr, (unsigned long)g_perf_frames, (unsigned long)MD_CPU(sys)->a[7],
        (unsigned long)MD_CPU(sys)->fault_native);
    dbgio_flush();
    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
}

void
user_init(void)
{
    cd_block_init();
    smpc_peripheral_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    saturn_video_init();
    vdp_sync_vblank_in_set(on_vblank_in, NULL);
    /* The VBlank-out handler issues the peripheral INTBACK: main installs it
     * after starting the sound CPU, whose SMPC commands it could collide
     * with (EXP-0034). */
}

#ifdef PORT_SLAVE_CACHE
/* Runs on the slave SH-2: its cache starts off (EXP-0055). */
static void
slave_cache_on(void)
{
    SLAVE_RAN = 0x51A7E000UL | (uint32_t)cpu_dual_executor_get();
    cpu_cache_enable();
#ifdef PORT_SLAVE_SLEEP
    /* Park it: SLEEP until an interrupt, none of which it takes. */
    for (;;) {
        __asm__ volatile("sleep");
    }
#endif
}
#endif

int
main(void)
{
    md_system_t *const sys = &s_system;
#ifdef PORT_GAME_SOR2
    const uint8_t *const rom = (const uint8_t *)CART_RAM_ADDR;
#else
    const uint8_t *const rom = (const uint8_t *)LOW_WRAM_ROM_ADDR;
#endif
#ifdef PORT_BENCH
    bench_stack_fill(); /* first: the watermark (EXP-0041) */
#endif
#ifdef PORT_CPU_ONCHIP
    {
        /*
         * CPU_ONCHIP=1 (EXP-0085): two-way cache mode before anything uses
         * the emulated CPU, whose state lives in the on-chip RAM it frees
         * (MD_CPU_ADDR, ways 0 and 1 of the data array): there a store
         * costs no bus cycle, where High WRAM's write-through costs about
         * 3.75 (D-059). The cache is halved to 2 KiB.
         */
        const uint8_t mask = cpu_intc_mask_get();
        cpu_intc_mask_set(15);
        cpu_cache_way_mode_set(CPU_CACHE_MODE_2_WAY);
        cpu_cache_purge();
        cpu_intc_mask_set(mask);
    }
#endif
    scu_ihr_guard();
#ifdef PORT_GAME_SOR2
    /* The cartridge goes to the 4 MiB extended RAM cartridge: cyan without it. */
    dram_cart_init();
    if (dram_cart_id_get() != DRAM_CART_ID_4MIB) {
        halt_with_color(COLOR_RGB1555(1, 0, 24, 24));
    }
#endif
#ifdef PORT_SLAVE_SPRITES
    s_slave_mode = load_slave_mode();
    if (s_slave_mode == 0u) {
        halt_with_color(COLOR_RGB1555(1, 24, 24, 24)); /* grey: MODE.BIN unreadable */
    }
    saturn_video_slave_mode_set(s_slave_mode);
#endif
    const uint32_t rom_size = load_rom();
    if (rom_size == 0u) {
        halt_with_color(COLOR_RGB1555(1, 24, 12, 0)); /* orange: ROM.BIN unreadable */
    }
    if (!rom_checksum_ok(rom, rom_size)) {
        halt_with_color(COLOR_RGB1555(1, 24, 0, 24)); /* magenta: checksum mismatch */
    }
#ifdef NAT_FIXED_ROM
    /* Natives take the image's address and size as constants (EXP-0094). */
    if (rom != (const uint8_t *)(uintptr_t)(NAT_FIXED_ROM) || rom_size != (uint32_t)(NAT_FIXED_ROM_SIZE)) {
        halt_with_color(COLOR_RGB1555(1, 24, 0, 24)); /* magenta: not the image the natives expect */
    }
#endif
#ifdef AOT_COLD_SPLIT
    if (!load_aot_cold()) {
        halt_with_color(COLOR_RGB1555(1, 24, 24, 0)); /* yellow: COLD.BIN missing or not this build's */
    }
#endif

#ifdef PORT_SLAVE_CACHE
    /*
     * The slave keeps running Yaul's idle loop, which polls an on-chip
     * register; with its cache on it fetches nothing over the bus (EXP-0055).
     */
    cpu_dual_slave_set(slave_cache_on);
    cpu_dual_slave_notify();
#endif
#ifdef PORT_SLAVE_SPRITES
    if (s_slave_mode == SV_SLAVE_A) {
        (void)smpc_smc_sshoff_call(); /* as PORT_SSHOFF */
    } else {
        /* B and C: Yaul's polling loop calls the entry on each notify; the
         * first turns its cache on and signs. */
        cpu_dual_slave_set(saturn_video_slave_entry);
        cpu_dual_slave_notify();
        for (uint32_t spin = 0u; spin < 4000000u &&
            saturn_video_slave_signature() == 0u; spin++) {
        }
    }
#endif
#ifdef PORT_SSHOFF
    /*
     * The port never uses the slave SH-2, which runs under this SDK and in
     * Mednafen cost the master bus time (EXP-0035). SSHOFF stops it for good.
     * Like SNDOFF/SNDON, it is sent before the VBlank-out handler starts the
     * per-VBlank INTBACK, which an SMPC command could collide with (EXP-0034).
     */
    (void)smpc_smc_sshoff_call();
#endif
#if PORT_SOUND
    s_sound_tries = saturn_sound_start();
#endif
    vdp_sync_vblank_out_set(on_vblank_out, NULL);
    scu_ihr_guard();

    /* Sample port 1 L button for Japan Bare Knuckle mode on cold boot. */
    for (unsigned i = 0; i < 3u; i++) {
        vdp2_sync();
        vdp2_sync_wait();
    }
    smpc_peripheral_process();
    bool japan_mode = false;
    (void)read_saturn_pad_as_md(1, &japan_mode);

#ifdef PORT_VRAM_HIGH
    /*
     * VRAM_HIGH=1 (EXP-0069): the guest VRAM in High WRAM, where a read miss
     * costs about 3.3 cycles a long word against 15.7 in Low WRAM and a
     * store 3.8 against 14.3 on the console (D-059). Only the CPU touches it.
     */
    static uint8_t s_md_vram[MD_VRAM_SIZE] __attribute__((aligned(16)));
    uint8_t *vram = s_md_vram;
#else
    uint8_t *vram = (uint8_t *)LOW_WRAM_VRAM_ADDR;
    __asm__("" : "+r"(vram)); /* a fixed address, not an object GCC can size */
#endif
    md_system_init(sys, port_wram, vram, rom, rom_size, japan_mode);
#ifdef PORT_RENDER_NATIVE
    /* RENDER=native (EXP-0098): the per-frame tables go to the snapshots. */
    sys->vdp.take = sor2_tables_take;
    sys->vdp.take_ctx = &sys->vdp;
    sor2_tables_reset();
#endif
    if (m68k_aot_timing != (uint8_t)MDRT_TIMING) {
        halt_with_color(COLOR_RGB1555(1, 31, 31, 31)); /* white: code for another timing */
    }
    md_system_set_timing(sys, (m68k_timing_t)MDRT_TIMING);
#if MDRT_TIMING == 2
    m68k_set_test_points(MD_CPU(sys), mdrt_test_points, mdrt_test_point_count);
#endif
    m68k_set_aot(MD_CPU(sys), m68k_aot_run);
#ifdef PORT_NATIVES
    /* Code left to the interpreter may call a native entry too (EXP-0047). */
    m68k_set_natives(MD_CPU(sys), sor2_natives, sor2_native_count);
#endif
#if PORT_SOUND
    saturn_sound_connect(sys);
#ifndef PORT_BENCH
    if (s_sound_tries == 0u) {
        /* The sound CPU never started: one second of red. */
        vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL),
            COLOR_RGB1555(1, 31, 0, 0));
        for (unsigned i = 0; i < 60u; i++) {
            vdp2_sync();
            vdp2_sync_wait();
        }
    }
#endif
#endif
#ifdef PORT_BENCH
    bench_run(sys);
#endif

    pace_t pace;
    pace_init(&pace);
    for (;;) {
        scu_ihr_guard();
        smpc_peripheral_process();
        md_system_set_pad(sys, 0u, read_saturn_pad_as_md(1, NULL));
        md_system_set_pad(sys, 1u, read_saturn_pad_as_md(2, NULL));

        const uint16_t t0 = cpu_frt_count_get();
        md_system_step_frame(sys);
#if PORT_SOUND
        saturn_sound_frame(sys);
#endif
        const uint16_t t1 = cpu_frt_count_get();

        (void)pace_present(&pace, &sys->vdp, PORT_PACING != 0);
        const uint16_t t2 = cpu_frt_count_get();

        g_perf_step_ticks = (uint16_t)(t1 - t0);
        g_perf_sync_ticks = (uint16_t)(t2 - t1);
        g_perf_frames++;

        if (MD_CPU(sys)->faulted) {
            play_fault_report(sys);
        }
    }
}
