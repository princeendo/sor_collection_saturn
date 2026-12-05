/*
 * Host check of RENDBENCH recordings (saturn/rendbench/rendbench.h): each
 * file's start state hashes as recorded, and replaying its port accesses
 * through the SoR2 VDP port decoder (the bench's own replay code,
 * rendbench_replay.h) from that state gives the recorded end state.
 * Prints, per file, the bytes each VRAM area received (by
 * sor2_vdp_port_classify at the time of the write), CRAM and VSRAM words.
 *
 *   clang -std=c11 -O2 -Itools/host_ref/mdrt -Isrc/sor2/render -Isaturn/rendbench \
 *       tools/host_ref/mdrt/rendbench_check.c src/sor2/render/sor2_vdp_port.c -o rendbench_check
 *   rendbench_check FILE...    exit status 0 when every file passes
 */
#include <stdio.h>
#include <stdlib.h>

#include "vdp_port_shadow.h"
#include "rendbench_replay.h"

static vdp_shadow_t g_sh;
static uint32_t g_area_bytes[6];
static uint32_t g_cram_words, g_vsram_words, g_fills, g_copies;

static void count_vram(void *ctx, uint16_t dest, const uint8_t *bytes, uint32_t len) {
    uint32_t a = dest;
    while (a < (uint32_t)dest + len) {
        uint32_t end;
        const sor2_vram_area_t area = sor2_vdp_port_classify(g_sh.reg, (uint16_t)a, &end);
        if (end > (uint32_t)dest + len) end = (uint32_t)dest + len;
        g_area_bytes[area] += end - a;
        a = end;
    }
    vdp_shadow_vram(ctx, dest, bytes, len);
}
static void count_cram(void *ctx, uint8_t index, const uint8_t *words, uint32_t n) {
    g_cram_words += n;
    vdp_shadow_cram(ctx, index, words, n);
}
static void count_vsram(void *ctx, uint8_t index, const uint8_t *words, uint32_t n) {
    g_vsram_words += n;
    vdp_shadow_vsram(ctx, index, words, n);
}
static void count_fill(void *ctx, uint16_t dest, uint8_t byte, uint32_t len, uint8_t inc) {
    g_fills++;
    vdp_shadow_fill(ctx, dest, byte, len, inc);
}
static void count_copy(void *ctx, uint16_t dest, uint16_t src, uint32_t len, uint8_t inc) {
    g_copies++;
    vdp_shadow_copy(ctx, dest, src, len, inc);
}

static bool check(const char *path) {
    static uint8_t file[RB_MAX_FILE];
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        perror(path);
        return false;
    }
    const size_t n = fread(file, 1, sizeof file, f);
    fclose(f);
    if (n < RB_RECORDS_OFF || rb_be32(file) != RB_MAGIC || rb_be32(file + 4u * RB_H_FILE_SIZE) != n) {
        printf("%s: not a RENDBENCH file\n", path);
        return false;
    }
    sor2_vdp_sink_t sink = vdp_shadow_sink(&g_sh);
    sink.vram = count_vram;
    sink.cram = count_cram;
    sink.vsram = count_vsram;
    sink.fill = count_fill;
    sink.copy = count_copy;
    const bool port_ok = rb_restore_port(file, &sink);
    memcpy(g_sh.vram, file + RB_VRAM_OFF, 0x10000u);
    for (unsigned i = 0; i < 64u; i++) g_sh.cram[i] = (uint16_t)(file[RB_CRAM_OFF + 2 * i] << 8 | file[RB_CRAM_OFF + 2 * i + 1]);
    for (unsigned i = 0; i < 40u; i++) g_sh.vsram[i] = (uint16_t)(file[RB_VSRAM_OFF + 2 * i] << 8 | file[RB_VSRAM_OFF + 2 * i + 1]);
    const bool start_ok = rb_state_hash(g_sh.vram, g_sh.cram, g_sh.vsram, g_sh.reg) == rb_be32(file + 4u * RB_H_START_HASH);
    memset(g_area_bytes, 0, sizeof g_area_bytes);
    g_cram_words = g_vsram_words = g_fills = g_copies = 0u;
    const bool replay_ok = rb_replay_frame(file);
    const bool end_ok = rb_state_hash(g_sh.vram, g_sh.cram, g_sh.vsram, g_sh.reg) == rb_be32(file + 4u * RB_H_END_HASH);
    const bool ok = port_ok && start_ok && replay_ok && end_ok;
    printf("%s: frame %u %s (port %d start %d replay %d end %d); VRAM bytes tiles %u sprites %u hscroll %u "
           "A %u B %u window %u; CRAM %u VSRAM %u fill %u copy %u; reg11 %02X reg17 %02X reg18 %02X\n",
           path, (unsigned)rb_be32(file + 4u * RB_H_FRAME), ok ? "pass" : "FAIL", port_ok, start_ok, replay_ok, end_ok,
           g_area_bytes[0], g_area_bytes[1], g_area_bytes[2], g_area_bytes[3], g_area_bytes[4], g_area_bytes[5],
           g_cram_words, g_vsram_words, g_fills, g_copies, g_sh.reg[11], g_sh.reg[17], g_sh.reg[18]);
    return ok;
}

int main(int argc, char **argv) {
    int status = 0;
    for (int i = 1; i < argc; i++) {
        if (!check(argv[i])) status = 1;
    }
    return status;
}
