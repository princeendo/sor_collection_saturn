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
};

static void menu(const uint8_t profile[2]) {
    const sor2_pause_t p = { .up = true, .open = true };
    const char *lines[SOR2_PAUSE_ROWS];
    const unsigned rows = sor2_pause_lines(&p, profile, lines);
    assert(rows == ROWS);
    for (unsigned n = 0; n < rows; n++) {
        sor2_rnd_text(&lines[n], 1u, 1u); /* not the chosen row: no cursor */
        const vdp1_cmdt_t *c = &s_cmdts[1]; /* after the box */
        const unsigned count = ov_put(0u);
        for (const char *t = lines[n]; *t != '\0'; t++) {
            if (*t == ' ') continue;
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
        assert(c == &s_cmdts[count - 1u]); /* and nothing more than the end */
    }
}

int main(void) {
    ov_setup();
    for (uint8_t k = 0; k < 3u; k++) {
        const uint8_t profile[2] = { k, (uint8_t)((k + 1u) % 3u) };
#ifdef SOR1_SLICE
        s_mode = k == 0u ? SAT_AUDIO_SYNTHESIZED : SAT_AUDIO_STREAMED;
#endif
        menu(profile);
    }
    puts("ov text: ok");
    return 0;
}
