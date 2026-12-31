/* Host checks for libsor_saturn's pure parts (M0.2): CRC-32, the handoff
 * layout, pad profiles / script / soft return, and the fiber switch. */
#include <stdio.h>
#include <string.h>

#include "boot_handoff.h"
#include "sat_bup.h"
#include "sat_crc32.h"
#include "sat_pad.h"
#include "sat_pak.h"
#include "sor_fiber.h"

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static void
test_crc32(void)
{
    CHECK(sat_crc32("123456789", 9) == 0xCBF43926u);
    CHECK(sat_crc32("", 0) == 0u);
    const char *s = "The quick brown fox jumps over the lazy dog";
    const uint32_t whole = sat_crc32(s, strlen(s));
    CHECK(whole == 0x414FA339u);
    CHECK(sat_crc32_update(sat_crc32(s, 10), s + 10, strlen(s) - 10) == whole);
}

static void
test_handoff(void)
{
    boot_handoff_t h;
    memset(&h, 0, sizeof(h));
    h.magic = BOOT_HANDOFF_MAGIC;
    h.version = BOOT_HANDOFF_VERSION;
    h.target = EXEC_TARGET_SOR2;
    h.bins[2].crc32 = 0x12345678u;
    CHECK(!boot_handoff_valid(&h));
    boot_handoff_seal(&h);
    CHECK(boot_handoff_valid(&h));
    h.bins[2].crc32 ^= 1u; /* the handoff CRC covers the expected file CRCs */
    CHECK(!boot_handoff_valid(&h));
    h.bins[2].crc32 ^= 1u;
    h.target = EXEC_TARGET_COUNT;
    boot_handoff_seal(&h);
    CHECK(!boot_handoff_valid(&h));
}

static void
test_pad_map(void)
{
    const uint16_t raw = SAT_BTN_X | SAT_BTN_L | SAT_BTN_UP | SAT_BTN_START;
    CHECK(sat_pad_map(raw, SAT_PAD_PROFILE_CLASSIC, NULL) ==
        (SAT_ACT_X | SAT_ACT_MODE | SAT_ACT_UP | SAT_ACT_START));
    CHECK(sat_pad_map(raw, SAT_PAD_PROFILE_QOL, NULL) ==
        (SAT_ACT_B | SAT_ACT_C | SAT_ACT_MODE | SAT_ACT_UP | SAT_ACT_START));
    const uint8_t swap[8] = { SAT_MAP_B, SAT_MAP_A, SAT_MAP_NONE, SAT_MAP_BACK,
        SAT_MAP_NONE, SAT_MAP_NONE, SAT_MAP_NONE, SAT_MAP_Z };
    CHECK(sat_pad_map(SAT_BTN_A | SAT_BTN_C | SAT_BTN_R, SAT_PAD_PROFILE_CUSTOM, swap) ==
        (SAT_ACT_B | SAT_ACT_Z));
    CHECK(sat_pad_map(SAT_BTN_X, SAT_PAD_PROFILE_CUSTOM, swap) == (SAT_ACT_B | SAT_ACT_C));
}

static void
test_pad_script_and_hold(void)
{
    const sat_pad_script_line_t lines[] = {
        { 2u, { 0u, SAT_BTN_START } },
        { 31u, { SAT_BTN_L | SAT_BTN_R | SAT_BTN_START, 0u } },
        { 1u, { SAT_BTN_A, 0u } },
    };
    const uint8_t profile[2] = { SAT_PAD_PROFILE_CLASSIC, SAT_PAD_PROFILE_CLASSIC };
    const uint8_t maps[2][8] = { { 0 }, { 0 } };
    sat_pad_script_cursor_t cur = { 0u, 0u, 0u };
    sat_pad_state_t st;
    memset(&st, 0, sizeof(st));
    uint16_t raw[2];
    unsigned returns = 0, return_tick = 0, a_presses = 0, p2_start = 0;
    for (unsigned t = 1; t <= 40u; t++) {
        const bool on = sat_pad_script_step(lines, 3u, &cur, raw);
        CHECK(on == (t <= 34u));
        sat_pad_update(&st, raw, on, profile, maps);
        if (st.soft_return) {
            returns++;
            return_tick = t;
        }
        a_presses += (st.pressed[0] & SAT_BTN_A) != 0u;
        p2_start += (st.actions[1] & SAT_ACT_START) != 0u;
    }
    CHECK(cur.tick == 34u);
    CHECK(returns == 1u);
    CHECK(return_tick == 2u + SAT_PAD_SOFT_RETURN_POLLS); /* held from tick 3 */
    CHECK(a_presses == 1u);
    CHECK(p2_start == 2u);
    CHECK(st.raw[0] == 0u && st.hold == 0u);
}

