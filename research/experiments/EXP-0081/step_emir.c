/*
 * Run Emir for deterministic frame spans and save each span's final frame as
 * a PPM (EXP-0015's frontend). EXP-0081 adds two environment settings:
 * EMIR_CART selects ymir_cartridge (default none; dram_32mbit for the SoR2
 * route images) and EMIR_EVERY=N also saves every Nth frame.
 */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"

static const char *run_dir;
static unsigned frame;
static unsigned checkpoint;
static unsigned button;
static bool captured;
static unsigned every;

static bool environment(unsigned command, void *data)
{
    switch (command) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = run_dir;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return *(const enum retro_pixel_format *)data == RETRO_PIXEL_FORMAT_XRGB8888;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)data = false;
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        static const struct retro_variable options[] = {
            { "ymir_region", "north_america" },
            { "ymir_sh2_cache", "enabled" },
            { "ymir_sh2_clock", "100" },
            { "ymir_cartridge", NULL },
            { "ymir_threaded_vdp1", "disabled" },
            { "ymir_threaded_vdp2", "disabled" },
            { "ymir_threaded_scsp", "disabled" },
        };
        struct retro_variable *option = data;
        option->value = NULL;
        for (size_t i = 0; i < sizeof(options) / sizeof(options[0]); i++) {
            if (strcmp(option->key, options[i].key) == 0) {
                option->value = options[i].value;
                if (option->value == NULL) {
                    const char *cart = getenv("EMIR_CART");
                    option->value = cart != NULL ? cart : "none";
                }
                return true;
            }
        }
        return false;
    }
    default:
        return false;
    }
}

static void video_refresh(const void *pixels, unsigned width, unsigned height, size_t pitch)
{
    if ((frame != checkpoint && (every == 0u || frame % every != 0u)) || pixels == NULL) {
        return;
    }
    char path[4096];
    const int length = snprintf(path, sizeof(path), "%s/frame-%06u.ppm", run_dir, frame);
    if (length < 0 || (size_t)length >= sizeof(path)) {
        return;
    }
    FILE *output = fopen(path, "wb");
    if (output == NULL) {
        return;
    }
    bool ok = fprintf(output, "P6\n%u %u\n255\n", width, height) > 0;
    for (unsigned y = 0; ok && y < height; y++) {
        const uint32_t *row = (const uint32_t *)((const uint8_t *)pixels + y * pitch);
        for (unsigned x = 0; ok && x < width; x++) {
            const uint32_t pixel = row[x];
            const uint8_t color[] = { (uint8_t)(pixel >> 16), (uint8_t)(pixel >> 8), (uint8_t)pixel };
            ok = fwrite(color, 1, sizeof(color), output) == sizeof(color);
        }
    }
    const bool done = fclose(output) == 0 && ok;
    if (frame == checkpoint) {
        captured = done;
    }
}

static size_t audio_batch(const int16_t *samples, size_t frames)
{
    (void)samples;
    return frames;
}

static void input_poll(void)
{
}

static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id)
{
    return port == 0 && device == RETRO_DEVICE_JOYPAD && index == 0 && id == button;
}

static bool run_span(const char *span)
{
    char *end;
    const unsigned long count = strtoul(span, &end, 10);
    if (*span < '0' || *span > '9' || count == 0 || count > UINT_MAX - frame ||
        *end != ':' || end[1] == '\0' || end[2] != '\0') {
        return false;
    }
    switch (end[1]) {
    case '-': button = UINT_MAX; break;
    case 'R': button = RETRO_DEVICE_ID_JOYPAD_RIGHT; break;
    case 'L': button = RETRO_DEVICE_ID_JOYPAD_LEFT; break;
    case 'S': button = RETRO_DEVICE_ID_JOYPAD_START; break;
    case 'A': button = RETRO_DEVICE_ID_JOYPAD_B; break; /* SATURN A */
    default: return false;
    }
    checkpoint = frame + (unsigned)count;
    captured = false;
    for (; frame < checkpoint;) {
        frame++;
        retro_run();
    }
    return captured;
}

int main(int argc, char **argv)
{
    if (argc < 4 || retro_api_version() != RETRO_API_VERSION) {
        fprintf(stderr, "Usage: %s DISC.cue RUN_DIR FRAMES:{-|R|L|S|A} ...\n", argv[0]);
        return EXIT_FAILURE;
    }
    run_dir = argv[2];
    const char *every_text = getenv("EMIR_EVERY");
    every = every_text != NULL ? (unsigned)strtoul(every_text, NULL, 10) : 0u;
    retro_set_environment(environment);
    retro_set_video_refresh(video_refresh);
    retro_set_audio_sample_batch(audio_batch);
    retro_set_input_poll(input_poll);
    retro_set_input_state(input_state);
    retro_init();
    const struct retro_game_info disc = { .path = argv[1] };
    if (!retro_load_game(&disc)) {
        retro_deinit();
        return EXIT_FAILURE;
    }
    retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    struct retro_system_info core;
    struct retro_system_av_info av;
    retro_get_system_info(&core);
    retro_get_system_av_info(&av);
    printf("%s %s (%.8f frames/s)\n", core.library_name, core.library_version, av.timing.fps);
    bool ok = true;
    for (int i = 3; i < argc && ok; i++) {
        ok = run_span(argv[i]);
        if (!ok) {
            fprintf(stderr, "Could not capture span %s at frame %u\n", argv[i], frame);
        }
    }
    retro_unload_game();
    retro_deinit();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
