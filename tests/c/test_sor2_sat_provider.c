/* sor2_sat_provider.c: the requests that the Sound Room's calls make of the driver. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../../src/sor2/saturn/sor2_sat_provider.c"

static char g_calls[16];
static uint16_t g_request;
static void call(const char *c) { strcat(g_calls, c); }
void sor2_sat_sound_use_driver(void) { call("u"); }
void sor2_snd_reset(void) { call("r"); }
void sor2_snd_request(uint16_t r) { g_request = r; call("q"); }
void sor2_snd_frame(void) { call("f"); }
void sor2_snd_effects(void) { call("e"); }

int main(void) {
    static const uint16_t k_effects[] = { /* INV-003 */
        0x0420u, 0x0421u, 0x0422u, 0x0423u, 0x0424u, 0x0425u, 0x0426u, 0x0427u, 0x0428u, 0x0429u, 0x042Au, 0x042Bu,
        0x042Cu, 0x042Du, 0x042Eu, 0x042Fu, 0x0430u, 0x0431u, 0x0432u, 0x0433u, 0x0434u, 0x0435u, 0x0436u, 0x0437u,
        0x0438u, 0x0439u, 0x043Au, 0x043Bu, 0x043Cu, 0x043Du, 0x043Eu, 0x043Fu, 0x0440u, 0x0441u, 0x0442u, 0x0443u,
        0x0444u, 0x0445u, 0x0446u, 0x0447u, 0x0448u, 0x0449u, 0x044Au, 0x044Bu, 0x0450u, 0x0451u, 0x0452u, 0x0453u,
        0x0454u, 0x0456u, 0x074Cu, 0x074Du, 0x074Eu, 0x074Fu,
    };
    const sat_sound_provider_t *const p = &g_sor2_sound_provider;
    assert(p->effect_count == sizeof k_effects / sizeof k_effects[0]);
    for (unsigned n = 0; n < p->effect_count; n++) {
        g_calls[0] = '\0';
        p->synth_effect(n);
        assert(g_request == k_effects[n] && strcmp(g_calls, "q") == 0);
    }
    g_calls[0] = '\0';
    p->synth_start(0x0117u);
    assert(g_request == 0x0117u && strcmp(g_calls, "urq") == 0);
    g_calls[0] = '\0';
    p->synth_start(0u);
    assert(strcmp(g_calls, "ur") == 0);
    g_calls[0] = '\0';
    p->synth_frame();
    assert(strcmp(g_calls, "fe") == 0);
    puts("sor2_sat_provider: ok");
    return 0;
}