/* Fiber: nested waits resume in order, and the scheduler's locals survive. */
static sor_fiber_t s_fiber;
static unsigned s_trace[64];
static unsigned s_trace_n;

static void
nested_wait(unsigned depth, unsigned id)
{
    volatile unsigned keep = id * 100u + depth; /* must survive the switch */
    if (depth > 0u) {
        nested_wait(depth - 1u, id);
    }
    sor_yield_frame();
    s_trace[s_trace_n++] = keep;
}

static void
game(void *arg)
{
    unsigned *frames = (unsigned *)arg;
    for (unsigned scene = 1; scene <= 3u; scene++) {
        nested_wait(2u, scene);
        (*frames)++;
    }
}

static void
test_fiber(void)
{
    static uint8_t stack[64 * 1024];
    unsigned frames = 0;
    sor_fiber_init(&s_fiber, stack, sizeof(stack), game, &frames);
    CHECK(sor_fiber_stack_used(&s_fiber) <= 32u); /* x86-64 seeds its first frame */
    unsigned resumes = 0;
    volatile double fp = 1.5; /* d8-d15 / callee-saved state on the main side */
    while (sor_fiber_resume(&s_fiber)) {
        resumes++;
        fp *= 2.0;
        CHECK(resumes < 100u);
    }
    /* Each scene yields 3 times (depth 2, 1, 0): 9 yields, then a return. */
    CHECK(resumes == 9u);
    CHECK(frames == 3u);
    CHECK(fp == 1.5 * 512.0);
    static const unsigned expect[9] = { 100, 101, 102, 200, 201, 202, 300, 301, 302 };
    CHECK(s_trace_n == 9u);
    for (unsigned i = 0; i < 9u && i < s_trace_n; i++) {
        CHECK(s_trace[i] == expect[i]);
    }
    const size_t used = sor_fiber_stack_used(&s_fiber);
    CHECK(used > 0u && used < sizeof(stack));
    CHECK(sor_fiber_resume(&s_fiber) == 0); /* finished stays finished */
}

/* The disc table (INV-005 sat_pak contract): 130 files in AUDIO/, listed
 * out of order, all found; no truncation; the manifest check. */
static void
put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void
put32(uint8_t *p, uint32_t v) { put16(p, v >> 16); put16(p + 2, v & 0xFFFFu); }

static void
test_pak_table(void)
{
    static sat_pak_file_t audio[130];
    for (unsigned i = 0; i < 130u; i++) {
        const unsigned k = (i * 77u) % 130u; /* a permutation of 0..129 */
        memset(&audio[i], 0, sizeof(audio[i]));
        snprintf(audio[i].name, SAT_PAK_NAME, "S2_%03u.ADP", k);
        audio[i].fad = 1000u + k;
        audio[i].size = 2048u * k + 5u;
    }
    sat_pak_file_t root[2];
    memset(root, 0, sizeof(root));
    memcpy(root[0].name, "SOR2.BIN", 8);
    root[0].fad = 150u;
    memcpy(root[1].name, "MANIFEST.BIN", 12); /* 12 characters: no NUL */
    root[1].fad = 151u;
    sat_pak_file_t sor2[1] = {{"STG1.PAK", 900u, 155648u}};
    sat_pak_table_reset();
    CHECK(sat_pak_table_add("", root, 2u));
    CHECK(sat_pak_table_add("AUDIO", audio, 130u));
    CHECK(sat_pak_table_add("SOR2", sor2, 1u));
    sat_pak_loc_t loc;
    unsigned found = 0;
    for (unsigned k = 0; k < 130u; k++) {
        char path[24];
        snprintf(path, sizeof(path), "AUDIO/S2_%03u.ADP", k);
        found += sat_pak_table_find(path, &loc) && loc.fad == 1000u + k && loc.size == 2048u * k + 5u;
    }
    CHECK(found == 130u);
    CHECK(sat_pak_table_find("SOR2.BIN", &loc) && loc.fad == 150u);
    CHECK(sat_pak_table_find("MANIFEST.BIN", &loc) && loc.fad == 151u);
    CHECK(!sat_pak_table_find("MANIFEST.BINX", &loc));
    CHECK(!sat_pak_table_find("MANIFEST.BI", &loc));
    CHECK(sat_pak_table_find("SOR2/STG1.PAK", &loc) && loc.size == 155648u);
    CHECK(!sat_pak_table_find("SOR2/STG2.PAK", &loc));
    CHECK(!sat_pak_table_find("AUDIO/S2_130.ADP", &loc));
    CHECK(!sat_pak_table_find("AUDI/S2_000.ADP", &loc));
    CHECK(!sat_pak_table_find("STG1.PAK", &loc)); /* not in the root */
    static sat_pak_file_t many[SAT_PAK_MAX_FILES];
    memset(many, 0, sizeof(many));
    CHECK(!sat_pak_table_add("BIG", many, SAT_PAK_MAX_FILES)); /* past the table */

    /* MANIFEST.BIN: no executables, an extension with two files. */
    uint8_t m[8 + 4 + 12 + 64];
    memset(m, 0, sizeof(m));
    memcpy(m, "SJMF", 4);
    put32(m + 12, 0x534A4D58u);
    put16(m + 18, 2u);
    snprintf((char *)m + 24, 24, "SOR2/STG1.PAK");
    put32(m + 24 + 24, 155648u);
    snprintf((char *)m + 56, 24, "AUDIO/S2_007.ADP");
    put32(m + 56 + 24, 2048u * 7u + 5u);
    CHECK(sat_pak_manifest_check(m, sizeof(m)) == NULL);
    put32(m + 56 + 24, 1u);
    CHECK(sat_pak_manifest_check(m, sizeof(m)) == (const char *)m + 56);
    CHECK(sat_pak_manifest_check(m, 20u) != NULL);
}

