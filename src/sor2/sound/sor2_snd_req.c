/*
 * SoR2's sound driver, request side (sor2_snd.h): the request decoder
 * ($040008 -> $040192), its handlers, and the start at reset ($04000C ->
 * $040C2E), lifted from the listing of $040000-$040D7F.
 *
 * Driver header at $FFA000 (A5 in the original): +$08/+$09 fade step and
 * counter, +$0A, +$0C flags (bit 0: music paused), +$0D/+$0E FM effect
 * priorities, +$0F/+$10 PSG effect priorities, +$13. Channel blocks are
 * $A0 bytes from $FFA014 (see sor2_snd.h of the channel code for fields).
 *
 * Every call site passes D1 = 0 (research/inv-003-streamed-effects.md),
 * so the D1 != 0 paths are not lifted. The original also stores the high
 * word of the caller's D0 as an effect's volume offset (+$78); this API
 * carries D0.W only, so that offset is 0, as with `moveq`/`move.l #imm,d0`.
 */
#include "sor2_snd.h"

#include "sor2_game.h"
#include "sor2_snd_int.h"
#include "sor2_snd_req_int.h"

enum {
    HDR = 0xFFA000u,       /* A5 */
    SOUND_TABLE = 0x0429CEu,
    Z80_BUSY = 0x1FFDu,    /* Z80 RAM: bit 7 while the Z80 reads the YM2612 */
};

/* The bus is the original's to request; only the Z80's busy flag is read. */
static void z80_wait(const sor2_snd_io_t *io) {
    while ((io->z80_r8(io->ctx, Z80_BUSY) & 0x80u) != 0u) {
    }
}

/* One YM2612 register write as the request side makes it: the busy wait, register, value. */
static void ym_pair(uint8_t port, uint8_t reg, uint8_t val) {
    const sor2_snd_io_t *io = &sor2_snd_io;
    z80_wait(io);
    io->ym(io->ctx, port, reg);
    io->ym(io->ctx, (uint8_t)(port + 1u), val);
}

/* A little-endian word of sound data (the driver's offsets are Z80-style). */
static uint16_t le16(uint32_t a) {
    const uint8_t *p = sor2_data(a, 2u);
    return (uint16_t)(p[0] | p[1] << 8);
}

static void bset(uint32_t a, uint8_t m) { sor2_w8(a, (uint8_t)(sor2_r8(a) | m)); }
static void bclr(uint32_t a, uint8_t m) { sor2_w8(a, (uint8_t)(sor2_r8(a) & ~m)); }

/* @routine $0409FE: key off all 8 YM channel slots, then TL and RR at maximum on every operator. */
static void key_off_all(void) {
    for (int ch = 7; ch >= 0; ch--) ym_pair(0u, 0x28u, (uint8_t)ch);
    for (uint8_t tl = 0x4Eu, rr = 0x8Eu; tl >= 0x40u; tl--, rr--) {
        ym_pair(0u, tl, 0xFFu);
        ym_pair(0u, rr, 0xFFu);
        ym_pair(2u, tl, 0xFFu);
        ym_pair(2u, rr, 0xFFu);
    }
}

/* @routine $040C16: the four PSG channels at full attenuation. */
static void psg_silence(void) {
    const sor2_snd_io_t *io = &sor2_snd_io;
    io->psg(io->ctx, 0x9Fu);
    io->psg(io->ctx, 0xBFu);
    io->psg(io->ctx, 0xDFu);
    io->psg(io->ctx, 0xFFu);
}

/* @routine $0409F6 */
void sor2_snd_silence(void) {
    key_off_all();
    psg_silence();
}

/* The sequence start (+$02) and the optional second pointer (+$22), both after `base`. */
static void seq_pointers(uint32_t a6, uint32_t *a0, uint32_t base) {
    sor2_w32(a6 + 0x02u, le16(*a0) + base);
    sor2_w32(a6 + 0x22u, 0u);
    const uint16_t alt = le16(*a0 + 2u);
    if (alt != 0u) sor2_w32(a6 + 0x22u, alt + base);
    *a0 += 4u;
}

