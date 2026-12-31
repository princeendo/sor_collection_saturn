/*
 * M4.2c: run_mdrt, which also writes to TRACE_OUT what the lift queue needs to know about
 * the code that ran. WAIT is the address of the game's frame wait (hexadecimal). Lines,
 * addresses hexadecimal, numbers decimal:
 *   I PC FIRST PLAY WHERE  an instruction: the first frame it ran in, in how many frames of
 *                          play (mode $0E) it ran, and a bit for each place: 0 to 7 the stage,
 *                          in a section's set-up, play and end; 8 battle; 9 the demos; 10 the rest
 *   J TARGET SOURCE COUNT  a JMP or JSR through a register or a table
 *   R TARGET SOURCE COUNT  an RTS that did not end the routine called last, but jumped (or that
 *                          ended a call which an interrupt hid: TARGET is then after a call)
 *   S ENTRY RTS COUNT      a called routine that was left without a return of its own: the RTS
 *                          at that address went to its caller's caller
 *   Y ENTRY COUNT          a called routine in which the frame wait was reached
 *   W ADDRESS COUNT        where a call that was open then goes back to (code entered by a jump
 *                          is no called routine, but may hold the call)
 *   A PC A4 A5 A6          those registers when the instruction ran; - for one that varied
 *   P FRAMES               frames of play
 * The Z80's answer to the sound driver is given as in research/m4.1b-probes/used.c.
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

void mdrt_trace_insn(const m68k_t *cpu);

enum { ROM_MAX = 0x200000u, PAIRS = 1u << 14, DEPTH = 256u, SETTINGS = 3u };
static md_system_t *s_sys;
static unsigned s_frame, s_mode, s_bit, s_play_frames;
static uint32_t s_first[ROM_MAX], s_play[ROM_MAX], s_last[ROM_MAX], s_yield[ROM_MAX], s_back[ROM_MAX];
static bool s_ran[ROM_MAX];
static uint16_t s_where[ROM_MAX];
static uint32_t s_and[ROM_MAX][SETTINGS], s_or[ROM_MAX][SETTINGS];
static struct { uint32_t kind, target, source; uint64_t n; } s_pairs[PAIRS];
static struct { uint32_t entry, sp; } s_calls[DEPTH];
static unsigned s_npairs, s_depth;
static uint32_t s_prev = UINT32_MAX, s_wait, s_vblank;
static bool s_full;

static unsigned word_at(uint32_t at) {
    return at + 1u < s_sys->rom_size ? (unsigned)(s_sys->rom[at] << 8 | s_sys->rom[at + 1u]) : 0u;
}

static void pair(uint32_t kind, uint32_t target, uint32_t source) {
    unsigned i = 0;
    while (i < s_npairs && !(s_pairs[i].kind == kind && s_pairs[i].target == target &&
                             s_pairs[i].source == source)) i++;
    if (i == PAIRS) { s_full = true; return; }
    if (i == s_npairs) {
        s_pairs[i].kind = kind;
        s_pairs[i].target = target;
        s_pairs[i].source = source;
        s_npairs++;
    }
    s_pairs[i].n++;
    if (i != 0u) { /* the frequent ones come to the front */
        const __typeof__(s_pairs[0]) t = s_pairs[i / 2u];
        s_pairs[i / 2u] = s_pairs[i];
        s_pairs[i] = t;
    }
}

/* The instruction at s_prev has run and led to pc. */
static void arrive(uint32_t pc, uint32_t sp) {
    const unsigned op = word_at(s_prev), mode = op >> 3 & 7u, reg = op & 7u;
    const bool jsr = (op & 0xFFC0u) == 0x4E80u, jmp = (op & 0xFFC0u) == 0x4EC0u;
    if (pc == s_vblank) { /* an interrupt came first: its frame is no call */
        return;
    }
    if ((jsr || jmp) && (mode == 2u || mode == 5u || mode == 6u || (mode == 7u && reg == 3u)))
        pair('J', pc, s_prev);
    if (jsr || (op & 0xFF00u) == 0x6100u) {
        if (s_depth == DEPTH) { s_full = true; return; }
        s_calls[s_depth].entry = pc;
        s_calls[s_depth++].sp = sp;
    }
}

/* The return address on the stack. */
static uint32_t back_at(uint32_t sp) {
    return (uint32_t)(s_sys->wram[(sp + 1u) & 0xFFFFu] << 16 | s_sys->wram[(sp + 2u) & 0xFFFFu] << 8 |
                      s_sys->wram[(sp + 3u) & 0xFFFFu]);
}