/* SOR_COLL_01 v2 and the v1 move (M2.3-user). */
static void
test_save(void)
{
    static sat_save_t save, out;
    static union { sat_save_v1_t v1; sat_save_t v2; } rec;
    sat_save_defaults(&save);
    save.sor2_rows[SAT_SAVE_SOR2_INDEX(ED_SOR2_EU)][5] = 0x42u;
    save.highest_stage[ED_SOR2_EU][3] = 7u;
    save.crc32 = sat_crc32(&save, offsetof(sat_save_t, crc32));
    rec.v2 = save;
    CHECK(sat_save_from_record(&out, &rec) == 0 && memcmp(&out, &save, sizeof(save)) == 0);
    rec.v2.sor2_rows[0][0] ^= 1u; /* a bad CRC: defaults */
    CHECK(sat_save_from_record(&out, &rec) == -2 && out.sor2_rows[2][5] == 0u && out.btn_map[1][1][7] == 6u);

    memset(&rec, 0, sizeof(rec));
    rec.v1.magic = SAT_SAVE_MAGIC;
    rec.v1.version = 1u;
    rec.v1.size = sizeof(sat_save_v1_t);
    rec.v1.audio_mode = 1u;
    rec.v1.pad_profile[1][0] = SAT_PAD_PROFILE_QOL;
    rec.v1.btn_map[2][1][7] = SAT_MAP_BACK;
    rec.v1.scores[ED_SOR3_EU][9].score = 1234u;
    rec.v1.highest_stage[ED_SOR2_JP][1] = 5u;
    rec.v1.sessions = 9u;
    rec.v1.crc32 = sat_crc32(&rec.v1, offsetof(sat_save_v1_t, crc32));
    CHECK(sat_save_from_record(&out, &rec) == 1);
    CHECK(out.version == 2u && out.size == 1280u && out.audio_mode == 1u &&
          out.pad_profile[1][0] == SAT_PAD_PROFILE_QOL && out.btn_map[2][1][7] == SAT_MAP_BACK &&
          out.scores[ED_SOR3_EU][9].score == 1234u && out.highest_stage[ED_SOR2_JP][1] == 5u &&
          out.highest_stage[ED_SOR2_EU][0] == 0u && out.sessions == 9u && out.sor2_rows[1][0] == 0u);
    /* The menu song's byte was reserved, 0, in every older record: it plays (M1.3-polish). */
    CHECK(offsetof(sat_save_t, menu_music_off) == offsetof(sat_save_v1_t, reserved0) && out.menu_music_off == 0u);
    rec.v1.sessions = 10u; /* v1 with a bad CRC */
    CHECK(sat_save_from_record(&out, &rec) == -2 && out.sessions == 0u);
}

int
main(void)
{
    test_crc32();
    test_handoff();
    test_save();
    test_pak_table();
    test_pad_map();
    test_pad_script_and_hold();
    test_fiber();
    if (failures == 0) {
        printf("sat_common OK\n");
    }
    return failures != 0;
}
