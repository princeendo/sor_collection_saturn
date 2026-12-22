/*
 * The host whole-game run of SoR1's lifted code (M3.2): the native reset, main
 * loop and VBlank handler on a fiber, against the lag-free reference
 * (run_mdrt.c, included here with its MDRT_WHOLE_RUN hooks) on the same route,
 * compared after every tick.
 *
 * The comparison point of tick T is the logic's frame wait ($01050C or
 * $01051E) after frame T's VBlank interrupt; tick 0 is the boot. A reference
 * anywhere else then fails the run. Compared: the VDP's memories and registers,
 * and every byte of work RAM but
 * - the 68000 stack (from the lowest A7 so far up to $FFFF00, the reset's A7),
 *   which the native side must leave zero;
 * - the queued unpacker's own state (D-141): $FFDD10-$FFDD27, $FFF600-$FFF7FF,
 *   and $FFDCD0-$FFDCD3 while both sides have a stream (neither is zero).
 *
 * - Lost ticks are the reference's (Colin, 2026-12-22): when its handler
 *   overran a frame, $FFFA00 is still clear at the comparison point, and the
 *   native logic does not run that tick either.
 * - Device reads (pads, version, VDP status, Z80 and YM2612) get the
 *   reference's answers, in its order; another address or size fails the run.
 * - Cartridge data comes from the packs; a read outside them fails the run.
 *
 * sor1_reset() and sor1_vblank_interrupt() are not lifted yet (M3.2b): the weak
 * ones below stop the run at their address. --reference-only checks the
 * reference's side alone.
 *
 * Usage: sor1_native_run ROM CORE.PAK SCRIPT CONSOLE RUN_DIR
 *            [--hold-life] [--reference-only]
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

#include "sor1_game.h"
#include "sor_fiber.h"
#include "vdp_port_shadow.h"

enum { STACK_TOP = 0xFF00, WAIT_FLAG = 0xFA00, READ_QUEUE = 1 << 16 };

static md_system_t *s_ref;
static m68k_bus_t s_bus; /* the reference's own callbacks */
static uint32_t s_floor = STACK_TOP;
static bool s_reference_only, s_bad;
static sor_fiber_t s_fiber;
static vdp_shadow_t s_shadow;
static unsigned long s_ticks, s_lost;
static uint32_t s_outside, s_unread;
static bool s_is_outside, s_is_unread;
static bool s_on_fiber; /* the main loop's code runs, not the VBlank handler's */

static struct {
    uint32_t addr, value;
    uint8_t size;
} s_reads[READ_QUEUE];
static uint32_t s_head, s_tail;

/* --- the reference --- */

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (s_ref == NULL || cpu != &s_ref->cpu) return;
    const uint32_t a7 = cpu->a[7] & 0xFFFFFFu;
    if (a7 >= 0xFF0000u && (a7 & 0xFFFFu) < s_floor) s_floor = a7 & 0xFFFFu;
}

static uint32_t record(uint32_t addr, uint8_t size, uint32_t value) {
    addr &= 0xFFFFFFu;
    if (s_reference_only || addr < 0xA00000u || addr >= 0xE00000u) return value;
    if (s_tail - s_head == READ_QUEUE) {
        if (!s_bad) fputs("device read queue full\n", stderr);
        s_bad = true;
        return value;
    }
    s_reads[s_tail % READ_QUEUE].addr = addr;
    s_reads[s_tail % READ_QUEUE].value = value;
    s_reads[s_tail++ % READ_QUEUE].size = size;
    return value;
}
static uint8_t ref_read8(void *c, uint32_t a) { return (uint8_t)record(a, 1u, s_bus.read8(c, a)); }
static uint16_t ref_read16(void *c, uint32_t a) { return (uint16_t)record(a, 2u, s_bus.read16(c, a)); }
static uint32_t ref_read32(void *c, uint32_t a) { return record(a, 4u, s_bus.read32(c, a)); }

/* --- the platform boundary (sor1_game.h) --- */

/* The run stops at this tick: the main loop's code goes no further. */
static void stop_logic(void) {
    while (s_on_fiber) sor_yield_frame();
}

