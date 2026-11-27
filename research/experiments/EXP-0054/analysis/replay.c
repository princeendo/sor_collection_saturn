/* Replay SoR2's real DAC requests through the Saturn path (lookup, chunk
 * upload, the player's C reference) and compare with md_dac, per play. */
#define main test_main
#include "test_copy.c"
#undef main
#include <stdlib.h>

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"); fread(g_rom, 1, sizeof(g_rom), f); fclose(f);
    f = fopen(argv[2], "rb"); fread(g_zram, 1, sizeof(g_zram), f); fclose(f);
    const unsigned first = (unsigned)atoi(argv[4]), last = (unsigned)atoi(argv[5]);
    static long long req_mclk[1024]; static unsigned req_val[1024]; unsigned nreq = 0;
    f = fopen(argv[3], "r");
    while (nreq < 1024 && fscanf(f, "%lld %x", &req_mclk[nreq], &req_val[nreq]) == 2) nreq++;
    fclose(f);
    static ym_scsp_t s; static md_dac_t dac;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    memset(g_ram, 0, sizeof(g_ram));
    ym_scsp_init(&s, &io); seq_drain(0u); md_dac_init(&dac);
    ym(&s, 0, 0x2B, 0x80);
    g_ref_log_count = 0u; g_ref_plays = 0u;
    static md_dac_write_t writes[65536]; size_t n_writes = 0u;
    static uint8_t play_req[4096];
    uint32_t ym_end = 0u, rem = 0u; unsigned next = 0;
    while (next < nreq && req_mclk[next] < (long long)first * FRAME_MCLK) next++;
    for (unsigned fr = first; fr < last; fr++) {
        const long long base = (long long)(fr - first) * FRAME_MCLK;
        while (next < nreq && req_mclk[next] < (long long)(fr + 1) * FRAME_MCLK) {
            const uint32_t in = (uint32_t)(req_mclk[next] - (long long)fr * FRAME_MCLK);
            const uint16_t before = g_ref_plays;
            md_dac_request(&dac, g_zram, g_rom, sizeof(g_rom), (uint8_t)req_val[next], base + in);
            play(&s, in, (uint8_t)req_val[next]);
            (void)before;
            next++;
        }
        n_writes += md_dac_run(&dac, base + FRAME_MCLK, writes + n_writes, 65536 - n_writes);
        rem += FRAME_MCLK; ym_end += rem / 1008u; rem %= 1008u;
        const uint32_t end_ring = (uint32_t)(((uint64_t)ym_end * 44100u) / 53267u) + 1800u;
        put_be16(SEQ_CONTROL + 4u, (uint16_t)(end_ring - 1800u));
        ym_scsp_flush(&s, ym_end);
        seq_drain(end_ring - 1800u);
    }
    /* Per play: compare values in order. */
    size_t k = 0, r = 0;
    while (k < n_writes && r < g_ref_log_count) {
        const uint8_t req = writes[k].request; const uint16_t pl = g_ref_log_play[r];
        size_t ml = 1, rl = 0;
        while (k + ml < n_writes && writes[k + ml].request == 0) ml++;
        while (r + rl < g_ref_log_count && g_ref_log_play[r + rl] == pl) rl++;
        size_t common = ml < rl ? ml : rl, same = 0;
        for (size_t i = 0; i < common; i++) same += g_ref_log_value[r + i] == writes[k + i].value;
        printf("$%02X md %5zu player %5zu same %5zu/%zu%s\n", req, ml, rl, same, common,
               same == common ? "" : "  <-- DIFFERS");
        k += ml; r += rl;
    }
    return 0;
}
