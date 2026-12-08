/*
 * SoR2 lost-tick census (INV-004, host only): the lag-free reference
 * (run_mdrt.c, included with the MDRT_WHOLE_RUN hooks; same command line)
 * with one line per logic tick that has a stage graphics DMA, a lag or a
 * lag-free giveup. A tick and its comparison point are those of
 * tests/parity/sor2_native_run.c: the frame wait after
 * md_system_finish_logic, before each frame's step (tick = frame - 1) and
 * once at the end. Everything the 68000 does after tick T - 1's comparison
 * point and up to tick T's counts for tick T.
 *
 * Columns (LOST_TICK_OUT names the file; a "#" summary line ends it):
 *   tick
 *   lag        $FFFC10 == 0 at the comparison point (sor2_native_run.c's
 *              reference lag tick)
 *   stage      1 when the VBlank handler reached $0006D4 (the stage graphics
 *              DMA, $FFFC54 bit 0)
 *   words      its word count from $FFFC5A ($94hh93ll -> $hhll; 0 = 65536)
 *   mode2      $FFFDF6 there; its bit 6 is the D-107 rule's display flag
 *   reg1       VDP register 1 there
 *   rule       sor2_stage_dma_loses_tick(words, display) at RULE_WORDS
 *              (SOR2_LOST_TICK_WORDS: 5,184 since INV-004; 5,200 before)
 *   vb_n vb_w  the other 68000-bus DMAs started inside the VBlank handler
 *              ($00049A on, until an instruction with the interrupt mask
 *              below 6): count and words (player, object and sprite table
 *              tiles, the mode's VBlank work, the palette)
 *   out_n out_w  68000-bus DMAs started outside the handler: count, words
 *   skipped    the handler was entered with $FFFC4B set (its work skipped)
 *   giveups    lag-free giveups since the previous comparison point
 *   mode stage area  $FFFC02, $FFFC42 and $FFFC44 (words)
 * A stage DMA whose started length (md_vdp's DMA hook) is not the word
 * count above is reported on stderr.
 *
 * Build (as tests/parity/sor2_native_run.sh, without the native side):
 *   m=tools/host_ref/mdrt
 *   clang -std=c11 -Wall -Wextra -Werror -O2 -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -I$m \
 *       $m/lost_tick_census.c $m/m68k.c $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c \
 *       -o lost_tick_census
 * Run:
 *   LOST_TICK_OUT=route.tsv lost_tick_census --no-ppm [--hold-life] --lag-free --timing exact \
 *       --script SCRIPT ntsc-u ROM NEW_RUN_DIR
 */
#define main run_mdrt_main
#define mdrt_trace_insn run_mdrt_trace_insn
#include "run_mdrt.c"
#undef main
#undef mdrt_trace_insn

void mdrt_trace_insn(const m68k_t *cpu);

enum { STAGE_DMA_PC = 0x0006D4u, STAGE_DMA_END = 0x000726u, HANDLER_PC = 0x00049Au, RULE_WORDS = 5184u };

static md_system_t *s_sys;
static FILE *s_out;
static uint32_t s_pc;
static bool s_in_handler;
/* this tick */
static bool s_stage, s_skipped;
static unsigned s_words, s_mode2, s_reg1, s_stage_started;
static unsigned s_vb_n, s_vb_w, s_out_n, s_out_w;
static uint64_t s_giveups0;
static unsigned long s_rows, s_lags, s_stages, s_bad_lengths;

static void census_dma(uint32_t src, uint32_t bytes, uint8_t code, uint16_t dst) {
    (void)src;
    (void)code;
    (void)dst;
    const unsigned w = bytes / 2u;
    if (s_in_handler && s_pc >= STAGE_DMA_PC && s_pc < STAGE_DMA_END) {
        s_stage_started += w;
    } else if (s_in_handler) {
        s_vb_n++;
        s_vb_w += w;
    } else {
        s_out_n++;
        s_out_w += w;
    }
}

void mdrt_trace_insn(const m68k_t *cpu) {
    run_mdrt_trace_insn(cpu);
    if (s_sys == NULL || cpu != &s_sys->cpu) return;
    s_pc = cpu->pc & 0xFFFFFFu;
    if (s_pc == HANDLER_PC) {
        s_in_handler = true;
        if (s_sys->wram[0xFC4Bu] != 0u) s_skipped = true;
    } else if (s_in_handler && ((cpu->sr >> 8) & 7u) < 6u) {
        s_in_handler = false;
    }
    if (s_pc == STAGE_DMA_PC) {
        const uint8_t *w = s_sys->wram;
        s_stage = true;
        s_words = (unsigned)(w[0xFC5B] << 8 | w[0xFC5D]);
        if (s_words == 0u) s_words = 0x10000u;
        s_mode2 = (unsigned)(w[0xFDF6] << 8 | w[0xFDF7]);
        s_reg1 = s_sys->vdp.reg[1];
    }
}

static unsigned word_at(const uint8_t *w, unsigned off) { return (unsigned)(w[off] << 8 | w[off + 1u]); }

static void tick_row(md_system_t *sys, unsigned long tick) {
    md_system_finish_logic(sys);
    const uint8_t *w = sys->wram;
    const bool lag = w[0xFC10u] == 0u;
    const uint64_t giveups = sys->no_lag_giveups - s_giveups0;
    s_giveups0 = sys->no_lag_giveups;
    const bool rule = s_stage && (s_mode2 & 0x0040u) != 0u && s_words >= RULE_WORDS;
    if (s_stage && s_stage_started != s_words) {
        s_bad_lengths++;
        fprintf(stderr, "tick %lu: stage DMA of %u words by $FFFC5A, %u started\n", tick, s_words, s_stage_started);
    }
    if (lag) s_lags++;
    if (s_stage) s_stages++;
    if (s_stage || lag || giveups != 0u) {
        s_rows++;
        fprintf(s_out, "%lu %d %d %u %04X %02X %d %u %u %u %u %d %llu %04X %04X %04X\n", tick, lag, s_stage, s_words,
                s_mode2, s_reg1, rule, s_vb_n, s_vb_w, s_out_n, s_out_w, s_skipped, (unsigned long long)giveups,
                word_at(w, 0xFC02u), word_at(w, 0xFC42u), word_at(w, 0xFC44u));
    }
    s_stage = s_skipped = false;
    s_words = s_mode2 = s_reg1 = s_stage_started = 0u;
    s_vb_n = s_vb_w = s_out_n = s_out_w = 0u;
}

bool mdrt_whole_tick(md_system_t *sys, unsigned frame) {
    if (frame == 1u) {
        s_sys = sys;
        mdrt_trace_dma = census_dma;
    }
    tick_row(sys, frame - 1u);
    return true;
}

bool mdrt_whole_end(md_system_t *sys, unsigned frame) {
    tick_row(sys, frame);
    fprintf(s_out, "# ticks 0-%u rows %lu lag_ticks %lu stage_dmas %lu giveups %llu bad_lengths %lu\n", frame, s_rows,
            s_lags, s_stages, (unsigned long long)sys->no_lag_giveups, s_bad_lengths);
    return s_bad_lengths == 0u;
}

int main(int argc, char **argv) {
    const char *path = getenv("LOST_TICK_OUT");
    if (path == NULL) {
        fputs("LOST_TICK_OUT is not set\n", stderr);
        return 2;
    }
    s_out = fopen(path, "w");
    if (s_out == NULL) {
        perror(path);
        return 2;
    }
    const int rc = run_mdrt_main(argc, argv);
    if (fclose(s_out) != 0) {
        perror(path);
        return 2;
    }
    return rc;
}
