/*
 * SoR1's sound driver (sor1_snd.h).
 *
 * Its work RAM is a header at $FFF000, then $30-byte tracks: the music's five FM
 * tracks, its sample track and its three PSG tracks, then the two effect tracks,
 * which take FM channel 3 or 4 from the music. A track plays a sequence in the
 * cartridge: a byte from $F0 up is a command, $80-$EF a rest of that many frames less
 * $80, $01-$7F a note's length (its pitch follows), and 0 the end.
 *
 * Left out, as no request the game makes reaches it (research/m3.3-sor1-sound-driver.md):
 * the stop of the effects alone ($E2), the effects' two PSG tracks and the third effect
 * track, and the commands no sequence has. sor1_outside_slice() takes the commands and
 * the requests; the check in tests/parity/sor1_sound_run.sh covers the rest.
 */
#include "sor1_snd.h"

#include <stdbool.h>

#include "sor1_game.h"

enum { /* the header */
    PRIORITY = 0xFFF000u, /* of the effect that plays */
    PRIORITY_2 = 0xFFF001u, /* cleared with it, never read */
    FADE = 0xFFF002u,      /* steps left of the music's fade, 0 when none */
    FADE_WAIT = 0xFFF003u, /* frames to the next step */
    PLAYING = 0xFFF006u,   /* whose tracks run: 0 the music's, $80 the effects', 1 neither */
    PAUSED = 0xFFF007u,    /* 1 while paused, $80 when the pause ends */
    SAMPLES = 0xFFF008u,   /* $80 while the sample track runs */
    REQUEST = 0xFFF009u,   /* the request taken from the queue; $80 none */
    QUEUE = 0xFFF00Au,     /* three requests */
    OFFSETS_MUSIC = 0xFFF010u, /* channel 3's four operator frequencies less the note's */
    MUSIC_VOICES = 0xFFF014u,
    EFFECT_VOICES = 0xFFF018u,
    OFFSETS_EFFECT = 0xFFF030u,
    HEADER_END = 0xFFF270u /* what a stop clears, the tracks included */
};
enum { /* the tracks */
    TRACK = 0x30u,
    MUSIC_FM = 0xFFF040u,
    MUSIC_FM3 = 0xFFF0A0u,
    MUSIC_FM4 = 0xFFF0D0u,
    MUSIC_SAMPLES = 0xFFF130u,
    MUSIC_PSG = 0xFFF160u,
    EFFECT_FM3 = 0xFFF1F0u,
    EFFECT_FM4 = 0xFFF220u
};
enum { /* a track's fields; +$00 is its flags */
    CHANNEL = 0x01u,   /* FM 0-2 and 4-6 (6: samples); PSG its latch bits $80, $A0, $C0 */
    SEQUENCE = 0x04u,  /* a long */
    TRANSPOSE = 0x03u, /* added to the level */
    LEVEL = 0x09u,
    VOLUME = 0x0Au,
    VOICE = 0x0Bu,     /* FM instrument or PSG envelope */
    STACK = 0x0Cu,     /* the track's loop counts, down from its end */
    CUT = 0x0Du,       /* the frame of a note, from its end, that ends it early */
    LEFT = 0x0Eu,      /* frames left of the note */
    DETUNE_ADD = 0x0Fu,
    PITCH = 0x10u,     /* a word; on the sample track the sample, and the one before a rest */
    ENVELOPE = 0x12u,  /* the place in the PSG envelope */
    PAN = 0x14u,       /* on a PSG track its last note */
    VIBRATO = 0x16u,   /* wait, speed, step (a word), steps in one direction */
    ALGORITHM = 0x1Bu,
    VIB_WAIT = 0x1Cu,  /* the vibrato's running copy of the same */
    VIB_SPEED = 0x1Du,
    VIB_STEP = 0x1Eu,
    VIB_COUNT = 0x20u,
    VIB_ADD = 0x22u,
    DETUNE_NEW = 0x24u,
    DETUNE = 0x26u,
    OPERATOR = 0x28u   /* a register and its value to write after each voice */
};
enum { /* a track's flags */
    ON = 0x80u,
    ENDED = 0x40u,   /* an effect: give the channel back in the next frame */
    TIED = 0x20u,    /* the next note goes on from this one */
    SILENT = 0x10u,  /* a PSG envelope is at its end */
    VIBRATES = 0x08u,
    SPECIAL = 0x04u, /* channel 3's operators have their own frequencies; the PSG's noise */
    RESTS = 0x02u,
    TAKEN = 0x01u    /* an effect has the channel */
};
enum { /* cartridge data */
    PRIORITIES = 0x072824u,  /* by request, from $81 */
    SONGS = 0x07288Cu,
    ENVELOPES = 0x0728D0u,
    FM_PITCHES = 0x0732D2u,  /* 12 words */
    PANS = 0x07353Au,
    LEVELS = 0x073600u,      /* volume to level */
    CARRIERS = 0x073728u,    /* by algorithm, a bit an operator */
    PSG_PITCHES = 0x073A64u, /* words, 12 to the octave */
    EFFECTS = 0x073B56u,
    COMMANDS_FM = 0x073302u, /* four bytes a command, from $F0 */
    COMMANDS_PSG = 0x073342u
};
enum { Z80_SAMPLE = 0x1FFFu, Z80_EFFECT = 0x1FF6u, NO_SAMPLE = 0x85u, FADE_STEPS = 0x10u, FADE_FRAMES = 4u };

