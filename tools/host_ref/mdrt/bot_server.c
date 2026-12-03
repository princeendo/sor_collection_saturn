/*
 * Bot server for the coverage bot (EXP-0062). Keeps one Mega Drive runtime
 * in memory and answers line commands on stdin, so a driver can try many
 * input continuations from the current state without replaying from boot:
 * each try runs in a fork()ed child (the whole process state is copied).
 *
 * Usage: bot_server [--natives sor2] [--timing exact|bulk|transfer]
 *                   [--hold-life] ROM
 *
 * Commands (one per line; spans as run_mdrt's FRAMES:BUTTONS):
 *   run SPANS...          advance the current state; reply
 *                         "ok FRAME FAULTED PC OPCODE NATIVE"
 *   try DIR ID SPANS...   fork a child that runs SPANS from the current
 *                         state and writes DIR/ID.wram (64 KiB of work RAM,
 *                         bus order) and DIR/ID.txt (the same fields as
 *                         "ok"); reply "forked" at once
 *   wait                  wait for every child; reply "done N"
 *   wram PATH             write the current work RAM; reply "ok"
 *   quit                  exit
 *
 * --hold-life (host-only coverage runs): after each frame, player 1's life
 * (word +$80 of the object at $FFEF00, Streets of Rage 2) is set back to
 * 104 when the object is in use and the life is between 1 and 103, so the
 * bot is not stopped by difficulty. Runs that use it are not the game as
 * played; they are for finding faults, slow code and divergence.
 */
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "md_bus.h"

#ifdef MDRT_NATIVE_SOR2
#include "../sor2_lifted_seed/sor2/sor2.h"
#endif

enum { LINE_MAX_BYTES = 1 << 20, MAX_SPANS = 4096 };

static md_system_t s_sys;
static uint8_t s_wram[MD_WRAM_SIZE];
static uint8_t s_vram[MD_VRAM_SIZE];
static bool s_hold_life;
static unsigned s_frame;

static bool
parse_span(const char *span, unsigned *out_count, uint16_t *out_mask)
{
    static const char buttons[] = "SABCUDLR";
    static const uint16_t masks[] = {
        MD_BTN_START, MD_BTN_A, MD_BTN_B, MD_BTN_C,
        MD_BTN_UP, MD_BTN_DOWN, MD_BTN_LEFT, MD_BTN_RIGHT,
    };
    char *end = NULL;
    errno = 0;
    unsigned long count = strtoul(span, &end, 10);
    if (*span < '0' || *span > '9' || *end != ':' || end[1] == '\0' || errno != 0 ||
        count == 0 || count > UINT_MAX) {
        return false;
    }
    uint16_t mask = 0;
    if (strcmp(end + 1, "-") != 0) {
        for (const char *key = end + 1; *key != '\0'; key++) {
            const char *found = strchr(buttons, *key);
            if (found == NULL) return false;
            mask |= masks[found - buttons];
        }
    }
    *out_count = (unsigned)count;
    *out_mask = mask;
    return true;
}

static uint8_t *
load_rom(const char *path, uint32_t *out_size)
{
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
        st.st_size > 4 * 1024 * 1024) {
        fprintf(stderr, "Unsupported ROM: %s\n", path);
        return NULL;
    }
    FILE *fp = fopen(path, "rb");
    uint8_t *buf = malloc((size_t)st.st_size);
    if (fp == NULL || buf == NULL || fread(buf, 1, (size_t)st.st_size, fp) != (size_t)st.st_size) {
        fprintf(stderr, "Cannot read ROM: %s\n", path);
        if (fp != NULL) fclose(fp);
        free(buf);
        return NULL;
    }
    fclose(fp);
    *out_size = (uint32_t)st.st_size;
    return buf;
}

static void
hold_life(void)
{
    /* Player 1: the object at $FFEF00; +$00 in use, +$80 life (word). */
    const uint16_t in_use = (uint16_t)((s_wram[0xEF00] << 8) | s_wram[0xEF01]);
    const uint16_t life = (uint16_t)((s_wram[0xEF80] << 8) | s_wram[0xEF81]);
    if (in_use != 0u && life >= 1u && life < 104u) {
        s_wram[0xEF80] = 0u;
        s_wram[0xEF81] = 104u;
    }
}

/* Run the spans in tokens[0..n); false on a malformed span. */
static bool
run_spans(char **tokens, int n)
{
    for (int i = 0; i < n && !s_sys.cpu.faulted; i++) {
        unsigned count = 0;
        uint16_t mask = 0;
        if (!parse_span(tokens[i], &count, &mask)) return false;
        md_system_set_pad(&s_sys, 0, mask);
        for (unsigned f = 0; f < count && !s_sys.cpu.faulted; f++) {
            md_system_step_frame(&s_sys);
            s_frame++;
            if (s_hold_life) hold_life();
        }
    }
    return true;
}

