/*
 * SoR1's Sound Room provider (M3.3-audio; sat_sound_provider.h): the 17 streams of
 * tools/pack/bgm_tables.json, SFX.PAK's 16 samples, and in Synthesized mode the native driver
 * (src/sor1/sound), which needs CORE.PAK open: its songs, and its 47 effects of the FM channels.
 */
#include "sor1_sat.h"

#include "sor1_game.h"

enum { MEMORY = 0xFFF000, MEMORY_END = 0xFFF270, QUEUE = 0xFFF00A, STOP = 0xE1, FIRST_EFFECT = 0xA0, PAUSE = 0xBD };

static const sat_sound_track_t k_tracks[] = {
    { "S1_81", 0x81u }, { "S1_82", 0x82u }, { "S1_83", 0x83u }, { "S1_84", 0x84u }, { "S1_85", 0x85u }, { "S1_86", 0x86u },
    { "S1_87", 0x87u }, { "S1_88", 0x88u }, { "S1_89", 0x89u }, { "S1_8A", 0x8Au }, { "S1_8B", 0x8Bu }, { "S1_8C", 0x8Cu },
    { "S1_8D", 0x8Du }, { "S1_8E", 0x8Eu }, { "S1_8F", 0x8Fu }, { "S1_90", 0x90u }, { "S1_91", 0x91u },
};

/* A song from the next frame on; 0 silences now, with the driver's own stop. */
static void synth_start(uint16_t request) {
    for (uint32_t at = MEMORY; at < MEMORY_END; at += 4u) sor1_w32(at, 0u);
    sor1_w8(QUEUE, request != 0u ? (uint8_t)request : STOP);
    if (request == 0u) sor1_sat_sound_tick();
}

/* The pause's sound is left out: it holds the driver until the next one. */
static void synth_effect(unsigned n) {
    const uint8_t request = (uint8_t)(FIRST_EFFECT + n);
    sor1_w8(QUEUE + 1u, request < PAUSE ? request : (uint8_t)(request + 1u));
}

const sat_sound_provider_t g_sor1_sound_provider = {
    "SoR1", "SOR1/SFX.PAK", k_tracks, (uint8_t)(sizeof k_tracks / sizeof k_tracks[0]), 16u,
    synth_start, sor1_sat_sound_tick, synth_effect, 47u,
};
