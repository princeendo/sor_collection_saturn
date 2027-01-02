/*
 * SoR3's captures for the parity runs (M4.2d): the CPU and work RAM at calls of lifted rows on
 * a recorded route. tools/decomp/sor3_parity.py builds and runs it. Needs the cartridge.
 *
 * Usage: sor3_capture first MAP OUT RUN_MDRT_ARGS...
 *        sor3_capture keep CALLS MAX OUT_DIR RUN_MDRT_ARGS...
 *
 * first: MAP has a line "PC ENTRY" for each instruction of a row (hexadecimal; ENTRY is the
 * row's). Writes a line "ENTRY CALL" for each call (from 1) in which one of the row's
 * instructions, or a target of one of its computed jumps, ran for the first time on the route,
 * and a line "ENTRY CALL CALLER" for the first call from each caller.
 * A routine that is called often and seldom does anything needs these calls: a sample of all
 * calls misses them.
 *
 * keep: CALLS has a line "ENTRY CALL CALL ..." for each row. Writes OUT_DIR/ENTRY.caps, those
 * calls and a uniform random sample of MAX of all calls, as replay_state_t records. An entry
 * that never runs gets no file. A rerun gives the same files.
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

#include "replay.h"

void mdrt_trace_insn(const m68k_t *cpu);

enum { HALVES = 0x400000 / 2, MOST = 4096 };
typedef struct {
    unsigned long calls, wanted[MOST];
    size_t count, next;           /* of wanted; keep: which of them comes next */
    replay_state_t *sample, *all; /* MAX; count */
    uint64_t seed;
    struct {
        uint32_t from;
        unsigned long call;
    } *callers; /* first: the return addresses seen */
    size_t caller_count;
} entry_t;
static uint16_t g_entry[HALVES]; /* by address / 2: entry number + 1 */
static uint16_t g_owner[HALVES]; /* first: whose instruction */
static uint8_t g_seen[HALVES];
static uint32_t g_address[0x10000];
static entry_t *g_entries;
static size_t g_count;
static unsigned long g_max;
static bool g_finding;
static uint32_t g_jump; /* the computed jump that ran just before, or 0 */
static uint32_t g_jumps[1u << 14][2];
static size_t g_jump_count;

static size_t entry_of(uint32_t addr) {
    if (g_entry[addr >> 1] == 0u) {
        g_entries = realloc(g_entries, (g_count + 1u) * sizeof *g_entries);
        if (g_entries == NULL || g_count == 0xFFFEu) abort();
        memset(&g_entries[g_count], 0, sizeof *g_entries);
        g_entries[g_count].seed = addr; /* so that a sample does not depend on the other rows */
        g_address[g_count] = addr;
        g_entry[addr >> 1] = (uint16_t)++g_count;
    }
    return g_entry[addr >> 1] - 1u;
}

static void want(entry_t *e, unsigned long call) {
    if (call == 0u || (e->count != 0u && e->wanted[e->count - 1u] == call)) return;
    if (e->count == MOST) abort();
    e->wanted[e->count++] = call;
}

/* The first call from each caller: what callers read is looked for behind each of them. */
static void see_caller(entry_t *e, const m68k_t *cpu) {
    const uint32_t at = cpu->a[7] & 0xFFFEu;
    if (at > 0xFFFCu) return;
    const uint8_t *const top = &cpu->bus.fast_wram[at];
    const uint32_t from = (uint32_t)top[0] << 24 | (uint32_t)top[1] << 16 | (uint32_t)top[2] << 8 | top[3];
    if (from < 0x200u || from >= 0x400000u || (from & 1u) != 0u) return;
    for (size_t i = 0u; i < e->caller_count; i++) {
        if (e->callers[i].from == from) return;
    }
    e->callers = realloc(e->callers, (e->caller_count + 1u) * sizeof *e->callers);
    if (e->callers == NULL) abort();
    e->callers[e->caller_count].from = from;
    e->callers[e->caller_count++].call = e->calls;
}

