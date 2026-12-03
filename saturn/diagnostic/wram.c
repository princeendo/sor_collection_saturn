#include <yaul.h>

#include <string.h>

#include "m68k_aot.h"

enum {
    LOW_WRAM_ADDRESS = 0x00200000,
    MD_WRAM_ADDRESS = 0x00FF0000,
    WRAM_BYTES = 0x10000,
    WORDS_PER_SLICE = 2048,
};

typedef struct {
    m68k_t cpu;
    uint8_t wram[WRAM_BYTES];
} workload_t;

typedef struct {
    uint32_t ticks;
    bool valid;
} result_t;

static workload_t high_workload __aligned(4096);

static __attribute__((noinline)) void
run_slice(m68k_t *cpu)
{
    for (unsigned i = 0; i < WORDS_PER_SLICE; i++) {
        cpu->d[0] = aot_r16(cpu, cpu->a[0], 0u);
        cpu->d[0] = aot_add_w(cpu, cpu->d[0], 1u);
        (void)aot_w16(cpu, cpu->a[0], (uint16_t)cpu->d[0], 0u);
        cpu->a[0] += 2u;
    }
}

static __attribute__((noinline, noclone)) result_t
measure(m68k_t *cpu, uint8_t *wram)
{
    memset(cpu, 0, sizeof(*cpu));
    cpu->bus.fast_wram = wram;
    cpu->a[0] = MD_WRAM_ADDRESS;
    for (unsigned offset = 0; offset < WRAM_BYTES; offset += 2) {
        aot_be_w16(wram + offset, (uint16_t)(offset / 2));
    }

    result_t result = { .valid = true };
    for (unsigned offset = 0; offset < WRAM_BYTES; offset += 2 * WORDS_PER_SLICE) {
        const uint16_t start = cpu_frt_count_get();
        run_slice(cpu);
        const uint16_t elapsed = (uint16_t)(cpu_frt_count_get() - start);
        result.ticks += elapsed;
        result.valid &= elapsed != 0;
    }

    result.valid &= cpu->a[0] == MD_WRAM_ADDRESS + WRAM_BYTES;
    result.valid &= cpu->d[0] == 0x8000u && cpu->sr == (AOT_SR_N | AOT_SR_V);
    for (unsigned offset = 0; offset < WRAM_BYTES; offset += 2) {
        result.valid &= aot_be_r16(wram + offset) == offset / 2 + 1;
    }
    return result;
}

void
user_init(void)
{
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
        VDP2_TVMD_HORZ_NORMAL_A, VDP2_TVMD_VERT_224);
    vdp2_tvmd_display_clear();
}

int
main(void)
{
    workload_t *const low_workload = (workload_t *)LOW_WRAM_ADDRESS;
    enum { HH, HL, LH, LL, PLACEMENTS };
    const struct {
        m68k_t *cpu;
        uint8_t *wram;
    } placements[PLACEMENTS] = {
        [HH] = { &high_workload.cpu, high_workload.wram },
        [HL] = { &high_workload.cpu, low_workload->wram },
        [LH] = { &low_workload->cpu, high_workload.wram },
        [LL] = { &low_workload->cpu, low_workload->wram },
    };
    static const uint8_t order[][PLACEMENTS] = {
        { HH, LL, HL, LH },
        { LH, HL, LL, HH },
        { HL, LH, HH, LL },
        { LL, HH, LH, HL },
    };
    enum { TRIALS = sizeof(order) / sizeof(order[0]) };
    result_t results[TRIALS][PLACEMENTS];

    /* Each placement runs once in each position with the display disabled. */
    for (unsigned trial = 0; trial < TRIALS; trial++) {
        for (unsigned position = 0; position < PLACEMENTS; position++) {
            const unsigned p = order[trial][position];
            results[trial][p] = measure(placements[p].cpu, placements[p].wram);
        }
    }

    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp2_tvmd_display_set();
    dbgio_printf("\x1B[H\x1B[2J\n  SATURN WRAM TIMING\n\n"
        "  %u WORD UPDATES  FRT /128\n"
        "  CPU/BUFFER  H=HIGH  L=LOW\n\n"
        "        HH     HL     LH     LL\n", WRAM_BYTES / 2u);
    for (unsigned trial = 0; trial < TRIALS; trial++) {
        dbgio_printf("  %u", trial + 1);
        bool valid = true;
        for (unsigned p = 0; p < PLACEMENTS; p++) {
            dbgio_printf(" %6lu", (unsigned long)results[trial][p].ticks);
            valid &= results[trial][p].valid;
        }
        dbgio_puts(valid ? "  PASS\n" : "  FAIL\n");
    }
    dbgio_flush();

    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
}
