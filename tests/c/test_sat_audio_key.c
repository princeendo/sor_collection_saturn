/* sat_audio.c against the chip. It looks at KYONEX once a sample, keys on only a slot in its
 * release phase and off only one that is not (Mednafen's scsp.inc), so a key off and on inside
 * one sample leave a slot whose last sample has ended silent. Time passes only where the code
 * waits: the writes themselves may all fall in one sample. And what a mode change leaves. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <yaul.h>

static void bus_write(uint32_t at, uint16_t value);
static uint16_t frt(void);
#undef MEMORY_READ
#define MEMORY_READ(size, at)       ((uint16_t)((at) & 0u))
#define MEMORY_WRITE(size, at, v)   bus_write((uint32_t)(at), (uint16_t)(v))
#define cpu_frt_count_get           only_through_sat_hw_frt /* interrupts masked */
typedef uint32_t fad_t;
#define cd_block_cmd_selector_reset(a, b)     0
#define cd_block_cmd_cd_dev_connection_set(a) 0
#define cd_block_cmd_disk_play(a, b, c)       0
#define cd_block_cmd_sector_number_get(a)     0
#define cd_block_transfer_data(a, b, c, d)    ((void)(c), 0)

#include "../../src/common/sat_audio.c"

uint16_t sat_hw_frt(void) { return frt(); }
/* not used here */
uint32_t sat_hw_sound_start_with(sat_hw_sound_loader_t load, void *ctx) { (void)load, (void)ctx; return 0u; }
void sat_hw_sound_load_program(const uint8_t *prog, size_t size) { (void)prog, (void)size; }
bool sat_pak_find(const char *name, sat_pak_loc_t *loc) { (void)name, (void)loc; return false; }
bool sat_pak_read(uint32_t fad, uint32_t size, void *dst) { (void)fad, (void)size, (void)dst; return false; }
void sat_pak_cd_range(uint32_t fad, uint32_t sectors) { (void)fad, (void)sectors; }

enum { SAMPLE_TICKS = 5 }; /* 1/44,100 s in FRT/128 ticks of 4.76 us, rounded up */
static bool g_on[32], g_execute, g_bit[32];
static unsigned g_starts[32];
static uint16_t g_time, g_words[32][16];
static uint16_t g_last; /* the value before: a queued register write is its offset, then its value */
static uint16_t g_pcm[12];
static unsigned g_pcm_writes;

static void bus_write(uint32_t at, uint16_t value) {
    if (at < SCSP_REGS && at % 8u == 6u) { /* the sound CPU's queue of register writes */
        const uint32_t word = (g_last - SAT_AUDIO_SYNTH_PCM_SLOT * 0x20u) / 2u;
        if (word < 12u) g_pcm[word] = value, g_pcm_writes++;
    }
    g_last = value;
    const uint32_t reg = at - SCSP_REGS;
    if (reg >= 32u * 0x20u) return;
    g_words[reg / 0x20u][(reg & 0x1Fu) / 2u] = value;
    if ((reg & 0x1Fu) != R_CTRL) return;
    g_bit[reg / 0x20u] = (value & CTRL_KEY_ON) != 0u;
    g_execute |= (value & CTRL_KEY_EXECUTE) != 0u;
}

static uint16_t frt(void) {
    if (++g_time % SAMPLE_TICKS == 0u && g_execute) {
        for (unsigned s = 0; s < 32u; s++) {
            g_starts[s] += !g_on[s] && g_bit[s];
            g_on[s] = g_bit[s];
        }
        g_execute = false;
    }
    return g_time;
}

static void entry_plays(const uint16_t *w, const sat_sfx_entry_t *e, uint32_t bank) {
    const uint32_t sa = bank + e->offset;
    assert((w[0] & 0xFu) == sa >> 16 && w[R_SA / 2] == (uint16_t)sa && (w[0] & (CTRL_KEY_ON | CTRL_KEY_EXECUTE)) == (CTRL_KEY_ON | CTRL_KEY_EXECUTE));
    assert((w[0] & CTRL_LOOP) == (e->flags & SAT_SFX_LOOP ? CTRL_LOOP : 0u) && (w[0] & CTRL_8BIT) == (e->flags & SAT_SFX_16BIT ? 0u : CTRL_8BIT));
    assert(w[R_LSA / 2] == e->loop_start && w[R_LEA / 2] == e->samples && w[R_PITCH / 2] == e->pitch);
    assert(w[R_EG1 / 2] == 0x1Fu && w[R_EG2 / 2] == 0x1Fu && w[R_TL / 2] == TL_DIRECT && w[R_MIX / 2] == e->level << 13); /* full level, both sides */
}