static sor1_snd_io_t s_io;

void sor1_snd_set_io(const sor1_snd_io_t *io) { s_io = *io; }

/* The driver, its songs and its effects are one piece of the cartridge, and of CORE.PAK. */
enum { ROM = 0x072680u, ROM_END = 0x0795A0u };
static const uint8_t *s_rom;
static const uint8_t *rom(uint32_t addr, uint32_t len) {
    return addr >= ROM && addr <= ROM_END - len ? s_rom + (addr - ROM) : sor1_data(addr, len);
}
static uint8_t rom8(uint32_t addr) { return rom(addr, 1u)[0]; }
static uint16_t rom16(uint32_t addr) { return sor1_be16(rom(addr, 2u)); }
static bool is(uint32_t track, uint8_t flags) { return (sor1_r8(track) & flags) != 0u; }
static void set(uint32_t track, uint8_t flags) { sor1_w8(track, sor1_r8(track) | flags); }
static void clear(uint32_t track, uint8_t flags) { sor1_w8(track, sor1_r8(track) & (uint8_t)~flags); }
static uint8_t count_down(uint32_t addr) {
    const uint8_t v = (uint8_t)(sor1_r8(addr) - 1u);
    sor1_w8(addr, v);
    return v;
}

/* --- the devices --- */

/* @routine $073206
 * A register of the YM2612's part 1.
 * @routine $073286
 * The same, asking for the Z80 bus first.
 * @inside $073298
 * The two writes and their wait. */
static void ym_part1(uint8_t reg, uint8_t value) {
    s_io.ym(s_io.ctx, 0u, reg, value);
}
/* @routine $07323E */
static void ym_part2(uint8_t reg, uint8_t value) {
    s_io.ym(s_io.ctx, 1u, reg, value);
}
/* @routine $0731FA
 * A register of the track's channel. */
static void ym_channel(uint32_t track, uint8_t reg, uint8_t value) {
    const uint8_t channel = sor1_r8(track + CHANNEL);
    if ((channel & 4u) != 0u) ym_part2((uint8_t)(reg + channel - 4u), value);
    else ym_part1((uint8_t)(reg + channel), value);
}
/* @routine $07326E
 * The same, unless an effect has the channel. */
static void ym_track(uint32_t track, uint8_t reg, uint8_t value) {
    if (!is(track, TAKEN)) ym_channel(track, reg, value);
}
static void psg(uint8_t value) { s_io.psg(s_io.ctx, value); }

/* @routine $0731BA */
static void key_on(uint32_t track) {
    if (!is(track, RESTS | TIED | TAKEN)) ym_part1(0x28u, sor1_r8(track + CHANNEL) | 0xF0u);
}
/* @routine $0731DE */
static void key_off(uint32_t track) {
    if (!is(track, TIED | TAKEN)) ym_part1(0x28u, sor1_r8(track + CHANNEL));
}
static void keys_off(void) {
    for (uint32_t n = 3u; n-- != 0u;) {
        ym_part1(0x28u, (uint8_t)n);
        ym_part1(0x28u, (uint8_t)(n + 4u));
    }
}
/* @routine $073102
 * Cut the track's FM channel: key off, no level, the fastest release. */
static void fm_cut(uint32_t track) {
    ym_part1(0x28u, sor1_r8(track + CHANNEL));
    for (uint8_t reg = 0x40u; reg < 0x50u; reg += 4u) ym_channel(track, reg, 0x7Fu);
    for (uint8_t reg = 0x80u; reg < 0x90u; reg += 4u) ym_channel(track, reg, 0x0Fu);
}
/* @routine $073142
 * The same for all six. */
static void fm_cut_all(void) {
    keys_off();
    for (uint8_t base = 0x40u; base <= 0x80u; base += 0x40u) {
        for (uint8_t channel = 0u; channel < 3u; channel++) {
            for (uint8_t reg = 0u; reg < 0x10u; reg += 4u) {
                const uint8_t value = base == 0x40u ? 0x7Fu : 0x0Fu;
                ym_part1((uint8_t)(base + channel + reg), value);
                ym_part2((uint8_t)(base + channel + reg), value);
            }
        }
    }
}
/* @routine $0731A2 */
static void psg_cut_all(void) {
    for (uint32_t v = 0x9Fu; v <= 0xFFu; v += 0x20u) psg((uint8_t)v);
}

/* --- levels and voices --- */

/* @inside $07354A
 * One FM register with its value, a carrier's level (register $40-$4F) with the
 * track's transposition added. */
