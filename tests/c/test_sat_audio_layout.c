/* M0.3: no two Sound RAM regions or slot ranges of one audio layout overlap
 * (src/common/sat_audio_layout.h, master plan §3.2). */
#include <assert.h>
#include <stdio.h>

#include "sat_audio_layout.h"

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static unsigned
region_overlaps(const sat_audio_region_t *r, unsigned n)
{
    unsigned bad = 0;
    for (unsigned i = 0; i < n; i++) {
        assert(r[i].start < r[i].end && r[i].end <= 0x80000u);
        for (unsigned j = i + 1; j < n; j++) {
            if (r[i].start < r[j].end && r[j].start < r[i].end) {
                printf("overlap: %s and %s\n", r[i].name, r[j].name);
                bad++;
            }
        }
    }
    return bad;
}

static unsigned
slot_overlaps(const sat_audio_slots_t *s, unsigned n)
{
    unsigned bad = 0;
    for (unsigned i = 0; i < n; i++) {
        assert(s[i].first <= s[i].last && s[i].last < 32u);
        for (unsigned j = i + 1; j < n; j++) {
            if (s[i].first <= s[j].last && s[j].first <= s[i].last) {
                printf("slot overlap: %s and %s\n", s[i].name, s[j].name);
                bad++;
            }
        }
    }
    return bad;
}

int
main(void)
{
    assert(region_overlaps(k_sat_audio_streamed_regions, COUNT(k_sat_audio_streamed_regions)) == 0);
    assert(region_overlaps(k_sat_audio_synth_regions, COUNT(k_sat_audio_synth_regions)) == 0);
    assert(slot_overlaps(k_sat_audio_streamed_slots, COUNT(k_sat_audio_streamed_slots)) == 0);
    assert(slot_overlaps(k_sat_audio_synth_slots, COUNT(k_sat_audio_synth_slots)) == 0);
    /* The checker itself: an overlapping pair is found. */
    const sat_audio_region_t clash[] = { { "a", 0x1000u, 0x2000u }, { "b", 0x1FFEu, 0x3000u } };
    assert(region_overlaps(clash, 2u) == 1u);
    const sat_audio_slots_t sclash[] = { { "a", 0u, 3u }, { "b", 3u, 5u } };
    assert(slot_overlaps(sclash, 2u) == 1u);
    /* Fixed parts of the Streamed layout (scsp_drv68k.py). */
    assert(SAT_AUDIO_LOOP_HEAD_END == SAT_AUDIO_FIFO);
    assert(SAT_AUDIO_LOOP_HEAD_END - SAT_AUDIO_LOOP_HEAD == 32768u);
    /* The live effects' tables and the sine's place below 64 KiB (ym_scsp.h). */
    assert(SAT_AUDIO_FX_SINE + 2048u <= SAT_AUDIO_RING_L && SAT_AUDIO_FX_SINE < 0x10000u);
    assert(SAT_AUDIO_FX_FM_CH + 18u <= SAT_AUDIO_VOICE_SLOT - 1u); /* 2 + 6k stays below the voice */
    printf("audio layouts: no overlaps\n");
    return 0;
}
