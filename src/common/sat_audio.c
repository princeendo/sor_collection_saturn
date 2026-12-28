#include "sat_audio.h"

#include <stdio.h>
#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"
#include "sat_cd.h"
#include "sat_crc32.h"
#include "sat_hw.h"
#include "sat_pak.h"
#include "ym_scsp.h"

#include "scsp_drv68k.inc"

#define SOUND_RAM 0x25A00000UL
#define SCSP_REGS 0x25B00000UL

/* scsp_drv68k mailbox (tools/audio/scsp_drv68k.py MB_*). */
enum {
    MB_CMD_SEQ = 0x00, MB_CMD = 0x02, MB_ACK_SEQ = 0x04, MB_FIFO_W = 0x08, MB_FIFO_R = 0x0A,
    MB_LOOP_END = 0x0C, MB_HEAD_BYTES = 0x10, MB_REJOIN_LEN = 0x14, MB_LOOP_FLAG = 0x18,
    MB_FREE = 0x1A, MB_STATE0 = 0x1C, MB_TICK_STEP = 0x2C, MB_STATE1 = 0x24, MB_POS = 0x30, MB_WRAPS = 0x34,
    MB_REJOINS = 0x36, MB_STARVES = 0x38, MB_TICKS = 0x3A, MB_PLAYING = 0x3E,
    MB_MIN_LEAD = 0x40, MB_LATE = 0x42, MB_PLAY_TICKS = 0x4C, MB_END_TICKS = 0x4E,
    CMD_PLAY = 1, CMD_STOP = 2, CMD_PAUSE = 3, CMD_RESUME = 4,
};

/* Slot registers. */
enum {
    R_CTRL = 0x00, R_SA = 0x02, R_LSA = 0x04, R_LEA = 0x06, R_EG1 = 0x08, R_EG2 = 0x0A,
    R_TL = 0x0C, R_PITCH = 0x10, R_MIX = 0x16,
    CTRL_KEY_EXECUTE = 1u << 12, CTRL_KEY_ON = 1u << 11, CTRL_LOOP = 1u << 5, CTRL_8BIT = 1u << 4,
    CTRL_NOISE = 1u << 7, TL_DIRECT = 0x100u, PAN_LEFT = 0x1Fu, PAN_RIGHT = 0x0Fu,
};

/* .ADP (tools/pack/adp.py). */
enum {
    ADP_SECTOR = 2048, ADP_HEAD_SECTORS = 16, ADP_BODY_SECTOR = 17, ADP_HEADER_BYTES = 64,
    ADP_FLAG_LOOP = 1,
};

/* Prefetch ring: whole sectors, each with the bytes of it the stream uses. */
#define RING_SECTORS 64u
/* Sectors cd_pump may move in one call. A game sets it low (SoR2's slice:
 * -DSAT_AUDIO_FRAME_SECTOR_LIMIT=2, research/m2.2b-sor2-slice.md) so a
 * restart's empty ring does not cost one frame ~47% of the CPU. */
#ifdef SAT_AUDIO_FRAME_SECTOR_LIMIT
#define FRAME_SECTOR_LIMIT SAT_AUDIO_FRAME_SECTOR_LIMIT
#else
#define FRAME_SECTOR_LIMIT 8u
#endif
/* A start's header and loop head sectors: twice as many a frame, since
 * they go to the scratch buffer with no FIFO writes behind them. */
#define HEAD_SECTOR_LIMIT (2u * FRAME_SECTOR_LIMIT)
#define PRIME_BYTES (32u * 1024u)
/* Bytes fifo_pump may write in one call. A game sets it low (the slice:
 * 2048, four times what the program drains a frame) so the FIFO's fill
 * after a start costs no frame more than that. */
#ifdef SAT_AUDIO_FRAME_FIFO_BYTES
#define FRAME_FIFO_BYTES SAT_AUDIO_FRAME_FIFO_BYTES
#else
#define FRAME_FIFO_BYTES 0xFFFEu
#endif

typedef struct {
    uint32_t total;
    uint32_t loop_start;
    uint32_t loop_end;
    uint32_t head_bytes;
    uint32_t rejoin_sector;
    uint16_t state[8];
    uint32_t head_crc;
    bool looping;
} adp_t;

static sat_audio_mode_t s_mode;
static sat_pak_loc_t s_sfx;
static bool s_sfx_ok;
static uint32_t s_sfx_crc;
static uint32_t s_sfx_bytes;
static uint32_t s_sfx_count;
static sat_sfx_entry_t s_sfx_table[SAT_SFX_MAX];
static unsigned s_sfx_next;
static ym_scsp_t s_ym;   /* Synthesized: the whole driver; Streamed: the live effects */
static bool s_fx;        /* Streamed: s_ym holds the live effects */
/* Synthesized: the frame's end in YM2612 samples (a Genesis NTSC frame is
 * 896,040 master clocks, a YM2612 sample 1,008), SFX.PAK in Sound RAM, and
 * the frames the PCM slot's sample has left (the Z80's "playing" flag). */
static uint32_t s_ym_end, s_ym_frac, s_pcm_left;
#define PCM_CUT 0xFFFFu
static unsigned s_pcm_next; /* the frame's last sample request + 1, 0 none, PCM_CUT silence */
static bool s_synth_bank;
static uint32_t s_bank_at; /* where Sound RAM holds a whole SFX.PAK bank, 0 none */
static bool s_paused;
/* The fade: TL (0.375 dB a unit) on the stream's slots with SDIR off, which
 * bypasses TL (Mednafen scsp.inc; without SDIR the gain is 127/128). */
static unsigned s_fade_tl, s_fade_wait, s_fade_every;

static struct {
    bool on;
    uint32_t fad;
    adp_t adp;
    uint32_t next_sector;  /* file sector the CD block delivers next */
    uint32_t end_sector;   /* end of the current pass's range (exclusive) */
    uint32_t last_sector;  /* file sector holding the body's last byte */
    uint32_t last_len;     /* bytes of it in the body */
    uint32_t head, count;  /* prefetch ring */
    uint16_t used[RING_SECTORS];
    uint16_t len[RING_SECTORS];
    uint16_t fifo_w;
    uint8_t faults;        /* of its plays since the last sector */
    uint8_t again;         /* frames until the play is tried again, 0 none due */
    sat_audio_status_t st;
} s_bgm;

/* Since the program's start, for sat_audio_fault_line. */
static struct {
    uint32_t restarts; /* plays tried again */
    uint32_t starves;
    bool cpu;          /* the sound CPU stood still */
} s_faults;

static inline uint16_t
mb_read(uint32_t off)
{
    return MEMORY_READ(16, SOUND_RAM + SAT_AUDIO_DRV_MAILBOX + off);
}

static inline void
mb_write(uint32_t off, uint16_t v)
{
    MEMORY_WRITE(16, SOUND_RAM + SAT_AUDIO_DRV_MAILBOX + off, v);
}

static inline void
mb_write32(uint32_t off, uint32_t v)
{
    mb_write(off, (uint16_t)(v >> 16));
    mb_write(off + 2u, (uint16_t)v);
}

static inline uint32_t
be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static inline uint16_t
be16(const uint8_t *p)
{
    return (uint16_t)((p[0] << 8) | p[1]);
}

static void
slot_write(unsigned slot, unsigned reg, uint16_t v)
{
    MEMORY_WRITE(16, SCSP_REGS + slot * 0x20u + reg, v);
}

/* Busy-wait `ticks` FRT/128 ticks (4.47 us each; under 0.29 s). Waits
 * between Sound RAM polls keep the SH-2 off the B-bus. */
static void
frt_delay(uint16_t ticks)
{
    const uint16_t start = sat_hw_frt();
    while ((uint16_t)(sat_hw_frt() - start) < ticks) {
    }
}

