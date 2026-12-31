/* The executable switch (sat_exec.c) on a model of the work RAM and of the drive: where each
 * program is staged, how large it may be, and what a bad read or a wrong image does. The copy
 * stub is a C model here (exec_switch.S itself runs only on the Saturn). */
#include <assert.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"
_Static_assert(SAT_EXEC_MAX_BYTES == 409600u, "SoR1's, SoR2's and the launcher's limit");
_Static_assert(SAT_LOW_STAGE_ADDR == 0x00250000u, "... and staging address");
_Static_assert(SAT_SOR3_STAGE_ADDR == 0x00200000u && SAT_SOR3_MAX_BYTES == 847872u, "SoR3's");
_Static_assert(SAT_SOR3_MAX_BYTES % 2048u == 0u && SAT_EXEC_MAX_BYTES % 2048u == 0u,
    "a read of whole sectors stays inside");
_Static_assert(SAT_EXEC_LOAD_ADDR + SAT_SOR3_MAX_BYTES <= 0x060F8000u, "and fits High WRAM");

enum { LOW = 0x100000, OLD_STAGE = 0x50000, OLD_MAX = 409600, SOR3_MAX = 847872, NOTE = 0xFEF00, DIAG = 0xFE000 };
static uint8_t g_low[LOW] __attribute__((aligned(32))), g_high[LOW];
#undef SAT_UNCACHED
#define SAT_UNCACHED 0u
#undef SAT_SOR3_STAGE_ADDR
#define SAT_SOR3_STAGE_ADDR ((uintptr_t)g_low)
#undef SAT_LOW_STAGE_ADDR
#define SAT_LOW_STAGE_ADDR ((uintptr_t)g_low + OLD_STAGE)
#undef SAT_SOR3_MAX_BYTES
#define SAT_SOR3_MAX_BYTES ((uint32_t)SOR3_MAX)
#undef SAT_LOW_DIAG_ADDR
#define SAT_LOW_DIAG_ADDR ((uintptr_t)g_low + DIAG)
#undef BOOT_HANDOFF_ADDR
#define BOOT_HANDOFF_ADDR ((uintptr_t)g_low + NOTE)
#undef EXEC_STUB_ADDR
#define EXEC_STUB_ADDR ((uintptr_t)stub_model)
static void stub_model(uint32_t size, uintptr_t from);
static void cpu_cache_purge(void) {}
#include "../../src/common/sat_exec.c"

/* Nothing is copied to the model's address: the stub's size is 0. */
__asm__(".globl _exec_switch_stub\n_exec_switch_stub:\n.globl _exec_switch_stub_end\n_exec_switch_stub_end:\n"
        ".globl exec_switch_stub\nexec_switch_stub:\n.globl exec_switch_stub_end\nexec_switch_stub_end:\n");

static uint8_t g_disc[SOR3_MAX + 4096];
static uint8_t g_before[LOW];
static jmp_buf g_jump;
static uint32_t g_reads, g_jumps, g_presses, g_teardowns, g_leave; /* g_leave: the retry screen ends the run */
static uint32_t g_cut_reads, g_old_reads, g_wrong_reads; /* the next reads that end early; keep an old last sector; have one other bit */