static void clear_loops(uint32_t a6) {
    sor2_w8(a6 + 0x27u, 0u);
    sor2_w32(a6 + 0x28u, 0u);
    sor2_w32(a6 + 0x2Cu, 0u);
}

/* @routine $04085E: start an FM block (music or effect); `voices` is the instrument table. */
static void fm_start(uint32_t a6, uint32_t *a0, uint32_t base, uint32_t voices) {
    seq_pointers(a6, a0, base);
    sor2_w32(a6 + 0x0Cu, voices);
    sor2_w8(a6 + 0x00u, 0u);
    sor2_w8(a6 + 0x01u, 5u);
    sor2_w8(a6 + 0x74u, 0u);
    sor2_w16(a6 + 0x06u, 0x0101u);
    sor2_w16(a6 + 0x20u, 0u);
    sor2_w16(a6 + 0x7Cu, 0u);
    sor2_w16(a6 + 0x08u, 0u);
    sor2_w8(a6 + 0x77u, 0xFFu);
    sor2_w8(a6 + 0x76u, 0u);
    sor2_w8(a6 + 0x17u, 3u);
    sor2_w8(a6 + 0x1Bu, 0u);
    sor2_w8(a6 + 0x18u, 0u);
    sor2_w8(a6 + 0x15u, 0u);
    sor2_w8(a6 + 0x16u, 8u);
    sor2_w8(a6 + 0x1Au, 0u);
    clear_loops(a6);
    sor2_w8(a6 + 0x8Du, 0u);
    sor2_w8(a6 + 0x8Eu, 0u);
}

/* @routine $0408DE: start a PSG block (music or effect). */
static void psg_start(uint32_t a6, uint32_t *a0, uint32_t base) {
    seq_pointers(a6, a0, base);
    sor2_w8(a6 + 0x00u, 0u);
    sor2_w8(a6 + 0x01u, 2u);
    sor2_w16(a6 + 0x06u, 0x0101u);
    sor2_w8(a6 + 0x74u, 0u);
    sor2_w8(a6 + 0x1Cu, 0xFFu);
    sor2_w16(a6 + 0x20u, 0u);
    sor2_w16(a6 + 0x7Cu, 0u);
    sor2_w16(a6 + 0x08u, 0u);
    sor2_w8(a6 + 0x75u, 4u);
    sor2_w8(a6 + 0x77u, 0xFFu);
    sor2_w8(a6 + 0x76u, 0u);
    sor2_w8(a6 + 0x18u, 0u);
    sor2_w8(a6 + 0x14u, 0u);
    sor2_w8(a6 + 0x15u, 7u);
    sor2_w8(a6 + 0x16u, 8u);
    sor2_w8(a6 + 0x1Au, 0u);
    sor2_w8(a6 + 0x1Bu, 0u);
    clear_loops(a6);
}

/* @routine $04095C: start the sample block. */
static void sample_start(uint32_t a6, uint32_t *a0, uint32_t base) {
    seq_pointers(a6, a0, base);
    sor2_w8(a6 + 0x00u, 0u);
    sor2_w8(a6 + 0x01u, 3u);
    sor2_w16(a6 + 0x06u, 0x0101u);
    sor2_w8(a6 + 0x17u, 3u);
    sor2_w8(a6 + 0x86u, 4u);
    sor2_w8(a6 + 0x18u, 0u);
    clear_loops(a6);
}

/*
 * A sound table entry's header: 0 when the entry is empty. Offsets in it
 * count from header + 9 (`base`); the instrument table is at
 * header + 5 + its word (`voices`).
 */
static uint32_t entry_header(uint16_t request, uint32_t *base, uint32_t *voices) {
    const uint32_t off = sor2_be32(sor2_data(SOUND_TABLE + 4u * (request & 0xFFu), 4u));
    if (off == 0u) return 0u;
    const uint32_t hdr = SOUND_TABLE + off;
    *voices = le16(hdr + 5u) + hdr + 5u;
    *base = hdr + 9u;
    return hdr;
}

