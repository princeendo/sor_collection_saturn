/*
 * EXP-0070: count executed 68000 instructions per PC from an MDRT_TRACE_HOOK
 * trace ("PC MCLK" lines, "F n" frame lines) read from stdin, keeping only
 * frames inside the FIRST-LAST ranges given as arguments and skipping the
 * listed wait-loop PCs (prefixed with "-"). Prints the number of distinct
 * instructions needed to cover each share of the executed instructions.
 *
 *     pc_count 4152-5148 10390-11368 -0011C0 -0011C4 < trace
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t counts[0x400000 / 2];

static int cmp_desc(const void *a, const void *b) {
    const uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return x < y ? 1 : (x > y ? -1 : 0);
}

int main(int argc, char **argv) {
    unsigned first[64], last[64], nr = 0, skip[16], ns = 0;
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && ns < 16) skip[ns++] = (unsigned)strtoul(argv[i] + 1, NULL, 16);
        else if (nr < 64 && sscanf(argv[i], "%u-%u", &first[nr], &last[nr]) == 2) nr++;
    }
    char line[64];
    int keep = 0;
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (line[0] == 'F') {
            const unsigned f = (unsigned)strtoul(line + 2, NULL, 10);
            keep = 0;
            for (unsigned r = 0; r < nr; r++) keep |= f >= first[r] && f <= last[r];
            continue;
        }
        if (!keep) continue;
        const unsigned pc = (unsigned)strtoul(line, NULL, 16) & 0x3FFFFEu;
        int s = 0;
        for (unsigned k = 0; k < ns; k++) s |= pc == skip[k];
        if (!s) counts[pc / 2]++;
    }
    uint64_t total = 0, distinct = 0;
    for (size_t i = 0; i < sizeof counts / sizeof counts[0]; i++) {
        total += counts[i];
        distinct += counts[i] != 0;
    }
    qsort(counts, sizeof counts / sizeof counts[0], sizeof counts[0], cmp_desc);
    printf("executed %llu, distinct %llu\n", (unsigned long long)total, (unsigned long long)distinct);
    const double shares[] = { 0.90, 0.95, 0.98, 0.986, 0.99, 0.995, 0.999, 1.0 };
    uint64_t run = 0;
    size_t i = 0;
    for (size_t k = 0; k < sizeof shares / sizeof shares[0]; k++) {
        while (i < distinct && (double)run < shares[k] * (double)total) run += counts[i++];
        printf("%.1f%%: %zu instructions\n", 100.0 * shares[k], i);
    }
    const size_t budgets[] = { 3000, 5000, 9000, 15000 };
    for (size_t k = 0; k < 4; k++) {
        uint64_t c = 0;
        for (size_t j = 0; j < budgets[k] && j < distinct; j++) c += counts[j];
        printf("hottest %zu: %.2f%%\n", budgets[k], 100.0 * (double)c / (double)total);
    }
    return 0;
}
