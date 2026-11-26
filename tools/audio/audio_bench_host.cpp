// Host build of the Saturn audio benchmark core (EXP-0028): prints the sample
// digest the Saturn run must match and, optionally, writes the output as WAV.
//
// Usage: audio_bench_host WINDOW.snd [OUT.wav]
#include <cstdint>
#include <cstdio>
#include <vector>

#include "audio_core.h"

namespace {

uint16_t no_clock() { return 0; }

void put16(std::FILE *f, uint16_t v) { std::fputc(v & 0xFF, f); std::fputc(v >> 8, f); }
void put32(std::FILE *f, uint32_t v) { put16(f, v & 0xFFFF); put16(f, v >> 16); }

}  // namespace

int main(int argc, char **argv) {
    if (argc != 2 && argc != 3) {
        std::fprintf(stderr, "Usage: %s WINDOW.snd [OUT.wav]\n", argv[0]);
        return 2;
    }
    std::FILE *in = std::fopen(argv[1], "rb");
    if (in == nullptr) {
        std::perror(argv[1]);
        return 1;
    }
    std::vector<uint8_t> window;
    int c;
    while ((c = std::fgetc(in)) != EOF) window.push_back(static_cast<uint8_t>(c));
    std::fclose(in);
    if (audio_core_init(window.data(), static_cast<uint32_t>(window.size())) != 0) {
        std::fprintf(stderr, "%s: not a sound window\n", argv[1]);
        return 1;
    }
    std::vector<int16_t> pcm;
    int16_t frame[2 * AUDIO_MAX_FRAME_SAMPLES];
    audio_ticks_t ticks;
    for (uint32_t f = 0; f < audio_core_frames(); f++) {
        const uint32_t n = audio_core_frame(frame, no_clock, &ticks);
        pcm.insert(pcm.end(), frame, frame + 2 * n);
    }
    std::printf("frames %u, sample pairs %zu, digest %08X\n", audio_core_frames(), pcm.size() / 2,
                audio_core_digest());
    if (argc == 3) {
        std::FILE *wav = std::fopen(argv[2], "wb");
        if (wav == nullptr) {
            std::perror(argv[2]);
            return 1;
        }
        const uint32_t rate = 53693175 / 7 / 144;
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
    }
    return 0;
}