/* @routine $04022A: the four effect blocks off, their priorities cleared. */
static void effects_off(void) {
    for (uint32_t a6 = 0xFFA5B4u; a6 <= 0xFFA794u; a6 += 0xA0u) bset(a6, 0x10u);
    for (uint32_t a = HDR + 0x0Du; a <= HDR + 0x10u; a++) sor2_w8(a, 0u);
}

/* @inside $040008 ($040192): $01xx at $040488, music entry xx. */
static void start_music(uint16_t request) {
    sor2_snd_silence();
    effects_off();
    ym_pair(0u, 0x22u, 0u); /* LFO off */
    uint32_t base, voices;
    const uint32_t hdr = entry_header(request, &base, &voices);
    if (hdr == 0u) return;
    sor2_w8(HDR + 0x0Cu, 0u);
    sor2_w8(HDR + 0x13u, 0u);
    uint32_t a0 = hdr + 10u;
    fm_start(0xFFA014u, &a0, base, voices);
    fm_start(0xFFA0B4u, &a0, base, voices);
    fm_start(0xFFA154u, &a0, base, voices);
    psg_start(0xFFA1F4u, &a0, base);
    psg_start(0xFFA294u, &a0, base);
    psg_start(0xFFA334u, &a0, base);
    a0 += 4u;
    fm_start(0xFFA3D4u, &a0, base, voices);
    fm_start(0xFFA474u, &a0, base, voices);
    a0 += 4u;
    sample_start(0xFFA514u, &a0, base);
}

/*
 * @inside $040008 ($040192): an effect entry xx on one or two blocks, if its priority
 * (header +9) is at least the playing one's at `prio`. $03xx ($0405FA): both
 * FM effect blocks from slot +$0E, both priority bytes; $04xx ($04068C): FM
 * effect block $FFA654 from slot +$12; $06xx ($040780): PSG effect block
 * $FFA6F4 from slot +$16; $07xx ($0407FA): PSG effect block $FFA794 from
 * slot +$16. `music` is the music block the effect takes over (0: none).
 */
static void start_effect(uint16_t request, uint32_t prio, uint32_t music, uint32_t slot, uint32_t a6, bool fm,
                         bool both) {
    uint32_t base, voices;
    const uint32_t hdr = entry_header(request, &base, &voices);
    if (hdr == 0u) return;
    const uint8_t p = sor2_data(hdr + 9u, 1u)[0];
    if (p < sor2_r8(prio)) return;
    sor2_w8(prio, p);
    if (both) sor2_w8(prio + 1u, p);
    if (music != 0u) bset(music + 0x01u, 0x40u);
    if (both) bset(music + 0xA0u + 0x01u, 0x40u);
    uint32_t a0 = hdr + slot;
    for (int n = both ? 2 : 1; n > 0; n--, a6 += 0xA0u) {
        if (fm) fm_start(a6, &a0, base, voices);
        else psg_start(a6, &a0, base);
        sor2_w8(a6 + 0x78u, 0u); /* the caller's D0 high byte: 0 through this API */
    }
}

/* @inside $040008 ($040192): $00E0+ at $04035C, block xx - $E0 (8: the sample block) resends its registers. */
static void resend(uint16_t request) {
    const uint8_t n = (uint8_t)(request - 0xE0u);
    const uint32_t a6 = n == 8u ? 0xFFA514u : 0xFFA014u + 0xA0u * n;
    bset(a6 + 0x01u, 0x01u);
    bclr(a6 + 0x01u, 0x40u);
}

/* @inside $040008 ($040192): $0002 at $040406, unpause: every music block resends its registers. */
static void resume(void) {
    static const uint8_t set[8] = { 3u, 3u, 3u, 2u, 2u, 2u, 3u, 3u }; /* FM: instrument too; PSG */
    uint32_t a6 = 0xFFA014u;
    for (unsigned i = 0u; i < 8u; i++, a6 += 0xA0u) {
        sor2_w8(a6 + 0x01u, (uint8_t)((sor2_r8(a6 + 0x01u) & 0xF7u) | set[i]));
    }
    bset(a6 + 0x01u, 0x04u); /* the sample block */
    bclr(HDR + 0x0Cu, 0x01u);
}

