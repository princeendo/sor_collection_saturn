#ifndef MDRT_MD_DAC_H
#define MDRT_MD_DAC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * High-level model of the Streets of Rage Z80 DAC sample driver (EXP-0020,
 * EXP-0021, EXP-0054). The 68000 posts `$81 + index` at Z80 RAM `$1FFF`;
 * the model produces the same DAC values the Z80 program writes, at the
 * driver's nominal times in master clocks, without running a Z80.
 *
 * The first and second games carry forms of one driver. Requests below
 * `$86` read a table in Z80 RAM (`$019B` in the first game, `$01BF` in the
 * second; the model finds it in the driver's code). `$86`-`$89` read the
 * same table with the ROM window mapped, and `$8A` up read a table at
 * `($1FF8)` in the 32 KiB ROM window at `($1FFA)`, whose pointers are
 * relative to `($1FF8)`. The second game's driver steps the window on by
 * 32 KiB for each bank's sample count in a list at `$0010`.
 */
enum { MD_DAC_ZRAM_SIZE = 0x2000, MD_DAC_WINDOW = 0x8000, MD_DAC_BANK_SIZE = 0x8000 };

/* md_dac_play_t.bank of a sample in Z80 RAM. */
#define MD_DAC_LOCAL UINT32_C(0xFFFFFFFF)

typedef struct {
    uint8_t value;
    uint8_t request; /* nonzero on the first write of a play: the request byte */
    int64_t mclk;    /* master clocks since power-on */
} md_dac_write_t;

/* Where a request's sample is (md_dac_lookup). */
typedef struct {
    /*
     * The bytes at Z80 address `base`: Z80 RAM (base 0) or the 32 KiB bank
     * of ROM in the window (base $8000).
     */
    const uint8_t *data;
    uint16_t base;
    /* 68000 address of that bank, or MD_DAC_LOCAL. */
    uint32_t bank;
    uint16_t ptr;   /* Z80 address of the sample: its delta table, then data */
    uint16_t len;   /* bytes, delta table included */
    uint8_t delay;
    /* The driver set YM register $B6 (channel 6 panning) to $C0 first. */
    bool pan;
} md_dac_play_t;

/* A play's position: the next write's value and time. */
typedef struct {
    bool active;
    uint8_t delay;
    uint8_t table[16];
    const uint8_t *data;
    uint16_t base;
    uint32_t pos;   /* Z80 addresses; a banked sample may end at $10000 */
    uint32_t end;
    bool low_next;
    uint16_t repeat_left;
    uint8_t repeat_low;
    uint8_t value;
    uint8_t last_delta;
    uint8_t prev_path;
    bool first;
    uint8_t request;
    int64_t next_mclk;
    int64_t last_mclk; /* the last write taken */
    uint8_t pending_value;
    uint8_t pending_path;
    bool has_pending;
    /*
     * Count the Z80's waits for the 68000 bus when it reads a sample from
     * the ROM window (EXP-0061); md_dac_run's writes leave them out.
     */
    bool window_waits;
} md_dac_cursor_t;

/* Z80 RAM byte the driver keeps nonzero while a sample from index 5 plays. */
enum { MD_DAC_FLAG = 0x1FF6 };

/*
 * A request md_dac_run has not reached yet (EXP-0061): the play it starts
 * after the writes due before `at`.
 */
typedef struct {
    int64_t at;
    md_dac_play_t play;
    uint8_t request;
    bool plays;
} md_dac_queued_t;

enum { MD_DAC_QUEUE = 8 };

/*
 * A sample from the cartridge (whose bytes do not change) as the $1FF6
 * timeline walks it at delay 0: its writes and the time from the first to
 * the last, and checkpoints for finding the write in progress (md_dac.c).
 */
enum { MD_DAC_SPANS = 32, MD_DAC_CHECKS = 32 };

typedef struct {
    uint32_t mclk;  /* the last write taken, after the first */
    uint32_t taken; /* writes taken; its path in the top 3 bits */
} md_dac_check_t;

typedef struct {
    const uint8_t *at; /* its delta table; NULL for an empty slot */
    uint16_t len;
    uint16_t stride; /* data bytes from one checkpoint to the next */
    uint8_t checks;
    uint32_t writes;
    int64_t last;
    md_dac_check_t check[MD_DAC_CHECKS];
} md_dac_span_t;

typedef struct {
    md_dac_cursor_t out; /* the writes md_dac_run emits */
    md_dac_queued_t queue[MD_DAC_QUEUE];
    uint8_t queued;
    uint64_t writes;
    uint32_t requests;
    uint32_t unsupported;
    /*
     * The driver's $1FF6 byte (EXP-0061) on a timeline of its own, so that
     * it does not depend on whether or when md_dac_run is called: `flag`
     * holds the byte as of the last md_dac_flag or md_dac_request, and
     * `flag_next` is a write of the driver still to come at `flag_at` (the
     * request's pick-up or the end of a sample). `voice` follows only the
     * plays that set the byte, to find where they end.
     */
    bool flag_live; /* a request reached the driver since its reset */
    bool held;      /* the 68000 holds the Z80 bus: the Z80 waits from held_at */
    int64_t held_at;
    bool flag_pending;
    uint8_t flag;
    uint8_t flag_next;
    int64_t flag_at;
    md_dac_cursor_t voice;
    /*
     * `voice_first` is the play's first write, moved on by the bus holds.
     * A play from the cartridge whose sample has a span (`voice_skip`) has
     * its last write's time in `voice_last`: the timeline then ends it in
     * one step, and walks `voice` only when a request needs the write in
     * progress, from the nearest checkpoint in its span. Other plays from
     * the cartridge walk at every read and learn their sample's span.
     */
    bool voice_skip;
    bool voice_learn;
    uint8_t voice_span; /* its sample in `spans` */
    uint8_t span_next;  /* the slot a new span takes */
    int64_t voice_first;
    int64_t voice_last;
    md_dac_span_t spans[MD_DAC_SPANS];
    md_dac_span_t learn; /* the span a learning play is walking */
    uint32_t learn_taken;
    uint32_t learn_mark; /* where its next checkpoint is */
} md_dac_t;

void md_dac_init(md_dac_t *dac);

/*
 * The sample a request plays, as the driver finds it from Z80 RAM and the
 * cartridge ROM (`rom` may be NULL: then only Z80 RAM samples are found).
 * False for a request that stops playback: below $81, zero-length, or out
 * of reach (then `play` still says whether the driver set the panning).
 */
bool md_dac_lookup(const uint8_t zram[MD_DAC_ZRAM_SIZE], const uint8_t *rom, uint32_t rom_size,
                   uint8_t request, md_dac_play_t *play);

/* A 68000 write of `request` to `$1FFF` at master clock `now`. */
#ifdef MDRT_TRACE_HOOK
/* Census hook (M2.1a), NULL when unused: a request plays `len` sample bytes
 * from cartridge address `addr` through the bank window. */
extern void (*mdrt_trace_dac)(uint32_t addr, uint32_t len);
#endif
void md_dac_request(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], const uint8_t *rom,
                    uint32_t rom_size, uint8_t request, int64_t now);

