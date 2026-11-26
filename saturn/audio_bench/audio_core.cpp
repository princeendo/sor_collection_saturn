// Audio cost benchmark core (EXP-0028); see audio_core.h.
#include "audio_core.h"

#include "ymfm_opn.h"

extern "C" {
#include "sn76489.h"
}

namespace {

constexpr uint32_t kFrameMclk = 262u * 3420u;
constexpr uint32_t kSampleMclk = 7u * 144u;
constexpr uint32_t kYmClock = 53693175u / 7u;
constexpr uint32_t kPsgClock = 53693175u / 15u;

class Interface : public ymfm::ymfm_interface {};

struct State {
    State() : ym(intf) {}
    Interface intf;
    ymfm::ym2612 ym;
    sn76489_t psg;
    const uint8_t *records = nullptr;
    uint32_t count = 0;
    uint32_t frames = 0;
    uint32_t frame = 0;
    uint32_t fm_next = 0;   // next record the FM pass applies
    uint32_t psg_next = 0;  // next record the PSG pass applies
    uint8_t addr_port = 0;
    uint8_t addr = 0;
    uint32_t digest = 2166136261u;
};

State *g_state;
ymfm::ym2612::output_data g_fm[AUDIO_MAX_FRAME_SAMPLES];
int32_t g_psg[AUDIO_MAX_FRAME_SAMPLES];

uint32_t be32(const uint8_t *p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

uint32_t record(uint32_t i) { return be32(g_state->records + 4u * i); }

// First output sample of guest frame f (0-based) within the window.
uint32_t frame_start(uint32_t f) { return uint32_t(uint64_t(f) * kFrameMclk / kSampleMclk); }

void apply_ym(State &s, uint32_t rec) {
    const uint8_t port = uint8_t((rec >> 8) & 7u);
    const uint8_t value = uint8_t(rec);
    if (port < 4u) {
        s.ym.write(port, value);
        if ((port & 1u) == 0u) {
            s.addr_port = port;
            s.addr = value;
        }
    } else if (port == 5u) {
        // DAC sample: register $2A, keeping the 68000's address latch.
        s.ym.write(0, 0x2A);
        s.ym.write(1, value);
        s.ym.write(s.addr_port, s.addr);
    }
}

}  // namespace

extern "C" int audio_core_init(const uint8_t *window, uint32_t bytes) {
    if (bytes < 20u || window[0] != 'S' || window[1] != 'N' || window[2] != 'D' ||
        window[3] != '1') {
        return 1;
    }
    const uint32_t first = be32(window + 4);
    const uint32_t last = be32(window + 8);
    const uint32_t count = be32(window + 12) + be32(window + 16);
    if (last < first || 20u + 4u * count > bytes) {
        return 2;
    }
    static State state;
    g_state = &state;
    state.ym.reset();
    sn76489_init(&state.psg, kPsgClock, state.ym.sample_rate(kYmClock));
    state.records = window + 20;
    state.count = count;
    state.frames = last - first + 1u;
    return 0;
}

extern "C" uint32_t audio_core_frames(void) { return g_state->frames; }

extern "C" uint32_t audio_core_frame(int16_t *stereo, uint16_t (*now)(void), audio_ticks_t *ticks) {
    State &s = *g_state;
    const uint32_t start = frame_start(s.frame);
    const uint32_t end = frame_start(s.frame + 1u);
    const uint32_t n = end - start;
    s.frame++;

    // FM: register and DAC writes due at each sample, then the samples.
    const uint16_t t0 = now();
    uint32_t pos = start;
    while (pos < end) {
        while (s.fm_next < s.count) {
            const uint32_t rec = record(s.fm_next);
            if ((rec >> 12) > pos) {
                break;
            }
            apply_ym(s, rec);
            s.fm_next++;
        }
        uint32_t stop = end;
        if (s.fm_next < s.count && (record(s.fm_next) >> 12) < stop) {
            stop = record(s.fm_next) >> 12;
        }
        s.ym.generate(&g_fm[pos - start], stop - pos);
        pos = stop;
    }

    // PSG: its writes, then its samples, over the same frame.
    const uint16_t t1 = now();
    for (uint32_t i = 0; i < n; i++) {
        g_psg[i] = 0;
    }
    pos = start;
    while (pos < end) {
        while (s.psg_next < s.count) {
            const uint32_t rec = record(s.psg_next);
            if ((rec >> 12) > pos) {
                break;
            }
            if (((rec >> 8) & 7u) == 4u) {
                sn76489_write(&s.psg, uint8_t(rec));
            }
            s.psg_next++;
        }
        uint32_t stop = end;
        if (s.psg_next < s.count && (record(s.psg_next) >> 12) < stop) {
            stop = record(s.psg_next) >> 12;
        }
        sn76489_render(&s.psg, &g_psg[pos - start], stop - pos);
        pos = stop;
    }

    // Mix to 16-bit stereo.
    const uint16_t t2 = now();
    for (uint32_t i = 0; i < n; i++) {
        for (uint32_t ch = 0; ch < 2u; ch++) {
            int32_t mix = g_fm[i].data[ch] + g_psg[i] / 4;
            if (mix > 32767) mix = 32767;
            if (mix < -32768) mix = -32768;
            stereo[2u * i + ch] = int16_t(mix);
        }
    }
    const uint16_t t3 = now();
    ticks->fm = uint16_t(t1 - t0);
    ticks->psg = uint16_t(t2 - t1);
    ticks->mix = uint16_t(t3 - t2);

    uint32_t digest = s.digest;
    for (uint32_t i = 0; i < 2u * n; i++) {
        digest = (digest ^ uint16_t(stereo[i])) * 16777619u;
    }
    s.digest = digest;
    return n;
}

extern "C" uint32_t audio_core_digest(void) { return g_state->digest; }
