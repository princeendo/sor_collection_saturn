#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "libretro.h"

static const char *region;
static const char *run_dir;
static bool rgb565;
static int16_t pad_mask;
static unsigned frame;
static unsigned checkpoint;
static unsigned video_calls;
static bool capture_ok;
static bool dump_state;
static FILE *wram_trace;
/* --audio FILE: the core's interleaved 16-bit stereo output, raw (EXP-0028). */
static FILE *audio_out;

static bool
environment(unsigned command, void *data)
{
    switch (command) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = run_dir;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        rgb565 = *(const unsigned *)data == RETRO_PIXEL_FORMAT_RGB565;
        return rgb565;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)data = false;
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *option = data;
        const struct retro_variable options[] = {
            { "genesis_plus_gx_system_hw", "mega drive / genesis" },
            { "genesis_plus_gx_region_detect", region },
            { "genesis_plus_gx_vdp_mode", "auto" },
            { "genesis_plus_gx_bios", "disabled" },
            { "genesis_plus_gx_frameskip", "disabled" },
        };

        option->value = NULL;
        for (size_t index = 0; index < sizeof(options) / sizeof(options[0]); index++) {
            if (strcmp(option->key, options[index].key) == 0) {
                option->value = options[index].value;
                return true;
            }
        }
        return false;
    }
    default:
        return false;
    }
}

static void
video_refresh(const void *pixels, unsigned width, unsigned height, size_t pitch)
{
    video_calls++;
    if (frame != checkpoint || pixels == NULL) {
        return;
    }

    char path[4096];
    int length = snprintf(path, sizeof(path), "%s/frame-%06u.ppm", run_dir, frame);
    if (length < 0 || (size_t)length >= sizeof(path)) {
        return;
    }

    FILE *output = fopen(path, "wb");
    if (output == NULL) {
        return;
    }

    // PPM hashes include geometry and visible RGB bytes but exclude row padding.
    bool written = fprintf(output, "P6\n%u %u\n255\n", width, height) > 0;
    for (unsigned y = 0; written && y < height; y++) {
        const uint16_t *row = (const uint16_t *)((const uint8_t *)pixels + y * pitch);
        for (unsigned x = 0; x < width; x++) {
            uint16_t pixel = row[x];
            const uint8_t rgb[] = {
                ((pixel >> 11) & 31) * 255 / 31,
                ((pixel >> 5) & 63) * 255 / 63,
                (pixel & 31) * 255 / 31,
            };
            if (fwrite(rgb, 1, sizeof(rgb), output) != sizeof(rgb)) {
                written = false;
                break;
            }
        }
    }
    capture_ok = fclose(output) == 0 && written;
}

static size_t
audio_batch(const int16_t *samples, size_t count)
{
    if (audio_out != NULL && fwrite(samples, 2u * sizeof(int16_t), count, audio_out) != count) {
        perror("audio");
        exit(EXIT_FAILURE);
    }
    return count;
}

static void
input_poll(void)
{
}

static int16_t
input_state(unsigned port, unsigned device, unsigned index, unsigned id)
{
    if (port != 0 || device != RETRO_DEVICE_JOYPAD || index != 0) {
        return 0;
    }

    if (id == RETRO_DEVICE_ID_JOYPAD_MASK) {
        return pad_mask;
    }
    return id < 16 && (pad_mask & (1 << id)) != 0;
}

static bool
save_state(void)
{
    char path[4096];
    int length = snprintf(path, sizeof(path), "%s/frame-%06u.state", run_dir, frame);
    if (length < 0 || (size_t)length >= sizeof(path)) {
        fprintf(stderr, "State path too long at frame %u\n", frame);
        return false;
    }

    size_t size = retro_serialize_size();
    if (size == 0) {
        fprintf(stderr, "Core reported zero serialize size at frame %u\n", frame);
        return false;
    }

    void *buffer = malloc(size);
    if (buffer == NULL) {
        fprintf(stderr, "Could not allocate %zu bytes for state at frame %u\n", size, frame);
        return false;
    }

    if (!retro_serialize(buffer, size)) {
        fprintf(stderr, "retro_serialize failed at frame %u\n", frame);
        free(buffer);
        return false;
    }

    FILE *output = fopen(path, "wb");
    if (output == NULL) {
        perror(path);
        free(buffer);
        return false;
    }

    bool written = fwrite(buffer, 1, size, output) == size;
    if (!written) {
        perror(path);
    }
    if (fclose(output) != 0) {
        if (written) {
            perror(path);
        }
        written = false;
    }
    free(buffer);
    return written;
}

// Append 64 KiB of 68000 work RAM in big-endian bus order. The core stores
// each 16-bit word in host order on little-endian hosts (READ_BYTE uses ^1).
static bool
write_wram_trace(void)
{
    const uint8_t *ram = retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    if (ram == NULL || retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM) != 0x10000) {
        return false;
    }
    uint8_t out[0x10000];
    const uint16_t probe = 1;
    const unsigned swap = *(const uint8_t *)&probe ? 1u : 0u;
    for (unsigned addr = 0; addr < sizeof(out); addr++) {
        out[addr] = ram[addr ^ swap];
    }
    return fwrite(out, 1, sizeof(out), wram_trace) == sizeof(out);
}