static void operator_write(uint32_t track, uint8_t reg, uint8_t value) {
    reg = (uint8_t)(reg - (sor1_r8(track + CHANNEL) & 3u));
    if ((reg & 0xF0u) == 0x40u &&
        (rom8(CARRIERS + (sor1_r8(track + ALGORITHM) & 7u)) >> ((reg & 0x0Fu) >> 2) & 1u) != 0u) {
        value = (uint8_t)(value + sor1_r8(track + TRANSPOSE));
    }
    ym_track(track, reg, value);
}

/* @routine $0736DA
 * The track's level to its carriers, and a music track's own operator write (command $FA). */
static void fm_level(uint32_t track) {
    const uint8_t carriers = rom8(CARRIERS + (sor1_r8(track + ALGORITHM) & 7u));
    const uint8_t level = (uint8_t)(sor1_r8(track + LEVEL) + sor1_r8(track + TRANSPOSE));
    for (uint32_t k = 0u; k < 4u; k++) {
        if ((carriers >> k & 1u) != 0u) ym_track(track, (uint8_t)(0x40u + 4u * k), level);
    }
    if (sor1_r8(PLAYING) == 0u && sor1_r8(track + OPERATOR) != 0u) {
        operator_write(track, sor1_r8(track + OPERATOR), sor1_r8(track + OPERATOR + 1u));
    }
}

/* @routine $07367E
 * The voice of a track that has its channel, from the bank at `voices`, 25 bytes each. */
static void fm_voice(uint32_t track, uint32_t voices) {
    if (!is(track, ON)) return;
    const uint32_t voice = voices + 25u * sor1_r8(track + VOICE);
    for (uint32_t k = 0u; k < 24u; k++) ym_channel(track, (uint8_t)(0x30u + 4u * k), rom8(voice + k));
    const uint8_t algorithm = rom8(voice + 24u);
    sor1_w8(track + ALGORITHM, algorithm);
    ym_channel(track, 0xB0u, algorithm);
    ym_channel(track, 0xB4u, sor1_r8(track + PAN));
    fm_level(track);
}

/* --- pitch --- */

/* @routine $072BD4
 * The vibrato from its start. */
static void vibrato_start(uint32_t track) {
    if (!is(track, VIBRATES)) return;
    sor1_w32(track + VIB_WAIT, sor1_r32(track + VIBRATO));
    sor1_w8(track + VIB_COUNT, sor1_r8(track + VIBRATO + 4u) >> 1);
    sor1_w16(track + VIB_ADD, 0u);
}

/* @routine $072BC8
 * Keep the place in the sequence, and start the vibrato unless the note is tied. */
static void note_start(uint32_t track, uint32_t at) {
    sor1_w32(track + SEQUENCE, at);
    if (!is(track, TIED)) vibrato_start(track);
}

/* @routine $072C1A
 * One frame of vibrato; whether the pitch changed. */
static bool vibrato_step(uint32_t track) {
    if (!is(track, VIBRATES)) return false;
    if (sor1_r8(track + VIB_WAIT) != 0u) {
        (void)count_down(track + VIB_WAIT);
        return false;
    }
    if (count_down(track + VIB_SPEED) != 0u) return false;
    sor1_w8(track + VIB_SPEED, sor1_r8(track + VIBRATO + 1u));
    if (sor1_r8(track + VIB_COUNT) != 0u) {
        (void)count_down(track + VIB_COUNT);
    } else {
        sor1_w8(track + VIB_COUNT, sor1_r8(track + VIBRATO + 4u));
        sor1_w16(track + VIB_STEP, (uint16_t)(0u - sor1_r16(track + VIB_STEP)));
    }
    sor1_w16(track + VIB_ADD, (uint16_t)(sor1_r16(track + VIB_ADD) + sor1_r16(track + VIB_STEP)));
    return true;
}

/* The vibrato a new note starts with: what a tie carried over. */
static uint16_t vibrato_tied(uint32_t track) {
    return is(track, VIBRATES) && is(track, TIED) ? sor1_r16(track + VIB_ADD) : 0u;
}

/* @routine $072C74
 * The note's pitch and `add` to the FM channel.
 * @routine $072C64
 * The same with vibrato_tied(). */
static void fm_pitch(uint32_t track, uint16_t add) {
    static const uint8_t OPERATORS[4] = { 0xA6u, 0xACu, 0xAEu, 0xADu };
    const uint16_t f = (uint16_t)(sor1_r16(track + PITCH) + add + sor1_r16(track + DETUNE));
    if (is(track, TAKEN)) return;
    if (!is(track, SPECIAL)) {
        ym_channel(track, 0xA4u, (uint8_t)(f >> 8));
        ym_channel(track, 0xA0u, (uint8_t)f);
    } else { /* channel 3 */
        const uint32_t offsets = sor1_r8(PLAYING) == 0u ? OFFSETS_MUSIC : OFFSETS_EFFECT;
        for (uint32_t k = 0u; k < 4u; k++) {
            const uint16_t v = (uint16_t)(f + sor1_r8(offsets + k));
            ym_part1(OPERATORS[k], (uint8_t)(v >> 8));
            ym_part1((uint8_t)(OPERATORS[k] - 4u), (uint8_t)v);
        }
    }
}

