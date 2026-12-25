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
#define cpu_frt_count_get           frt
typedef uint32_t fad_t;
#define cd_block_cmd_selector_reset(a, b)     0
#define cd_block_cmd_cd_dev_connection_set(a) 0
#define cd_block_cmd_disk_play(a, b, c)       0
#define cd_block_cmd_sector_number_get(a)     0
#define cd_block_transfer_data(a, b, c, d)    ((void)(c), 0)

#include "../../src/common/sat_audio.c"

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

static void bus_write(uint32_t at, uint16_t value) {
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

    /* From Synthesized: nothing of its operators stays in the slots that Streamed plays. */
    bool ok;
    memset(g_words, 0xB8, sizeof g_words);
    load_streamed(&ok);
    for (unsigned s = 0; s < 32u; s++) {
        if (s == SAT_AUDIO_BGM_SLOT_L || s == SAT_AUDIO_BGM_SLOT_R || s >= SAT_AUDIO_VOICE_SLOT) {
            assert(g_words[s][0x0E / 2] == 0u && g_words[s][0x12 / 2] == 0u && g_words[s][0x14 / 2] == 0u);
        }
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
    assert(sat_audio_fx_sample(0u));
    sat_audio_fx_flush();
    sat_audio_fx_sample_stop();
    assert(!sat_audio_fx_sample_playing() && s_pcm_next == PCM_CUT);
    assert(sat_audio_fx_sample(0u)); /* the last wins */
    sat_audio_fx_flush();
    assert(sat_audio_fx_sample_playing());
    puts("sat_audio key: ok");
    return 0;
}