/* A command posted and not yet waited for (post_nowait). */
static bool s_ack_pending;
static uint16_t s_ack_due;

static bool
ack_wait(uint16_t seq)
{
    const uint16_t start = sat_hw_frt();
    while (mb_read(MB_ACK_SEQ) != seq) {
        if ((uint16_t)(sat_hw_frt() - start) > 20000u) { /* ~90 ms */
            return false;
        }
    }
    return true;
}

/* Post a command without waiting for its ack. A stop's ring clear takes
 * the program about 24 ms (Mednafen), so the stop does not wait; the next
 * post waits for it first, so a command is never overwritten. */
static uint16_t
post_nowait(uint16_t cmd)
{
    if (s_ack_pending) {
        (void)ack_wait(s_ack_due);
        s_ack_pending = false;
    }
    mb_write(MB_CMD, cmd);
    const uint16_t seq = (uint16_t)(mb_read(MB_CMD_SEQ) + 1u);
    mb_write(MB_CMD_SEQ, seq);
    s_ack_due = seq;
    s_ack_pending = true;
    return seq;
}

/* Empty the FIFO for a new stream. Only once the last stop is acked: a
 * program still decoding writes its read position back over this one. */
static void
fifo_reset(void)
{
    if (s_ack_pending) {
        (void)ack_wait(s_ack_due);
        s_ack_pending = false;
    }
    s_bgm.fifo_w = mb_read(MB_FIFO_W);
    mb_write(MB_FIFO_R, s_bgm.fifo_w); /* empty: the program only reads it */
}

static bool
post(uint16_t cmd)
{
    const uint16_t seq = post_nowait(cmd);
    s_ack_pending = false;
    return ack_wait(seq);
}

/* --- SFX.PAK --------------------------------------------------------------- */

static bool
sfx_table_read(void)
{
    uint8_t *const buf = (uint8_t *)SAT_LOW_SCRATCH_ADDR;
    if (s_sfx.size < 24u || !sat_pak_read(s_sfx.fad, 2048u, buf) || be32(buf) != SAT_SFX_MAGIC ||
        be16(buf + 4) != 1u) {
        return false;
    }
    const uint32_t count = be16(buf + 6);
    const uint32_t table_end = 24u + 16u * count;
    if (count > SAT_SFX_MAX || table_end > 2048u) {
        return false;
    }
    uint32_t crc = sat_crc32_update(0u, buf, 20u);
    crc = sat_crc32_update(crc, buf + 24, table_end - 24u);
    if (crc != be32(buf + 20)) {
        return false;
    }
    const uint32_t data_offset = be32(buf + 8);
    s_sfx_bytes = be32(buf + 12);
    s_sfx_crc = be32(buf + 16);
    if (data_offset % 2048u != 0u || s_sfx_bytes > SAT_AUDIO_SFX_BANK_END - SAT_AUDIO_SFX_BANK ||
        data_offset + s_sfx_bytes > s_sfx.size) {
        return false;
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *const e = buf + 24u + 16u * i;
        const sat_sfx_entry_t x = { be32(e), be32(e + 4), be16(e + 8), e[10], e[11], be32(e + 12) };
        /* What sfx_pak.py guarantees, checked again: one slot's LEA holds the
         * length, and a slot must not read past the bank into the loop head
         * or the FIFO. */
        const uint32_t width = (x.flags & SAT_SFX_16BIT) ? 2u : 1u;
        if (x.samples == 0u || x.samples > 0xFFFFu || x.loop_start >= x.samples ||
            x.offset > s_sfx_bytes || x.samples * width > s_sfx_bytes - x.offset ||
            (width == 2u && (x.offset & 1u))) {
            return false;
        }
        s_sfx_table[i] = x;
    }
    s_sfx_count = count;
    return true;
}

/* The bank already in Sound RAM to `base` (the reset keeps Sound RAM), in
 * scratch-sized pieces taken from the end first when moving up. */
static void
sfx_bank_move(uint32_t base)
{
    uint16_t *const buf = (uint16_t *)SAT_LOW_SCRATCH_ADDR;
    const uint32_t bytes = (s_sfx_bytes + 1u) & ~1u, piece = 32u * 1024u;
    const bool up = base > s_bank_at;
    for (uint32_t done = 0; done < bytes; done += piece) {
        const uint32_t n = bytes - done < piece ? bytes - done : piece;
        const uint32_t at = up ? bytes - done - n : done;
        for (uint32_t i = 0; i < n; i += 2u) {
            buf[i / 2u] = MEMORY_READ(16, SOUND_RAM + s_bank_at + at + i);
        }
        for (uint32_t i = 0; i < n; i += 2u) {
            MEMORY_WRITE(16, SOUND_RAM + base + at + i, buf[i / 2u]);
        }
    }
}

/* The bank into Sound RAM at `base` (68EC000 held): moved when Sound RAM
 * still holds it, else read from the CD in scratch-sized pieces. Call it
 * before the loader writes anything else: the two modes' banks overlap the
 * other mode's tables. */
static bool
sfx_bank_load(uint32_t base)
{
    if (s_bank_at != 0u) {
        if (s_bank_at != base) {
            sfx_bank_move(base);
        }
        s_bank_at = base;
        return true;
    }
    uint8_t *const buf = (uint8_t *)SAT_LOW_SCRATCH_ADDR;
    if (!sat_pak_read(s_sfx.fad, 2048u, buf)) {
        return false;
    }
    const uint32_t data_fad = s_sfx.fad + be32(buf + 8) / 2048u;
    const uint32_t piece = 32u * 1024u;
    for (uint32_t done = 0; done < s_sfx_bytes; done += piece) {
        const uint32_t n = s_sfx_bytes - done < piece ? s_sfx_bytes - done : piece;
        if (!sat_pak_read(data_fad + done / 2048u, n, buf)) {
            return false;
        }
        for (uint32_t i = 0; i + 1u < n; i += 2u) {
            MEMORY_WRITE(16, SOUND_RAM + base + done + i, (uint16_t)((buf[i] << 8) | buf[i + 1u]));
        }
        if (n & 1u) {
            MEMORY_WRITE(8, SOUND_RAM + base + done + n - 1u, buf[n - 1u]);
        }
    }
    s_bank_at = base;
    return true;
}

uint32_t
sat_audio_bank_crc(void)
{
    uint32_t crc = 0u;
    uint8_t chunk[256];
    for (uint32_t done = 0; done < s_sfx_bytes; done += sizeof(chunk)) {
        const uint32_t n = s_sfx_bytes - done < sizeof(chunk) ? s_sfx_bytes - done : sizeof(chunk);
        for (uint32_t i = 0; i < n; i += 2u) {
            const uint16_t w = MEMORY_READ(16, SOUND_RAM + SAT_AUDIO_SFX_BANK + done + i);
            chunk[i] = (uint8_t)(w >> 8);
            chunk[i + 1u] = (uint8_t)w;
        }
        crc = sat_crc32_update(crc, chunk, n);
    }
    return crc;
}

bool
sat_audio_init(const char *sfx_pak_path)
{
    s_bank_at = 0u;
    s_sfx_ok = sfx_pak_path != NULL && sat_pak_find(sfx_pak_path, &s_sfx) && sfx_table_read();
    return s_sfx_ok;
}

unsigned
sat_audio_sfx_count(void)
{
    return s_sfx_ok ? s_sfx_count : 0u;
}

/* --- mode loaders ----------------------------------------------------------- */

static void io_reg16(void *ctx, uint32_t offset, uint16_t value);
static uint16_t io_ram_read16(void *ctx, uint32_t offset);
static void io_ram8(void *ctx, uint32_t offset, uint8_t value);
static void io_ram16(void *ctx, uint32_t offset, uint16_t value);
static void io_wait_sample(void *ctx);