/* @routine $040008 (a BRA to $040192): a request. D1 = 0 at every call site. */
void sor2_snd_request(uint16_t request) {
    const uint8_t lo = (uint8_t)request;
    switch (request & 0xFF00u) {
    case 0x0000u:
        if (request == 0u) { /* $040262: pause */
            sor2_snd_silence();
            bset(HDR + 0x0Cu, 0x01u);
        } else if (lo == 1u) { /* $040270: fade out */
            sor2_w8(HDR + 0x08u, 2u);
            sor2_w8(HDR + 0x09u, 0x7Eu);
            bset(HDR + 0x0Cu, 0x02u);
            bclr(HDR + 0x0Cu, 0x04u | 0x08u);
        } else if (lo == 2u) {
            resume();
        } else if (lo == 3u) { /* $040292: fast fade out */
            sor2_w8(HDR + 0x08u, 2u);
            sor2_w8(HDR + 0x09u, 0x0Au);
            bset(HDR + 0x0Cu, 0x02u | 0x08u);
            bclr(HDR + 0x0Cu, 0x04u);
        } else if (lo == 4u) { /* $0402B4: fade cancelled */
            sor2_w8(HDR + 0x09u, 0u);
            bclr(HDR + 0x0Cu, 0x02u | 0x08u);
            bset(HDR + 0x0Cu, 0x04u);
        } else if (lo == 5u) { /* $0402CE */
            bset(HDR + 0x0Cu, 0x10u);
        } else if (lo >= 0xE0u) {
            resend(request);
        }
        /* $0402D8 ($0006) only returns, in D0, a mask of the music blocks that are off: no caller reads it. */
        break;
    case 0x0100u:
        start_music(request);
        break;
    case 0x0200u: { /* $0409AC: Z80 sample $8A + xx; the sample block holds the music's drums */
        const sor2_snd_io_t *io = &sor2_snd_io;
        sor2_w8(0xFFA514u + 0x19u, 0x80u);
        io->z80_w8(io->ctx, 0x1FFFu, (uint8_t)(lo + 0x8Au));
        break;
    }
    case 0x0300u:
        start_effect(request, HDR + 0x0Du, 0xFFA0B4u, 0x0Eu, 0xFFA5B4u, true, true);
        break;
    case 0x0400u:
        start_effect(request, HDR + 0x0Eu, 0xFFA154u, 0x12u, 0xFFA654u, true, false);
        break;
    case 0x0600u:
        start_effect(request, HDR + 0x0Fu, 0xFFA1F4u, 0x16u, 0xFFA6F4u, false, false);
        break;
    case 0x0700u:
        start_effect(request, HDR + 0x10u, 0u, 0x16u, 0xFFA794u, false, false);
        break;
    default: /* $05xx ($040708) and $0800+: ignored */
        break;
    }
}

/* @routine $04000C (a BRA to $040C2E): the driver's state cleared, the Z80 program loaded, silence. */
void sor2_snd_reset(void) {
    const sor2_snd_io_t *io = &sor2_snd_io;
    for (uint32_t a = HDR; a < HDR + 0x834u; a++) sor2_w8(a, 0u);
    bset(HDR + 0x0Cu, 0x01u);
    sor2_w8(HDR + 0x0Au, 3u);
    for (uint32_t a6 = 0xFFA014u; a6 <= 0xFFA514u; a6 += 0xA0u) sor2_w16(a6, 0x1000u); /* off */
    for (uint32_t a6 = 0xFFA5B4u; a6 <= 0xFFA794u; a6 += 0xA0u) bset(a6, 0x10u);
    sor2_snd_z80_load();
    io->z80_w8(io->ctx, 0x1FF6u, 0u);
    io->z80_w8(io->ctx, Z80_BUSY, 0u);
    ym_pair(0u, 0x2Bu, 0u);    /* DAC off */
    ym_pair(0u, 0x27u, 0x3Fu); /* channel 3 normal mode, timers reset */
    sor2_snd_silence();
}
