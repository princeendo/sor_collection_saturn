/* Feed the route's YM/PSG writes and DAC requests through ym_scsp as
 * saturn_sound.c does; print the DAC slot's mix word at each request. */
#define main test_main
#include "test_copy.c"
#undef main
#include <stdlib.h>
typedef struct { long long mclk; int port; unsigned val; } ev_t;
static ev_t evs[600000];
static int cmp(const void *a, const void *b) {
    const ev_t *x = a, *y = b;
    return x->mclk < y->mclk ? -1 : x->mclk > y->mclk ? 1 : 0;
}
int main(int argc, char **argv) {
    (void)argc;
    FILE *f = fopen(argv[1], "rb"); fread(g_rom, 1, sizeof(g_rom), f); fclose(f);
    f = fopen(argv[2], "rb"); fread(g_zram, 1, sizeof(g_zram), f); fclose(f);
    size_t n = 0;
    f = fopen(argv[3], "r"); /* sound log: MCLK PORT VALUE */
    while (n < 600000 && fscanf(f, "%lld %d %x", &evs[n].mclk, &evs[n].port, &evs[n].val) == 3) n++;
    fclose(f);
    f = fopen(argv[4], "r"); /* requests: MCLK VALUE */
    long long m; unsigned v;
    while (n < 600000 && fscanf(f, "%lld %x", &m, &v) == 2) { evs[n].mclk = m; evs[n].port = 6; evs[n].val = v; n++; }
    fclose(f);
    qsort(evs, n, sizeof(evs[0]), cmp); /* stable enough: requests rarely tie */
    static ym_scsp_t s;
    const ym_scsp_io_t io = { rec_reg16, rec_ram_read16, rec_ram8, rec_ram16, rec_wait, NULL, g_ram };
    ym_scsp_init(&s, &io); seq_drain(0u);
    long long frame = 0; size_t i = 0; uint32_t ym_end = 0, rem = 0;
    const long long FR = 262 * 3420;
    while (i < n) {
        while (i < n && evs[i].mclk < (frame + 1) * FR) {
            const ev_t *e = &evs[i++];
            const uint32_t in = (uint32_t)(e->mclk - frame * FR);
            if (e->port == 6) {
                md_dac_play_t p;
                if (!md_dac_lookup(g_zram, g_rom, sizeof(g_rom), (uint8_t)e->val, &p)) p.len = 0;
                if (e->val >= 0x81) {
                    ym_scsp_reg(&s, 0, 0x2B, 0x80);
                    if (p.pan) ym_scsp_reg(&s, 1, 0xB6, 0xC0);
                }
                ym_scsp_dac_play(&s, in, p.data, p.bank == MD_DAC_LOCAL ? YM_SCSP_DAC_LOCAL : p.bank, p.ptr, p.len, p.delay);
                printf("frame %lld req %02X dac_enable %d B6 %02X", frame, e->val, s.dac_enable, s.regs[1][0xB6]);
                printf(" mix-before-flush %04X\n", s.slot[24][11]);
            } else if (e->port < 4) {
                ym_scsp_write(&s, (uint8_t)e->port, (uint8_t)e->val);
            } else {
                ym_scsp_psg_write(&s, (uint8_t)e->val);
            }
        }
        rem += FR; ym_end += rem / 1008u; rem %= 1008u;
        ym_scsp_flush(&s, ym_end);
        const uint32_t end_ring = (uint32_t)(((uint64_t)ym_end * 44100u) / 53267u) + 1800u;
        put_be16(SEQ_CONTROL + 4u, (uint16_t)(end_ring - 1800u));
        seq_drain(end_ring - 1800u);
        frame++;
    }
    return 0;
}
