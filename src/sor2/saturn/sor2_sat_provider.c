/*
 * SoR2's Sound Room provider (M2.3-audio step 7; sat_sound_provider.h):
 * the 26 music streams of tools/pack/bgm_tables.json (order and requests
 * as there; tests/unit/test_sound_provider.py checks), SFX.PAK's 58
 * samples (Z80 requests $81-$85, then $8A on), and Synthesized audition
 * through the native driver, which needs CORE_*.PAK loaded (SOR2.BIN; the
 * launcher passes NULL hooks until it loads CORE, M1.3-sound).
 */
#include "sor2_sat.h"

#include "sor2_snd.h"

static const sat_sound_track_t k_tracks[] = {
    { "S2_00", 0x0100u },
    { "S2_01", 0x0101u },
    { "S2_02", 0x0102u },
    { "S2_03", 0x0103u },
    { "S2_04", 0x0104u },
    { "S2_05", 0x0105u },
    { "S2_06", 0x0106u },
    { "S2_07", 0x0107u },
    { "S2_08", 0x0108u },
    { "S2_09", 0x0109u },
    { "S2_0A", 0x010Au },
    { "S2_0B", 0x010Bu },
    { "S2_0D", 0x010Du },
    { "S2_0E", 0x010Eu },
    { "S2_0F", 0x010Fu },
    { "S2_11", 0x0111u },
    { "S2_12", 0x0112u },
    { "S2_13", 0x0113u },
    { "S2_14", 0x0114u },
    { "S2_15", 0x0115u },
    { "S2_16", 0x0116u },
    { "S2_17", 0x0117u },
    { "S2_18", 0x0118u },
    { "S2_19", 0x0119u },
    { "S2_1A", 0x011Au },
    { "S2_1B", 0x011Bu },
};

/* Request 0 silences: the driver's start ($04000C). */
static void synth_start(uint16_t request) {
    sor2_sat_sound_use_driver();
    sor2_snd_reset();
    if (request != 0u) sor2_snd_request(request);
}

static void synth_frame(void) {
    sor2_snd_frame();
    sor2_snd_effects();
}

const sat_sound_provider_t g_sor2_sound_provider = {
    "SoR2", "SOR2/SFX.PAK", k_tracks, (uint8_t)(sizeof(k_tracks) / sizeof(k_tracks[0])), 58u,
    synth_start, synth_frame,
};
