/* Sound CPU program with the DAC idle (no plays): the SCSP clock runs on for
 * STALL samples with no frames flushed, then frames resume. Reports 68000
 * writes in sound RAM 0x18000-0x7FFFF. */
#define main test_main
#include "test_copy2.c"
#undef main
#include <stdlib.h>
int main(int argc, char **argv) {
    (void)argc;
    const unsigned stall = (unsigned)atoi(argv[1]);
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs)); memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus); m68k_reset(&g_cpu); g_cpu_start = (uint32_t)g_cpu.cycles;
    cpu_run_samples(16u);
    uint32_t ym_end = 0, rem = 0;
    for (unsigned fr = 0; fr < 300; fr++) {
        cpu_run_samples(fr == 100 ? stall : 735u);
        rem += FRAME_MCLK; ym_end += rem / 1008u; rem %= 1008u;
        ym_scsp_flush(&s, ym_end);
    }
    cpu_run_samples(3000u);
    printf("idle, stall %5u samples: 68000 writes in 0x18000-0x7FFFF: %u (highest %05X)\n", stall, g_stray_count, g_stray_max);
    return 0;
}
