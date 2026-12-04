/*
 * LIFTBENCH expectations (M2.2b; saturn/liftbench/liftbench.h). Host only:
 * links the 68000 interpreter as the reference, never a Saturn build.
 *
 * Usage: liftbench_expect ROM CORE_US.PAK CALLS.BIN EXPECT.BIN
 *
 * Rebuilds every call's entry state from CALLS.BIN (base work RAM, the
 * call's diffs, its registers), checks it against the interpreter's
 * checksum at the return (so the file was read as written), runs the
 * reference (replay_reference) and the lifted routine (lift_call, cartridge
 * data from CORE_US.PAK) and compares work RAM as
 * tests/parity/sor2_parity.c does. Writes EXPECT.BIN only when every call
 * agrees, with no device write by the reference and no read outside
 * CORE_US.PAK. Prints the totals of the reference's figures per entry.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "liftbench.h"
#include "natbench_format.h"
#include "replay.h"
#include "sat_pak.h"
#include "sor_game_mem.h"

extern sat_spak_t g_sor2_core;

static unsigned long g_faults;
static uint8_t g_zeros[0x10000];

const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    (void)addr;
    (void)len;
    g_faults++;
    return g_zeros;
}

static uint8_t *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        perror(path);
        exit(2);
    }
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc((size_t)n + 1u);
    if (buf == NULL || fread(buf, 1u, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "%s: read failed\n", path);
        exit(2);
    }
    fclose(f);
    *size = (size_t)n;
    return buf;
}

static const uint8_t *g_file;
static uint32_t hdr(uint32_t w) { return lb_be32(g_file + 4u * w); }
static uint32_t rec(uint32_t call, uint32_t w) {
    return lb_be32(g_file + hdr(NB_H_CALLS_OFF) + 4u * (call * NB_CALL_WORDS + w));
}

static void put32(FILE *f, uint32_t v) {
    const uint8_t b[4] = {(uint8_t)(v >> 24), (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v};
    fwrite(b, 1u, 4u, f);
}

int main(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s ROM CORE_US.PAK CALLS.BIN EXPECT.BIN\n", argv[0]);
        return 2;
    }
    size_t rom_size, pak_size, file_size;
    uint8_t *rom = read_file(argv[1], &rom_size);
    uint8_t *pak = read_file(argv[2], &pak_size);
    uint8_t *file = read_file(argv[3], &file_size);
    g_file = file;
    if (pak_size > SOR_GAME_CORE_PAK_SIZE) {
        fprintf(stderr, "%s: %zu bytes, more than g_core_pak\n", argv[2], pak_size);
        return 2;
    }
    memcpy(g_core_pak, pak, pak_size);
    if (sat_spak_open(&g_sor2_core, g_core_pak, (uint32_t)pak_size) != SAT_SPAK_OK) {
        fprintf(stderr, "%s: not a valid SPAK\n", argv[2]);
        return 2;
    }
    if (file_size < 4u * NB_HEADER_WORDS || hdr(NB_H_MAGIC) != NB_MAGIC ||
        hdr(NB_H_VERSION) != NB_VERSION || hdr(NB_H_FILE_SIZE) != file_size) {
        fprintf(stderr, "%s: not a calls file\n", argv[3]);
        return 2;
    }
    const uint32_t calls = hdr(NB_H_CALL_COUNT);
    if (calls == 0u || calls > LB_MAX_CALLS) {
        fprintf(stderr, "%s: %u calls (1..%u)\n", argv[3], calls, LB_MAX_CALLS);
        return 2;
    }
    static replay_state_t in;
    static replay_result_t ref;
    static uint32_t sums[LB_MAX_CALLS];
    struct { uint32_t pc, calls, insns, cycles; } per[8] = {{0}};
    unsigned bad = 0;
    for (uint32_t c = 0; c < calls; c++) {
        memcpy(in.wram, file + hdr(NB_H_BASE_OFF), sizeof in.wram);
        const uint8_t *d = file + hdr(NB_H_DIFFS_OFF) + rec(c, NB_C_DIFF_OFF);
        const uint8_t *end = d + rec(c, NB_C_DIFF_BYTES);
        while (d < end) {
            const uint32_t head = lb_be32(d);
            memcpy(in.wram + (head >> 16), d + 4, head & 0xFFFFu);
            d += 4u + (((head & 0xFFFFu) + 3u) & ~3u);
        }
        for (unsigned k = 0; k < 8u; k++) {
            in.d[k] = rec(c, NB_C_D + k);
            in.a[k] = rec(c, NB_C_A + k);
        }
        in.sr = (uint16_t)rec(c, NB_C_SR);
        in.pc = rec(c, NB_C_PC);
        in.frame = hdr(NB_H_FRAME);
        memset(&ref, 0, sizeof ref);
        replay_reference(rom, (uint32_t)rom_size, &in, 1000000u, &ref);
        const char *why = NULL;
        if (!ref.supported) why = "reference did not return";
        else if (lb_checksum(ref.end.wram) != rec(c, NB_C_REF_CHK)) why = "entry state misread";
        else if (ref.write_count != 0u) why = "reference wrote a device";
        memcpy(g_wram, in.wram, sizeof in.wram);
        g_faults = 0u;
        if (why == NULL && !lift_call(in.pc, in.a)) why = "entry not lifted";
        if (why == NULL && g_faults != 0u) why = "read outside CORE_US.PAK";
        if (why == NULL) {
            const uint32_t dead_lo = ref.stack_low & 0xFFFFu, dead_hi = in.a[7] & 0xFFFFu;
            for (uint32_t i = 0; i < 0x10000u && why == NULL; i++) {
                if ((i < dead_lo || i >= dead_hi) && g_wram[i] != ref.end.wram[i]) {
                    why = "work RAM differs";
                }
            }
        }
        if (why != NULL) {
            if (bad++ < 5u) printf("call %u $%06X: %s\n", c, in.pc, why);
            continue;
        }
        sums[c] = lb_checksum(g_wram);
        for (unsigned k = 0; k < 8u; k++) {
            if (per[k].pc == 0u || per[k].pc == in.pc) {
                per[k].pc = in.pc;
                per[k].calls++;
                per[k].insns += rec(c, NB_C_REF_INSNS);
                per[k].cycles += rec(c, NB_C_REF_CYCLES);
                break;
            }
        }
    }
    for (unsigned k = 0; k < 8u && per[k].pc != 0u; k++) {
        printf("routine %06X calls %u insns %u cycles %u\n", per[k].pc, per[k].calls, per[k].insns,
               per[k].cycles);
    }
    printf("liftbench_expect: frame %u, %u calls, %u differ\n", hdr(NB_H_FRAME), calls, bad);
    if (bad != 0u) return 1;
    FILE *out = fopen(argv[4], "wb");
    if (out == NULL) {
        perror(argv[4]);
        return 2;
    }
    put32(out, LB_MAGIC);
    put32(out, calls);
    for (uint32_t c = 0; c < calls; c++) put32(out, sums[c]);
    fclose(out);
    free(rom);
    free(pak);
    free(file);
    return 0;
}
