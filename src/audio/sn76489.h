#ifndef MDRT_SN76489_H
#define MDRT_SN76489_H

#include <stdint.h>

/*
 * Sega SN76489-compatible PSG (EXP-0028): three square-wave tones and one
 * noise channel with 2 dB attenuation steps, as on the Mega Drive. The chip
 * clock (3,579,545 Hz on NTSC) is divided by 16; sn76489_render steps it to
 * an output rate in 16.16 fixed point.
 */
typedef struct {
    uint16_t period[4];   /* tone periods (10-bit); [3] is the noise control */
    uint16_t counter[4];
    uint8_t atten[4];     /* 0 loudest .. 15 off */
    uint8_t output[4];    /* current polarity of each channel */
    uint16_t lfsr;
    uint8_t latch;        /* channel * 2 + (1 for volume) of the last latch byte */
    uint32_t step;        /* chip ticks (clock / 16) per output sample, 16.16 */
    uint32_t phase;       /* fractional ticks carried between samples */
} sn76489_t;

void sn76489_init(sn76489_t *psg, uint32_t clock, uint32_t rate);
void sn76489_write(sn76489_t *psg, uint8_t value);
/* Add `count` mono samples to `out` (summing into what is there). */
void sn76489_render(sn76489_t *psg, int32_t *out, uint32_t count);

#endif /* MDRT_SN76489_H */