static void
status(FILE *out, const char *head)
{
    fprintf(out, "%s %u %d %06X %04X %06X\n", head, s_frame, s_sys.cpu.faulted ? 1 : 0,
            (unsigned)(s_sys.cpu.fault_pc & 0xFFFFFFu), (unsigned)s_sys.cpu.fault_opcode,
            (unsigned)s_sys.cpu.fault_native);
}

static bool
write_file(const char *path, const void *data, size_t size)
{
    FILE *fp = fopen(path, "wb");
    if (fp == NULL) return false;
    const bool ok = fwrite(data, 1, size, fp) == size;
    return fclose(fp) == 0 && ok;
}

int
main(int argc, char **argv)
{
    m68k_timing_t timing = M68K_TIMING_TRANSFER;
    bool natives = false;
    int arg = 1;
    for (; arg < argc - 1; arg++) {
        if (strcmp(argv[arg], "--natives") == 0 && arg + 1 < argc - 1 &&
            strcmp(argv[arg + 1], "sor2") == 0) {
            natives = true;
            arg++;
        } else if (strcmp(argv[arg], "--timing") == 0 && arg + 1 < argc - 1) {
            const char *t = argv[++arg];
            if (strcmp(t, "exact") == 0) timing = M68K_TIMING_EXACT;
            else if (strcmp(t, "bulk") == 0) timing = M68K_TIMING_BULK;
            else if (strcmp(t, "transfer") == 0) timing = M68K_TIMING_TRANSFER;
            else break;
        } else if (strcmp(argv[arg], "--hold-life") == 0) {
            s_hold_life = true;
        } else {
            break;
        }
    }
    if (arg != argc - 1) {
        fprintf(stderr, "Usage: %s [--natives sor2] [--timing exact|bulk|transfer] [--hold-life] ROM\n",
                argv[0]);
        return 2;
    }
    uint32_t rom_size = 0;
    uint8_t *rom = load_rom(argv[arg], &rom_size);
    if (rom == NULL) return 2;
    md_system_init(&s_sys, s_wram, s_vram, rom, rom_size, false);
    md_system_set_timing(&s_sys, timing);
#ifdef MDRT_NATIVE_SOR2
    if (natives) m68k_set_natives(&s_sys.cpu, sor2_natives, sor2_native_count);
#else
    if (natives) {
        fputs("--natives needs a -DMDRT_NATIVE_SOR2 build\n", stderr);
        return 2;
    }
#endif

    static char line[LINE_MAX_BYTES];
    static char *tokens[MAX_SPANS + 3];
    unsigned children = 0;
    setvbuf(stdout, NULL, _IOLBF, 0);
    while (fgets(line, sizeof line, stdin) != NULL) {
        int n = 0;
        for (char *tok = strtok(line, " \t\r\n"); tok != NULL && n < MAX_SPANS + 3;
             tok = strtok(NULL, " \t\r\n")) {
            tokens[n++] = tok;
        }
        if (n == 0) continue;
        if (strcmp(tokens[0], "run") == 0) {
            if (!run_spans(tokens + 1, n - 1)) {
                puts("error span");
                continue;
            }
            status(stdout, "ok");
        } else if (strcmp(tokens[0], "try") == 0 && n >= 3) {
            fflush(stdout);
            const pid_t pid = fork();
            if (pid < 0) {
                puts("error fork");
                continue;
            }
            if (pid == 0) {
                char path[4096];
                const bool spans_ok = run_spans(tokens + 3, n - 3);
                snprintf(path, sizeof path, "%s/%s.wram", tokens[1], tokens[2]);
                bool ok = spans_ok && write_file(path, s_wram, sizeof s_wram);
                snprintf(path, sizeof path, "%s/%s.txt", tokens[1], tokens[2]);
                FILE *fp = fopen(path, "w");
                if (fp != NULL) {
                    status(fp, spans_ok ? "ok" : "error");
                    ok = fclose(fp) == 0 && ok;
                }
                _exit(ok ? 0 : 1);
            }
            children++;
            puts("forked");
        } else if (strcmp(tokens[0], "wait") == 0) {
            unsigned done = 0;
            while (children > 0) {
                int st = 0;
                if (wait(&st) < 0) break;
                children--;
                done++;
            }
            printf("done %u\n", done);
        } else if (strcmp(tokens[0], "wram") == 0 && n == 2) {
            puts(write_file(tokens[1], s_wram, sizeof s_wram) ? "ok" : "error write");
        } else if (strcmp(tokens[0], "quit") == 0) {
            break;
        } else {
            puts("error command");
        }
    }
    free(rom);
    return 0;
}