/* @routine $073980
 * @inside $073964
 * The note's pitch and `add` sixteenths to the PSG channel. */
static void psg_pitch(uint32_t track, uint16_t add) {
    const uint16_t f = (uint16_t)(sor1_r16(track + PITCH) + ((int16_t)add >> 4) +
                                  ((int16_t)sor1_r16(track + DETUNE) >> 4));
    psg(sor1_r8(track + CHANNEL) | (f & 0x0Fu));
    psg((uint8_t)(f >> 4));
}

/* --- PSG level --- */

/* @routine $073A42 */
static void psg_cut(uint32_t track) {
    set(track, SILENT);
    psg((uint8_t)(0x1Fu + sor1_r8(track + CHANNEL)));
    if (is(track, SPECIAL)) psg(0xFFu);
}

/* @routine $0739B6
 * @inside $0739AC
 * The level with the envelope's next step: $81 holds the level and $83 cuts the note.
 * ($80 would start the envelope again; none of the five has it.) */
static void psg_level(uint32_t track) {
    uint8_t level = sor1_r8(track + LEVEL);
    if (sor1_r8(track + VOICE) != 0u) {
        const uint32_t envelope = sor1_be32(rom(ENVELOPES + 4u * (sor1_r8(track + VOICE) - 1u), 4u));
        const uint8_t at = sor1_r8(track + ENVELOPE), step = rom8(envelope + at);
        sor1_w8(track + ENVELOPE, (uint8_t)(at + 1u));
        if (step == 0x83u) {
            psg_cut(track);
            return;
        }
        if (step == 0x81u) {
            set(track, SILENT);
            return;
        }
        level = (uint8_t)(level + step);
        if ((int8_t)(level - 0x0Fu) >= 0) level = 0x0Fu;
    }
    if (is(track, SILENT)) return;
    psg(is(track, SPECIAL) ? level | 0xF0u : (uint8_t)((level | sor1_r8(track + CHANNEL)) + 0x10u));
}

/* --- the sequences --- */

/* @inside $07347E
 * An offset in the sequence, its low byte first. */
static uint16_t offset_at(uint32_t at) { return (uint16_t)(rom8(at) | rom8(at + 1u) << 8); }

/* @routine $073730
 * A track's end: cut its channel. A music track is off; an effect's gives the channel
 * back in the next frame. */
static void track_end(uint32_t track) {
    if ((sor1_r8(track + CHANNEL) & 0x80u) != 0u) {
        psg_cut_all();
    } else if ((sor1_r8(SAMPLES) & 0x80u) == 0u) {
        fm_cut(track);
    } else {
        clear(track, ON);
        return;
    }
    if (sor1_r8(PLAYING) == 0u) clear(track, ON);
    else set(track, ENDED);
}

/* @inside $073400
 * Command $F4: 0 and five bytes set the vibrato and start it, the others change it. No
 * sequence has 4 (the speed) or 6 (the steps in one direction). */
static uint32_t vibrato_command(uint32_t track, uint32_t at) {
    const uint32_t v = track + VIBRATO;
    const uint8_t what = rom8(at);
    const uint8_t a = rom8(at + 1u);
    switch (what) {
    case 0u:
        set(track, VIBRATES);
        sor1_w8(v, a);
        sor1_w8(v + 1u, rom8(at + 2u));
        sor1_w8(v + 3u, rom8(at + 3u));
        sor1_w8(v + 2u, rom8(at + 4u));
        sor1_w8(v + 4u, rom8(at + 5u));
        vibrato_start(track);
        return at + 6u;
    case 1u: clear(track, VIBRATES); return at + 1u;
    case 2u: set(track, VIBRATES); return at + 1u;
    case 3u:
        sor1_w8(v, a);
        sor1_w8(track + VIB_WAIT, a);
        return at + 2u;
    case 5u:
        sor1_w8(v + 3u, a);
        sor1_w8(v + 2u, rom8(at + 2u));
        sor1_w16(track + VIB_STEP, sor1_r16(v + 2u));
        return at + 3u;
    default: sor1_outside_slice(0x07340Au + 4u * (what - 1u)); return at + 1u;
    }
}

static void volume_set(uint32_t track, uint8_t volume) {
    sor1_w8(track + VOLUME, volume);
    sor1_w8(track + LEVEL, rom8(LEVELS + (uint32_t)(int8_t)volume));
    fm_level(track);
}

/* @routine $0732EA
 * The command `op` whose operands are at `at`; returns where the sequence goes on. */
