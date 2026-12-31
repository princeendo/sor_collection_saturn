/* The pause menu's letters (sor2_rnd.c): each line's commands name the glyphs of its letters,
 * and each glyph is the letter. Built for SoR2 and, with SOR1_RENDER and SOR1_SLICE, for SoR1. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <yaul.h>

struct host_sat g_sat;

#include "sat_video.h"

const sat_video_stats_t *sat_video_stats(void) { return NULL; }
bool sat_video_queue(volatile void *dst, const void *src, size_t size) { (void)dst; (void)src; (void)size; return true; }
void sat_video_backdrop(uint16_t rgb) { (void)rgb; }
void sat_video_commit(const vdp1_cmdt_t *cmdts, uint16_t count) { (void)cmdts; (void)count; }
bool sat_video_vdp1_plotting(void) { return false; }

#define set_layout rnd_set_layout
#define s_sink     rnd_sink
#include "sor2_draw.c"
#include "sor2_rnd.c"
#include "../../src/sor2/saturn/sor2_sat_pause.c"
static const char *s_fault;
const char *sat_audio_fault_line(void) { return s_fault; }
#ifdef SOR1_SLICE
static sat_audio_mode_t s_mode;
sat_audio_mode_t sat_audio_mode(void) { return s_mode; }
#else
const uint8_t *sor2_data(uint32_t addr, uint32_t len) { (void)addr; (void)len; return NULL; } /* not called */
#endif

/* Seven rows of five dots, the top row in the highest digits, bit 4 the left dot. */
static const struct { char ch; uint8_t row[7]; } k_letters[] = {
    { '>', { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 } }, { 'A', { 0x0E, 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11 } },
    { 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } }, { 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } }, { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
    { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } }, { 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } }, { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
    { 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } }, { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } }, { 'Q', { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D } },
    { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } }, { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
    { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } }, { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } }, { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } },
    { '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } },
    { '3', { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E } },
    { '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } },
    { '5', { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E } },
    { '6', { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E } },
    { '7', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 } },
    { '8', { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E } },
    { '9', { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } },
    { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
};

static void menu(const uint8_t profile[2]) {
    const sor2_pause_t p = { .up = true, .open = true };
    const char *lines[SOR2_PAUSE_ROWS];
    const unsigned rows = sor2_pause_lines(&p, profile, lines);
    assert(rows == ROWS + (s_fault != NULL));
    for (unsigned n = 0; n < rows; n++) {
        sor2_rnd_text(&lines[n], 1u, 1u); /* not the chosen row: no cursor */
        memset(s_cmdts, 0x25, sizeof s_cmdts); /* what the last list left */
        const vdp1_cmdt_t *c = &s_cmdts[1]; /* after the box */
        const unsigned count = ov_put(0u);
        static const uint32_t k_box[8] = { 0x00040000u, 0x0080u << 16 | 0x4000u | 66u, 0u,
            72u << 16 | 66u, 248u << 16 | 66u, 248u << 16 | 94u, 72u << 16 | 94u, 0u }; /* a polygon in the box's colour */
        assert(memcmp(&s_cmdts[0], k_box, sizeof k_box) == 0);
        for (const char *t = lines[n]; *t != '\0'; t++) {
            if (*t == ' ') continue;
            /* eight dots a letter, 14 lines a row, the chosen row in the other colours */
            assert(c->pair[3] == ((uint32_t)(88 + 8 * (int)(t - lines[n])) << 16 | 76u));
            assert(c->pair[0] == 0u && c->pair[1] == (0x0080u << 16 | 0x4000u | 64u)); /* a sprite, 16 colours */
            assert((c->pair[2] & 0xFFFFu) == 0x0108u && (c->pair[4] | c->pair[5] | c->pair[6] | c->pair[7]) == 0u); /* 8 by 8 */
            const uint8_t *const glyph = &g_sat.vdp1[(c++->pair[2] >> 16) * 8u];
            unsigned k = 0u;
            while (k < sizeof k_letters / sizeof k_letters[0] && k_letters[k].ch != *t) k++;
            assert(k < sizeof k_letters / sizeof k_letters[0]);
            for (unsigned y = 0; y < 7u; y++) {
                const uint16_t *const w = (const uint16_t *)(const void *)(glyph + 4u * y);
                const uint32_t dots = (uint32_t)w[0] << 16 | w[1]; /* eight of 4 bits, the letter in 1 to 5 */
                for (unsigned x = 0; x < 8u; x++) {
                    const bool on = x >= 1u && x <= 5u && (k_letters[k].row[y] >> (5u - x) & 1u) != 0u;
                    assert((dots >> (28u - 4u * x) & 0xFu) == (on ? 1u : 0u));
                }
            }
        }
        assert(c == &s_cmdts[count - 1u] && (c->pair[0] & 0x80000000u) != 0u); /* and nothing more than the end */
    }
    /* The chosen row: a cursor 12 dots before it, and the other colours; the next row is as before. */
    sor2_rnd_text(lines, 2u, 0u);
    (void)ov_put(0u);
    assert(s_cmdts[1].pair[3] == (76u << 16 | 76u));
    const unsigned first = (unsigned)strlen(lines[0]); /* RESUME: no space */
    assert(s_cmdts[1].pair[2] >> 16 == (0x30000u + 32u) / 8u); /* '>', the second glyph */
    for (unsigned k = 1u; k <= 1u + first; k++) assert((s_cmdts[k].pair[1] & 0xFFFFu) == (0x4000u | 80u));
    assert(s_cmdts[2].pair[3] == (88u << 16 | 76u) && s_cmdts[2u + first].pair[3] == (88u << 16 | 90u));
    assert((s_cmdts[2u + first].pair[1] & 0xFFFFu) == (0x4000u | 64u));
}

int main(void) {
    ov_setup();
    assert(g_sat.cram[65] == 0xFFFFu && g_sat.cram[66] == 0xB062u && g_sat.cram[81] == 0x939Fu); /* white, navy, yellow */
    for (uint8_t k = 0; k < 3u; k++) {
        const uint8_t profile[2] = { k, (uint8_t)((k + 1u) % 3u) };
#ifdef SOR1_SLICE
        s_mode = k == 0u ? SAT_AUDIO_SYNTHESIZED : SAT_AUDIO_STREAMED;
#endif
        menu(profile);
    }
    /* A fault's line (sat_audio_fault_line): every character that it may have, inside the box. */
    static const char *const k_faults[] = { "R12 S34 5N 6789 0ABC", "SOUND CPU STOPPED", "R1 S0 8 DEF0 0041" };
    for (unsigned k = 0; k < 3u; k++) {
        s_fault = k_faults[k];
        menu((const uint8_t[2]){ 0u, 1u });
    }
    puts("ov text: ok");
    return 0;
}