static void
load_streamed(void *ctx)
{
    bool *const bank_ok = ctx;
    *bank_ok = s_sfx_ok && sfx_bank_load(SAT_AUDIO_SFX_BANK);
    sat_hw_sound_load_program(k_scsp_drv68k, sizeof(k_scsp_drv68k));
    for (uint32_t i = 0; i < sizeof(k_scsp_drv68k_table); i += 2u) {
        MEMORY_WRITE(16, SOUND_RAM + SAT_AUDIO_TABLE + i,
            (uint16_t)((k_scsp_drv68k_table[i] << 8) | k_scsp_drv68k_table[i + 1u]));
    }
    for (uint32_t i = 0; i < 0x100u; i += 2u) {
        MEMORY_WRITE(16, SOUND_RAM + SAT_AUDIO_DRV_MAILBOX + i, 0u);
    }
    mb_write32(MB_TICK_STEP, SCSP_DRV68K_TICK_STEP);
    for (uint32_t i = 0; i < SAT_AUDIO_PSG_SQUARE_N; i++) {
        MEMORY_WRITE(16, SOUND_RAM + SAT_AUDIO_PSG_SQUARE + 2u * i,
            i < SAT_AUDIO_PSG_SQUARE_N / 2u ? 0x6000u : 0xA000u);
    }
    /* Synthesized leaves its operators' modulation, LFO and DSP input behind (a slot's words
     * 0x0E, 0x12 and 0x14), and no write of this mode's sets them: the stream would be noise. */
    for (unsigned k = 0; k < 32u; k++) {
        slot_write(k, 0x0Eu, 0u);
        slot_write(k, 0x12u, 0u);
        slot_write(k, 0x14u, 0u);
    }
    /* The live effects' slots and tables; the white noise follows the bank. */
    const uint32_t noise = SAT_AUDIO_SFX_BANK + (*bank_ok ? (s_sfx_bytes + 1u) & ~1u : 0u);
    s_fx = noise + SAT_AUDIO_FX_NOISE_BYTES <= SAT_AUDIO_SFX_BANK_END;
    if (s_fx) {
        const ym_scsp_io_t io = { io_reg16, io_ram_read16, io_ram8, io_ram16, io_wait_sample, NULL,
            (volatile uint8_t *)SOUND_RAM };
        const ym_scsp_direct_t d = { SAT_AUDIO_FX_FM_MASK, SAT_AUDIO_PSG_SLOT0, SAT_AUDIO_FX_SINE,
            SAT_AUDIO_PSG_SQUARE, SAT_AUDIO_FX_PERIODIC, noise };
        ym_scsp_init_direct(&s_ym, &io, &d);
    }
    /* BGM slots: 16-bit loops over the rings at the stream rate, no
     * envelope, hard left and right, keyed on by the program after its first
     * timer overflow. */
    static const uint32_t k_ring[2] = { SAT_AUDIO_RING_L, SAT_AUDIO_RING_R };
    for (unsigned k = 0; k < 2u; k++) {
        slot_write(k, R_CTRL, CTRL_LOOP);
        slot_write(k, R_SA, (uint16_t)k_ring[k]);
        slot_write(k, R_LSA, 0u);
        slot_write(k, R_LEA, SAT_AUDIO_RING_SAMPLES);
        slot_write(k, R_EG1, 0x1Fu);
        slot_write(k, R_EG2, 0x1Fu);
        slot_write(k, R_TL, TL_DIRECT);
        slot_write(k, R_PITCH, SCSP_DRV68K_SLOT_PITCH);
        slot_write(k, R_MIX, (uint16_t)((7u << 13) | ((k == 0u ? PAN_LEFT : PAN_RIGHT) << 8)));
    }
}

static void
io_reg16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    MEMORY_WRITE(16, SCSP_REGS + offset, value);
}

static uint16_t
io_ram_read16(void *ctx, uint32_t offset)
{
    (void)ctx;
    return MEMORY_READ(16, SOUND_RAM + offset);
}

static void
io_ram8(void *ctx, uint32_t offset, uint8_t value)
{
    (void)ctx;
    MEMORY_WRITE(8, SOUND_RAM + offset, value);
}

static void
io_ram16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    MEMORY_WRITE(16, SOUND_RAM + offset, value);
}

static void
io_wait_sample(void *ctx)
{
    (void)ctx;
    const uint16_t start = sat_hw_frt();
    while ((uint16_t)(sat_hw_frt() - start) < 7u) {
    }
}

static void
load_synth(void *ctx)
{
    const ym_scsp_io_t io = { io_reg16, io_ram_read16, io_ram8, io_ram16, io_wait_sample, NULL,
        (volatile uint8_t *)SOUND_RAM };
    s_fx = false;
    s_synth_bank = s_sfx_ok && SAT_AUDIO_SYNTH_SFX_BANK + s_sfx_bytes <= SAT_AUDIO_SYNTH_SFX_END &&
        sfx_bank_load(SAT_AUDIO_SYNTH_SFX_BANK);
    if (!s_synth_bank) {
        s_bank_at = 0u; /* ym_scsp_init writes over the Streamed bank */
    }
    ym_scsp_init(&s_ym, &io);
    s_ym_end = s_ym_frac = s_pcm_left = 0u;
    s_pcm_next = 0u;
    if (ctx != NULL) {
        *(bool *)ctx = s_synth_bank;
    }
}

bool
sat_audio_set_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *report)
{
    sat_audio_bgm_stop();
    s_ack_pending = false; /* a new program and a cleared mailbox */
    bool bank_ok = false;
    const uint32_t tries = mode == SAT_AUDIO_STREAMED ?
        sat_hw_sound_start_with(load_streamed, &bank_ok) : sat_hw_sound_start_with(load_synth, &bank_ok);
    if (tries == 0u) {
        s_bank_at = 0u; /* no handshake: trust nothing in Sound RAM */
    }
    s_mode = mode;
    s_sfx_next = 0u;
    if (report != NULL) {
        report->tries = tries;
        report->pak_crc = s_sfx_crc;
        report->bank_bytes = bank_ok ? s_sfx_bytes : 0u;
        report->bank_crc = mode == SAT_AUDIO_STREAMED && bank_ok ? sat_audio_bank_crc() : 0u;
    }
    return tries != 0u && (mode != SAT_AUDIO_STREAMED || bank_ok);
}

sat_audio_mode_t
sat_audio_mode(void)
{
    return s_mode;
}

/* --- BGM stream --------------------------------------------------------------- */

/* No sector for this long and the music's play is taken for dead. A new play throws away the seek under way, so a
 * drive that is only slow gets SAT_CD_SILENCE, as a pack does; one that the block calls paused all the while is not
 * seeking. After a try that brought nothing the first is twice as long, and the second longer with every try, up to 5 s:
 * else a drive slower than that would be sent off for ever. */
#define BGM_STILL       (SAT_CD_SECOND / 2u)
#define BGM_AGAIN_FIRST 3u  /* frames: the refused play's own, one for the reset, one for the play */
#define BGM_AGAIN       30u /* the next tries: a block that refuses costs a frame 5 ms or more */

static void
cd_fault(void)
{
    s_bgm.st.cd_errors++;
    s_bgm.again = s_bgm.faults == 0u ? BGM_AGAIN_FIRST : BGM_AGAIN;
    s_bgm.faults += s_bgm.faults < 9u;
}

/* The one way to play the music's sectors: a play that fails is tried again by stream_take. */
static void
cd_play(uint32_t first_sector, uint32_t end_sector)
{
    s_bgm.next_sector = first_sector;
    s_bgm.end_sector = end_sector;
    s_bgm.again = 0u;
    s_bgm.st.cd_restarts++;
    if (!sat_cd_play_brief(s_bgm.fad + first_sector, end_sector - first_sector)) {
        cd_fault();
    }
}

