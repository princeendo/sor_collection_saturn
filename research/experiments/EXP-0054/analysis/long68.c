/* The sound CPU program over SoR2's real requests from boot to LAST, at one
 * frame per 735 SCSP samples; reports 68000 writes above the ring's spill. */
#define main test_main
#include "test_copy3.c"
#undef main
#include <stdlib.h>
int main(int argc, char **argv) {
    (void)argc;
    FILE *f = fopen(argv[1], "rb"); fread(g_rom, 1, sizeof(g_rom), f); fclose(f);
    f = fopen(argv[2], "rb"); fread(g_zram, 1, sizeof(g_zram), f); fclose(f);
    const unsigned last = (unsigned)atoi(argv[4]);
    static long long rm[1024]; static unsigned rv[1024]; unsigned nreq = 0;
    f = fopen(argv[3], "r");
    while (nreq < 1024 && fscanf(f, "%lld %x", &rm[nreq], &rv[nreq]) == 2) nreq++;
    fclose(f);
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_regs, 0, sizeof(g_regs)); memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io);
    const m68k_bus_t bus = { snd_read8, snd_read16, snd_read32, snd_write8, snd_write16,
        snd_write32, NULL, NULL, NULL, NULL, NULL, 0u, NULL, NULL };
    m68k_init(&g_cpu, &bus); m68k_reset(&g_cpu); g_cpu_start = (uint32_t)g_cpu.cycles;
    cpu_run_samples(16u);
    unsigned next = 0; uint32_t ym_end = 0, rem = 0;
    for (unsigned fr = 0; fr < last; fr++) {
        while (next < nreq && rm[next] < (long long)(fr + 1) * FRAME_MCLK) {
            play(&s, (uint32_t)(rm[next] - (long long)fr * FRAME_MCLK), (uint8_t)rv[next]); next++;
        }
        cpu_run_samples(735u);
        rem += FRAME_MCLK; ym_end += rem / 1008u; rem %= 1008u;
        ym_scsp_flush(&s, ym_end);
    }
    cpu_run_samples(3000u);
    printf("frames 0-%u, %u requests: stray 68000 writes %u (first at %05X, pc %06X, sample %u)\n",
        last, next, g_stray_writes, g_first_stray, g_first_stray_pc, g_first_stray_sample);
    return 0;
}
