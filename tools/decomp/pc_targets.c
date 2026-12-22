/*
 * Indirect jump and call targets in a run (M2.2b slice accounting).
 *
 * Reads the "PC MCLK" trace a -DMDRT_TRACE_HOOK run_mdrt writes (frame
 * lines "F n" and run_mdrt's summary line are skipped) on standard input
 * and the cartridge named by argv[1], and writes "TARGET SOURCE COUNT"
 * lines (hex, hex, decimal): each address a JMP or JSR through a register,
 * an index or a PC-relative operand went to, with the instruction that
 * went there. A handler a dispatch table in another routine reaches needs
 * an entry of its own (tools/decomp/sor2_m22b.py dispatch_targets).
 * Host-only.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { MAX_PAIRS = 1 << 16 };
static uint8_t rom[0x400000];
static struct { uint32_t target, source; unsigned long long n; } pairs[MAX_PAIRS];
static unsigned npairs;

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s ROM < trace\n", argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (f == NULL) {
        perror(argv[1]);
        return 2;
    }
    const size_t size = fread(rom, 1, sizeof rom, f);
    fclose(f);
    char line[160];
    uint32_t prev = UINT32_MAX;
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (line[0] == 'F' || line[0] == 'm') continue;
        const uint32_t pc = (uint32_t)strtoul(line, NULL, 16);
        if (prev != UINT32_MAX && prev + 1u < size && pc < 0x400000u) {
            const uint16_t op = (uint16_t)(rom[prev] << 8 | rom[prev + 1u]);
            const unsigned mode = (op >> 3) & 7u, reg = op & 7u;
            /* JSR 0x4E80, JMP 0x4EC0: (An), (d16,An), (d8,An,Xn), (d16,PC), (d8,PC,Xn) */
            const int indirect = (op & 0xFF80u) == 0x4E80u &&
                (mode == 2u || mode == 5u || mode == 6u || (mode == 7u && (reg == 2u || reg == 3u)));
            if (indirect) {
                unsigned i = 0;
                while (i < npairs && !(pairs[i].target == pc && pairs[i].source == prev)) i++;
                if (i == npairs) {
                    if (npairs == MAX_PAIRS) {
                        fprintf(stderr, "pc_targets: more than %u pairs\n", MAX_PAIRS);
                        return 1;
                    }
                    pairs[i].target = pc;
                    pairs[i].source = prev;
                    npairs++;
                }
                pairs[i].n++;
            }
        }
        prev = pc;
    }
    for (unsigned i = 0; i < npairs; i++) {
        printf("%06X %06X %llu\n", (unsigned)pairs[i].target, (unsigned)pairs[i].source, pairs[i].n);
    }
    return fflush(stdout) != 0 || ferror(stdout) ? 1 : 0;
}
