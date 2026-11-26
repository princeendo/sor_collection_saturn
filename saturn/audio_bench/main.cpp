// Saturn audio cost benchmark (EXP-0028): render a sound window from the disc
// (SND.BIN, tools/audio/sound_window.py) with ymfm's YM2612 and the project's
// SN76489 on the master SH-2, one guest frame at a time, and time each part
// of each frame in FRT/128 ticks (3,507 per refresh). The samples go to sound
// RAM as playback would need them. The timings and a digest of every sample
// are written over backup RAM for tools/audio/audio_bench_dump.py.
#include <yaul.h>

#include <stdint.h>
#include <string.h>

#include "audio_core.h"

namespace {

constexpr uintptr_t kLowWram = 0x00200000u;
constexpr uint32_t kLowWramSize = 0x00100000u;
constexpr uint32_t kMaxFrames = 1024u;
// Sound RAM ring for the output: 16,384 stereo pairs from 0x25A10000.
constexpr uintptr_t kSoundRam = 0x25A10000u;
constexpr uint32_t kRingPairs = 16384u;

struct Record {
    audio_ticks_t ticks;
    uint16_t out;
};

Record s_records[kMaxFrames];
int16_t s_frame[2 * AUDIO_MAX_FRAME_SAMPLES];

uint16_t frt_now() { return cpu_frt_count_get(); }

uint32_t load_window() {
    static cdfs_filelist_entry_t entries[16];
    cdfs_filelist_t filelist;
    cdfs_filelist_default_init(&filelist, entries, 16);
    cdfs_filelist_root_read(&filelist);
    for (uint32_t i = 0; i < filelist.entries_count; i++) {
        const cdfs_filelist_entry_t *entry = &filelist.entries[i];
        if (entry->type != CDFS_ENTRY_TYPE_FILE || strcmp(entry->name, "SND.BIN") != 0) {
            continue;
        }
        if (entry->size == 0u || entry->size > kLowWramSize) {
            return 0u;
        }
        if (cd_block_sectors_read(entry->starting_fad, reinterpret_cast<void *>(kLowWram),
                entry->size) != 0) {
            return 0u;
        }
        return static_cast<uint32_t>(entry->size);
    }
    return 0u;
}

void halt_with_color(color_rgb1555_t color) {
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL), color);
    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
}

// "SAB1", frame count, field count (4), digest, then per frame the FM, PSG,
// mix and sound RAM ticks, all big-endian, on the odd bytes of backup RAM.
void dump(uint32_t frames, uint32_t digest) {
    volatile uint8_t *const bup = reinterpret_cast<volatile uint8_t *>(0x00180001UL);
    uint32_t at = 0u;
    auto put8 = [&](uint8_t v) { bup[2u * at++] = v; };
    auto put16 = [&](uint16_t v) { put8(uint8_t(v >> 8)); put8(uint8_t(v)); };
    put8('S');
    put8('A');
    put8('B');
    put8('1');
    put16(uint16_t(frames));
    put16(4u);
    put16(uint16_t(digest >> 16));
    put16(uint16_t(digest));
    for (uint32_t f = 0; f < frames; f++) {
        put16(s_records[f].ticks.fm);
        put16(s_records[f].ticks.psg);
        put16(s_records[f].ticks.mix);
        put16(s_records[f].out);
    }
}

}  // namespace

extern "C" void user_init(void) {
    cd_block_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE, VDP2_TVMD_HORZ_NORMAL_A,
        VDP2_TVMD_VERT_224);
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL),
        COLOR_RGB1555(1, 0, 0, 8));
    vdp2_tvmd_display_set();
}

int main(void) {
    const uint32_t bytes = load_window();
    if (bytes == 0u) {
        halt_with_color(COLOR_RGB1555(1, 24, 12, 0));  // orange: SND.BIN unreadable
    }
    if (audio_core_init(reinterpret_cast<const uint8_t *>(kLowWram), bytes) != 0) {
        halt_with_color(COLOR_RGB1555(1, 24, 0, 24));  // magenta: not a sound window
    }
    uint32_t frames = audio_core_frames();
    if (frames > kMaxFrames) {
        frames = kMaxFrames;
    }
    volatile uint16_t *const ring = reinterpret_cast<volatile uint16_t *>(kSoundRam);
    uint32_t ring_at = 0u;
    uint32_t sum[4] = { 0u, 0u, 0u, 0u };
    uint32_t peak = 0u;
    for (uint32_t f = 0; f < frames; f++) {
        Record &rec = s_records[f];
        const uint32_t n = audio_core_frame(s_frame, frt_now, &rec.ticks);
        const uint16_t t0 = cpu_frt_count_get();
        for (uint32_t i = 0; i < 2u * n; i++) {
            ring[ring_at] = uint16_t(s_frame[i]);
            ring_at = (ring_at + 1u) & (2u * kRingPairs - 1u);
        }
        rec.out = uint16_t(cpu_frt_count_get() - t0);
        sum[0] += rec.ticks.fm;
        sum[1] += rec.ticks.psg;
        sum[2] += rec.ticks.mix;
        sum[3] += rec.out;
        const uint32_t total = uint32_t(rec.ticks.fm) + rec.ticks.psg + rec.ticks.mix + rec.out;
        if (total > peak) {
            peak = total;
        }
    }
    const uint32_t digest = audio_core_digest();
    dump(frames, digest);

    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    dbgio_printf("\x1B[H\x1B[2J\n  SOR1 AUDIO COST  %u FRAMES\n  FRT /128 TICKS (3507/REFRESH)\n\n",
        unsigned(frames));
    dbgio_printf("  FM/F   %5u\n  PSG/F  %5u\n  MIX/F  %5u\n  OUT/F  %5u\n  PEAK   %5u\n\n"
                 "  DIGEST %08X\n",
        unsigned(sum[0] / frames), unsigned(sum[1] / frames), unsigned(sum[2] / frames),
        unsigned(sum[3] / frames), unsigned(peak), unsigned(digest));
    dbgio_flush();
    vdp2_sync();
    vdp2_sync_wait();
    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
    return 0;
}
