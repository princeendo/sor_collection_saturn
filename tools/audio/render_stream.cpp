// Render a run_mdrt --sound-log (EXP-0028) to stereo PCM at a stream rate,
// for tools/pack/render_bgm_streams.py (M0.3).
//
// Usage: render_stream LOG FIRST_MCLK SAMPLES MCLK_NUM MCLK_DEN OUT.raw
//
// The YM2612 (ymfm), the project's SN76489 and the modelled DAC run from
// master clock 0 at the YM2612's own rate (clock / 144, one sample per 1,008
// master clocks), mixed as render_sound.cpp mixes them. Output sample k is
// taken at master clock FIRST_MCLK + k * MCLK_NUM / MCLK_DEN by a windowed
// sinc low-pass interpolator, as big-endian int16 left/right pairs. The
// caller picks MCLK_NUM / MCLK_DEN so that a loop's period is a whole number
// of output samples.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "ymfm_opn.h"

extern "C" {
#include "sn76489.h"
}

namespace {

constexpr int64_t kSampleMclk = 7 * 144;
constexpr uint32_t kYmClock = 53693175 / 7;
constexpr uint32_t kPsgClock = 53693175 / 15;
constexpr int kTaps = 32;        // per side: 64-tap kernel
constexpr int kPhases = 512;

struct Event {
    int64_t mclk;
    uint8_t port;
    uint8_t value;
};

class Interface : public ymfm::ymfm_interface {};

}  // namespace

int main(int argc, char **argv) {
    if (argc != 7) {
        std::fprintf(stderr, "Usage: %s LOG FIRST_MCLK SAMPLES MCLK_NUM MCLK_DEN OUT.raw\n", argv[0]);
        return 2;
    }
    std::FILE *in = std::fopen(argv[1], "r");
    if (in == nullptr) {
        std::perror(argv[1]);
        return 1;
    }
    std::vector<Event> events;
    long long mclk;
    unsigned port, value;
    while (std::fscanf(in, "%lld %u %x", &mclk, &port, &value) == 3) {
        events.push_back({mclk, static_cast<uint8_t>(port), static_cast<uint8_t>(value)});
    }
    std::fclose(in);
    const int64_t first = std::atoll(argv[2]);
    const int64_t samples = std::atoll(argv[3]);
    const double num = std::atof(argv[4]), den = std::atof(argv[5]);
    const double step = num / den / kSampleMclk;  // YM samples per output sample
    // Low-pass at 0.45 of the output rate (both rates in YM samples).
    const double cutoff = 0.9 * 0.5 / step;
    std::vector<float> kernel((kTaps * 2) * (kPhases + 1));
    for (int p = 0; p <= kPhases; p++) {
        double sum = 0;
        for (int t = 0; t < 2 * kTaps; t++) {
            const double x = (t - kTaps + 1) - static_cast<double>(p) / kPhases;
            const double w = 0.42 + 0.5 * std::cos(M_PI * x / kTaps) + 0.08 * std::cos(2 * M_PI * x / kTaps);
            const double s = x == 0 ? 2 * cutoff : std::sin(2 * M_PI * cutoff * x) / (M_PI * x);
            kernel[p * 2 * kTaps + t] = static_cast<float>(s * (std::abs(x) < kTaps ? w : 0));
            sum += kernel[p * 2 * kTaps + t];
        }
        for (int t = 0; t < 2 * kTaps; t++) kernel[p * 2 * kTaps + t] = static_cast<float>(kernel[p * 2 * kTaps + t] / sum);
    }

    Interface intf;
    ymfm::ym2612 ym(intf);
    ym.reset();
    const uint32_t rate = ym.sample_rate(kYmClock);
    sn76489_t psg;
    sn76489_init(&psg, kPsgClock, rate);

    // YM-rate samples: index i is at master clock i * 1008.
    std::vector<int16_t> ym_l, ym_r;
    size_t next = 0;
    int last_addr_port = 0;
    uint8_t last_addr = 0;
    auto generate_to = [&](int64_t index) {
        while (static_cast<int64_t>(ym_l.size()) <= index) {
            const int64_t t = static_cast<int64_t>(ym_l.size()) * kSampleMclk;
            while (next < events.size() && events[next].mclk <= t) {
                const Event &e = events[next++];
                if (e.port < 4) {
                    ym.write(e.port, e.value);
                    if ((e.port & 1) == 0) {
                        last_addr_port = e.port;
                        last_addr = e.value;
                    }
                } else if (e.port == 4) {
                    sn76489_write(&psg, e.value);
                } else if (e.port == 5) {
                    ym.write(0, 0x2A);
                    ym.write(1, e.value);
                    ym.write(last_addr_port, last_addr);
                }
            }
            ymfm::ym2612::output_data out;
            ym.generate(&out);
            int32_t psg_out = 0;
            sn76489_render(&psg, &psg_out, 1);
            for (int ch = 0; ch < 2; ch++) {
                int32_t mix = out.data[ch] + psg_out / 4;
                mix = mix > 32767 ? 32767 : mix < -32768 ? -32768 : mix;
                (ch == 0 ? ym_l : ym_r).push_back(static_cast<int16_t>(mix));
            }
        }
    };

    std::FILE *outf = std::fopen(argv[6], "wb");
    if (outf == nullptr) {
        std::perror(argv[6]);
        return 1;
    }
    int32_t peak = 0;
    unsigned clipped = 0;
    for (int64_t k = 0; k < samples; k++) {
        // Exact position in YM samples: (first + k * num / den) / 1008.
        const double pos = (static_cast<double>(first) + static_cast<double>(k) * num / den) / kSampleMclk;
        const int64_t base = static_cast<int64_t>(std::floor(pos));
        const double frac = pos - static_cast<double>(base);
        const double pf = frac * kPhases;
        const int p0 = static_cast<int>(pf);
        const float a = static_cast<float>(pf - p0);
        generate_to(base + kTaps);
        double acc[2] = {0, 0};
        for (int t = 0; t < 2 * kTaps; t++) {
            const int64_t i = base - kTaps + 1 + t;
            if (i < 0) continue;
            const float kv = kernel[p0 * 2 * kTaps + t] * (1 - a) + kernel[(p0 + 1) * 2 * kTaps + t] * a;
            acc[0] += kv * ym_l[static_cast<size_t>(i)];
            acc[1] += kv * ym_r[static_cast<size_t>(i)];
        }
        uint8_t pair[4];
        for (int ch = 0; ch < 2; ch++) {
            long v = std::lround(acc[ch]);
            if (v > 32767 || v < -32768) clipped++;
            v = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
            if (std::labs(v) > peak) peak = static_cast<int32_t>(std::labs(v));
            pair[2 * ch] = static_cast<uint8_t>((v >> 8) & 0xFF);
            pair[2 * ch + 1] = static_cast<uint8_t>(v & 0xFF);
        }
        std::fwrite(pair, 1, 4, outf);
    }
    std::fclose(outf);
    std::printf("samples %lld\npeak %d\nclipped %u\nym_rate %u\n", static_cast<long long>(samples), peak, clipped, rate);
    return 0;
}
