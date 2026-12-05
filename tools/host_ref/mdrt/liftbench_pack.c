/*
 * LIFTBENCH packer (M2.2b; saturn/liftbench/liftbench.h). Host only: links
 * the 68000 interpreter as the reference, never a Saturn build.
 *
 * Usage: liftbench_pack ROM CORE_US.PAK CAPTURES LIFT.BIN
 *
 * CAPTURES holds replay_state_t records (replay.h) of one frame's calls, in
 * call order (natbench_capture --frame, entries from NATBENCH_ENTRIES).
 * Every call is run on the reference (replay_reference) and on the lifted
 * routine (lift_call, cartridge data from CORE_US.PAK), and compared as
 * tests/parity/sor2_parity.c does: all of work RAM but the reference's dead
 * stack, the values the routine returns, no device write by the reference
 * and no read outside CORE_US.PAK. LIFT.BIN is written only when every call
 * agrees. Prints the reference's 68000 cycles per entry.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "liftbench.h"
#include "replay.h"
#include "sat_pak.h"
#include "sor_game_mem.h"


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

static uint8_t g_out[LB_MAX_FILE];
static size_t g_used;

static void put32_at(size_t at, uint32_t v) {
    g_out[at] = (uint8_t)(v >> 24);
    g_out[at + 1u] = (uint8_t)(v >> 16);
    g_out[at + 2u] = (uint8_t)(v >> 8);
    g_out[at + 3u] = (uint8_t)v;
}

static int room(size_t bytes) {
    if (g_used + bytes > sizeof g_out) {
        fprintf(stderr, "LIFT.BIN over %u bytes\n", LB_MAX_FILE);
        return 0;
    }
    return 1;
}

static void align16(void) { g_used = (g_used + 15u) & ~(size_t)15u; }

int main(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s ROM CORE_US.PAK CAPTURES LIFT.BIN\n", argv[0]);
        return 2;
    }
    size_t rom_size, pak_size, caps_size;
    uint8_t *rom = read_file(argv[1], &rom_size);
    uint8_t *pak = read_file(argv[2], &pak_size);
    uint8_t *caps_file = read_file(argv[3], &caps_size);
    if (pak_size > SOR_GAME_CORE_PAK_SIZE) {
        fprintf(stderr, "%s: %zu bytes, more than g_core_pak\n", argv[2], pak_size);
        return 2;
    }
    memcpy(g_core_pak, pak, pak_size);
    if (sor2_open_core(g_core_pak, (uint32_t)pak_size) != SAT_SPAK_OK) {
        fprintf(stderr, "%s: not a valid SPAK\n", argv[2]);
        return 2;
    }
    const replay_state_t *caps = (const replay_state_t *)(void *)caps_file;
    const size_t calls = caps_size / sizeof *caps;
    if (calls == 0u || calls > LB_MAX_CALLS || caps_size % sizeof *caps != 0u) {
        fprintf(stderr, "%s: %zu calls (1..%u)\n", argv[3], calls, LB_MAX_CALLS);
        return 2;
    }

    const size_t base_off = 4u * LB_HEADER_WORDS;
    const size_t calls_off = base_off + 0x10000u;
    g_used = calls_off + 4u * LB_CALL_WORDS * calls;
    align16();
    const size_t diffs_off = g_used;
    if (!room(0u)) return 2;
    memcpy(g_out + base_off, caps[0].wram, 0x10000u);

    static replay_result_t ref;
    struct { uint32_t pc, calls; uint64_t cycles; } per[32] = {{0}};
    unsigned bad = 0;
    for (size_t c = 0; c < calls; c++) {
        const replay_state_t *in = &caps[c];
        const uint32_t pc = in->pc & 0x00FFFFFFu;
        memset(&ref, 0, sizeof ref);
        replay_reference(rom, (uint32_t)rom_size, in, 1000000u, &ref);
        const char *why = NULL;
        if (!ref.supported) why = "reference did not return";
        else if (ref.write_count != 0u) why = "reference wrote a device";
        memcpy(g_wram, in->wram, sizeof in->wram);
        g_faults = 0u;
        lb_result_t result = 0u;
        if (why == NULL && !lift_call(pc, in->a, in->d, &result)) why = "entry not lifted";
        if (why == NULL && g_faults != 0u) why = "read outside CORE_US.PAK";
        if (why == NULL && result != lb_reference_result(pc, ref.end.d, ref.end.a, ref.end.sr)) why = "returned value differs";
        if (why == NULL) {
            const uint32_t dead_lo = ref.stack_low & 0xFFFFu, dead_hi = in->a[7] & 0xFFFFu;
            for (uint32_t i = 0; i < 0x10000u && why == NULL; i++) {
                if ((i < dead_lo || i >= dead_hi) && g_wram[i] != ref.end.wram[i]) why = "work RAM differs";
            }
        }
        if (why != NULL) {
            if (bad++ < 5u) printf("call %zu $%06X: %s\n", c, pc, why);
            continue;
        }
        /* The diffs from base: runs of differing bytes, joined across gaps
         * shorter than a run header. */
        const size_t diff_start = g_used;
        for (uint32_t i = 0; i < 0x10000u;) {
            if (in->wram[i] == caps[0].wram[i]) {
                i++;
                continue;
            }
            uint32_t end = i + 1u, same = 0u;
            for (uint32_t j = i + 1u; j < 0x10000u && end - i < 0xFFFFu; j++) {
                if (in->wram[j] != caps[0].wram[j]) {
                    end = j + 1u;
                    same = 0u;
                } else if (++same > 4u) {
                    break;
                }
            }
            const uint32_t len = end - i;
            if (!room(4u + ((len + 3u) & ~3u))) return 2;
            put32_at(g_used, i << 16 | len);
            memcpy(g_out + g_used + 4u, in->wram + i, len);
            g_used += 4u + ((len + 3u) & ~3u);
            i = end;
        }
        const size_t rec = calls_off + 4u * LB_CALL_WORDS * c;
        const uint32_t cycles = (uint32_t)(ref.cycles - ref.delay_cycles);
        put32_at(rec + 4u * LB_C_PC, pc);
        for (unsigned k = 0; k < 8u; k++) put32_at(rec + 4u * (LB_C_A + k), in->a[k]);
        put32_at(rec + 4u * LB_C_DIFF_OFF, (uint32_t)(diff_start - diffs_off));
        put32_at(rec + 4u * LB_C_DIFF_BYTES, (uint32_t)(g_used - diff_start));
        put32_at(rec + 4u * LB_C_REF_CYCLES, cycles);
        put32_at(rec + 4u * LB_C_CHECKSUM, lb_checksum(g_wram));
        put32_at(rec + 4u * LB_C_RESULT, result);
        for (unsigned k = 0; k < 8u; k++) put32_at(rec + 4u * (LB_C_D + k), in->d[k]);
        for (unsigned k = 0; k < 32u; k++) {
            if (per[k].pc == 0u || per[k].pc == pc) {
                per[k].pc = pc;
                per[k].calls++;
                per[k].cycles += cycles;
                break;
            }
        }
    }
    align16();
    put32_at(4u * LB_H_MAGIC, LB_MAGIC);
    put32_at(4u * LB_H_CALL_COUNT, (uint32_t)calls);
    put32_at(4u * LB_H_FRAME, caps[0].frame);
    put32_at(4u * LB_H_BASE_OFF, (uint32_t)base_off);
    put32_at(4u * LB_H_CALLS_OFF, (uint32_t)calls_off);
    put32_at(4u * LB_H_DIFFS_OFF, (uint32_t)diffs_off);
    put32_at(4u * LB_H_FILE_SIZE, (uint32_t)g_used);
    uint64_t all = 0u;
    for (unsigned k = 0; k < 32u && per[k].pc != 0u; k++) {
        printf("routine %06X calls %u cycles %llu\n", per[k].pc, per[k].calls,
               (unsigned long long)per[k].cycles);
        all += per[k].cycles;
    }
    printf("liftbench_pack: frame %u, %zu calls, %llu 68000 cycles, %u differ, %zu bytes\n",
           caps[0].frame, calls, (unsigned long long)all, bad, g_used);
    if (bad != 0u) return 1;
    FILE *out = fopen(argv[4], "wb");
    if (out == NULL || fwrite(g_out, 1u, g_used, out) != g_used || fclose(out) != 0) {
        perror(argv[4]);
        return 2;
    }
    free(rom);
    free(pak);
    free(caps_file);
    return 0;
}
