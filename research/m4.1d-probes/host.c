/* Runs a cartridge in the Genesis Plus GX core built by emulator.py:
 * host CORE ROM FRAMES WRITES. Writes the YM2612 writes (frame, master clock in it, port,
 * byte) that the patched core keeps, and prints the loudest sample after 1 s (the request comes at 60 frames). */
#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "libretro.h"
static long samples;
static int loudest;
static void audio1(int16_t l, int16_t r) {
    if (samples++ > 44100) {
        loudest = abs(l) > loudest ? abs(l) : loudest;
        loudest = abs(r) > loudest ? abs(r) : loudest;
    }
}
static size_t audio(const int16_t *d, size_t n) { for (size_t i = 0; i < n; i++) audio1(d[2 * i], d[2 * i + 1]); return n; }
static bool environment(unsigned c, void *d) {
    if (c == RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY || c == RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY) { *(const char **)d = "/nonexistent"; return true; }
    return c == RETRO_ENVIRONMENT_SET_PIXEL_FORMAT;
}
static void video(const void *a, unsigned w, unsigned h, size_t p) { (void)a; (void)w; (void)h; (void)p; }
static void poll(void) {}
static int16_t input(unsigned a, unsigned b, unsigned c, unsigned d) { (void)a; (void)b; (void)c; (void)d; return 0; }
int main(int argc, char **argv) {
    void *core = argc == 5 ? dlopen(argv[1], RTLD_NOW) : NULL;
    if (core == NULL) return 2;
#define SYM(name) ((__typeof__(&name))dlsym(core, #name))
    SYM(retro_set_environment)(environment);
    SYM(retro_set_video_refresh)(video);
    SYM(retro_set_audio_sample)(audio1);
    SYM(retro_set_audio_sample_batch)(audio);
    SYM(retro_set_input_poll)(poll);
    SYM(retro_set_input_state)(input);
    SYM(retro_init)();
    static uint8_t rom[0x400000];
    FILE *f = fopen(argv[2], "rb");
    struct retro_game_info game = {argv[2], rom, fread(rom, 1, sizeof rom, f), NULL};
    if (!SYM(retro_load_game)(&game)) return 1;
    long *frame = dlsym(core, "fm_log_frame");
    for (*frame = 0; *frame < atol(argv[3]); ++*frame) SYM(retro_run)();
    const long n = *(long *)dlsym(core, "fm_log_count");
    unsigned(*log)[4] = dlsym(core, "fm_log");
    f = fopen(argv[4], "w");
    for (long i = 0; i < n; i++) fprintf(f, "%u %u %u %02X\n", log[i][0], log[i][1], log[i][2], log[i][3]);
    fclose(f);
    printf("%d\n", loudest);
    return 0;
}
