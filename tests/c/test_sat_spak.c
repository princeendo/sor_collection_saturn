/*
 * Host driver for src/common/sat_spak.c (M2.1b): reads a pack, opens it and
 * prints "open RESULT" then, for each address on stdin (hex), "ADDR OFFSET
 * SIZE" (offset into the pack's data, or -1 when the lookup finds nothing).
 */
#include <stdio.h>
#include <stdlib.h>

#include "sat_pak.h"

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    FILE *f = fopen(argv[1], "rb");
    if (f == NULL) return 1;
    static uint8_t buf[1u << 20];
    const size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    sat_spak_t pak;
    const sat_spak_result_t r = sat_spak_open(&pak, buf, (uint32_t)n);
    printf("open %d\n", (int)r);
    unsigned a;
    while (r == SAT_SPAK_OK && scanf("%x", &a) == 1) {
        uint32_t size = 0;
        const uint8_t *p = sat_spak_lookup(&pak, a, &size);
        /* The page-directory search (src/sor2/game/sor2_data.c) must find
         * the same entry. */
        const uint32_t first = sat_spak_lower_bound(&pak, a & ~0xFFFu);
        uint32_t range_size = 0;
        const uint8_t *q = sat_spak_lookup_range(&pak, a, &range_size, first != 0u ? first - 1u : 0u,
                                                 sat_spak_lower_bound(&pak, (a | 0xFFFu) + 1u));
        if (q != p || (p != NULL && range_size != size)) {
            printf("%X range lookup differs\n", a);
            continue;
        }
        printf("%X %ld %u\n", a, p == NULL ? -1L : (long)(p - pak.data), p == NULL ? 0u : size);
    }
    return 0;
}
