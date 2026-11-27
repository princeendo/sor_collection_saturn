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
    uint8_t pending_value;
    uint8_t pending_path;
    bool has_pending;
    uint64_t writes;
    uint32_t requests;
    uint32_t unsupported;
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
void md_dac_request(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], const uint8_t *rom,
                    uint32_t rom_size, uint8_t request, int64_t now);

/*
 * Emit DAC writes due before `until` into out (at most cap); returns the
 * count. The sample's bytes are read from where md_dac_request found them.
 */
size_t md_dac_run(md_dac_t *dac, int64_t until, md_dac_write_t *out, size_t cap);

#endif /* MDRT_MD_DAC_H */
