/*
 * Native routine benchmark (EXP-0044), step 1 on the host: the route runner
 * with per-call counts and captures for the second game's five native
 * entries. Needs the cartridge; build with -DMDRT_TRACE_HOOK and without
 * translated code or natives, so every instruction start passes the hook
 * (tools/host_ref/mdrt/natbench.sh).
 *
 * Usage:
 *   natbench_capture --stats FIRST LAST FILE RUN_MDRT_ARGS...
 *     writes "frame calls insns" for frames FIRST..LAST: calls to the five
 *     entries and the 68000 instructions run inside them (entry to return,
 *     the RTS included)
 *   natbench_capture --frame F FILE RUN_MDRT_ARGS...
 *     appends a replay_state_t (replay.h) to FILE at every call to one of
 *     the five entries in frame F, in call order
 *
 * A call runs from the instruction start at an entry to the first
 * instruction start at its return address with A7 back at the entry A7 + 4.
 * An entry reached inside another call (none on this route) is counted in
 * that call, not as a call of its own.
 *
 * NATBENCH_ENTRIES (comma-separated hex, up to 128) replaces the five
 * entries, for the lifted-routine benchmark (saturn/liftbench).
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

#include "replay.h"

void mdrt_trace_insn(const m68k_t *cpu);

static uint32_t k_entries[128] = { 0x020D0Eu, 0x020DF4u, 0x021DD8u, 0x021E98u, 0x021F6Au };
static size_t g_nb_entry_count = 5u;

static FILE *g_nb_stats;
static unsigned g_nb_first;
static unsigned g_nb_last;
static FILE *g_nb_cap;
static unsigned g_nb_frame;
static bool g_nb_failed;

static bool g_nb_inside;
static uint32_t g_nb_ret;
static uint32_t g_nb_sp;

static unsigned g_nb_stat_frame;
static unsigned long g_nb_calls;
static unsigned long g_nb_insns;
static unsigned long g_nb_captured;

static void nb_flush(void) {
    if (g_nb_stats != NULL && g_nb_stat_frame >= g_nb_first && g_nb_stat_frame <= g_nb_last) {
        fprintf(g_nb_stats, "%u %lu %lu\n", g_nb_stat_frame, g_nb_calls, g_nb_insns);
    }
    g_nb_calls = 0u;
    g_nb_insns = 0u;
}

static uint32_t nb_wram32(const uint8_t *wram, uint32_t addr) {
    uint32_t v = 0u;
    for (uint32_t i = 0u; i < 4u; i++) {
        v = (v << 8) | wram[(addr + i) & 0xFFFFu];
    }
    return v;
}

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (g_trace_frame != g_nb_stat_frame) {
        nb_flush();
        g_nb_stat_frame = g_trace_frame;
    }
    const uint32_t pc = cpu->pc & 0x00FFFFFFu;
    if (g_nb_inside) {
        if (pc == g_nb_ret && cpu->a[7] == g_nb_sp) {
            g_nb_inside = false;
        } else {
            g_nb_insns++;
            return;
        }
    }
    bool entry = false;
    for (size_t i = 0; i < g_nb_entry_count; i++) {
        entry |= pc == k_entries[i];
    }
    if (!entry) {
        return;
    }
    g_nb_inside = true;
    g_nb_ret = nb_wram32(cpu->bus.fast_wram, cpu->a[7]) & 0x00FFFFFFu;
    g_nb_sp = cpu->a[7] + 4u;
    g_nb_calls++;
    g_nb_insns++;
    if (g_nb_cap == NULL || g_trace_frame != g_nb_frame || g_nb_failed) {
        return;
    }
    static replay_state_t st;
    st.frame = g_trace_frame;
    memcpy(st.d, cpu->d, sizeof(st.d));
    memcpy(st.a, cpu->a, sizeof(st.a));
    st.sr = cpu->sr;
    st.pc = pc;
    memcpy(st.wram, cpu->bus.fast_wram, sizeof(st.wram));
    if (fwrite(&st, sizeof(st), 1, g_nb_cap) != 1u) {
        g_nb_failed = true;
        return;
    }
    g_nb_captured++;
}

int main(int argc, char **argv) {
    const char *path = NULL;
    int used = 0;
    if (argc > 5 && strcmp(argv[1], "--stats") == 0) {
        g_nb_first = (unsigned)strtoul(argv[2], NULL, 10);
        g_nb_last = (unsigned)strtoul(argv[3], NULL, 10);
        path = argv[4];
        g_nb_stats = fopen(path, "w");
        used = 4;
    } else if (argc > 4 && strcmp(argv[1], "--frame") == 0) {
        g_nb_frame = (unsigned)strtoul(argv[2], NULL, 10);
        path = argv[3];
        g_nb_cap = fopen(path, "wb");
        used = 3;
    } else {
        fprintf(stderr, "Usage: %s {--stats FIRST LAST FILE | --frame F FILE} RUN_MDRT_ARGS...\n",
                argv[0]);
        return EXIT_FAILURE;
    }
    if (g_nb_stats == NULL && g_nb_cap == NULL) {
        perror(path);
        return EXIT_FAILURE;
    }
    const char *list = getenv("NATBENCH_ENTRIES");
    if (list != NULL && *list != '\0') {
        g_nb_entry_count = 0u;
        while (*list != '\0' && g_nb_entry_count < sizeof(k_entries) / sizeof(k_entries[0])) {
            char *end;
            k_entries[g_nb_entry_count++] = (uint32_t)strtoul(list, &end, 16) & 0x00FFFFFFu;
            if (end == list) {
                fprintf(stderr, "NATBENCH_ENTRIES: not hex at %s\n", list);
                return EXIT_FAILURE;
            }
            list = *end == ',' ? end + 1 : end;
        }
    }
    argv[used] = argv[0];
    argc -= used;
    argv += used;
    int rc = run_mdrt_main(argc, argv);
    nb_flush();
    FILE *fp = g_nb_stats != NULL ? g_nb_stats : g_nb_cap;
    if (fclose(fp) != 0 || g_nb_failed) {
        perror(path);
        rc = EXIT_FAILURE;
    }
    if (g_nb_cap != NULL) {
        printf("natbench frame %u captured %lu calls\n", g_nb_frame, g_nb_captured);
    }
    return rc;
}