int main(void) {
    static const sat_sfx_entry_t k_bank[1] = { { .samples = 100u, .level = 5u } };
    memcpy(s_sfx_table, k_bank, sizeof k_bank);
    s_sfx_count = 1u;
    s_mode = SAT_AUDIO_STREAMED;
    for (unsigned n = 1; n <= 20u; n++) {
        assert(sat_audio_voice_play(0u));
        io_wait_sample(NULL); /* the frame goes on */
        assert(g_starts[SAT_AUDIO_VOICE_SLOT] == n);
    }
    assert(!sat_audio_voice_play(1u));

    /* What the slot plays: every field of the entry. */
    static const sat_sfx_entry_t k_fields[2] = {
        { .offset = 0x11234u, .samples = 0x3456u, .loop_start = 0x789u, .pitch = 0x7123u, .level = 6u, .flags = SAT_SFX_LOOP },
        { .offset = 0x20u, .samples = 5000u, .pitch = 0x0801u, .level = 3u, .flags = SAT_SFX_16BIT },
    };
    memcpy(s_sfx_table, k_fields, sizeof k_fields);
    s_sfx_count = 2u;
    for (unsigned n = 0; n < 2u; n++) {
        memset(g_words, 0xB8, sizeof g_words);
        assert(sat_audio_voice_play(n));
        entry_plays(g_words[SAT_AUDIO_VOICE_SLOT], &k_fields[n], SAT_AUDIO_SFX_BANK);
    }

    /* From Synthesized: nothing of its operators stays in the slots that Streamed plays. */
    bool ok;
    memset(g_words, 0xB8, sizeof g_words);
    load_streamed(&ok);
    for (unsigned s = 0; s < 32u; s++) {
        if (s == SAT_AUDIO_BGM_SLOT_L || s == SAT_AUDIO_BGM_SLOT_R || s >= SAT_AUDIO_VOICE_SLOT) {
            assert(g_words[s][0x0E / 2] == 0u && g_words[s][0x12 / 2] == 0u && g_words[s][0x14 / 2] == 0u);
        }
    }
    /* Over a stream: *SoR2*'s effects have FM channel 3; *SoR1*'s, by its Makefile's mask, 3 and 4. */
#ifndef FX_FM4
#define FX_FM4 0
#endif
    for (unsigned channel = 0; channel < 6u; channel++) {
        memset(g_bit, 0, sizeof g_bit);
        sat_audio_fx_reg(0u, 0x28u, (uint8_t)(0xF0u | (channel + channel / 3u)));
        sat_audio_fx_flush();
        const bool sounds = channel == 2u || (channel == 3u && FX_FM4);
        for (unsigned op = 0; op < 4u; op++) assert(g_bit[channel + 6u * op] == sounds);
    }
    /* Synthesized: a sample's length by its pitch, and its cut. */
    static const sat_sfx_entry_t k_slow[1] = { { .samples = 2516u, .level = 5u, .pitch = 0x71ACu } }; /* OCT -2: 15,651 Hz */
    memcpy(s_sfx_table, k_slow, sizeof k_slow);
    s_mode = SAT_AUDIO_SYNTHESIZED;
    load_synth(&ok);
    s_synth_bank = true;
    unsigned frames = 0u;
    assert(sat_audio_fx_sample(0u));
    for (sat_audio_fx_flush(); sat_audio_fx_sample_playing(); sat_audio_fx_flush()) frames++;
    assert(frames == 10u); /* 9.6 */
    for (unsigned n = 0; n < 2u; n++) {
        s_sfx_table[1] = k_fields[n];
        assert(sat_audio_fx_sample(1u));
        sat_audio_fx_flush();
        entry_plays(g_pcm, &k_fields[n], SAT_AUDIO_SYNTH_SFX_BANK);
    }
    assert(s_pcm_left == 4u && !sat_audio_fx_sample(2u)); /* 3.4 at 88,286 Hz */
    sat_audio_fx_reg(1u, 0xA5u, 0x22u);
    sat_audio_fx_reg(0u, 0x40u, 0x33u);
    assert(s_ym.regs[1][0xA5] == 0x22u && s_ym.regs[0][0x40] == 0x33u);
    assert(sat_audio_fx_sample(0u));
    sat_audio_fx_flush();
    sat_audio_fx_sample_stop();
    assert(!sat_audio_fx_sample_playing() && g_pcm[R_MIX / 2] == 5u << 13); /* silent at the VBlank, not before */
    sat_audio_fx_flush();
    assert(g_pcm[R_MIX / 2] == 0u && (g_pcm[0] & (CTRL_LOOP | 0xFu)) == 0u);
    const unsigned writes = g_pcm_writes;
    sat_audio_fx_flush();
    assert(g_pcm_writes == writes && !sat_audio_fx_sample_playing()); /* once */
    sat_audio_fx_sample_stop();
    assert(sat_audio_fx_sample(0u)); /* the last wins */
    sat_audio_fx_flush();
    assert(sat_audio_fx_sample_playing() && g_pcm[R_MIX / 2] == 5u << 13);
    s_mode = SAT_AUDIO_STREAMED;
    sat_audio_fx_sample_stop(); /* the PCM slot is Synthesized's */
    assert(s_pcm_next == 0u && s_pcm_left != 0u);

    /* The stream's level, on both channels, and only while there is one. */
    memset(g_words, 0, sizeof g_words);
    sat_audio_bgm_level(30u);
    assert(g_words[SAT_AUDIO_BGM_SLOT_L][R_TL / 2] == 0u && g_words[SAT_AUDIO_BGM_SLOT_R][R_TL / 2] == 0u);
    s_bgm.on = true;
    sat_audio_bgm_level(30u);
    assert(g_words[SAT_AUDIO_BGM_SLOT_L][R_TL / 2] == 30u && g_words[SAT_AUDIO_BGM_SLOT_R][R_TL / 2] == 30u);
    sat_audio_bgm_level(0u);
    assert(g_words[SAT_AUDIO_BGM_SLOT_L][R_TL / 2] == TL_DIRECT && g_words[SAT_AUDIO_BGM_SLOT_R][R_TL / 2] == TL_DIRECT);
    puts("sat_audio key: ok");
    return 0;
}