/* The music's next sector into dst; false: none yet. Its play is tried again for as long as the
 * music is wanted, after a reset, from the second try on each time the other way about the filter's range. */
static bool
stream_take(void *dst)
{
    if (s_bgm.again != 0u) {
        s_bgm.again--;
        if (s_bgm.again == 1u) {
            sat_cd_again(s_bgm.faults > 1u);
        } else if (s_bgm.again == 0u) {
            s_faults.restarts++;
            cd_play(s_bgm.next_sector, s_bgm.end_sector);
        }
        return false;
    }
    const int got = sat_cd_take(dst, (s_bgm.faults == 0u ? 1u : 2u) * SAT_CD_SILENCE, (s_bgm.faults + 1u) * BGM_STILL);
    if (got < 0) {
        cd_fault();
    } else if (got > 0) {
        s_bgm.faults = 0u;
    }
    return got > 0;
}

static uint32_t s_fill; /* the FIFO's fill at the last fifo_pump */
static uint32_t s_pak_buffer_min = 0xFFFFFFFFu; /* ring + FIFO bytes during pack reads, least */
static bool s_pak_reading;                      /* a pack holds the CD */

static void stream_resume(void);

/* A pack read over frames (sat_audio_pak_request): the CD plays the pack's
 * sectors while `started`; the stream's next_sector waits. */
static struct {
    bool on, started, failed;
    uint32_t fad, sectors, done, from, faults;
    uint8_t *dst;
} s_pak;

/* Ready sectors from the CD block into the prefetch ring. */
static void
cd_pump(void)
{
    uint32_t moved = 0u;
    while (s_bgm.count < RING_SECTORS && s_bgm.next_sector < s_bgm.end_sector && moved < FRAME_SECTOR_LIMIT) {
        const uint32_t slot = (s_bgm.head + s_bgm.count) % RING_SECTORS;
        if (!stream_take((uint8_t *)SAT_LOW_STREAM_ADDR + slot * ADP_SECTOR)) {
            break;
        }
        s_bgm.used[slot] = 0u;
        s_bgm.len[slot] = s_bgm.next_sector == s_bgm.last_sector ? (uint16_t)s_bgm.last_len : ADP_SECTOR;
        s_bgm.count++;
        s_bgm.next_sector++;
        moved++;
        if (s_bgm.next_sector == s_bgm.end_sector && s_bgm.adp.looping) {
            /* Next pass: from the rejoin sector to the body's end. */
            cd_play(s_bgm.adp.rejoin_sector, s_bgm.last_sector + 1u);
        }
    }
    s_bgm.st.sectors += moved;
    if (moved > s_bgm.st.max_frame_sectors) {
        s_bgm.st.max_frame_sectors = moved;
    }
}

/* Prefetch ring -> Sound RAM FIFO; returns the FIFO's fill. */
static uint32_t
fifo_pump(void)
{
    const uint16_t r = mb_read(MB_FIFO_R);
    uint32_t room = 0xFFFEu - (uint16_t)(s_bgm.fifo_w - r);
    if (room > FRAME_FIFO_BYTES) {
        room = FRAME_FIFO_BYTES;
    }
    while (room != 0u && s_bgm.count != 0u) {
        const uint32_t slot = s_bgm.head;
        const uint8_t *src = (const uint8_t *)SAT_LOW_STREAM_ADDR + slot * ADP_SECTOR + s_bgm.used[slot];
        uint32_t n = (uint32_t)s_bgm.len[slot] - s_bgm.used[slot];
        if (n > room) {
            n = room;
        }
        uint32_t i = 0u;
        if ((s_bgm.fifo_w & 1u) != 0u && n != 0u) {
            MEMORY_WRITE(8, SOUND_RAM + SAT_AUDIO_FIFO + s_bgm.fifo_w, src[0]);
            s_bgm.fifo_w++;
            i = 1u;
        }
        for (; i + 1u < n; i += 2u) {
            MEMORY_WRITE(16, SOUND_RAM + SAT_AUDIO_FIFO + s_bgm.fifo_w, (uint16_t)((src[i] << 8) | src[i + 1u]));
            s_bgm.fifo_w = (uint16_t)(s_bgm.fifo_w + 2u);
        }
        if (i < n) {
            MEMORY_WRITE(8, SOUND_RAM + SAT_AUDIO_FIFO + s_bgm.fifo_w, src[i]);
            s_bgm.fifo_w++;
        }
        room -= n;
        s_bgm.used[slot] = (uint16_t)(s_bgm.used[slot] + n);
        if (s_bgm.used[slot] == s_bgm.len[slot]) {
            s_bgm.head = (s_bgm.head + 1u) % RING_SECTORS;
            s_bgm.count--;
        }
    }
    mb_write(MB_FIFO_W, s_bgm.fifo_w);
    s_fill = (uint16_t)(s_bgm.fifo_w - mb_read(MB_FIFO_R));
    if (s_pak_reading && s_bgm.count * ADP_SECTOR + s_fill < s_pak_buffer_min) {
        s_pak_buffer_min = s_bgm.count * ADP_SECTOR + s_fill;
    }
    return s_fill;
}

/* The header (sector 0 of `buf`), checked, into s_bgm.adp; `size` is the
 * file's. The loop head after it is checked against head_crc apart. */
static bool
adp_parse(const uint8_t *buf, uint32_t size)
{
    if (be32(buf) != 0x53414450u || sat_crc32(buf, 60u) != be32(buf + 60) || be16(buf + 4) != 1u || be32(buf + 48) != 0x8800u) {
        return false;
    }
    adp_t *const a = &s_bgm.adp;
    a->looping = (be16(buf + 6) & ADP_FLAG_LOOP) != 0u;
    a->total = be32(buf + 12);
    a->loop_start = be32(buf + 16);
    a->loop_end = be32(buf + 20);
    a->head_bytes = be32(buf + 24);
    a->rejoin_sector = be32(buf + 28);
    for (unsigned k = 0; k < 8u; k++) {
        a->state[k] = be16(buf + 32u + 2u * k);
    }
    a->head_crc = be32(buf + 52);
    if (a->total == 0u || ADP_BODY_SECTOR * ADP_SECTOR + a->total > size ||
        a->head_bytes > SAT_AUDIO_LOOP_HEAD_END - SAT_AUDIO_LOOP_HEAD ||
        (a->looping && (a->loop_end != a->total || a->head_bytes == 0u ||
            a->loop_start + a->head_bytes >= a->loop_end || /* adp.check_layout */
            a->rejoin_sector * ADP_SECTOR != ADP_BODY_SECTOR * ADP_SECTOR + a->loop_start + a->head_bytes))) {
        return false;
    }
    return true;
}

/* The mailbox for the stream in s_bgm.adp, then the play command. */
static void
bgm_go(void)
{
    const adp_t *const a = &s_bgm.adp;
    mb_write32(MB_LOOP_END, a->looping ? a->loop_end : a->total);
    mb_write32(MB_HEAD_BYTES, a->head_bytes);
    mb_write32(MB_REJOIN_LEN, a->looping ? a->loop_end - (a->loop_start + a->head_bytes) : 0u);
    mb_write(MB_LOOP_FLAG, a->looping ? 1u : 0u);
    mb_write(MB_FREE, 0u);
    for (unsigned k = 0; k < 4u; k++) {
        mb_write(MB_STATE0 + 2u * k, a->state[k]);
        mb_write(MB_STATE1 + 2u * k, a->state[4u + k]);
    }
    s_bgm.st.fifo_min = 0xFFFFFFFFu;
    if (s_fade_every == 0u) { /* else it began during the start and goes on */
        slot_write(SAT_AUDIO_BGM_SLOT_L, R_TL, TL_DIRECT); /* after a fade */
        slot_write(SAT_AUDIO_BGM_SLOT_R, R_TL, TL_DIRECT);
    }
    s_paused = false; /* play ends a pause (the program keys the slots on) */
    s_bgm.on = post(CMD_PLAY);
}

