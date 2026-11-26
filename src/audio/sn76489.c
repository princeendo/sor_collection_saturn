#include "sn76489.h"

/* 2 dB steps from full scale per channel (one quarter of 16 bits each). */
static const uint16_t k_volume[16] = {
    8191, 6506, 5168, 4105, 3261, 2590, 2057, 1634,
    1298, 1031, 819, 650, 516, 410, 326, 0,
};

void sn76489_init(sn76489_t *psg, uint32_t clock, uint32_t rate) {
    for (unsigned i = 0; i < 4u; i++) {
        psg->period[i] = 0u;
        psg->counter[i] = 0u;
        psg->atten[i] = 15u;
        psg->output[i] = 0u;
    }
    psg->lfsr = 0x8000u;
    psg->latch = 0u;
    psg->step = (uint32_t)((((uint64_t)clock << 16) / 16u) / rate);
    psg->phase = 0u;
}

void sn76489_write(sn76489_t *psg, uint8_t value) {
    if ((value & 0x80u) != 0u) {
        psg->latch = (uint8_t)((value >> 4) & 7u);
        const unsigned ch = psg->latch >> 1;
        if ((psg->latch & 1u) != 0u) {
            psg->atten[ch] = value & 0x0Fu;
        } else if (ch == 3u) {
            psg->period[3] = value & 0x07u;
            psg->lfsr = 0x8000u;
        } else {
            psg->period[ch] = (uint16_t)((psg->period[ch] & 0x3F0u) | (value & 0x0Fu));
        }
        return;
    }
    const unsigned ch = psg->latch >> 1;
    if ((psg->latch & 1u) != 0u) {
        psg->atten[ch] = value & 0x0Fu;
    } else if (ch == 3u) {
        psg->period[3] = value & 0x07u;
        psg->lfsr = 0x8000u;
    } else {
        psg->period[ch] = (uint16_t)((psg->period[ch] & 0x00Fu) | ((uint16_t)(value & 0x3Fu) << 4));
    }
}

/* One tick of the divided clock. */
static void sn76489_tick(sn76489_t *psg) {
    for (unsigned ch = 0; ch < 3u; ch++) {
        if (psg->counter[ch] != 0u) {
            psg->counter[ch]--;
        }
        if (psg->counter[ch] == 0u) {
            /* Periods 0 and 1 hold the output high, as on the Sega chip. */
            const uint16_t period = psg->period[ch];
            psg->counter[ch] = period;
            psg->output[ch] = period <= 1u ? 1u : (uint8_t)(psg->output[ch] ^ 1u);
        }
    }
    if (psg->counter[3] != 0u) {
        psg->counter[3]--;
    }
    if (psg->counter[3] == 0u) {
        const unsigned rate = psg->period[3] & 3u;
        psg->counter[3] = rate == 3u ? psg->period[2] : (uint16_t)(0x10u << rate);
        if (psg->counter[3] == 0u) {
            psg->counter[3] = 1u;
        }
        /* The shift register clocks on every other flip of its input. */
        psg->output[3] ^= 0x80u;
        if ((psg->output[3] & 0x80u) != 0u) {
            const uint16_t white = (psg->period[3] & 4u) != 0u;
            const uint16_t tap = white ? (uint16_t)((psg->lfsr ^ (psg->lfsr >> 3)) & 1u)
                                       : (uint16_t)(psg->lfsr & 1u);
            psg->lfsr = (uint16_t)((psg->lfsr >> 1) | (tap << 15));
            psg->output[3] = (uint8_t)((psg->output[3] & 0x80u) | (psg->lfsr & 1u));
        }
    }
}

void sn76489_render(sn76489_t *psg, int32_t *out, uint32_t count) {
    for (uint32_t i = 0; i < count; i++) {
        psg->phase += psg->step;
        while (psg->phase >= 0x10000u) {
            psg->phase -= 0x10000u;
            sn76489_tick(psg);
        }
        int32_t sum = 0;
        for (unsigned ch = 0; ch < 4u; ch++) {
            const int32_t level = k_volume[psg->atten[ch]];
            sum += (psg->output[ch] & 1u) ? level : -level;
        }
        out[i] += sum;
    }
}
