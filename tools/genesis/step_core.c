#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "libretro.h"
#include "../host_ref/mdrt/pad_script.h"

static const char *region;
static const char *run_dir;
static bool rgb565;
/* Libretro joypad bit masks of ports 1 and 2 (M2.2a: port 2 from the script). */
static int16_t pad_mask[2];
/* --wram-hash FILE (M2.2a): per frame, "FRAME FNV1A64" of the 68000 work RAM. */
static FILE *wram_hash;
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
    if (port > 1 || device != RETRO_DEVICE_JOYPAD || index != 0) {
        return 0;
    }

    if (id == RETRO_DEVICE_ID_JOYPAD_MASK) {
        return pad_mask[port];
    }
    return id < 16 && (pad_mask[port] & (1 << id)) != 0;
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

/* A script button set (pad_script.h) as a libretro joypad mask (the core's
 * three-button pad: A, B, C are libretro Y, B, A). */
static bool
joypad_mask(uint16_t buttons, int16_t *out)
{
    static const struct { uint16_t letter; unsigned id; } map[] = {
        { PAD_S, RETRO_DEVICE_ID_JOYPAD_START }, { PAD_A, RETRO_DEVICE_ID_JOYPAD_Y },
        { PAD_B, RETRO_DEVICE_ID_JOYPAD_B }, { PAD_C, RETRO_DEVICE_ID_JOYPAD_A },
        { PAD_U, RETRO_DEVICE_ID_JOYPAD_UP }, { PAD_D, RETRO_DEVICE_ID_JOYPAD_DOWN },
        { PAD_L, RETRO_DEVICE_ID_JOYPAD_LEFT }, { PAD_R, RETRO_DEVICE_ID_JOYPAD_RIGHT },
    };
    if ((buttons & PAD_SIX_BUTTON) != 0u) {
        fputs("X, Y, Z and M are six-button letters; the pad is three-button\n", stderr);
        return false;
    }
    *out = 0;
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
        if ((buttons & map[i].letter) != 0u) *out = (int16_t)(*out | (1 << map[i].id));
    }
    return true;
}

static bool
write_wram_hash(void)
{
    const uint8_t *ram = retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    if (ram == NULL || retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM) != 0x10000) {
        return false;
    }
    const uint16_t probe = 1;
    const unsigned swap = *(const uint8_t *)&probe ? 1u : 0u;
    uint64_t h = UINT64_C(14695981039346656037);
    for (unsigned addr = 0; addr < 0x10000u; addr++) {
        h = (h ^ ram[addr ^ swap]) * UINT64_C(1099511628211);
    }
    return fprintf(wram_hash, "%u %016llx\n", frame, (unsigned long long)h) > 0;
}

static bool
run_span(const pad_span_t *parsed)
{
    if (parsed->ticks > UINT_MAX - frame ||
        !joypad_mask(parsed->pad[0], &pad_mask[0]) || !joypad_mask(parsed->pad[1], &pad_mask[1])) {
        return false;
    }
    const unsigned long count = parsed->ticks;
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
        if (wram_hash != NULL && !write_wram_hash()) {
            fprintf(stderr, "Could not write WRAM hash at frame %u\n", frame);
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
    const char *script_path = NULL;
    while (arg_offset < argc && strncmp(argv[arg_offset], "--", 2) == 0) {
        if (strcmp(argv[arg_offset], "--dump-state") == 0) {
            dump_state = true;
            arg_offset++;
        } else if (strcmp(argv[arg_offset], "--script") == 0 && arg_offset + 1 < argc) {
            script_path = argv[arg_offset + 1];
            arg_offset += 2;
        } else if (strcmp(argv[arg_offset], "--wram-hash") == 0 && arg_offset + 1 < argc) {
            wram_hash = fopen(argv[arg_offset + 1], "w");
            if (wram_hash == NULL) {
                perror(argv[arg_offset + 1]);
                return EXIT_FAILURE;
            }
            arg_offset += 2;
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
    if (argc - arg_offset < 3 || (argc - arg_offset == 3 && script_path == NULL) ||
        (strcmp(argv[arg_offset], "ntsc-u") != 0 && strcmp(argv[arg_offset], "ntsc-j") != 0)) {
        fprintf(stderr,
            "Usage: %s [--dump-state] [--script FILE] [--wram-hash FILE] [--wram-trace FILE] [--audio FILE] {ntsc-u|ntsc-j} ROM NEW_RUN_DIR [FRAMES:P1[/P2] ...]\n",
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
    pad_span_t *spans = NULL;
    size_t span_n = 0u;
    size_t span_cap = 0u;
    if (script_path != NULL) {
        ok = pad_script_load(script_path, &spans, &span_n, &span_cap);
    }
    for (int arg = arg_offset + 3; ok && arg < argc; arg++) {
        pad_span_t span;
        ok = pad_span_parse(argv[arg], &span) && pad_script_push(&spans, &span_n, &span_cap, span);
    }
    for (size_t i = 0; ok && i < span_n; i++) {
        ok = run_span(&spans[i]);
    }
    free(spans);
    if (wram_hash != NULL && fclose(wram_hash) != 0) {
        ok = false;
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