bool
sat_audio_bgm_play(const char *path, uint32_t *guard_changed)
{
    sat_audio_bgm_stop();
    sat_pak_loc_t loc;
    uint8_t *const buf = (uint8_t *)SAT_LOW_SCRATCH_ADDR;
    if (s_mode != SAT_AUDIO_STREAMED || !sat_pak_find(path, &loc) ||
        !sat_pak_read(loc.fad, (1u + ADP_HEAD_SECTORS) * ADP_SECTOR, buf) || be32(buf) != 0x53414450u) {
        return false;
    }
    if (!adp_parse(buf, loc.size) || sat_crc32(buf + ADP_SECTOR, s_bgm.adp.head_bytes) != s_bgm.adp.head_crc) {
        return false;
    }
    const adp_t *const a = &s_bgm.adp;
    const uint8_t *const head = buf + ADP_SECTOR;
    /* The loop head, never past 0x67FFF: the FIFO's first 64 bytes must not
     * change while it is copied (M0.3 gate). */
    uint16_t before[32];
    for (unsigned i = 0; i < 32u; i++) {
        before[i] = MEMORY_READ(16, SOUND_RAM + SAT_AUDIO_FIFO + 2u * i);
    }
    for (uint32_t i = 0; i < a->head_bytes; i += 2u) {
        const uint16_t w = (uint16_t)((head[i] << 8) | (i + 1u < a->head_bytes ? head[i + 1u] : 0u));
#ifdef SAT_AUDIO_FAULT_HEAD_OVERRUN
        /* Test build: the copy runs on past the head's region, through the
         * FIFO's first 64 bytes (whole words from the even address below). */
        if (i + 2u >= a->head_bytes) {
            for (uint32_t at = (SAT_AUDIO_LOOP_HEAD + a->head_bytes) & ~1u; at < SAT_AUDIO_FIFO + 64u; at += 2u) {
                MEMORY_WRITE(16, SOUND_RAM + at, (uint16_t)(MEMORY_READ(16, SOUND_RAM + at) ^ 0x5A5Au));
            }
        }
#endif
        MEMORY_WRITE(16, SOUND_RAM + SAT_AUDIO_LOOP_HEAD + i, w);
    }
    uint32_t changed = 0u;
    for (unsigned i = 0; i < 32u; i++) {
        const uint16_t now = MEMORY_READ(16, SOUND_RAM + SAT_AUDIO_FIFO + 2u * i);
        changed += ((now ^ before[i]) & 0xFF00u) != 0u;
        changed += ((now ^ before[i]) & 0x00FFu) != 0u;
    }
    if (guard_changed != NULL) {
        *guard_changed = changed;
    }

    memset(&s_bgm.st, 0, sizeof(s_bgm.st));
    s_bgm.fad = loc.fad;
    s_bgm.head = s_bgm.count = 0u;
    fifo_reset();
    s_bgm.last_sector = ADP_BODY_SECTOR + (a->total - 1u) / ADP_SECTOR;
    s_bgm.last_len = (a->total - 1u) % ADP_SECTOR + 1u;
    cd_play(ADP_BODY_SECTOR, s_bgm.last_sector + 1u);
    /* Prime the FIFO before the program starts reading it. */
    const uint32_t want = a->total < PRIME_BYTES ? a->total : PRIME_BYTES;
    for (unsigned spins = 0; spins < 1500u; spins++) { /* up to ~6.7 s */
        cd_pump();
        if (fifo_pump() >= want) {
            break;
        }
        frt_delay(1000u);
    }
    bgm_go();
    return s_bgm.on;
}

/* --- asynchronous start (sat_audio_bgm_start) ------------------------------ */

/*
 * The file plays from its first sector in one CD read. The header and the
 * 16 loop head sectors go to the scratch buffer, at most HEAD_SECTOR_LIMIT
 * a frame; once they are in the header is checked and the loop head is
 * checked (head_crc) and copied into Sound RAM, START_COPY_BYTES a frame
 * (the body's sectors wait in the CD block meanwhile); then the body goes
 * through the ring into the FIFO as when playing, and the play command goes
 * once the FIFO holds START_PRIME_BYTES. The FIFO fills several times
 * faster than the program drains it (534 B a frame), so the rest comes in
 * the next frames.
 */
enum { START_NONE, START_HEAD, START_COPY, START_PRIME };
#define START_PRIME_BYTES (8u * 1024u)
#define START_COPY_BYTES  2048u

static struct {
    uint8_t phase;
    bool failed;
    uint32_t size;      /* the file's bytes */
    uint32_t copied;    /* loop head bytes in Sound RAM */
    uint32_t crc;       /* of those bytes */
    uint16_t guard[32]; /* the FIFO's first 64 bytes before the copy */
    char path[24];      /* the stream starting (sat_audio_pak_read restarts it) */
} s_start;

static void
start_fail(void)
{
    s_start.phase = START_NONE;
    s_start.failed = true;
    sat_cd_stop();
}

/* The header's and the loop head's sectors into the scratch buffer. */
static void
head_pump(void)
{
    uint8_t *const buf = (uint8_t *)SAT_LOW_SCRATCH_ADDR;
    uint32_t moved = 0u;
    while (s_bgm.next_sector < ADP_BODY_SECTOR && moved < HEAD_SECTOR_LIMIT) {
        if (!stream_take(buf + s_bgm.next_sector * ADP_SECTOR)) {
            break;
        }
        s_bgm.next_sector++;
        moved++;
    }
    s_bgm.st.sectors += moved;
    if (moved > s_bgm.st.max_frame_sectors) {
        s_bgm.st.max_frame_sectors = moved;
    }
}

static void
start_step(void)
{
    s_bgm.st.start_frames++;
    const uint8_t *const buf = (const uint8_t *)SAT_LOW_SCRATCH_ADDR;
    const adp_t *const a = &s_bgm.adp;
    switch (s_start.phase) {
    case START_HEAD:
        head_pump();
        if (s_bgm.next_sector < ADP_BODY_SECTOR) {
            return;
        }
        fifo_reset(); /* the stop's ack came frames ago: no wait */
        if (!adp_parse(buf, s_start.size)) {
            start_fail();
            return;
        }
        s_bgm.last_sector = ADP_BODY_SECTOR + (a->total - 1u) / ADP_SECTOR;
        s_bgm.last_len = (a->total - 1u) % ADP_SECTOR + 1u;
        s_bgm.end_sector = s_bgm.last_sector + 1u; /* the CD read goes on to the file's end: ignored */
        for (unsigned i = 0; i < 32u; i++) {
            s_start.guard[i] = MEMORY_READ(16, SOUND_RAM + SAT_AUDIO_FIFO + 2u * i);
        }
        s_start.copied = 0u;
        s_start.crc = 0u;
        s_start.phase = START_COPY;
        return;
    case START_COPY: {
        /* The loop head, never past 0x67FFF; the FIFO's first 64 bytes must
         * not change while it is copied (M0.3 gate). */
        const uint8_t *const head = buf + ADP_SECTOR;
        uint32_t i = s_start.copied;
        const uint32_t end = a->head_bytes - i > START_COPY_BYTES ? i + START_COPY_BYTES : a->head_bytes;
        s_start.crc = sat_crc32_update(s_start.crc, head + i, end - i);
        for (; i < end; i += 2u) {
            const uint16_t w = (uint16_t)((head[i] << 8) | (i + 1u < a->head_bytes ? head[i + 1u] : 0u));
            MEMORY_WRITE(16, SOUND_RAM + SAT_AUDIO_LOOP_HEAD + i, w);
        }
        s_start.copied = end;
        if (end < a->head_bytes) {
            return;
        }
        if (s_start.crc != a->head_crc) {
            start_fail();
            return;
        }
        for (unsigned k = 0; k < 32u; k++) {
            if (MEMORY_READ(16, SOUND_RAM + SAT_AUDIO_FIFO + 2u * k) != s_start.guard[k]) {
                start_fail();
                return;
            }
        }
        s_start.phase = START_PRIME;
        return;
    }
    case START_PRIME: {
        cd_pump();
        const uint32_t want = a->total < START_PRIME_BYTES ? a->total : START_PRIME_BYTES;
        if (fifo_pump() < want || s_paused) {
            return;
        }
        s_start.phase = START_NONE;
        bgm_go();
        s_start.failed = !s_bgm.on;
        return;
    }
    default:
        return;
    }
}