static uint32_t command(uint32_t track, uint8_t op, uint32_t at) {
    const bool on_psg = (sor1_r8(track + CHANNEL) & 0x80u) != 0u;
    const uint8_t a = rom8(at);
    switch (op) {
    case 0xF2u: { /* the detune: a word, low byte first, and whether to add it */
        sor1_w8(track + DETUNE_NEW + 1u, a);
        sor1_w8(track + DETUNE_NEW, rom8(at + 1u));
        sor1_w8(track + DETUNE_ADD, rom8(at + 2u));
        const uint16_t old = sor1_r8(track + DETUNE_ADD) != 0u ? sor1_r16(track + DETUNE) : 0u;
        sor1_w16(track + DETUNE, (uint16_t)(old + sor1_r16(track + DETUNE_NEW)));
        return at + 3u;
    }
    case 0xF3u: sor1_w8(track + CUT, a); return at + 1u;
    case 0xF4u: return vibrato_command(track, at);
    case 0xF5u: /* a loop's start: its count is where the offset points */
        (void)count_down(track + STACK);
        sor1_w8(track + sor1_r8(track + STACK), rom8(at + offset_at(at)));
        return at + 2u;
    case 0xF6u: /* a loop's end */
        if (count_down(track + sor1_r8(track + STACK)) != 0u) {
            return at + 2u - (uint32_t)(int32_t)(int16_t)offset_at(at + 2u);
        }
        sor1_w8(track + STACK, sor1_r8(track + STACK) + 1u);
        return at + 4u;
    case 0xFDu: set(track, TIED); return at;
    case 0xFEu: /* out of a loop in its last round */
        if (sor1_r8(track + sor1_r8(track + STACK)) != 1u) return at + 2u;
        sor1_w8(track + STACK, sor1_r8(track + STACK) + 1u);
        clear(track, TIED);
        return at + 4u + offset_at(at);
    case 0xFFu: /* a jump */
        if (!on_psg) clear(track, VIBRATES | TIED);
        sor1_w8(track + PAN, 0xC0u);
        return at + 1u + (uint32_t)(int32_t)(int16_t)rom16(at);
    default: break;
    }
    if (on_psg) {
        switch (op) {
        case 0xF0u: sor1_w8(track + VOLUME, a); return at + 1u;
        case 0xF1u: sor1_w8(track + LEVEL, (uint8_t)(((0u - a) & 0x0Fu) + sor1_r8(track + TRANSPOSE))); return at + 1u;
        case 0xF7u: /* the third channel's pitch drives the noise */
            set(track, SPECIAL);
            sor1_w8(track + CHANNEL, 0xC0u);
            psg(0xDFu);
            psg(0xE7u);
            psg(0xC0u);
            psg(0x00u);
            return at + 1u;
        case 0xF8u: return at + 1u;
        case 0xFAu: sor1_w8(track + VOICE, a); return at + 1u;
        case 0xFBu: sor1_w8(track + LEVEL, (uint8_t)(sor1_r8(track + LEVEL) - a)); return at + 1u;
        default: sor1_outside_slice(COMMANDS_PSG + 4u * (op - 0xF0u)); return at;
        }
    }
    const bool samples = (sor1_r8(SAMPLES) & 0x80u) != 0u;
    switch (op) {
    case 0xF0u: /* a voice, or a sample */
        if (samples) {
            sor1_w8(track + PITCH, a | 0x80u);
            return at + 1u;
        }
        sor1_w8(track + VOICE, a);
        if (is(track, TAKEN)) return at + 1u;
        sor1_w16(track + OPERATOR, 0u);
        if (sor1_r8(track + CHANNEL) == 2u && !is(track, SPECIAL)) ym_part1(0x27u, 0u);
        fm_voice(track, sor1_r32(sor1_r8(PLAYING) == 0u ? MUSIC_VOICES : EFFECT_VOICES));
        return at + 1u;
    case 0xF1u: /* the volume; not during a fade */
        if (sor1_r8(FADE) == 0u && !samples) volume_set(track, a);
        return at + 1u;
    case 0xF7u: { /* channel 3's operators at their own offsets */
        const uint32_t offsets = sor1_r8(PLAYING) == 0u ? OFFSETS_MUSIC : OFFSETS_EFFECT;
        for (uint32_t k = 0u; k < 4u; k++) sor1_w8(offsets + k, rom8(at + k));
        if (sor1_r32(offsets) != 0u && !is(track, TAKEN)) {
            set(track, SPECIAL);
            ym_part1(0x27u, 0x40u);
        }
        return at + 4u;
    }
    case 0xF8u: { /* the panning */
        const uint8_t pan = rom8(PANS + a) | (sor1_r8(track + PAN) & 0x3Fu);
        sor1_w8(track + PAN, pan);
        ym_track(track, 0xB4u, pan);
        return at + 1u;
    }
    case 0xF9u: sor1_w8(PAUSED, sor1_r8(PAUSED) == 0u ? 1u : 0x80u); return at;
    case 0xFAu: /* an operator's register, written again after each voice */
        sor1_w8(track + OPERATOR, a);
        sor1_w8(track + OPERATOR + 1u, rom8(at + 1u));
        operator_write(track, a, rom8(at + 1u));
        return at + 2u;
    case 0xFBu: /* the volume changed; not during a fade */
        if (sor1_r8(FADE) == 0u && !samples) volume_set(track, (uint8_t)(a + sor1_r8(track + VOLUME)));
        return at + 1u;
    case 0xFCu: { /* the LFO, and how much of it the channel takes */
        ym_part1(0x22u, a | 8u);
        const uint8_t pan = (uint8_t)(rom8(at + 1u) | rom8(at + 2u) << 4) | (sor1_r8(track + PAN) & 0xC0u);
        sor1_w8(track + PAN, pan);
        ym_track(track, 0xB4u, pan);
        return at + 3u;
    }
    default: sor1_outside_slice(COMMANDS_FM + 4u * (op - 0xF0u)); return at;
    }
}

