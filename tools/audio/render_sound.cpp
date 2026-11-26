// Render a run_mdrt --sound-log (EXP-0028) to a WAV file with ymfm's YM2612
// and the project's SN76489, at the YM2612's own rate (clock / 144).
//
// Usage: render_sound LOG OUT.wav [FIRST_FRAME LAST_FRAME]
// Log lines are "MCLK PORT VALUE": ports 0-3 are YM2612 ports, 4 the PSG and
// 5 a modelled DAC sample (register $2A). Frames are 262 * 3420 master clocks.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "ymfm_opn.h"

extern "C" {
#include "sn76489.h"
}

namespace {

constexpr int64_t kFrameMclk = 262 * 3420;
constexpr int64_t kSampleMclk = 7 * 144;  // one YM2612 output sample
constexpr uint32_t kYmClock = 53693175 / 7;
constexpr uint32_t kPsgClock = 53693175 / 15;

struct Event {
    int64_t mclk;
    uint8_t port;
    uint8_t value;
};

class Interface : public ymfm::ymfm_interface {};

void put16(std::FILE *f, uint16_t v) { std::fputc(v & 0xFF, f); std::fputc(v >> 8, f); }
void put32(std::FILE *f, uint32_t v) { put16(f, v & 0xFFFF); put16(f, v >> 16); }

}  // namespace

int main(int argc, char **argv) {
    if (argc != 3 && argc != 5) {
        std::fprintf(stderr, "Usage: %s LOG OUT.wav [FIRST_FRAME LAST_FRAME]\n", argv[0]);
        return 2;
    }
    std::FILE *in = std::fopen(argv[1], "r");
    if (in == nullptr) {
        std::perror(argv[1]);
        return 1;
    }
    std::vector<Event> events;
    long long mclk;
    unsigned port;
    unsigned value;
    while (std::fscanf(in, "%lld %u %x", &mclk, &port, &value) == 3) {
        events.push_back({mclk, static_cast<uint8_t>(port), static_cast<uint8_t>(value)});
    }
    std::fclose(in);
    const int64_t first = argc == 5 ? (std::atoll(argv[3]) - 1) * kFrameMclk : 0;
    const int64_t last = argc == 5 ? std::atoll(argv[4]) * kFrameMclk
                                   : (events.empty() ? 0 : events.back().mclk + kFrameMclk);

    Interface intf;
    ymfm::ym2612 ym(intf);
    ym.reset();
    const uint32_t rate = ym.sample_rate(kYmClock);
    sn76489_t psg;
    sn76489_init(&psg, kPsgClock, rate);

    // RENDER_MUTE=psg|dac leaves that source out (EXP-0028 checks).
    const char *mute = std::getenv("RENDER_MUTE");
    const bool mute_psg = mute != nullptr && std::strstr(mute, "psg") != nullptr;
    const bool mute_dac = mute != nullptr && std::strstr(mute, "dac") != nullptr;
    std::vector<int16_t> pcm;
    size_t next = 0;
    int last_addr_port = 0;
    uint8_t last_addr = 0;
    int32_t peak_fm = 0;
    for (int64_t t = 0; t < last; t += kSampleMclk) {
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
            } else if (!mute_dac) {
                // The Z80 driver writes $2A then the sample; the 68000 holds the
                // bus while it writes, so keep its address latch afterwards.
                ym.write(0, 0x2A);
                ym.write(1, e.value);
                ym.write(last_addr_port, last_addr);
            }
        }
        ymfm::ym2612::output_data out;
        ym.generate(&out);
        int32_t psg_out = 0;
        sn76489_render(&psg, &psg_out, 1);
        if (t < first) {
            continue;
        }
        for (int ch = 0; ch < 2; ch++) {
            const int32_t fm = out.data[ch];
            if (std::abs(fm) > peak_fm) peak_fm = std::abs(fm);
            int32_t mix = fm + (mute_psg ? 0 : psg_out / 4);
            if (mix > 32767) mix = 32767;
            if (mix < -32768) mix = -32768;
            pcm.push_back(static_cast<int16_t>(mix));
        }
    }

    std::FILE *wav = std::fopen(argv[2], "wb");
    if (wav == nullptr) {
        std::perror(argv[2]);
        return 1;
    }
    const uint32_t bytes = static_cast<uint32_t>(pcm.size() * 2);
    std::fwrite("RIFF", 1, 4, wav);
    put32(wav, 36 + bytes);
    std::fwrite("WAVEfmt ", 1, 8, wav);
    put32(wav, 16);
    put16(wav, 1);
    put16(wav, 2);
    put32(wav, rate);
    put32(wav, rate * 4);
    put16(wav, 4);
    put16(wav, 16);
    std::fwrite("data", 1, 4, wav);
    put32(wav, bytes);
    for (int16_t s : pcm) put16(wav, static_cast<uint16_t>(s));
    std::fclose(wav);
    std::printf("%s: %zu events, %u Hz, %zu frames, FM peak %d\n", argv[2], events.size(), rate,
                pcm.size() / 2, peak_fm);
    return 0;
}