static bool
run_span(const char *span)
{
    static const char buttons[] = "SABCUDLR";
    static const unsigned ids[] = {
        RETRO_DEVICE_ID_JOYPAD_START,
        RETRO_DEVICE_ID_JOYPAD_Y, RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_A,
        RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_DOWN,
        RETRO_DEVICE_ID_JOYPAD_LEFT, RETRO_DEVICE_ID_JOYPAD_RIGHT,
    };

    char *end;
    errno = 0;
    unsigned long count = strtoul(span, &end, 10);
    if (*span < '0' || *span > '9' || *end != ':' || end[1] == '\0' ||
        errno != 0 || count == 0 || count > UINT_MAX - frame) {
        fprintf(stderr, "Invalid input span: %s\n", span);
        return false;
    }

    pad_mask = 0;
    if (strcmp(end + 1, "-") != 0) {
        for (const char *key = end + 1; *key != '\0'; key++) {
            const char *button = strchr(buttons, *key);
            if (button == NULL) {
                fprintf(stderr, "Invalid pad button in span: %s\n", span);
                return false;
            }
            pad_mask |= 1 << ids[button - buttons];
        }
    }

    checkpoint = frame + (unsigned)count;
    capture_ok = false;
    do {
        frame++;
        video_calls = 0;
        retro_run();
        if (video_calls != 1) {
            fprintf(stderr, "Expected one video callback at frame %u, got %u\n",
                frame, video_calls);
            return false;
        }
        if (wram_trace != NULL && !write_wram_trace()) {
            fprintf(stderr, "Could not write WRAM trace at frame %u\n", frame);
            return false;
        }
    } while (frame < checkpoint);

    if (!capture_ok) {
        fprintf(stderr, "Could not save checkpoint at frame %u\n", frame);
        return false;
    }
    if (dump_state && !save_state()) {
        fprintf(stderr, "Could not save state at frame %u\n", frame);
        return false;
    }
    return true;
}

int
main(int argc, char **argv)
{
    int arg_offset = 1;
    const char *wram_trace_path = NULL;
    while (arg_offset < argc && strncmp(argv[arg_offset], "--", 2) == 0) {
        if (strcmp(argv[arg_offset], "--dump-state") == 0) {
            dump_state = true;
            arg_offset++;
        } else if (strcmp(argv[arg_offset], "--wram-trace") == 0 && arg_offset + 1 < argc) {
            wram_trace_path = argv[arg_offset + 1];
            arg_offset += 2;
        } else if (strcmp(argv[arg_offset], "--audio") == 0 && arg_offset + 1 < argc) {
            audio_out = fopen(argv[arg_offset + 1], "wb");
            if (audio_out == NULL) {
                perror(argv[arg_offset + 1]);
                return EXIT_FAILURE;
            }
            arg_offset += 2;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[arg_offset]);
            return EXIT_FAILURE;
        }
    }
    if (argc - arg_offset < 4 ||
        (strcmp(argv[arg_offset], "ntsc-u") != 0 && strcmp(argv[arg_offset], "ntsc-j") != 0)) {
        fprintf(stderr,
            "Usage: %s [--dump-state] [--wram-trace FILE] [--audio FILE] {ntsc-u|ntsc-j} ROM NEW_RUN_DIR FRAMES:BUTTONS ...\n",
            argv[0]);
        return EXIT_FAILURE;
    }
    if (retro_api_version() != RETRO_API_VERSION) {
        fputs("Libretro API version mismatch\n", stderr);
        return EXIT_FAILURE;
    }

    region = argv[arg_offset];
    const char *rom_path = argv[arg_offset + 1];
    run_dir = argv[arg_offset + 2];
    if (mkdir(run_dir, 0700) != 0) {
        perror(run_dir);
        return EXIT_FAILURE;
    }

    if (wram_trace_path != NULL) {
        wram_trace = fopen(wram_trace_path, "wb");
        if (wram_trace == NULL) {
            perror(wram_trace_path);
            return EXIT_FAILURE;
        }
    }

    retro_set_environment(environment);
    retro_set_video_refresh(video_refresh);
    retro_set_audio_sample_batch(audio_batch);
    retro_set_input_poll(input_poll);
    retro_set_input_state(input_state);
    retro_init();

    struct retro_game_info content = { .path = rom_path };
    if (!retro_load_game(&content)) {
        fprintf(stderr, "Could not load cartridge: %s\n", rom_path);
        retro_deinit();
        return EXIT_FAILURE;
    }
    if (!rgb565) {
        fputs("Expected the core to select RGB565 output\n", stderr);
        retro_unload_game();
        retro_deinit();
        return EXIT_FAILURE;
    }

    retro_set_controller_port_device(0, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));
    retro_set_controller_port_device(1, RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0));

    struct retro_system_info core;
    struct retro_system_av_info av;
    retro_get_system_info(&core);
    retro_get_system_av_info(&av);
    printf("%s %s, %s, %.12f frames/s, %.0f samples/s\n",
        core.library_name, core.library_version, region, av.timing.fps, av.timing.sample_rate);

    bool ok = true;
    for (int arg = arg_offset + 3; ok && arg < argc; arg++) {
        ok = run_span(argv[arg]);
    }
    retro_unload_game();
    retro_deinit();
    if (audio_out != NULL && fclose(audio_out) != 0) {
        perror("audio");
        return EXIT_FAILURE;
    }
    if (wram_trace != NULL && fclose(wram_trace) != 0) {
        perror(wram_trace_path);
        ok = false;
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
