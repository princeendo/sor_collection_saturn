/* Run the sound CPU program (on the mdrt 68000 core) over SoR2's real DAC
 * requests for a span of frames; compare ring and state with the C reference. */
#define main test_main
#include "test_copy.c"
#undef main
#include <stdlib.h>
int main(int argc, char **argv) {
    (void)argc;
    FILE *f = fopen(argv[1], "rb"); fread(g_rom, 1, sizeof(g_rom), f); fclose(f);
    f = fopen(argv[2], "rb"); fread(g_zram, 1, sizeof(g_zram), f); fclose(f);
    const unsigned first = (unsigned)atoi(argv[4]), last = (unsigned)atoi(argv[5]);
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
    ym(&s, 0, 0x2B, 0x80);
    unsigned next = 0; uint32_t ym_end = 0, rem = 0; unsigned plays = 0;
    while (next < nreq && rm[next] < (long long)first * FRAME_MCLK) next++;
    for (unsigned fr = first; fr < last; fr++) {
        while (next < nreq && rm[next] < (long long)(fr + 1) * FRAME_MCLK) {
            play(&s, (uint32_t)(rm[next] - (long long)fr * FRAME_MCLK), (uint8_t)rv[next]);
            printf("frame %u request %02X\n", fr, rv[next]); plays++; next++;
        }
        cpu_run_samples(735u);
        rem += FRAME_MCLK; ym_end += rem / 1008u; rem %= 1008u;
        ym_scsp_flush(&s, ym_end);
    }
    cpu_run_samples(3000u);
    assert(be16(DAC_READ) == be16(DAC_WRITE) && s.dac_write < DAC_ENTRIES);
    static uint8_t ring[4096]; static uint8_t state[S_SIZE];
    memcpy(ring, g_ram + DAC_RING, sizeof(ring)); memcpy(state, g_ram + STATE, sizeof(state));
    unsigned distinct = 0;
    for (unsigned i = 1; i < 4096; i++) distinct += ring[i] != ring[i - 1];
    memset(g_ram + DAC_RING, 0, sizeof(ring)); memset(g_ram + STATE, 0, S_LUT);
    stw_set(S_FILLED, 1800u); put_be16(DAC_READ, 0u);
    while (ref_dac_pass()) {}
    unsigned ring_diff = 0;
    for (unsigned i = 0; i < 4096; i++) ring_diff += ring[i] != g_ram[DAC_RING + i];
    printf("68000 vs reference: ring bytes differing %u of 4096 (68000 ring has %u steps); state %s\n",
        ring_diff, distinct, memcmp(state, g_ram + STATE, S_LUT) == 0 ? "same" : "DIFFERS");
    return 0;
}