bool
sat_audio_bgm_start(const char *path)
{
    sat_audio_bgm_stop();
    s_start.failed = false;
    sat_pak_loc_t loc;
    if (s_mode != SAT_AUDIO_STREAMED || !sat_pak_find(path, &loc) ||
        loc.size <= ADP_BODY_SECTOR * ADP_SECTOR) {
        return false;
    }
    memset(&s_bgm.st, 0, sizeof(s_bgm.st));
    strncpy(s_start.path, path, sizeof(s_start.path) - 1u);
    s_bgm.fad = loc.fad;
    s_bgm.head = s_bgm.count = 0u;
    /* The FIFO is emptied once the stop's ack is in (START_HEAD's end). */
    s_start.size = loc.size;
    cd_play(0u, (loc.size + ADP_SECTOR - 1u) / ADP_SECTOR);
    s_start.phase = START_HEAD;
    return true;
}

sat_audio_bgm_state_t
sat_audio_bgm_state(void)
{
    return s_bgm.on ? SAT_BGM_PLAYING : s_start.phase != START_NONE ? SAT_BGM_STARTING :
        s_start.failed ? SAT_BGM_FAILED : SAT_BGM_OFF;
}

void
sat_audio_bgm_stop(void)
{
    s_pak.started = false; /* the selector reset below ends its play; it starts again */
    s_start.failed = false;
    s_bgm.faults = 0u;
    if (s_start.phase != START_NONE) {
        s_start.phase = START_NONE;
        sat_cd_stop();
    }
    s_fade_every = 0u;
    s_paused = false; /* stop ends a pause (the program keys the slots on) */
    if (!s_bgm.on) {
        return;
    }
    s_bgm.on = false;
    (void)post_nowait(CMD_STOP); /* the next post waits for its ack */
    sat_cd_stop();
}

/* The stream holds this much and more before a pack read takes the CD, and
 * the read gives it back below RESUME_BYTES (INV-005 CD arbitration). */
#define PAK_START_RING  48u
#define PAK_START_FIFO  (48u * 1024u)
#define PAK_RESUME_BYTES 64000u

static void
stream_resume(void)
{
    if ((s_bgm.on || s_start.phase != START_NONE) && s_bgm.next_sector < s_bgm.end_sector) {
        cd_play(s_bgm.next_sector, s_bgm.end_sector);
    }
}

/* The stream takes the CD, after a reset: its old play may still run if the pack's was refused. The pack asks again
 * for its next sector, a few times. The stream claims the CD back sooner than sat_cd_take calls a play silent, so
 * that a play that brought nothing counts. */
static bool
pak_fault(void)
{
    s_pak.started = false;
    if (++s_pak.faults == 4u) {
        s_pak.on = false;
        s_pak.failed = true;
    }
    s_bgm.again = BGM_AGAIN_FIRST;
    return false;
}

/* This frame's share of a pack read; true while the pack holds the CD. */
static bool
pak_step(void)
{
    if (!s_pak.started) {
        if (s_bgm.on && (s_bgm.count < PAK_START_RING || s_fill < PAK_START_FIFO)) {
            return false; /* the stream fills first */
        }
        s_pak.started = sat_cd_play(s_pak.fad + s_pak.done, s_pak.sectors - s_pak.done);
        if (!s_pak.started) {
            return pak_fault();
        }
        s_pak.from = s_pak.done;
    }
    for (uint32_t moved = 0u; s_pak.done < s_pak.sectors && moved < FRAME_SECTOR_LIMIT; moved++) {
        const int got = sat_cd_take(s_pak.dst + s_pak.done * ADP_SECTOR, SAT_CD_SILENCE, SAT_CD_SILENCE);
        if (got == 0) {
            break;
        }
        if (got < 0) {
            return pak_fault();
        }
        s_pak.done++;
    }
    if (s_pak.done == s_pak.sectors) {
        s_pak.on = s_pak.started = false;
        stream_resume();
        return false;
    }
    if (s_bgm.on && s_bgm.count * ADP_SECTOR + s_fill < PAK_RESUME_BYTES) {
        if (s_pak.done == s_pak.from) {
            return pak_fault();
        }
        s_pak.started = false; /* the stream refills, then the read goes on */
        stream_resume();
        return false;
    }
    return true;
}

uint32_t
sat_audio_pak_buffer_min(void)
{
    return s_pak_buffer_min;
}

bool
sat_audio_pak_request(uint32_t fad, uint32_t size, void *dst)
{
    if (s_pak.on) {
        return false;
    }
    s_pak.fad = fad;
    s_pak.sectors = sat_pak_sector_round(size) / ADP_SECTOR;
    s_pak.done = 0u;
    s_pak.faults = 0u;
    s_pak.dst = dst;
    s_pak.failed = false;
    s_pak.started = false;
    s_pak.on = true;
    return true;
}

int
sat_audio_pak_status(void)
{
    return s_pak.on ? 1 : s_pak.failed ? -1 : 0;
}

void
sat_audio_pak_cancel(void)
{
    if (s_pak.on && s_pak.started) {
        sat_cd_stop();
        stream_resume();
    }
    s_pak.on = s_pak.started = false;
}

bool
sat_audio_pak_wait(void)
{
    if (!s_pak.on) {
        return !s_pak.failed;
    }
    const uint32_t fad = s_pak.fad + s_pak.done;
    uint8_t *const dst = s_pak.dst + s_pak.done * ADP_SECTOR;
    const uint32_t bytes = (s_pak.sectors - s_pak.done) * ADP_SECTOR;
    sat_audio_pak_cancel();
    s_pak.failed = !sat_audio_pak_read(fad, bytes, dst);
    return !s_pak.failed;
}

void
sat_audio_bgm_pause(bool paused)
{
    if ((!s_bgm.on && s_start.phase == START_NONE) || paused == s_paused) {
        return;
    }
    s_paused = paused; /* a start waits with its play command (START_PRIME) */
    if (s_bgm.on) {
        (void)post_nowait(paused ? CMD_PAUSE : CMD_RESUME); /* the lead's copy takes the program ~10 ms */
    }
}

void
sat_audio_bgm_fade(unsigned frames)
{
    if ((!s_bgm.on && s_start.phase == START_NONE) || s_fade_every != 0u) {
        return;
    }
    /* 63 steps of 4 TL units (1.5 dB) to 252, then the stop: the original's
     * fade ($0001) adds 2 YM TL units (0.75 dB each) up to $7E. */
    s_fade_every = (frames + 31u) / 63u != 0u ? (frames + 31u) / 63u : 1u; /* 187: every 3 frames */
    s_fade_wait = s_fade_every;
    s_fade_tl = 0u;
}

void
sat_audio_bgm_level(unsigned tl)
{
    if (s_bgm.on) {
        slot_write(SAT_AUDIO_BGM_SLOT_L, R_TL, (uint16_t)(tl != 0u ? tl : TL_DIRECT));
        slot_write(SAT_AUDIO_BGM_SLOT_R, R_TL, (uint16_t)(tl != 0u ? tl : TL_DIRECT));
    }
}