static void store(replay_state_t *to, const m68k_t *cpu, uint32_t pc) {
    to->frame = g_trace_frame;
    memcpy(to->d, cpu->d, sizeof to->d);
    memcpy(to->a, cpu->a, sizeof to->a);
    to->sr = cpu->sr;
    to->pc = pc;
    memcpy(to->wram, cpu->bus.fast_wram, sizeof to->wram);
}

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    const uint32_t pc = cpu->pc & 0x00FFFFFFu;
    if (pc >= 0x400000u) return;
    entry_t *const e = g_entry[pc >> 1] != 0u ? &g_entries[g_entry[pc >> 1] - 1u] : NULL;
    if (e != NULL) e->calls++;
    if (g_finding) {
        if (g_jump != 0u) {
            size_t k = 0u;
            while (k < g_jump_count && (g_jumps[k][0] != g_jump || g_jumps[k][1] != pc)) k++;
            if (k == g_jump_count) {
                if (k == sizeof g_jumps / sizeof g_jumps[0]) abort();
                g_jumps[g_jump_count][0] = g_jump;
                g_jumps[g_jump_count++][1] = pc;
                entry_t *const from = &g_entries[g_owner[g_jump >> 1] - 1u];
                /* The jump's own row may have been called again since. */
                want(from, from->calls);
            }
            g_jump = 0u;
        }
        if (e != NULL) see_caller(e, cpu);
        if (g_owner[pc >> 1] == 0u) return;
        if (g_seen[pc >> 1] == 0u) {
            g_seen[pc >> 1] = 1u;
            entry_t *const own = &g_entries[g_owner[pc >> 1] - 1u];
            want(own, own->calls);
        }
        const uint8_t *const at = cpu->bus.fast_rom + pc;
        const unsigned mode = at[1] >> 3 & 7u;
        if (at[0] == 0x4Eu && (at[1] & 0x80u) != 0u &&
            (mode == 2u || mode == 5u || mode == 6u || (mode == 7u && (at[1] & 7u) == 3u))) g_jump = pc;
        return;
    }
    if (e == NULL) return;
    if (e->next < e->count && e->wanted[e->next] == e->calls) store(&e->all[e->next++], cpu, pc);
    unsigned long at = e->calls - 1u;
    if (at >= g_max) {
        e->seed = e->seed * 6364136223846793005ull + 1442695040888963407ull;
        at = (unsigned long)((e->seed >> 24) % e->calls);
    }
    if (at < g_max) store(&e->sample[at], cpu, pc);
}

/* SoR3 waits for its Z80's answer, which no Z80 gives here (as in sor3_trace.c). */
bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    (void)frame;
    if (sys->zram[0] == 0xC3u) sys->zram[4] = 0u;
    return true;
}
bool mdrt_whole_end(md_system_t *sys, unsigned frame) {
    (void)sys;
    (void)frame;
    return true;
}

int main(int argc, char **argv) {
    g_finding = argc > 4 && strcmp(argv[1], "first") == 0;
    FILE *const in = argc > 5 ? fopen(argv[2], "r") : NULL;
    if (in == NULL) {
        fprintf(stderr, "Usage: see tools/decomp/sor3_capture.c\n");
        return EXIT_FAILURE;
    }
    char line[65536];
    while (fgets(line, sizeof line, in) != NULL) {
        char *s = line;
        const uint32_t one = (uint32_t)strtoul(s, &s, 16) & 0x3FFFFEu;
        if (g_finding) {
            const size_t e = entry_of((uint32_t)strtoul(s, &s, 16) & 0x3FFFFEu);
            g_owner[one >> 1] = (uint16_t)(e + 1u);
            continue;
        }
        const size_t at = entry_of(one); /* before g_entries is read: it can move */
        entry_t *const e = &g_entries[at];
        while (*(s += strspn(s, " \n")) != '\0') want(e, strtoul(s, &s, 10));
    }
    fclose(in);
    const char *const out = g_finding ? argv[3] : argv[4];
    const int used = g_finding ? 3 : 4;
    g_max = g_finding ? 0u : strtoul(argv[3], NULL, 10);
    for (size_t i = 0; i < g_count && !g_finding; i++) {
        entry_t *const e = &g_entries[i];
        /* The first MAX calls are in the sample's places until later ones take them. */
        e->sample = calloc(g_max + 1u, sizeof *e->sample);
        e->all = calloc(e->count + 1u, sizeof *e->all);
        if (e->sample == NULL || e->all == NULL) abort();
    }
    argv[used] = argv[0];
    int rc = run_mdrt_main(argc - used, argv + used);
    FILE *calls = g_finding ? fopen(out, "w") : NULL;
    if (g_finding && calls == NULL) return EXIT_FAILURE;
    for (size_t i = 0; i < g_count; i++) {
        const entry_t *const e = &g_entries[i];
        if (g_finding) {
            for (size_t k = 0; k < e->count; k++) fprintf(calls, "%06X %lu\n", (unsigned)g_address[i], e->wanted[k]);
            for (size_t k = 0; k < e->caller_count; k++) {
                fprintf(calls, "%06X %lu %06X\n", (unsigned)g_address[i], e->callers[k].call, (unsigned)e->callers[k].from);
            }
            continue;
        }
        const size_t n = e->calls < g_max ? e->calls : g_max;
        if (n == 0u) continue;
        char path[4096], part[4096 + 8];
        snprintf(path, sizeof path, "%s/%06X.caps", out, (unsigned)g_address[i]);
        snprintf(part, sizeof part, "%s.part", path); /* so that no half file has the name */
        FILE *const f = fopen(part, "wb");
        if (f == NULL || e->next != e->count || fwrite(e->all, sizeof *e->all, e->count, f) != e->count ||
            fwrite(e->sample, sizeof *e->sample, n, f) != n || fclose(f) != 0 || rename(part, path) != 0) {
            fprintf(stderr, "%s: %zu of %zu calls came\n", path, e->next, e->count);
            rc = EXIT_FAILURE;
        }
    }
    if (calls != NULL && fclose(calls) != 0) rc = EXIT_FAILURE;
    return rc;
}