/*
 * Emit DAC writes due before `until` into out (at most cap); returns the
 * count. The sample's bytes are read from where md_dac_request found them.
 * A request cuts the play in progress after the writes due before it, and
 * its own play starts after the write in progress (EXP-0061). Requests
 * wait in a queue for md_dac_run; when more than MD_DAC_QUEUE wait (a
 * caller that never runs the model), the oldest takes effect at once.
 */
size_t md_dac_run(md_dac_t *dac, int64_t until, md_dac_write_t *out, size_t cap);

/*
 * The driver's $1FF6 byte at master clock `now` (EXP-0061): at a request's
 * pick-up it writes 0, then the sample index (request - $81) when that is 5
 * or more; it writes 0 again when the sample ends, but not when a stop
 * request ($80) or a zero-length entry ends it. Valid once `flag_live` is
 * set; `now` must not go back in time.
 */
uint8_t md_dac_flag(md_dac_t *dac, int64_t now);

/* The Z80 was reset: the driver restarts and $1FF6 is Z80 RAM again. */
void md_dac_flag_reset(md_dac_t *dac);

/*
 * The 68000 takes (held) or releases the Z80 bus at master clock `now`.
 * The Z80 waits while the bus is held, so the $1FF6 timeline stops: reads
 * and requests meanwhile happen at the time the bus was taken, and the
 * timeline's later events move on by the time it was held. md_dac_run's
 * writes keep their nominal times.
 */
void md_dac_bus(md_dac_t *dac, bool held, int64_t now);

/*
 * md_dac_bus's work when it needs no call (EXP-0075): a release, or a
 * take while nothing on the $1FF6 timeline is due by `now` (no flag
 * change pending at or before it, and no voice to walk or end). Returns
 * true when done; false (nothing changed) when md_dac_bus must run.
 */
static inline bool md_dac_bus_quick(md_dac_t *dac, bool held, int64_t now) {
    if (held == dac->held) {
        return true;
    }
    if (held) {
        if ((dac->flag_pending && dac->flag_at <= now) ||
            (dac->voice.active && (!dac->voice_skip || dac->voice_last < now))) {
            return false;
        }
        dac->held_at = now;
        dac->held = true;
        return true;
    }
    /* Everything still to come waits as long as the bus was held. */
    const int64_t wait = now - dac->held_at;
    dac->held = false;
    if (wait > 0) {
        if (dac->flag_pending) {
            dac->flag_at += wait;
        }
        if (dac->voice.active) {
            dac->voice.next_mclk += wait;
            dac->voice_first += wait;
            dac->voice_last += wait;
        }
    }
    return true;
}

#endif /* MDRT_MD_DAC_H */