static void
fade_step(void)
{
    if (s_fade_every == 0u || --s_fade_wait != 0u) {
        return;
    }
    s_fade_wait = s_fade_every;
    s_fade_tl += 4u;
    if (s_fade_tl > 252u) {
        sat_audio_bgm_stop();
        return;
    }
    slot_write(SAT_AUDIO_BGM_SLOT_L, R_TL, (uint16_t)s_fade_tl);
    slot_write(SAT_AUDIO_BGM_SLOT_R, R_TL, (uint16_t)s_fade_tl);
}

/* What the sound CPU counts: its starves, which a play clears, and its ticks, three a frame while it runs. */
static void
drv_watch(void)
{
    static uint16_t starves, ticks;
    static uint8_t still, frame;
    if (s_mode != SAT_AUDIO_STREAMED || ++frame % 8u != 0u) { /* a read of Sound RAM is slow */
        return;
    }
    const uint16_t n = mb_read(MB_STARVES), t = mb_read(MB_TICKS);
    s_faults.starves += n > starves ? (uint16_t)(n - starves) : 0u;
    starves = n;
    still = t != ticks ? 0u : (uint8_t)(still + (still < 4u));
    ticks = t;
    s_faults.cpu |= still == 4u;
}

const char *
sat_audio_fault_line(void)
{
    static char text[24];
    const sat_cd_faults_t *const cd = sat_cd_faults();
    if (s_faults.cpu) {
        return "SOUND CPU STOPPED";
    }
    if (s_faults.restarts == 0u && s_faults.starves == 0u && cd->faults == 0u) {
        return NULL;
    }
    const int n = snprintf(text, sizeof text, "R%u S%u", (unsigned)(s_faults.restarts < 99u ? s_faults.restarts : 99u),
        (unsigned)(s_faults.starves < 99u ? s_faults.starves : 99u));
    if (cd->faults != 0u) {
        snprintf(text + n, sizeof text - (size_t)n, " %u%s %04X %04X", (unsigned)cd->first.step % 10u,
            cd->first.no_range ? "N" : "", cd->first.cr1, cd->first.hirq);
    }
    return text;
}

void
sat_audio_update(void)
{
    drv_watch();
    fade_step();
    /* A start keeps the CD, but not between its tries or while the game is paused. */
    const bool lent = s_start.phase == START_NONE || s_pak.started || s_bgm.again != 0u ||
        (s_start.phase == START_PRIME && s_paused);
    if (s_pak.on && lent && pak_step()) {
        if (s_bgm.on) {
            s_pak_reading = true;
            const uint32_t fill = fifo_pump();
            if (fill < s_bgm.st.fifo_min) {
                s_bgm.st.fifo_min = fill;
            }
            s_pak_reading = false;
        }
        return;
    }
    if (s_start.phase != START_NONE) {
        start_step();
        return;
    }
    if (!s_bgm.on) {
        return;
    }
    cd_pump();
    const uint32_t fill = fifo_pump();
    if (fill < s_bgm.st.fifo_min) {
        s_bgm.st.fifo_min = fill;
    }
}

/*
 * A pack read with the CD shared (INV-005, "CD arbitration": a dark-window
 * load). A playing stream stops at the first sector not yet in the
 * prefetch ring; the pack is read in chunks, the Sound RAM FIFO fed from
 * the ring between them (ring and FIFO hold about 6 s); then the stream
 * resumes from that sector. A stream still starting starts again after.
 */
bool
sat_audio_pak_read(uint32_t fad, uint32_t size, void *dst)
{
    if (s_pak.started) { /* an asynchronous read goes on after this one */
        sat_cd_stop();
        s_pak.started = false;
    }
    char restart[sizeof(s_start.path)];
    restart[0] = '\0';
    const bool paused = s_paused; /* what came during the start: it holds for the new one */
    const unsigned every = s_fade_every, tl = s_fade_tl;
    if (s_start.phase != START_NONE) {
        memcpy(restart, s_start.path, sizeof(restart));
        sat_audio_bgm_stop();
    }
    bool ok;
    if (!s_bgm.on) {
        ok = sat_pak_read(fad, size, dst);
    } else {
        /* One play of the pack's sectors (a seek each way), taken as they
         * come; the FIFO is fed from the ring after each. */
        s_pak_reading = true;
        const uint32_t sectors = sat_pak_sector_round(size) / ADP_SECTOR;
        ok = sat_cd_play(fad, sectors);
        uint32_t done = 0u;
        while (ok && done < sectors) {
            const int got = sat_cd_take((uint8_t *)dst + done * ADP_SECTOR, SAT_CD_SILENCE, SAT_CD_SILENCE);
            ok = got >= 0;
            done += got > 0;
            const uint32_t fill = fifo_pump();
            if (fill < s_bgm.st.fifo_min) {
                s_bgm.st.fifo_min = fill;
            }
        }
        /* Better a gap in the music than no pack. */
        ok = ok || sat_cd_read(fad + done, sectors - done, (uint8_t *)dst + done * ADP_SECTOR);
        s_pak_reading = false;
        stream_resume();
    }
    if (restart[0] != '\0') {
        sat_audio_bgm_pause(sat_audio_bgm_start(restart) && paused);
        s_fade_every = s_fade_wait = every;
        s_fade_tl = tl;
    }
    return ok;
}

void
sat_audio_status(sat_audio_status_t *out)
{
    *out = s_bgm.st;
    if (s_mode != SAT_AUDIO_STREAMED) {
        /* Synthesized: the register queue's stalls (D-057) in the same
         * fields, so a run's starves and late read 0 only without them. */
        out->starves = s_ym.seq_dropped;
        out->late = s_ym.seq_waits;
        return;
    }
    out->playing = mb_read(MB_PLAYING);
    out->wraps = mb_read(MB_WRAPS);
    out->rejoins = mb_read(MB_REJOINS);
    out->starves = mb_read(MB_STARVES);
    out->late = mb_read(MB_LATE);
    out->min_lead = mb_read(MB_MIN_LEAD);
    out->pos = ((uint32_t)mb_read(MB_POS) << 16) | mb_read(MB_POS + 2u);
}

/* --- SFX and PSG ------------------------------------------------------------- */

static bool sfx_key(unsigned slot, unsigned id, int pan);

bool
sat_audio_sfx_play(unsigned id, int pan)
{
    const unsigned slot = SAT_AUDIO_SFX_SLOT0 + s_sfx_next;
    s_sfx_next = (s_sfx_next + 1u) % SAT_AUDIO_SFX_SLOTS;
    return sfx_key(slot, id, pan);
}

static void pcm_key(unsigned id);

static bool
fx_on(void)
{
    return s_mode == SAT_AUDIO_SYNTHESIZED || (s_fx && s_mode == SAT_AUDIO_STREAMED);
}

void
sat_audio_fx_ym(uint8_t port, uint8_t value)
{
    if (fx_on()) {
        ym_scsp_write(&s_ym, port, value);
    }
}

void
sat_audio_fx_reg(uint8_t part, uint8_t reg, uint8_t value)
{
    if (fx_on()) {
        ym_scsp_reg(&s_ym, part, reg, value);
    }
}

void
sat_audio_fx_psg(uint8_t value)
{
    if (fx_on()) {
        ym_scsp_psg_write(&s_ym, value);
    }
}

