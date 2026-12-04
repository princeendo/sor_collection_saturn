/*
 * Count executed 68000 instructions per address (M2.2b scope measurement).
 *
 * Reads the "PC MCLK" trace a -DMDRT_TRACE_HOOK run_mdrt writes with
 * MDRT_TRACE_FILE / MDRT_TRACE_FIRST / MDRT_TRACE_LAST (frame lines "F n"
 * and run_mdrt's summary line are skipped) on standard input, and writes
 * "PC COUNT" lines (hex, decimal) for every cartridge address below $400000
 * that ran. Host-only.
 */
#include <stdio.h>
#include <stdlib.h>

static unsigned long long counts[0x200000];

int main(void) {
    char line[160];
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (line[0] == 'F' || line[0] == 'm') continue;
        const unsigned long pc = strtoul(line, NULL, 16);
        if (pc < 0x400000ul) counts[pc >> 1]++;
    }
    for (unsigned i = 0; i < 0x200000u; i++) {
        if (counts[i] != 0u) printf("%06X %llu\n", i << 1, counts[i]);
    }
    return 0;
}