/* An RTS is about to run. */
static void leave(uint32_t pc, uint32_t sp) {
    while (s_depth != 0u && s_calls[s_depth - 1u].sp < sp) pair('S', s_calls[--s_depth].entry, pc);
    if (s_depth != 0u && s_calls[s_depth - 1u].sp == sp) s_depth--;
    else pair('R', back_at(sp), pc);
}

void mdrt_trace_insn(const m68k_t *cpu) {
    if (s_sys == NULL || cpu != &s_sys->cpu) return;
    const uint32_t pc = cpu->pc & 0xFFFFFFu;
    if (s_prev != UINT32_MAX) arrive(pc, cpu->a[7]);
    s_prev = pc;
    if (pc >= ROM_MAX) return;
    if (!s_ran[pc]) {
        s_ran[pc] = true;
        s_first[pc] = s_frame;
        for (unsigned r = 0; r < SETTINGS; r++) s_and[pc][r] = UINT32_MAX;
    }
    s_where[pc] |= (uint16_t)(1u << s_bit);
    if (s_mode == 0x0Eu && s_last[pc] != s_frame) {
        s_last[pc] = s_frame;
        s_play[pc]++;
    }
    for (unsigned r = 0; r < SETTINGS; r++) {
        s_and[pc][r] &= cpu->a[4u + r];
        s_or[pc][r] |= cpu->a[4u + r];
    }
    if (word_at(pc) == 0x4E75u) leave(pc, cpu->a[7]);
    if (pc == s_wait)
        for (unsigned i = 0; i < s_depth; i++) {
            s_yield[s_calls[i].entry & (ROM_MAX - 1u)]++;
            s_back[back_at(s_calls[i].sp) & (ROM_MAX - 1u)]++;
        }
}

bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    if (frame == 1u) {
        s_sys = sys;
        s_vblank = word_at(0x78u) << 16 | word_at(0x7Au);
    }
    s_frame = frame;
    s_mode = (unsigned)(sys->wram[0xFB00u] << 8 | sys->wram[0xFB01u]);
    const unsigned m = s_mode / 2u;
    s_bit = m == 6u || m == 7u || m == 16u || m == 17u ? sys->wram[0xFB05u] & 7u
            : m == 24u || m == 25u                     ? 8u
            : m == 36u || m == 37u                     ? 9u
                                                       : 10u;
    s_play_frames += s_mode == 0x0Eu;
    if (sys->zram[0] == 0xC3u) sys->zram[4] = 0u;
    return true;
}

bool mdrt_whole_end(md_system_t *sys, unsigned frame) {
    (void)sys;
    (void)frame;
    FILE *out = fopen(getenv("TRACE_OUT"), "w");
    if (out == NULL || s_full) return false;
    for (uint32_t pc = 0; pc < ROM_MAX; pc++) {
        if (s_yield[pc] != 0u) fprintf(out, "Y %06X %u\n", pc, s_yield[pc]);
        if (s_back[pc] != 0u) fprintf(out, "W %06X %u\n", pc, s_back[pc]);
        if (!s_ran[pc]) continue;
        fprintf(out, "I %06X %u %u %X\nA %06X", pc, s_first[pc], s_play[pc], s_where[pc], pc);
        for (unsigned r = 0; r < SETTINGS; r++) {
            if (s_and[pc][r] == s_or[pc][r]) fprintf(out, " %08X", s_and[pc][r]);
            else fputs(" -", out);
        }
        fputc('\n', out);
    }
    for (unsigned i = 0; i < s_npairs; i++)
        fprintf(out, "%c %06X %06X %llu\n", (char)s_pairs[i].kind, s_pairs[i].target,
                s_pairs[i].source, (unsigned long long)s_pairs[i].n);
    fprintf(out, "P %u\n", s_play_frames);
    return ferror(out) == 0 && fclose(out) == 0;
}

int main(int argc, char **argv) {
    const char *wait = getenv("WAIT");
    if (getenv("TRACE_OUT") == NULL || wait == NULL) {
        fputs("TRACE_OUT and WAIT must be set\n", stderr);
        return 2;
    }
    s_wait = (uint32_t)strtoul(wait, NULL, 16);
    return run_mdrt_main(argc, argv);
}
