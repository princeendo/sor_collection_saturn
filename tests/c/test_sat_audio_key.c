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
static uint16_t bus_read(uint32_t at);
#define MEMORY_READ(size, at)       bus_read((uint32_t)(at))
#define MEMORY_WRITE(size, at, v)   bus_write((uint32_t)(at), (uint16_t)(v))
#define cpu_frt_count_get           only_through_sat_hw_frt /* interrupts masked */

#include "sat_audio.h"
#include "boot_handoff.h"
static uint16_t g_low_scratch[0x4000];
#undef SAT_LOW_SCRATCH_ADDR
#define SAT_LOW_SCRATCH_ADDR ((uintptr_t)g_low_scratch)
static uint8_t g_low_stream[2][2048];
#undef SAT_LOW_STREAM_ADDR
#define SAT_LOW_STREAM_ADDR ((uintptr_t)g_low_stream)
#include "../../src/common/sat_audio.c"

uint16_t sat_hw_frt(void) { return frt(); }
static uint32_t g_tries; /* the sound CPU's start: 0, it never signed */
static const uint8_t *g_program;
uint32_t sat_hw_sound_start_with(sat_hw_sound_loader_t load, void *ctx) { load(ctx); return g_tries; }
void sat_hw_sound_load_program(const uint8_t *prog, size_t size) { g_program = size == sizeof k_scsp_drv68k ? prog : NULL; }
bool sat_pak_find(const char *name, sat_pak_loc_t *loc) { (void)name, (void)loc; return false; }
bool sat_pak_read(uint32_t fad, uint32_t size, void *dst) { (void)fad, (void)size, (void)dst; return false; }
bool sat_cd_play(uint32_t fad, uint32_t sectors) { (void)fad, (void)sectors; return true; }
bool sat_cd_play_brief(uint32_t fad, uint32_t sectors) { return sat_cd_play(fad, sectors); }
void sat_cd_again(bool other_way) { (void)other_way; }
const sat_cd_faults_t *sat_cd_faults(void) { static const sat_cd_faults_t k_none; return &k_none; }
static const signed char *g_takes; /* what each take gives; NULL: nothing */
static unsigned g_reads_fad, g_reads_sectors, g_cd_reads;
int sat_cd_take(void *dst, uint32_t silent, uint32_t still) {
    (void)silent, (void)still;
    const int got = g_takes != NULL ? *g_takes++ : 0;
    if (got > 0) memset(dst, 0x5A, 2048u);
    return got;
}
void sat_cd_stop(void) {}
bool sat_cd_read(uint32_t fad, uint32_t sectors, void *dst) {
    memset(dst, 0xA6, sectors * 2048u);
    g_reads_fad = fad, g_reads_sectors = sectors, g_cd_reads++;
    return true;
}

enum { SAMPLE_TICKS = 5 }; /* 1/44,100 s in FRT/128 ticks of 4.76 us, rounded up */
static bool g_on[32], g_execute, g_bit[32];
static unsigned g_starts[32];
static uint16_t g_time, g_words[32][16];
static uint16_t g_last; /* the value before: a queued register write is its offset, then its value */
static uint16_t g_pcm[12];
static unsigned g_pcm_writes;
static uint16_t g_sound[0x40000]; /* Sound RAM; read as 0 unless g_reads */
static bool g_reads;

static uint16_t bus_read(uint32_t at) {
    return g_reads && at >= SOUND_RAM && at < SOUND_RAM + 0x80000u ? g_sound[(at - SOUND_RAM) / 2u] : 0u;
}

