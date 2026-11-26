#ifndef MDRT_MD_DAC_H
#define MDRT_MD_DAC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * High-level model of the Streets of Rage (World) Z80 DAC sample driver
 * (EXP-0020, EXP-0021). The 68000 posts `$81 + index` at Z80 RAM `$1FFF`;
 * the model produces the same DAC values the Z80 program writes, at the
 * driver's nominal times in master clocks, without running a Z80.
 */
enum { MD_DAC_ZRAM_SIZE = 0x2000 };

typedef struct {
    uint8_t value;
    uint8_t request; /* nonzero on the first write of a play: the request byte */
    int64_t mclk;    /* master clocks since power-on */
} md_dac_write_t;

typedef struct {
    bool active;
    uint8_t delay;
    uint8_t table[16];
    uint16_t pos;
    uint16_t end;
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
 * The sample a request plays, from the driver's table in Z80 RAM: its delta
 * table address, length in bytes (delta table included) and delay. False
 * for a request that stops playback: unsupported or zero-length.
 */
bool md_dac_sample(const uint8_t zram[MD_DAC_ZRAM_SIZE], uint8_t request, uint16_t *ptr,
                   uint16_t *len, uint8_t *delay);

/* A 68000 write of `request` to `$1FFF` at master clock `now`. */
void md_dac_request(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], uint8_t request,
                    int64_t now);

/* Emit DAC writes due before `until` into out (at most cap); returns the count. */
size_t md_dac_run(md_dac_t *dac, const uint8_t zram[MD_DAC_ZRAM_SIZE], int64_t until,
                  md_dac_write_t *out, size_t cap);

#endif /* MDRT_MD_DAC_H */