void
sat_audio_fx_flush(void)
{
    if (s_mode == SAT_AUDIO_SYNTHESIZED) {
        s_ym_end += 888u;
        s_ym_frac += 936u;
        if (s_ym_frac >= 1008u) {
            s_ym_frac -= 1008u;
            s_ym_end++;
        }
        ym_scsp_flush(&s_ym, s_ym_end);
        if (s_pcm_left != 0u) {
            s_pcm_left--;
        }
        if (s_pcm_next == PCM_CUT) {
            static const uint16_t silent[12];
            ym_scsp_slot_key(&s_ym, SAT_AUDIO_SYNTH_PCM_SLOT, 0u, silent);
            s_pcm_next = 0u;
        } else if (s_pcm_next != 0u) {
            pcm_key(s_pcm_next - 1u);
            s_pcm_next = 0u;
        }
    } else if (s_fx && s_mode == SAT_AUDIO_STREAMED) {
        ym_scsp_flush(&s_ym, 0u);
    }
}

bool
sat_audio_fx_sample(unsigned id)
{
    if (s_mode != SAT_AUDIO_SYNTHESIZED || !s_synth_bank || id >= s_sfx_count) {
        return false;
    }
    s_pcm_next = id + 1u;
    s_pcm_left = 1u; /* playing from the request on, as the Z80 is */
    return true;
}

/* After the frame's flush, so the key carries that frame's time. */
static void
pcm_key(unsigned id)
{
    const sat_sfx_entry_t *const e = &s_sfx_table[id];
    const uint32_t sa = SAT_AUDIO_SYNTH_SFX_BANK + e->offset;
    const uint16_t ctrl = (uint16_t)(((sa >> 16) & 0xFu) | ((e->flags & SAT_SFX_LOOP) ? CTRL_LOOP : 0u) |
        ((e->flags & SAT_SFX_16BIT) ? 0u : CTRL_8BIT));
    uint16_t w[12] = { 0u };
    w[R_SA / 2u] = (uint16_t)sa;
    w[R_LSA / 2u] = (uint16_t)e->loop_start;
    w[R_LEA / 2u] = (uint16_t)e->samples;
    w[R_EG1 / 2u] = 0x1Fu;
    w[R_EG2 / 2u] = 0x1Fu;
    w[R_TL / 2u] = TL_DIRECT;
    w[R_PITCH / 2u] = e->pitch;
    w[R_MIX / 2u] = (uint16_t)((e->level & 7u) << 13);
    ym_scsp_slot_key(&s_ym, SAT_AUDIO_SYNTH_PCM_SLOT, ctrl, w);
    /* Its length in frames: 44,100 Hz x (1024 + FNS) / 1024 x 2^OCT. */
    const int oct = (int)((e->pitch >> 11 & 0xFu) ^ 8u) - 8; /* four bits, signed */
    uint32_t rate = (44100u * (1024u + (e->pitch & 0x3FFu))) >> 10;
    rate = oct >= 0 ? rate << oct : rate >> -oct;
    s_pcm_left = (uint32_t)e->samples * 60u / rate + 1u;
}

void
sat_audio_fx_sample_stop(void)
{
    if (s_mode == SAT_AUDIO_SYNTHESIZED) {
        s_pcm_next = PCM_CUT;
        s_pcm_left = 0u;
    }
}

bool
sat_audio_fx_sample_playing(void)
{
    return s_pcm_left != 0u;
}

bool
sat_audio_voice_play(unsigned id)
{
    return sfx_key(SAT_AUDIO_VOICE_SLOT, id, 0);
}

static bool
sfx_key(unsigned slot, unsigned id, int pan)
{
    if (s_mode != SAT_AUDIO_STREAMED || id >= s_sfx_count) {
        return false;
    }
    const sat_sfx_entry_t *const e = &s_sfx_table[id];
    const uint32_t sa = SAT_AUDIO_SFX_BANK + e->offset;
    const uint16_t ctrl = (uint16_t)(((sa >> 16) & 0xFu) | ((e->flags & SAT_SFX_LOOP) ? CTRL_LOOP : 0u) |
        ((e->flags & SAT_SFX_16BIT) ? 0u : CTRL_8BIT));
    slot_write(slot, R_CTRL, (uint16_t)(ctrl | CTRL_KEY_EXECUTE)); /* key this slot off */
    slot_write(slot, R_SA, (uint16_t)sa);
    slot_write(slot, R_LSA, (uint16_t)e->loop_start);
    slot_write(slot, R_LEA, (uint16_t)e->samples); /* <= 0xFFFF: sfx_table_read */
    slot_write(slot, R_EG1, 0x1Fu);
    slot_write(slot, R_EG2, 0x1Fu);
    slot_write(slot, R_TL, TL_DIRECT);
    slot_write(slot, R_PITCH, e->pitch);
    const unsigned dipan = pan < 0 ? PAN_LEFT : pan > 0 ? PAN_RIGHT : 0u;
    slot_write(slot, R_MIX, (uint16_t)(((e->level & 7u) << 13) | (dipan << 8)));
    io_wait_sample(NULL); /* the chip takes a key once a sample, and keys on only a slot that is off */
    slot_write(slot, R_CTRL, (uint16_t)(ctrl | CTRL_KEY_ON | CTRL_KEY_EXECUTE));
    return true;
}

void
sat_audio_psg(unsigned voice, uint16_t pitch, unsigned level)
{
    if (s_mode != SAT_AUDIO_STREAMED || voice > 3u) {
        return;
    }
    const unsigned slot = SAT_AUDIO_PSG_SLOT0 + voice;
    const uint16_t ctrl = (uint16_t)(CTRL_LOOP | (voice == 3u ? CTRL_NOISE : 0u));
    if (level == 0u) {
        slot_write(slot, R_CTRL, (uint16_t)(ctrl | CTRL_KEY_EXECUTE));
        return;
    }
    slot_write(slot, R_SA, (uint16_t)SAT_AUDIO_PSG_SQUARE);
    slot_write(slot, R_LSA, 0u);
    slot_write(slot, R_LEA, SAT_AUDIO_PSG_SQUARE_N);
    slot_write(slot, R_EG1, 0x1Fu);
    slot_write(slot, R_EG2, 0x1Fu);
    slot_write(slot, R_TL, TL_DIRECT);
    slot_write(slot, R_PITCH, pitch);
    slot_write(slot, R_MIX, (uint16_t)((level & 7u) << 13));
    slot_write(slot, R_CTRL, (uint16_t)(ctrl | CTRL_KEY_ON | CTRL_KEY_EXECUTE));
}

/* --- decode-cost bench ---------------------------------------------------------- */

uint32_t
sat_audio_bench(uint32_t samples)
{
    if (s_mode != SAT_AUDIO_STREAMED || s_bgm.on) {
        return 0u;
    }
    /* Any bytes: noise-like nibbles exercise every table row. */
    uint32_t x = 0x12345678u;
    for (uint32_t i = 0; i < SAT_AUDIO_FIFO_BYTES; i += 2u) {
        x = x * 1664525u + 1013904223u;
        MEMORY_WRITE(16, SOUND_RAM + SAT_AUDIO_FIFO + i, (uint16_t)(x >> 16));
    }
    mb_write(MB_FIFO_R, 0u);
    mb_write(MB_FIFO_W, 0u);
    mb_write32(MB_LOOP_END, samples);
    mb_write(MB_LOOP_FLAG, 0u);
    mb_write(MB_FREE, 1u);
    MEMORY_WRITE(16, SCSP_REGS + 0x400u, 0x0200u); /* master volume 0: the rings fill with noise */
    if (!post(CMD_PLAY)) {
        return 0u;
    }
    for (unsigned spins = 0; spins < 6000u && mb_read(MB_PLAYING) != 2u; spins++) { /* ~27 s */
        frt_delay(1000u);
    }
    const uint32_t ticks = mb_read(MB_PLAYING) == 2u ?
        (uint16_t)(mb_read(MB_END_TICKS) - mb_read(MB_PLAY_TICKS)) : 0u;
    mb_write(MB_FREE, 0u);
    (void)post(CMD_STOP);
    MEMORY_WRITE(16, SCSP_REGS + 0x400u, 0x020Fu);
    return ticks;
}