/* Commands up to the next note or rest: its byte, with the frames kept; `at` goes past it. */
static uint8_t next_note(uint32_t track, uint32_t *at) {
    uint8_t b;
    while ((b = rom8((*at)++)) >= 0xF0u) *at = command(track, b, *at);
    return b;
}

/* @inside $072BFE
 * @inside $0738BC
 * Whether a note is at the frame that ends it early. */
static bool note_cut(uint32_t track, uint32_t at) {
    return rom8(at) != 0xFDu && sor1_r8(track + LEFT) == sor1_r8(track + CUT);
}

/* @routine $073762
 * An effect gives its channel back to the music. */
static void effect_end(uint32_t track) {
    clear(track, ENDED | ON);
    sor1_w8(PRIORITY, 0u);
    sor1_w8(PRIORITY_2, 0u);
    sor1_w8(PLAYING, 0u);
    const uint32_t music = sor1_r8(track + CHANNEL) == 2u ? MUSIC_FM3 : MUSIC_FM4;
    clear(music, TAKEN);
    set(music, RESTS);
    fm_voice(music, sor1_r32(MUSIC_VOICES));
    if (sor1_r8(music + CHANNEL) == 2u) ym_part1(0x27u, is(music, SPECIAL) ? 0x40u : 0u);
}

/* @routine $072B5E
 * The next note; false at the track's end. */
static bool fm_next(uint32_t track, uint32_t at) {
    const uint8_t b = next_note(track, &at);
    key_off(track);
    sor1_w8(track + LEFT, b & 0x7Fu);
    if (b == 0u) {
        track_end(track);
        return false;
    }
    if (b >= 0x80u) {
        set(track, RESTS);
        note_start(track, at);
        return true;
    }
    const uint8_t note = rom8(at++);
    const uint16_t pitch = rom16(FM_PITCHES + 2u * (note & 0x0Fu)) | (uint16_t)((note & 0x70u) << 7);
    sor1_w32(track + SEQUENCE, at);
    if (is(track, TIED) && pitch == sor1_r16(track + PITCH)) return true;
    sor1_w16(track + PITCH, pitch);
    vibrato_start(track);
    fm_pitch(track, vibrato_tied(track));
    return true;
}

/* @routine $072B08
 * One frame of an FM track. */
static void fm_frame(uint32_t track) {
    const uint32_t at = sor1_r32(track + SEQUENCE);
    if (is(track, ENDED)) {
        effect_end(track);
        return;
    }
    if (count_down(track + LEFT) == 0u) {
        clear(track, rom8(at) != 0xFDu && !is(track, TIED) ? RESTS | TIED : TIED);
        sor1_w8(SAMPLES, 0u);
        if (fm_next(track, at)) key_on(track);
    } else if (is(track, RESTS)) {
        clear(track, TIED);
        key_off(track);
    } else if (note_cut(track, at)) {
        key_off(track);
    } else if (vibrato_step(track)) {
        fm_pitch(track, sor1_r16(track + VIB_ADD));
    }
}

/* @routine $072A4E
 * One frame of the sample track; false at its end. A rest asks for sample $85, which is
 * empty, and nothing is asked for while an effect's sample plays. */
static bool samples_frame(uint32_t track) {
    uint32_t at = sor1_r32(track + SEQUENCE);
    bool rests = true;
    if (count_down(track + LEFT) != 0u) {
        if (sor1_r8(track + LEFT) != sor1_r8(track + CUT)) return true;
    } else {
        sor1_w8(SAMPLES, 0x80u);
        if (s_io.z80_r8(s_io.ctx, Z80_EFFECT) != 0u) set(track, TAKEN);
        if (is(track, RESTS)) {
            sor1_w8(track + PITCH, sor1_r8(track + PITCH + 1u));
            clear(track, RESTS);
        }
        const uint8_t b = next_note(track, &at);
        sor1_w8(track + LEFT, b & 0x7Fu);
        if (b == 0u) {
            track_end(track);
            return false;
        }
        rests = b >= 0x80u;
        if (!rests) at++; /* the pitch, not used */
    }
    if (rests) {
        sor1_w8(track + PITCH + 1u, sor1_r8(track + PITCH));
        sor1_w8(track + PITCH, NO_SAMPLE);
        set(track, RESTS);
    }
    if (s_io.z80_r8(s_io.ctx, Z80_EFFECT) == 0u) {
        s_io.z80_w8(s_io.ctx, Z80_SAMPLE, sor1_r8(track + PITCH));
        clear(track, TAKEN);
    }
    note_start(track, at);
    return true;
}