void sor1_reset(void); /* $000208, into the main loop: never returns */
void sor1_vblank_interrupt(void); /* $019D16 */
__attribute__((weak)) void sor1_reset(void) { sor1_outside_slice(0x000208u); }
__attribute__((weak)) void sor1_vblank_interrupt(void) {
    if (!s_is_outside) s_outside = 0x019D16u;
    s_is_outside = true;
}

const uint8_t *sor1_fault(uint32_t addr, uint32_t len) {
    static const uint8_t zeros[0x10000];
    (void)len;
    if (!s_is_unread) s_unread = addr;
    s_is_unread = true;
    return zeros;
}
void sor1_outside_slice(uint32_t pc) {
    if (!s_is_outside) s_outside = pc;
    s_is_outside = true;
    stop_logic();
}
void sor1_wait_vblank(void) {
    if (!s_on_fiber) sor1_outside_slice(0x01050Cu); /* no wait belongs in the handler */
    if (!s_on_fiber) return;
    do {
        sor_yield_frame();
    } while (sor1_r8(0xFFFA00u) != 0u);
}
/* shortcut: no driver runs here, so the run stops at the first call; M3.2c
 * gives it the interpreter, as sor2_native_run.c does. */
void sor1_sound_driver(uint32_t entry) {
    if (!s_is_outside) s_outside = entry;
    s_is_outside = true;
}
void sor1_dev_write(uint32_t addr, uint32_t value, uint8_t size) {
    addr &= 0xFFFFFFu;
    if (addr >= 0xC00000u && addr < 0xE00000u) sor2_vdp_port_write(addr, value, size);
}
uint32_t sor1_dev_read(uint32_t addr, uint8_t size) {
    addr &= 0xFFFFFFu;
    if (s_head != s_tail && s_reads[s_head % READ_QUEUE].addr == addr && s_reads[s_head % READ_QUEUE].size == size) {
        return s_reads[s_head++ % READ_QUEUE].value;
    }
    (void)sor1_fault(addr, size);
    stop_logic(); /* a poll would never end */
    return 0u;
}
/* A VDP DMA's source bytes (sor2_vdp_port.h). */
const uint8_t *sor2_vdp_port_source(uint32_t addr, uint32_t len) { return sor1_data(addr, len); }

/* --- the comparison --- */

static void logic(void *arg) {
    (void)arg;
    sor1_reset();
}

static bool long_set(const uint8_t *p) { return (p[0] | p[1] | p[2] | p[3]) != 0u; }

static bool compare(md_system_t *sys, unsigned long tick) {
    md_system_finish_logic(sys);
    const uint32_t pc = sys->cpu.pc & 0xFFFFFFu;
    const bool waits = (pc >= 0x01050Cu && pc <= 0x010510u) || (pc >= 0x01051Eu && pc <= 0x010522u);
    if (!waits) {
        printf("tick %lu: the reference is not at a frame wait: $%06X\n", tick, (unsigned)pc);
        return false;
    }
    s_ticks++;
    const bool lost = sys->wram[WAIT_FLAG] == 0u;
    if (lost) {
        s_lost++;
        printf("tick %lu: the reference lost a tick\n", tick);
    }
    if (s_reference_only) return !s_bad;

    if (tick >= 2u) sor1_vblank_interrupt(); /* the reference's first frame has none (md_bus.c) */
    s_on_fiber = true;
    const bool alive = lost || sor_fiber_resume(&s_fiber);
    s_on_fiber = false;
    if (!alive) {
        printf("tick %lu: the native logic returned\n", tick);
        return false;
    }
    if (s_is_outside) printf("tick %lu: native code not lifted: $%06X\n", tick, (unsigned)s_outside);
    if (s_is_unread) printf("tick %lu: a read with no answer: $%06X\n", tick, (unsigned)s_unread);
    if (s_is_outside || s_is_unread || s_bad) return false;
    if (s_head != s_tail) {
        printf("tick %lu: the reference read a device %u times more, next $%06X\n", tick,
               (unsigned)(s_tail - s_head), (unsigned)s_reads[s_head % READ_QUEUE].addr);
        return false;
    }
    unsigned shown = 0u;
    const bool streams = long_set(&sys->wram[0xDCD0]) && long_set(&g_wram[0xDCD0]);
    for (uint32_t i = 0; i < 0x10000u; i++) {
        if ((i >= 0xDD10u && i < 0xDD28u) || (i >= 0xF600u && i < 0xF800u)) continue;
        if (streams && i >= 0xDCD0u && i < 0xDCD4u) continue;
        const uint8_t want = i >= s_floor && i < STACK_TOP ? 0u : sys->wram[i];
        if (g_wram[i] != want && shown++ < 16u) {
            printf("  $FF%04X: native %02X, reference %02X\n", (unsigned)i, g_wram[i], want);
        }
    }
    const uint32_t vdp = vdp_shadow_diff(&s_shadow, &sys->vdp);
    if (shown != 0u || vdp != 0u) {
        printf("tick %lu: %u work RAM and %u VDP bytes differ (mode %02X%02X)\n", tick, shown, (unsigned)vdp,
               sys->wram[0xFF00], sys->wram[0xFF01]);
        return false;
    }
    return true;
}

bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    if (frame == 1u) {
        s_ref = sys;
        s_bus = sys->cpu.bus;
        sys->cpu.bus.read8 = ref_read8;
        sys->cpu.bus.read16 = ref_read16;
        sys->cpu.bus.read32 = ref_read32;
    }
    return compare(sys, frame - 1u);
}
bool mdrt_whole_end(md_system_t *sys, unsigned frame) { return compare(sys, frame); }

/* --- setup --- */

static void open_pack(const char *core, const char *name) {
    char path[1024];
    const char *slash = strrchr(core, '/');
    const int dir = slash == NULL ? 0 : (int)(slash - core) + 1;
    snprintf(path, sizeof path, "%.*s%s", dir, core, name);
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        perror(path);
        exit(2);
    }
    (void)fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    rewind(f);
    void *blob = malloc((size_t)n + 1u); /* the packs stay open to the end */
    if (blob == NULL || fread(blob, 1u, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "%s: read failed\n", path);
        exit(2);
    }
    (void)fclose(f);
    const bool is_core = strcmp(name, "CORE.PAK") == 0;
    if ((is_core ? sor1_open_core : sor1_open_pack)(blob, (uint32_t)n) != SAT_SPAK_OK) {
        fprintf(stderr, "%s: not a pack\n", path);
        exit(2);
    }
}

int main(int argc, char **argv) {
    bool hold = false;
    if (argc < 6) {
        fprintf(stderr, "Usage: %s ROM CORE.PAK SCRIPT CONSOLE RUN_DIR [--hold-life] [--reference-only]\n", argv[0]);
        return 2;
    }
    for (int i = 6; i < argc; i++) {
        if (strcmp(argv[i], "--hold-life") == 0) hold = true;
        else if (strcmp(argv[i], "--reference-only") == 0) s_reference_only = true;
        else {
            fprintf(stderr, "unknown option %s\n", argv[i]);
            return 2;
        }
    }
    open_pack(argv[2], "CORE.PAK");
    open_pack(argv[2], "PLAYERS.PAK");
    open_pack(argv[2], "ART.PAK");
    if (hold && !s_reference_only) {
        /* shortcut: the native side cannot hold the life yet; M3.2c adds it
         * once a routine to hold it for is lifted. */
        fputs("--hold-life needs --reference-only for now\n", stderr);
        return 2;
    }
    const sor2_vdp_sink_t sink = vdp_shadow_sink(&s_shadow);
    sor2_vdp_port_init(&sink);
    static uint8_t stack[1u << 20];
    sor_fiber_init(&s_fiber, stack, sizeof stack, logic, NULL);
    char *args[] = { argv[0], "--no-ppm", "--lag-free", "--timing", "exact", "--script", argv[3], argv[4],
                     argv[1], argv[5], hold ? "--hold-life" : NULL, NULL };
    if (hold) { /* options come before the console */
        for (int i = 10; i > 1; i--) args[i] = args[i - 1];
        args[1] = "--hold-life";
    }
    const bool pass = run_mdrt_main(hold ? 11 : 10, args) == 0 && s_ticks != 0u;
    printf("%s %s: %lu ticks, %lu of them lost, "
           "stack floor $FF%04X\n",
           s_reference_only ? "reference" : "native run", pass ? "pass" : "FAIL", s_ticks, s_lost,
           (unsigned)s_floor);
    return pass ? 0 : 1;
}