static void bus_write(uint32_t at, uint16_t value) {
    if (at < SCSP_REGS && at % 8u == 6u) { /* the sound CPU's queue of register writes */
        const uint32_t word = (g_last - SAT_AUDIO_SYNTH_PCM_SLOT * 0x20u) / 2u;
        if (word < 12u) g_pcm[word] = value, g_pcm_writes++;
    }
    g_last = value;
    if (at >= SOUND_RAM && at < SOUND_RAM + 0x80000u) g_sound[(at - SOUND_RAM) / 2u] = value;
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

/* A change of mode, over whatever the other mode left: the sound program, its tables and mailbox,
 * the stream's slots, and this side's state. (The bank's bytes: the gates compare their CRC.) */
static void mode_changes(void) {
    sat_audio_mode_report_t rep;
    /* The bank moves whole between the modes' places, which overlap, both ways. */
    g_reads = true;
    s_sfx_bytes = 0x21235u;
    s_bank_at = SAT_AUDIO_SFX_BANK;
    for (uint32_t i = 0; i < 0x21236u / 2u; i++) g_sound[SAT_AUDIO_SFX_BANK / 2u + i] = (uint16_t)(i * 40503u >> 3);
    for (unsigned n = 0; n < 2u; n++) {
        const uint32_t base = n == 0u ? SAT_AUDIO_SYNTH_SFX_BANK : SAT_AUDIO_SFX_BANK;
        assert(sfx_bank_load(base) && s_bank_at == base);
        for (uint32_t i = 0; i < 0x21236u / 2u; i++) assert(g_sound[base / 2u + i] == (uint16_t)(i * 40503u >> 3));
    }
    g_reads = false;
    s_sfx_ok = true;
    s_sfx_crc = 0x12345678u;
    s_sfx_bytes = 64u;
    s_bank_at = SAT_AUDIO_SFX_BANK;
    g_tries = 1u;
    memset(g_sound, 0xA5, sizeof g_sound);
    memset(g_words, 0xA5, sizeof g_words);
    s_bgm.on = s_ack_pending = true;
    s_sfx_next = 3u;
    assert(sat_audio_set_mode(SAT_AUDIO_STREAMED, &rep) && sat_audio_mode() == SAT_AUDIO_STREAMED);
    assert(rep.tries == 1u && rep.pak_crc == 0x12345678u && rep.bank_bytes == 64u && rep.bank_crc == sat_audio_bank_crc());
    assert(!s_bgm.on && !s_ack_pending && s_sfx_next == 0u && s_fx && g_program == k_scsp_drv68k);
    for (uint32_t i = 0; i < sizeof k_scsp_drv68k_table; i += 2u) {
        assert(g_sound[(SAT_AUDIO_TABLE + i) / 2u] == (k_scsp_drv68k_table[i] << 8 | k_scsp_drv68k_table[i + 1u]));
    }
    for (uint32_t i = 0; i < 0x100u; i += 2u) { /* the mailbox: only the tick's length, 185.75 samples */
        assert(g_sound[(SAT_AUDIO_DRV_MAILBOX + i) / 2u] == (i == 0x2Cu ? 0x00B9u : i == 0x2Eu ? 0xC000u : 0u));
    }
    for (unsigned i = 0; i < 32u; i++) assert(g_sound[SAT_AUDIO_PSG_SQUARE / 2u + i] == (i < 16u ? 0x6000u : 0xA000u));
    for (unsigned k = 0; k < 2u; k++) { /* 16-bit loops over the rings, no envelope, full level, hard left and right */
        const uint16_t *const w = g_words[k];
        assert(w[0] == 0x0020u && w[1] == (k == 0u ? 0x2000u : 0x4100u) && w[2] == 0u && w[3] == 4096u && w[4] == 0x1Fu && w[5] == 0x1Fu);
        assert(w[6] == 0x100u && w[8] == 0x79CEu && w[11] == (k == 0u ? 0xFF00u : 0xEF00u));
    }

    s_ym_end = s_ym_frac = s_pcm_left = 9u;
    s_pcm_next = 9u;
    s_sfx_next = 3u;
    assert(sat_audio_set_mode(SAT_AUDIO_SYNTHESIZED, &rep) && sat_audio_mode() == SAT_AUDIO_SYNTHESIZED);
    assert(rep.tries == 1u && rep.bank_bytes == 64u && rep.bank_crc == 0u && !s_fx && s_synth_bank && s_bank_at == SAT_AUDIO_SYNTH_SFX_BANK);
    assert(s_ym_end == 0u && s_ym_frac == 0u && s_pcm_left == 0u && s_pcm_next == 0u && s_sfx_next == 0u);
    /* Its time: a frame is 888 and 936/1,008 of the YM's samples, and each flush says where it ends. */
    for (unsigned n = 1; n <= 1100u; n++) {
        sat_audio_fx_flush();
        assert(s_ym_end == n * 888u + n * 936u / 1008u && s_ym.frame_ym == s_ym_end);
    }
    sat_audio_fx_psg(0x9Au);
    assert(s_ym.psg_atten[0] == 10u);
    /* No start: an error, and Sound RAM's bank is not trusted again. */
    s_bank_at = SAT_AUDIO_SFX_BANK;
    g_tries = 0u;
    assert(!sat_audio_set_mode(SAT_AUDIO_STREAMED, &rep) && rep.tries == 0u && s_bank_at == 0u);
    /* No bank: Streamed says so; Synthesized plays its music without samples, over where the bank was. */
    g_tries = 1u;
    s_sfx_ok = false;
    s_sfx_bytes = 100u;
    assert(!sat_audio_set_mode(SAT_AUDIO_STREAMED, &rep) && rep.bank_bytes == 0u);
    s_bank_at = SAT_AUDIO_SFX_BANK;
    assert(sat_audio_set_mode(SAT_AUDIO_SYNTHESIZED, NULL) && !s_synth_bank && s_bank_at == 0u);
    s_sfx_bytes = 0u;
}

/* A sector that the CD block refuses is no sector, and a pack is asked for again. */
static void refused_sectors(void) {
    static uint8_t pack[4u * 2048u];
    static const signed char k_once[] = { 1, -1, 1, 1, 1, 0 }, k_under[] = { 1, 0, 1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    static const signed char k_never[] = { -1, -1, -1, -1, 0 }, k_music[] = { 1, -1, 0, 0 }, k_one[] = { 1, 0 };
    g_takes = k_once;
    assert(sat_audio_pak_request(500u, sizeof pack, pack));
    for (unsigned n = 0; n < 2u; n++) sat_audio_update();
    assert(sat_audio_pak_status() == 0 && s_pak.done == 4u && s_pak.faults == 1u && pack[sizeof pack - 1u] == 0x5Au);
    g_takes = k_never;
    assert(sat_audio_pak_request(500u, sizeof pack, pack));
    for (unsigned n = 0; n < 3u; n++) sat_audio_update();
    assert(sat_audio_pak_status() == 1);
    sat_audio_update();
    assert(sat_audio_pak_status() == -1);
    /* Under music: a play that brings nothing before the stream must have the CD back is a fault. */
    memset(&s_bgm, 0, sizeof s_bgm);
    g_takes = NULL;
    assert(sat_audio_pak_request(500u, sizeof pack, pack));
    s_bgm.on = true;
    s_bgm.count = PAK_START_RING;
    s_fill = PAK_START_FIFO;
    assert(pak_step() && s_pak.started && s_pak.faults == 0u);
    s_bgm.count = s_fill = 0u;
    assert(!pak_step() && !s_pak.started && s_pak.faults == 1u);
    /* One that brought some is not. */
    s_bgm.count = PAK_START_RING;
    s_fill = PAK_START_FIFO;
    g_takes = k_one;
    assert(pak_step() && s_pak.done == 1u);
    s_bgm.count = s_fill = 0u;
    g_takes = NULL;
    assert(!pak_step() && !s_pak.started && s_pak.faults == 1u);
    sat_audio_pak_cancel();
    /* And one that the game waits for: the rest is read whole. */
    memset(&s_bgm, 0, sizeof s_bgm);
    s_bgm.on = true;
    g_takes = k_under;
    assert(sat_audio_pak_read(500u, sizeof pack, pack) && g_cd_reads == 1u && g_reads_fad == 502u && g_reads_sectors == 2u);
    assert(pack[2u * 2048u - 1u] == 0x5Au && pack[2u * 2048u] == 0xA6u);
    /* The music itself: its play is tried again (test_sat_audio_stream.c). */
    memset(&s_bgm, 0, sizeof s_bgm);
    s_bgm.end_sector = 9u;
    g_takes = k_music;
    cd_pump();
    assert(s_bgm.count == 1u && s_bgm.next_sector == 1u && s_bgm.st.cd_errors == 1u);
    memset(&s_bgm, 0, sizeof s_bgm);
    g_takes = NULL;
}

int main(void) {
    refused_sectors();
    mode_changes();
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
    assert(sat_audio_fx_sample(0u) && sat_audio_fx_sample_playing()); /* from the request on */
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