static void stub_model(uint32_t size, uintptr_t from) {
    assert(g_teardowns == g_jumps + 1u);
    g_jumps++;
    memcpy(g_high + 0x4000, (const void *)from, (size + 3u) & ~3u);
    longjmp(g_jump, 1);
}
bool sat_pak_read(uint32_t fad, uint32_t size, void *dst) {
    const uint32_t bytes = (size + 2047u) & ~2047u;
    assert(fad == 1000u);
    g_reads++;
    if (g_cut_reads != 0u) {
        g_cut_reads--;
        memcpy(dst, g_disc, bytes / 2u);
        return false;
    }
    if (g_old_reads != 0u) {
        g_old_reads--;
        memcpy(dst, g_disc, bytes - 2048u);
        return true;
    }
    memcpy(dst, g_disc, bytes);
    if (g_wrong_reads != 0u) {
        g_wrong_reads--;
        ((uint8_t *)dst)[size - 1u] ^= 1u;
    }
    return true;
}
const char *sat_cd_fault_line(void) { return "cd"; }
const char *sat_cd_fault_text(void) { return "cd"; }
static sat_video_stats_t g_stats;
const sat_video_stats_t *sat_video_stats(void) { return &g_stats; }
void sat_video_commit(const vdp1_cmdt_t *c, uint16_t n) { (void)c, (void)n; }
void sat_video_text_again(void) {}
void sat_video_text_clear(void) {}
void sat_video_text_puts(const char *s) { (void)s; }
void sat_video_text_printf(const char *fmt, ...) { (void)fmt; }
void sat_video_backdrop(uint16_t c) { (void)c; }
void sat_video_plot_stop(void) {}
void sat_video_mask(void) {}
void sat_video_unmask(void) {}
bool sat_loading_up(void) { return false; }
void scu_ihr_guard(void) {}
void sat_hw_teardown(void) { g_teardowns++; }
void sat_pad_poll(sat_pad_state_t *s, sat_pad_script_cursor_t *c, const uint8_t p[2], const uint8_t m[2][8]) {
    (void)c, (void)p, (void)m;
    if (g_leave != 0u) longjmp(g_jump, 2);
    s->pressed[0] = SAT_BTN_A;
    g_presses++;
}

/* `next` has `size` bytes on the disc; the rest of Low WRAM is somebody's. */
static void setup(exec_target_t next, uint32_t size) {
    for (uint32_t i = 0; i < sizeof g_disc; i++) g_disc[i] = (uint8_t)((i * 2654435761u) >> 23);
    for (uint32_t i = 0; i < LOW; i++) g_low[i] = (uint8_t)(0x5Au ^ i >> 11 ^ i);
    memset(g_high, 0xEE, sizeof g_high);
    memset(g_low + DIAG, 0, sizeof(sat_diag_t));
    boot_handoff_t *const h = sat_exec_handoff();
    memset(h, 0, sizeof *h);
    h->magic = BOOT_HANDOFF_MAGIC;
    h->version = BOOT_HANDOFF_VERSION;
    h->bins[next] = (exec_file_loc_t){ 1000u, size, size <= sizeof g_disc ? sat_crc32(g_disc, size) : 0u };
    boot_handoff_seal(h);
    memcpy(g_before, g_low, LOW);
    g_reads = g_jumps = g_presses = g_teardowns = g_cut_reads = g_old_reads = g_wrong_reads = 0u;
}

/* Low WRAM is as before but for [from, from + size in sectors), the evidence and the note. */
static void rest_kept(uint32_t from, uint32_t size) {
    const uint32_t to = from + ((size + 2047u) & ~2047u);
    assert(memcmp(g_low, g_before, from) == 0);
    assert(memcmp(g_low + to, g_before + to, DIAG - to) == 0);
    assert(memcmp(g_low + NOTE + sizeof(boot_handoff_t), g_before + NOTE + sizeof(boot_handoff_t),
        LOW - NOTE - sizeof(boot_handoff_t)) == 0);
}

static sat_exec_err_t launch(exec_target_t next) {
    if (setjmp(g_jump) != 0) return 0;
    return sat_exec_launch(next);
}

static void started(exec_target_t next, uint32_t at, uint32_t size) {
    assert(g_jumps == 1u);
    assert(memcmp(g_high + 0x4000, g_disc, size) == 0);
    for (uint32_t i = 0; i < 0x4000; i++) assert(g_high[i] == 0xEE);
    for (uint32_t i = 0x4000 + ((size + 3u) & ~3u); i < LOW; i++) assert(g_high[i] == 0xEE);
    assert(sat_exec_handoff()->target == next && boot_handoff_valid(sat_exec_handoff()));
    rest_kept(at, size);
}