/* @routine $0738D8
 * The next PSG note; false at the track's end. */
static bool psg_next(uint32_t track) {
    uint32_t at = sor1_r32(track + SEQUENCE);
    clear(track, RESTS | SILENT);
    const uint8_t b = next_note(track, &at);
    sor1_w8(track + LEFT, b & 0x7Fu);
    if (b == 0u) {
        track_end(track);
        return false;
    }
    if (b >= 0x80u) {
        set(track, RESTS);
        psg_cut(track);
        note_start(track, at);
        return true;
    }
    const uint8_t note = rom8(at++);
    sor1_w8(track + PAN, note);
    const uint16_t pitch = rom16(PSG_PITCHES + 2u * ((note >> 4) * 12u + (note & 0x0Fu)));
    sor1_w8(track + ENVELOPE, 0u);
    if (is(track, TIED) && pitch == sor1_r16(track + PITCH)) {
        sor1_w32(track + SEQUENCE, at);
        return true;
    }
    sor1_w16(track + PITCH, pitch);
    note_start(track, at);
    if (!is(track, SPECIAL | RESTS)) psg_pitch(track, vibrato_tied(track));
    return true;
}

/* @routine $07388C
 * One frame of a PSG track. */
static void psg_frame(uint32_t track) {
    if (count_down(track + LEFT) == 0u) {
        clear(track, TIED);
        if (psg_next(track)) psg_level(track);
        return;
    }
    if (is(track, RESTS)) return;
    if (note_cut(track, sor1_r32(track + SEQUENCE))) {
        psg_cut(track);
        return;
    }
    if (!is(track, SILENT)) psg_level(track);
    if (vibrato_step(track)) psg_pitch(track, sor1_r16(track + VIB_ADD));
}

/* --- the requests --- */

/* @routine $072F8A
 * Stop everything and clear the driver's memory.
 * @inside $072F82
 * Channel 3's special mode off: register $27 alone, here and where a song or an effect starts. */
static void stop_all(void) {
    ym_part1(0x2Bu, 0x80u);
    ym_part1(0x27u, 0u);
    for (uint8_t reg = 0xB4u; reg < 0xB7u; reg++) {
        ym_part1(reg, 0xC0u);
        ym_part2(reg, 0xC0u);
    }
    for (uint32_t a = PRIORITY; a < HEADER_END; a += 4u) sor1_w32(a, 0u);
    fm_cut_all();
    psg_cut_all();
}

/* What every track starts with: heard on both sides, its first note in the next frame. */
static void track_start(uint32_t track, uint32_t head, uint32_t sequence, uint8_t transpose) {
    sor1_w32(track, head);
    sor1_w32(track + SEQUENCE, sequence);
    sor1_w8(track + TRANSPOSE, transpose);
    sor1_w8(track + LEFT, 1u);
    sor1_w8(track + STACK, TRACK);
}

/* @inside $072EA0 */
static void song_start(uint32_t song) {
    static const uint8_t CHANNELS[6] = { 0u, 1u, 2u, 4u, 5u, 6u };
    stop_all();
    sor1_w32(MUSIC_VOICES, song + rom16(song));
    uint32_t track = MUSIC_FM, at = song + 4u;
    for (uint32_t n = 0u; n < rom8(song + 2u); n++, track += TRACK, at += 3u) {
        const int16_t to = (int16_t)(uint16_t)(rom8(at) << 8 | rom8(at + 1u));
        track_start(track, 0x80000100u | (uint32_t)CHANNELS[n] << 16, song + (uint32_t)(int32_t)to, rom8(at + 2u));
        sor1_w8(track + PAN, 0xC0u);
    }
    for (uint32_t n = 0u; n < rom8(song + 3u); n++, track += TRACK, at += 4u) {
        track_start(track, 0x80C00100u - (n << 21), song + rom16(at), rom8(at + 2u));
        sor1_w8(track + VOICE, rom8(at + 3u));
    }
}

/* @inside $072DCE
 * An effect's one track takes its channel from the music. */
