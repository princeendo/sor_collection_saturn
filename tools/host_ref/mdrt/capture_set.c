/*
 * Entry captures for many routines in one run (M3.2a). Needs the cartridge;
 * build with -DMDRT_TRACE_HOOK, as replay_capture.c.
 *
 * Usage: capture_set ENTRIES MAX OUT_DIR RUN_MDRT_ARGS...
 *
 * ENTRIES is a text file of hex addresses. Each time the PC reaches one of
 * them is a call. A uniform random sample of MAX calls of each (reservoir
 * sampling, fixed seed: a rerun gives the same files) is written to
 * OUT_DIR/XXXXXX.caps as replay_state_t records; an entry that never runs
 * gets no file. replay_capture.c takes one run an entry, too slow for the
 * thousand and more routines of a game.
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

#include "replay.h"

void mdrt_trace_insn(const m68k_t *cpu);

enum { SLOTS = 0x400000 / 2 };
typedef struct {
    uint32_t addr;
    unsigned long calls;
    replay_state_t *kept;
} entry_t;
static uint16_t g_index[SLOTS]; /* entry number + 1 by address / 2; 0 none */
static entry_t *g_entries;
static size_t g_count;
static unsigned long g_max;
static uint64_t g_seed = 0x43u;

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    const uint32_t pc = cpu->pc & 0x00FFFFFFu;
    if (pc >= 0x400000u || g_index[pc >> 1] == 0u) return;
    entry_t *e = &g_entries[g_index[pc >> 1] - 1u];
    unsigned long at = e->calls++;
    if (at >= g_max) {
        g_seed = g_seed * 6364136223846793005ull + 1442695040888963407ull;
        at = (unsigned long)((g_seed >> 24) % e->calls);
        if (at >= g_max) return;
    }
    if (e->kept == NULL && (e->kept = calloc(g_max, sizeof *e->kept)) == NULL) {
        perror("capture_set");
        exit(EXIT_FAILURE);
    }
    replay_state_t *st = &e->kept[at];
    st->frame = g_trace_frame;
    memcpy(st->d, cpu->d, sizeof st->d);
    memcpy(st->a, cpu->a, sizeof st->a);
    st->sr = cpu->sr;
    st->pc = pc;
    memcpy(st->wram, cpu->bus.fast_wram, sizeof st->wram);
}

int main(int argc, char **argv) {
    FILE *f = argc > 4 ? fopen(argv[1], "r") : NULL;
    g_max = argc > 4 ? strtoul(argv[2], NULL, 10) : 0u;
    if (f == NULL || g_max == 0u) {
        fprintf(stderr, "Usage: %s ENTRIES MAX OUT_DIR RUN_MDRT_ARGS...\n", argv[0]);
        return EXIT_FAILURE;
    }
    const char *dir = argv[3];
    unsigned addr;
    int got;
    while ((got = fscanf(f, "%x", &addr)) == 1) {
        entry_t *grown = realloc(g_entries, (g_count + 1u) * sizeof *g_entries);
        if (grown == NULL || addr >= 0x400000u || (addr & 1u) != 0u || g_index[addr >> 1] != 0u ||
            g_count == 0xFFFEu) {
            fprintf(stderr, "%s: bad or repeated entry %X\n", argv[1], addr);
            return EXIT_FAILURE;
        }
        g_entries = grown;
        g_entries[g_count] = (entry_t){ addr, 0u, NULL };
        g_index[addr >> 1] = (uint16_t)++g_count;
    }
    fclose(f);
    if (got != EOF) {
        fprintf(stderr, "%s: not a hex address after %zu entries\n", argv[1], g_count);
        return EXIT_FAILURE;
    }
    argv[3] = argv[0];
    int rc = run_mdrt_main(argc - 3, argv + 3);
    for (size_t i = 0; i < g_count; i++) {
        const entry_t *e = &g_entries[i];
        const size_t n = e->calls < g_max ? e->calls : g_max;
        printf("capture %06X calls %lu kept %zu\n", (unsigned)e->addr, e->calls, n);
        if (n == 0u) continue;
        char path[4096];
        snprintf(path, sizeof path, "%s/%06X.caps", dir, (unsigned)e->addr);
        FILE *out = fopen(path, "wb");
        if (out == NULL || fwrite(e->kept, sizeof *e->kept, n, out) != n || fclose(out) != 0) {
            perror(path);
            rc = EXIT_FAILURE;
        }
    }
    return rc;
}
