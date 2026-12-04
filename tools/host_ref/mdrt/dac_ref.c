/*
 * M2.1b: the C DAC model's writes for each sample request, so
 * tools/pack/sor2_dac.py can be compared with it. For every request on stdin
 * (hex, one per line) prints "REQ N" and then N lines "VALUE MCLK" (hex
 * value, master clocks after the first write), or "REQ 0" when the request
 * plays nothing.
 *
 *   clang -std=c11 -O2 -Itools/host_ref/mdrt tools/host_ref/mdrt/dac_ref.c \
 *       tools/host_ref/mdrt/md_dac.c -o dac_ref
 *   dac_ref ROM ZRAM < requests.txt
 */
#include <stdio.h>
#include <stdlib.h>

#include "md_dac.h"

static uint8_t *slurp(const char *path, long *size) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *p = malloc((size_t)*size);
    if (p == NULL || fread(p, 1, (size_t)*size, f) != (size_t)*size) { perror(path); exit(1); }
    fclose(f);
    return p;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s ROM ZRAM < requests\n", argv[0]);
        return 2;
    }
    long rom_size, zram_size;
    uint8_t *rom = slurp(argv[1], &rom_size);
    uint8_t *zram = slurp(argv[2], &zram_size);
    if (zram_size != MD_DAC_ZRAM_SIZE) { fprintf(stderr, "Z80 RAM must be 8 KiB\n"); return 1; }
    static md_dac_t dac;
    static md_dac_write_t w[1u << 20];
    unsigned req;
    while (scanf("%x", &req) == 1) {
        md_dac_init(&dac);
        md_dac_request(&dac, zram, rom, (uint32_t)rom_size, (uint8_t)req, 0);
        size_t n = 0, got;
        while ((got = md_dac_run(&dac, INT64_MAX / 2, w + n, (sizeof(w) / sizeof(w[0])) - n)) != 0u) {
            n += got;
        }
        printf("%02X %zu\n", req, n);
        for (size_t i = 0; i < n; i++) {
            printf("%02X %lld\n", w[i].value, (long long)(w[i].mclk - w[0].mclk));
        }
    }
    return 0;
}