static void effect_start(uint32_t effect) {
    const uint8_t channel = rom8(effect + 3u);
    const uint32_t music = channel == 2u ? MUSIC_FM3 : MUSIC_FM4;
    const uint32_t track = channel == 2u ? EFFECT_FM3 : EFFECT_FM4;
    ym_part1(0x27u, 0u);
    sor1_w32(EFFECT_VOICES, effect + (uint32_t)(int32_t)(int16_t)rom16(effect));
    set(music, TAKEN);
    for (uint32_t a = track; a < track + TRACK; a += 4u) sor1_w32(a, 0u);
    track_start(track, 0x80000100u | (uint32_t)channel << 16,
                effect + (uint32_t)(int32_t)(int16_t)rom16(effect + 4u), rom8(effect + 2u));
    sor1_w8(track + PAN, 0xC0u);
    fm_cut(music);
}

/* @routine $072D08
 * Take the queue's request of the highest priority, the last of equals, unless it is below
 * the effect's that plays, and start it. */
static void request_take(void) {
    uint16_t index = 0u;
    for (uint32_t slot = QUEUE; slot < QUEUE + 3u; slot++) {
        const uint8_t request = sor1_r8(slot);
        sor1_w8(slot, 0u);
        if (request < 0x80u) continue;
        index = (uint16_t)((index & 0xFF00u) | request);
        index = (uint16_t)(index - 0x81u); /* below 0 for $80, and for all that follow it */
        if (index >= 0x8000u) continue;
        const uint8_t priority = rom8(PRIORITIES + index);
        if (priority < sor1_r8(PRIORITY)) continue;
        sor1_w8(PRIORITY, priority);
        sor1_w8(REQUEST, request);
    }
    if (sor1_r8(PRIORITY) >= 0x80u) sor1_w8(PRIORITY, 0u);

    const uint8_t request = sor1_r8(REQUEST);
    if (request == 0xE0u) { /* the fade: the samples and the PSG stop at once */
        sor1_w8(FADE, FADE_STEPS);
        sor1_w8(FADE_WAIT, FADE_FRAMES);
        for (uint32_t track = MUSIC_SAMPLES; track < MUSIC_PSG + 3u * TRACK; track += TRACK) sor1_w8(track, 0u);
        psg_cut_all();
        return;
    }
    if (request == 0xE1u) {
        stop_all();
        return;
    }
    if (request < 0x80u || request >= 0xE4u) {
        stop_all();
    } else if (request >= 0xE0u) {
        sor1_outside_slice(0x072D90u + 4u * (request - 0xE0u));
    } else if (request >= 0xD0u) { /* an effect's sample, $86 up */
        s_io.z80_w8(s_io.ctx, Z80_SAMPLE, (uint8_t)(request - 0x4Au));
        sor1_w8(PRIORITY, 0u);
    } else if (request >= 0xA0u) {
        effect_start(sor1_be32(rom(EFFECTS + 4u * (request - 0xA0u), 4u)));
    } else if (request > 0x80u) {
        song_start(sor1_be32(rom(SONGS + 4u * (request - 0x81u), 4u)));
    }
    sor1_w8(REQUEST, 0x80u);
}

/* @routine $073066
 * The fade: the FM tracks one level (0.75 dB) lower every five frames, then a stop. */
static void fade_step(void) {
    if (sor1_r8(FADE) == 0u) return;
    if (sor1_r8(FADE_WAIT) != 0u) {
        (void)count_down(FADE_WAIT);
        return;
    }
    if (count_down(FADE) == 0u) {
        stop_all();
        return;
    }
    sor1_w8(FADE_WAIT, FADE_FRAMES);
    for (uint32_t n = 0u; n < 5u; n++) {
        const uint32_t track = MUSIC_FM + n * TRACK;
        sor1_w8(track + LEVEL, sor1_r8(track + LEVEL) + 1u);
        fm_level(track);
    }
}

/* @routine $072914
 * One frame. While paused only the effects run, and the frame that ends the pause does
 * nothing else. A sample track's end ends the frame: neither the PSG nor the effects run. */
void sor1_snd_frame(void) {
    s_rom = sor1_data(ROM, ROM_END - ROM);
    const uint8_t paused = sor1_r8(PAUSED);
    if (paused >= 0x80u) {
        sor1_w8(PAUSED, 0u);
        return;
    }
    if (paused != 0u) {
        keys_off();
        psg_cut_all();
    }
    if (sor1_r8(FADE) == 0u) request_take();
    fade_step();
    if (sor1_r8(PAUSED) == 0u) {
        sor1_w8(PLAYING, 0u);
        for (uint32_t track = MUSIC_FM; track < MUSIC_SAMPLES; track += TRACK) {
            if (is(track, ON)) fm_frame(track);
        }
        if (is(MUSIC_SAMPLES, ON) && !samples_frame(MUSIC_SAMPLES)) return;
        for (uint32_t track = MUSIC_PSG; track < MUSIC_PSG + 3u * TRACK; track += TRACK) {
            if (is(track, ON)) psg_frame(track);
        }
    }
    sor1_w8(PLAYING, 0x80u);
    if (is(EFFECT_FM3, ON)) fm_frame(EFFECT_FM3);
    if (is(EFFECT_FM4, ON)) fm_frame(EFFECT_FM4);
    sor1_w8(PLAYING, 1u);
}
