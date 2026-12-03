/*
 * Function replay harness (EXP-0036): the route runner with routine entry
 * captures. Needs the cartridge; build with -DMDRT_TRACE_HOOK and without
 * translated code, so every instruction start passes the hook (replay.sh).
 *
 * Usage: replay_capture [--capture ADDR:EVERY:MAX[:r] FILE] RUN_MDRT_ARGS...
 *
 * Each time the PC reaches ADDR at an instruction start is one entry. Every
 * EVERYth entry, up to MAX, appends a replay_state_t to FILE. With ":r" the
 * gaps between captures are pseudo-random, 1 to 2 * EVERY - 1 entries (a
 * fixed seed, so a rerun captures the same entries): a fixed gap can fall
 * in step with the order the game calls a routine in each frame and capture
 * the same object again and again (EXP-0043).
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

#include "replay.h"

void mdrt_trace_insn(const m68k_t *cpu);

static FILE *g_cap_fp;
static uint32_t g_cap_addr;
static unsigned long g_cap_every;
static unsigned long g_cap_max;
static unsigned long g_cap_entries;
static unsigned long g_cap_written;
static unsigned long g_cap_next;
static bool g_cap_random;
static uint64_t g_cap_seed = 0x43u;
static bool g_cap_failed;
/* REPLAY_FIRST_FRAME (EXP-0062): entries before this frame are not counted. */
static unsigned g_cap_first;

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (g_cap_fp == NULL || (cpu->pc & 0x00FFFFFFu) != g_cap_addr || g_trace_frame < g_cap_first) {
        return;
    }
    g_cap_entries++;
    if (g_cap_entries != g_cap_next || g_cap_written >= g_cap_max || g_cap_failed) {
        return;
    }
    if (g_cap_random) {
        /* 1 to 2 * EVERY - 1 entries to the next capture, EVERY on average. */
        g_cap_seed = g_cap_seed * 6364136223846793005ull + 1442695040888963407ull;
        g_cap_next += 1u + (unsigned long)((g_cap_seed >> 33) % (2u * g_cap_every - 1u));
    } else {
        g_cap_next += g_cap_every;
    }
    static replay_state_t st;
    st.frame = g_trace_frame;
    memcpy(st.d, cpu->d, sizeof(st.d));
    memcpy(st.a, cpu->a, sizeof(st.a));
    st.sr = cpu->sr;
    st.pc = cpu->pc & 0x00FFFFFFu;
    memcpy(st.wram, cpu->bus.fast_wram, sizeof(st.wram));
    if (fwrite(&st, sizeof(st), 1, g_cap_fp) != 1u) {
        g_cap_failed = true;
        return;
    }
    g_cap_written++;
}

static bool parse_capture(const char *spec) {
    char *end = NULL;
    errno = 0;
    unsigned long addr = strtoul(spec, &end, 16);
    if (end == spec || *end != ':' || addr > 0xFFFFFFul || (addr & 1u) != 0u) {
        return false;
    }
    const char *p = end + 1;
    g_cap_every = strtoul(p, &end, 10);
    if (end == p || *end != ':' || g_cap_every == 0u) {
        return false;
    }
    p = end + 1;
    g_cap_max = strtoul(p, &end, 10);
    if (end == p || errno != 0) {
        return false;
    }
    if (strcmp(end, ":r") == 0) {
        g_cap_random = true;
    } else if (*end != '\0') {
        return false;
    }
    g_cap_addr = (uint32_t)addr;
    g_cap_next = g_cap_every;
    return true;
}

int main(int argc, char **argv) {
    const char *path = NULL;
    if (getenv("REPLAY_FIRST_FRAME") != NULL) {
        g_cap_first = (unsigned)strtoul(getenv("REPLAY_FIRST_FRAME"), NULL, 10);
    }
    if (argc > 3 && strcmp(argv[1], "--capture") == 0) {
        if (!parse_capture(argv[2])) {
            fprintf(stderr, "Invalid capture spec (hex ADDR:EVERY:MAX[:r]): %s\n", argv[2]);
            return EXIT_FAILURE;
        }
        path = argv[3];
        g_cap_fp = fopen(path, "wb");
        if (g_cap_fp == NULL) {
            perror(path);
            return EXIT_FAILURE;
        }
        argv[3] = argv[0];
        argc -= 3;
        argv += 3;
    } else if (argc > 1 && strcmp(argv[1], "--capture") == 0) {
        fprintf(stderr, "Usage: %s [--capture ADDR:EVERY:MAX[:r] FILE] RUN_MDRT_ARGS...\n", argv[0]);
        return EXIT_FAILURE;
    }
    int rc = run_mdrt_main(argc, argv);
    if (g_cap_fp != NULL) {
        if (fclose(g_cap_fp) != 0 || g_cap_failed) {
            perror(path);
            rc = EXIT_FAILURE;
        }
        printf("capture %06lX entries %lu written %lu\n", (unsigned long)g_cap_addr,
               g_cap_entries, g_cap_written);
    }
    return rc;
}
