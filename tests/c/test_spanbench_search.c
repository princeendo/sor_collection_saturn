/* Host test for the span bench's lookup (M4.2b): argv[1] lists an address and a length a line;
 * prints the steps of sor3_data.c, those when it is asked again, those of
 * sat_spak_lookup_range over the same entries, and the address found or -1. The Python test counts the steps: it builds
 * copies of both sources with a STEP at each halving. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned steps;
#define STEP() (steps++)

#include "sat_spak_steps.c"
#include "sor3_data_steps.c"
#include "spans_test.h" /* SPANS, k_spans (address, size), k_index (SPAK entries) */

uint8_t g_wram[0x10000];
static uint8_t s_bytes[1u << 22];

const uint8_t *sor3_data_missing(uint32_t addr, uint32_t len) {
    (void)addr;
    (void)len;
    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    FILE *f = fopen(argv[1], "r");
    if (f == NULL) return 2;
    static sor3_span_t spans[SPANS];
    for (uint32_t i = 0; i < SPANS; i++) {
        spans[i] = (sor3_span_t){ k_spans[i][0], k_spans[i][1], s_bytes + k_spans[i][0] };
    }
    sor3_data_open(spans, SPANS);
    const sat_spak_t pak = { .index = k_index, .data = s_bytes, .count = SPANS, .data_bytes = sizeof(s_bytes) };
    unsigned long address, len;
    while (fscanf(f, "%lu %lu", &address, &len) == 2) {
        sor3_data_forget();
        steps = 0;
        const uint8_t *const p = sor3_data((uint32_t)address, (uint32_t)len);
        const unsigned mine = steps;
        const uint8_t *const again = sor3_data((uint32_t)address, (uint32_t)len);
        if (again != p) return 3;
        /* Found: kept, so the second time takes no step. Not found: searched again. */
        const unsigned kept = steps - mine;
        uint32_t first = sat_spak_lower_bound(&pak, (uint32_t)address >> 12 << 12);
        const uint32_t end = sat_spak_lower_bound(&pak, (((uint32_t)address >> 12) + 1u) << 12);
        if (first != 0u) first--;
        steps = 0;
        uint32_t size;
        (void)sat_spak_lookup_range(&pak, (uint32_t)address, &size, first, end);
        printf("%u %u %u %ld\n", mine, kept, steps, p == NULL ? -1L : (long)(p - s_bytes));
    }
    fclose(f);
    sor3_data_forget();
    return sor3_data(0xFF0010u, 4u) == g_wram + 0x10 && sor3_data(0xFFFFFEu, 4u) == NULL ? 0 : 4;
}
