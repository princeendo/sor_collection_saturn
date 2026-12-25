/* sor1_sat_provider.c: what each call of the Sound Room leaves in the driver's memory. */
#include <assert.h>
#include <stdio.h>

#include "../../src/sor1/saturn/sor1_sat_provider.c"

static unsigned g_ticks;
static uint8_t g_first; /* the request that the tick found */
void sor1_sat_sound_tick(void) {
    g_ticks++;
    g_first = sor1_r8(QUEUE);
}

static void fill(void) {
    for (uint32_t at = MEMORY - 4u; at < MEMORY_END + 4u; at++) sor1_w8(at, 0x5Au);
}
static void only(uint32_t place, uint8_t value) { /* the driver's memory clear but for one byte, the rest as it was */
    for (uint32_t at = MEMORY - 4u; at < MEMORY_END + 4u; at++) {
        const bool mine = at >= MEMORY && at < MEMORY_END;
        assert(sor1_r8(at) == (at == place ? value : mine ? 0u : 0x5Au));
    }
}

int main(void) {
    const sat_sound_provider_t *const p = &g_sor1_sound_provider;
    fill();
    p->synth_start(0x8Eu);
    only(0xFFF00Au, 0x8Eu);
    assert(g_ticks == 0u); /* the next frame plays it */
    fill();
    p->synth_start(0u);
    only(0xFFF00Au, 0xE1u);
    assert(g_ticks == 1u && g_first == 0xE1u); /* silent now */
    p->synth_frame();
    assert(g_ticks == 2u);

    /* $A0 to $CF without $BD, the pause; the song's place in the queue is left alone. */
    uint8_t want = 0xA0u;
    sor1_w8(0xFFF00Au, 0x81u);
    for (unsigned n = 0; n < p->effect_count; n++, want++) {
        want += want == 0xBDu;
        p->synth_effect(n);
        assert(sor1_r8(0xFFF00Bu) == want && sor1_r8(0xFFF00Au) == 0x81u && sor1_r8(0xFFF00Cu) == 0u);
    }
    assert(want == 0xD0u);
    puts("sor1_sat_provider: ok");
    return 0;
}