static void check_target(exec_target_t next, uint32_t at, uint32_t max) {
    const uint32_t sizes[] = { 1u, 40000u, 409600u, 409601u, 520193u, 650001u, max - 1u, max };
    for (unsigned i = 0; i < sizeof sizes / sizeof *sizes; i++) {
        if (sizes[i] > max) continue;
        setup(next, sizes[i]);
        assert(launch(next) == 0);
        started(next, at, sizes[i]);
    }
    /* One byte over, 0 and nonsense: refused before the drive is asked, and nothing is touched. */
    const uint32_t bad[] = { max + 1u, max + 2048u, 0u, 0xFFFFFFFFu };
    for (unsigned i = 0; i < 4u; i++) {
        setup(next, bad[i]);
        assert(launch(next) == SAT_EXEC_ERR_SIZE);
        assert(g_reads == 0u && g_jumps == 0u && g_teardowns == 0u);
        rest_kept(0u, 0u);
    }
    /* A read that ends early, one that says it did not, and a wrong image; then it works. */
    setup(next, max);
    g_cut_reads = 1u;
    assert(launch(next) == SAT_EXEC_ERR_READ);
    g_old_reads = 1u;
    memset(g_low + at + max - 2048u, 0, 2048u);
    assert(launch(next) == SAT_EXEC_ERR_CRC);
    g_wrong_reads = 1u;
    assert(launch(next) == SAT_EXEC_ERR_CRC);
    assert(g_jumps == 0u && g_teardowns == 0u);
    assert(sat_diag()->shelf_failures == 3u && sat_diag()->crc_fails == 2u && sat_diag()->read_fails == 1u);
    rest_kept(at, max);
    assert(launch(next) == 0);
    started(next, at, max);
    /* No such program on the disc. */
    setup(next, 100u);
    sat_exec_handoff()->bins[next].fad = 0u;
    boot_handoff_seal(sat_exec_handoff());
    assert(launch(next) == SAT_EXEC_ERR_HANDOFF);
}

int main(void) {
    check_target(EXEC_TARGET_SOR1, OLD_STAGE, OLD_MAX);
    check_target(EXEC_TARGET_SOR2, OLD_STAGE, OLD_MAX);
    check_target(EXEC_TARGET_SOR3, 0u, SOR3_MAX);

    /* SoR3 back to the launcher: at the old place; two rounds of three bad tries, A after each. */
    setup(EXEC_TARGET_LAUNCHER, 200001u);
    sat_exec_handoff()->target = EXEC_TARGET_SOR3;
    boot_handoff_seal(sat_exec_handoff());
    g_cut_reads = 4u;
    g_wrong_reads = 2u;
    if (setjmp(g_jump) == 0) sat_exec_return_to_launcher();
    started(EXEC_TARGET_LAUNCHER, OLD_STAGE, 200001u);
    assert(g_reads == 7u && g_presses == 2u);
    assert(sat_diag()->last_from == EXEC_TARGET_SOR3 && sat_diag()->retry_screens == 2u);

    /* The launcher's own limit: started at 400 KiB, refused one byte over with no read. */
    g_leave = 1u; /* a refusal ends the run instead of asking again */
    setup(EXEC_TARGET_LAUNCHER, OLD_MAX);
    if (setjmp(g_jump) == 0) sat_exec_return_to_launcher();
    started(EXEC_TARGET_LAUNCHER, OLD_STAGE, OLD_MAX);
    setup(EXEC_TARGET_LAUNCHER, OLD_MAX + 1u);
    if (setjmp(g_jump) == 0) sat_exec_return_to_launcher();
    assert(sat_diag()->retry_screens == 1u && g_reads == 0u && g_jumps == 0u && g_teardowns == 0u);
    rest_kept(0u, 0u);
    puts("sat_exec OK");
    return 0;
}
