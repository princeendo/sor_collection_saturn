/*
 * Native routine benchmark (EXP-0044), step 2 on the host: turn the
 * captures of one frame (natbench_capture --frame) into the Saturn
 * program's calls file (saturn/natbench/natbench_format.h).
 *
 * Usage: natbench_pack ROM CAPTURES OUT_FILE [MAX_BYTES]
 *
 * For every capture: replays it on the interpreter with the cartridge
 * served through the bus callbacks, which records the lowest and highest
 * cartridge address and every 4 KiB page read (instruction fetches
 * included), and keeps the instructions, instruction cycles and state at
 * the return. The window is the range read rounded outward to 4 KiB; the
 * file holds only the pages read (natbench_format.h). Then checks, still
 * on the host, that the interpreter and the native routine give the
 * reference's work RAM, registers and SR when the cartridge outside those
 * pages is filled with $A5, and writes the file. Fails if the file would
 * exceed MAX_BYTES (default NB_MAX_FILE).
 *
 * Build: tools/host_ref/mdrt/natbench.sh (with -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN
 * and the tools/host_ref/sor2_lifted_seed/sor2 sources).
 */
#define REPLAY_NO_MAIN
#include "replay_run.c"

#include <stdio.h>
#include <stdlib.h>

#include "natbench_format.h"
#include "sor2/sor2.h"

enum { MAX_CALLS = 512, MAX_INSNS = 10000000, WINDOW_ALIGN = 4096 };

static const uint32_t k_entries[NB_ROUTINES] = {
    0x020D0Eu, 0x020DF4u, 0x021DD8u, 0x021E98u, 0x021F6Au,
};

/* The cartridge through the bus, with the range of addresses read. */
static const uint8_t *g_rom;
static uint32_t g_rom_size;
static uint32_t g_lo = UINT32_MAX;
static uint32_t g_hi;
static bool g_outside;
static uint32_t g_page_reads[0x1000]; /* byte reads per 4 KiB page */

static uint8_t rom_byte(uint32_t a) {
    a &= 0x00FFFFFFu;
    if (a >= g_rom_size) {
        g_outside = true;
        return 0u;
    }
    if (a < g_lo) g_lo = a;
    if (a + 1u > g_hi) g_hi = a + 1u;
    g_page_reads[a / WINDOW_ALIGN]++;
    return g_rom[a];
}
static uint8_t win_read8(void *ctx, uint32_t a) {
    (void)ctx;
    return rom_byte(a);
}
static uint16_t win_read16(void *ctx, uint32_t a) {
    (void)ctx;
    return (uint16_t)(((uint16_t)rom_byte(a) << 8) | rom_byte(a + 1u));
}
static uint32_t win_read32(void *ctx, uint32_t a) {
    (void)ctx;
    return ((uint32_t)win_read16(ctx, a) << 16) | win_read16(ctx, a + 2u);
}

static uint32_t checksum(const uint8_t *wram) {
    uint32_t h = 2166136261u;
    for (uint32_t i = 0u; i < 0x10000u; i += 4u) {
        const uint32_t w = ((uint32_t)wram[i] << 24) | ((uint32_t)wram[i + 1u] << 16) |
                           ((uint32_t)wram[i + 2u] << 8) | wram[i + 3u];
        h = (h ^ w) * 16777619u;
    }
    return h;
}

/* The reference run with the cartridge behind the bus callbacks. */
static void run_measured(const replay_state_t *in, replay_result_t *out, uint64_t *insns) {
    static m68k_t cpu;
    replay_bus_t bus;
    replay_begin(&cpu, &bus, g_rom, g_rom_size, in, out);
    cpu.bus.fast_rom = NULL;
    cpu.bus.fast_rom_size = 0u;
    cpu.bus.read8 = win_read8;
    cpu.bus.read16 = win_read16;
    cpu.bus.read32 = win_read32;
    const uint32_t ret = replay_wram32(in->wram, in->a[7]) & 0x00FFFFFFu;
    const uint32_t sp = in->a[7] + 4u;
    for (uint32_t n = 0u; n < MAX_INSNS; n++) {
        (void)m68k_step(&cpu);
        if (cpu.faulted || bus.bad || g_outside) {
            break;
        }
        if ((cpu.pc & 0x00FFFFFFu) == ret && cpu.a[7] == sp) {
            out->supported = true;
            break;
        }
    }
    replay_end(&cpu, out);
    *insns = cpu.instructions;
}

/* The native routine as the hook calls it, then the RTS. */
static void run_native(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                       replay_result_t *out) {
    static m68k_t cpu;
    replay_bus_t bus;
    replay_begin(&cpu, &bus, rom, rom_size, in, out);
    m68k_native_fn fn = NULL;
    for (uint32_t i = 0u; i < sor2_native_count; i++) {
        if (sor2_natives[i].pc == in->pc) fn = sor2_natives[i].fn;
    }
    if (fn == NULL) {
        return;
    }
    cpu.cycles += fn(&cpu) + 16u;
    cpu.pc = replay_wram32(out->end.wram, cpu.a[7]);
    cpu.a[7] += 4u;
    replay_end(&cpu, out);
    out->supported = !bus.bad && !cpu.faulted;
}

static uint8_t *read_rom(const char *path, size_t *out_size) {
    const size_t max = 4u * 1024u * 1024u;
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        return NULL;
    }
    uint8_t *buf = malloc(max);
    const size_t n = buf != NULL ? fread(buf, 1, max, fp) : 0u;
    fclose(fp);
    if (n == 0u || n == max) {
        fprintf(stderr, "%s: cannot read a cartridge of at most %zu bytes\n", path, max - 1u);
        free(buf);
        return NULL;
    }
    *out_size = n;
    return buf;
}

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static uint32_t align16(uint32_t v) { return (v + 15u) & ~15u; }

int main(int argc, char **argv) {
    if (argc != 4 && argc != 5) {
        fprintf(stderr, "Usage: %s ROM CAPTURES OUT_FILE [MAX_BYTES]\n", argv[0]);
        return 2;
    }
    const uint32_t max_bytes = argc == 5 ? (uint32_t)strtoul(argv[4], NULL, 0) : NB_MAX_FILE;
    size_t rom_size = 0u;
    uint8_t *rom = read_rom(argv[1], &rom_size);
    if (rom == NULL) return 2;
    g_rom = rom;
    g_rom_size = (uint32_t)rom_size;

    FILE *fp = fopen(argv[2], "rb");
    if (fp == NULL) {
        perror(argv[2]);
        return 2;
    }
    static replay_state_t caps[MAX_CALLS];
    static replay_result_t refs[MAX_CALLS];
    static uint64_t insns[MAX_CALLS];
    uint32_t n = 0u;
    while (n < MAX_CALLS && fread(&caps[n], sizeof(caps[n]), 1, fp) == 1u) n++;
    const bool more = fgetc(fp) != EOF;
    fclose(fp);
    if (n == 0u || more) {
        fprintf(stderr, "%s: no captures, or more than %d\n", argv[2], MAX_CALLS);
        return 2;
    }

    int status = 0;
    uint32_t routine_of[MAX_CALLS];
    for (uint32_t i = 0u; i < n; i++) {
        routine_of[i] = NB_ROUTINES;
        for (uint32_t r = 0u; r < NB_ROUTINES; r++) {
            if (caps[i].pc == k_entries[r]) routine_of[i] = r;
        }
        run_measured(&caps[i], &refs[i], &insns[i]);
        if (routine_of[i] == NB_ROUTINES || !refs[i].supported || refs[i].write_count != 0u) {
            fprintf(stderr, "call %u (pc %06X): not a supported call (writes %u, outside %d)\n", i,
                    caps[i].pc, refs[i].write_count, g_outside);
            return 1;
        }
        /* The same run with the cartridge on the fast path must agree. */
        static replay_result_t fast;
        replay_reference(rom, g_rom_size, &caps[i], MAX_INSNS, &fast);
        if (replay_compare(&refs[i], &fast) != 0u) {
            fprintf(stderr, "call %u: the two interpreter runs differ\n", i);
            return 1;
        }
    }
    const uint32_t lo = g_lo / WINDOW_ALIGN * WINDOW_ALIGN;
    const uint32_t hi = (g_hi + WINDOW_ALIGN - 1u) / WINDOW_ALIGN * WINDOW_ALIGN;
    printf("frame %u calls %u cartridge read $%06X-$%06X window [$%06X, $%06X) %u bytes\n",
           caps[0].frame, n, g_lo, g_hi - 1u, lo, hi, hi - lo);
    /*
     * The Saturn program keeps only the pages read, each at its own offset
     * from the window's start in High work RAM's mirrored area, so the
     * window may span up to 2 MiB if no two pages share a place in the
     * 1 MiB of RAM (natbench_format.h).
     */
    static uint32_t pages[NB_MAX_PAGES];
    uint32_t page_count = 0u;
    uint32_t page_bytes_read = 0u;
    static uint8_t used[NB_HIGH_WRAM_SIZE / WINDOW_ALIGN];
    for (uint32_t p = 0u; p < sizeof(g_page_reads) / sizeof(g_page_reads[0]); p++) {
        if (g_page_reads[p] == 0u) continue;
        const uint32_t addr = p * WINDOW_ALIGN;
        printf("page $%06X bytes read %u\n", addr, g_page_reads[p]);
        page_bytes_read += g_page_reads[p];
        const uint32_t slot = ((addr - lo) % NB_HIGH_WRAM_SIZE) / WINDOW_ALIGN;
        if (page_count == NB_MAX_PAGES || used[slot] || hi - lo > NB_MIRROR_SPAN) {
            fprintf(stderr, "the pages read do not fit High work RAM's mirrors (page $%06X)\n", addr);
            return 1;
        }
        used[slot] = 1u;
        pages[page_count++] = addr;
    }
    (void)page_bytes_read;

    /* Host check: every cartridge byte outside those pages poisoned. */
    uint8_t *poisoned = malloc(rom_size);
    if (poisoned == NULL) return 2;
    memset(poisoned, 0xA5, rom_size);
    for (uint32_t k = 0u; k < page_count; k++) {
        memcpy(poisoned + pages[k], rom + pages[k], WINDOW_ALIGN);
    }
    uint32_t native_bad = 0u;
    uint32_t interp_bad = 0u;
    uint32_t native_cycles_off = 0u;
    for (uint32_t i = 0u; i < n; i++) {
        static replay_result_t got;
        replay_reference(poisoned, g_rom_size, &caps[i], MAX_INSNS, &got);
        interp_bad += replay_compare(&refs[i], &got) != 0u;
        run_native(poisoned, g_rom_size, &caps[i], &got);
        const uint64_t want = refs[i].cycles - refs[i].delay_cycles;
        native_cycles_off += got.cycles != want;
        got.cycles = refs[i].cycles;
        if (replay_compare(&refs[i], &got) != 0u) {
            native_bad++;
            printf("call %u native mask %u\n", i, replay_compare(&refs[i], &got));
        }
    }
    printf("host check, cartridge outside the %u pages poisoned: interpreter %u different, "
           "native %u different, native cycles not exact %u\n",
           page_count, interp_bad, native_bad, native_cycles_off);
    if (interp_bad != 0u || native_bad != 0u || native_cycles_off != 0u) status = 1;
    free(poisoned);

    /* Layout. */
    const uint32_t pages_off = align16(NB_HEADER_WORDS * 4u);
    const uint32_t base_off = align16(pages_off + page_count * (4u + WINDOW_ALIGN));
    const uint32_t calls_off = align16(base_off + 0x10000u);
    const uint32_t diffs_off = align16(calls_off + n * NB_CALL_WORDS * 4u);
    static uint8_t diffs[MAX_CALLS * 0x12000u / 64u];
    uint32_t diff_size = 0u;
    uint32_t diff_off[MAX_CALLS];
    uint32_t diff_bytes[MAX_CALLS];
    const uint8_t *base = caps[0].wram;
    for (uint32_t i = 0u; i < n; i++) {
        diff_off[i] = diff_size;
        const uint8_t *w = caps[i].wram;
        uint32_t a = 0u;
        while (a < 0x10000u) {
            if (w[a] == base[a]) {
                a++;
                continue;
            }
            /* A run ends after 8 equal bytes in a row or at 65,535 bytes. */
            uint32_t end = a + 1u;
            uint32_t same = 0u;
            while (end < 0x10000u && end - a < 0xFFFFu && same < 8u) {
                same = w[end] == base[end] ? same + 1u : 0u;
                end++;
            }
            end -= same;
            const uint32_t len = end - a;
            const uint32_t need = 4u + ((len + 3u) & ~3u);
            if (diff_size + need > sizeof(diffs)) {
                fprintf(stderr, "diffs too large\n");
                return 1;
            }
            put32(diffs + diff_size, (a << 16) | len);
            memcpy(diffs + diff_size + 4u, w + a, len);
            memset(diffs + diff_size + 4u + len, 0, ((len + 3u) & ~3u) - len);
            diff_size += need;
            a = end;
        }
        diff_bytes[i] = diff_size - diff_off[i];
    }
    const uint32_t file_size = align16(diffs_off + diff_size);
    printf("file: pages %u + base 65536 + calls %u + diffs %u = %u bytes (limit %u)\n",
           page_count * (4u + WINDOW_ALIGN),
           n * NB_CALL_WORDS * 4u, diff_size, file_size, max_bytes);
    if (file_size > max_bytes) {
        fprintf(stderr, "the calls file does not fit: %u > %u bytes\n", file_size, max_bytes);
        return 1;
    }
    uint8_t *file = calloc(1u, file_size);
    if (file == NULL) return 2;
    const uint32_t header[NB_HEADER_WORDS] = {
        [NB_H_MAGIC] = NB_MAGIC,        [NB_H_VERSION] = NB_VERSION,
        [NB_H_FRAME] = caps[0].frame,   [NB_H_CALL_COUNT] = n,
        [NB_H_WIN_LO] = lo,             [NB_H_WIN_HI] = hi,
        [NB_H_PAGE_COUNT] = page_count, [NB_H_PAGES_OFF] = pages_off,
        [NB_H_BASE_OFF] = base_off,
        [NB_H_CALLS_OFF] = calls_off,   [NB_H_DIFFS_OFF] = diffs_off,
        [NB_H_FILE_SIZE] = file_size,   [NB_H_ROM_SIZE] = g_rom_size,
    };
    for (uint32_t k = 0u; k < NB_HEADER_WORDS; k++) put32(file + 4u * k, header[k]);
    for (uint32_t k = 0u; k < page_count; k++) {
        uint8_t *p = file + pages_off + k * (4u + WINDOW_ALIGN);
        put32(p, pages[k]);
        memcpy(p + 4u, rom + pages[k], WINDOW_ALIGN);
    }
    memcpy(file + base_off, base, 0x10000u);
    memcpy(file + diffs_off, diffs, diff_size);

    uint64_t r_calls[NB_ROUTINES] = { 0 }, r_insns[NB_ROUTINES] = { 0 }, r_cyc[NB_ROUTINES] = { 0 };
    for (uint32_t i = 0u; i < n; i++) {
        uint32_t rec[NB_CALL_WORDS] = { 0 };
        const replay_state_t *c = &caps[i];
        const replay_result_t *r = &refs[i];
        const uint32_t cyc = (uint32_t)(r->cycles - r->delay_cycles);
        rec[NB_C_PC] = c->pc;
        rec[NB_C_ROUTINE] = routine_of[i];
        rec[NB_C_SR] = c->sr;
        rec[NB_C_DIFF_OFF] = diff_off[i];
        rec[NB_C_DIFF_BYTES] = diff_bytes[i];
        rec[NB_C_REF_INSNS] = (uint32_t)insns[i];
        rec[NB_C_REF_CYCLES] = cyc;
        rec[NB_C_REF_CHK] = checksum(r->end.wram);
        rec[NB_C_END_PC] = r->end.pc;
        rec[NB_C_END_SR] = r->end.sr;
        for (unsigned k = 0u; k < 8u; k++) {
            rec[NB_C_D + k] = c->d[k];
            rec[NB_C_A + k] = c->a[k];
            rec[NB_C_END_D + k] = r->end.d[k];
            rec[NB_C_END_A + k] = r->end.a[k];
        }
        for (uint32_t k = 0u; k < NB_CALL_WORDS; k++) {
            put32(file + calls_off + (i * NB_CALL_WORDS + k) * 4u, rec[k]);
        }
        printf("call %2u %06X insns %5u cycles %6u chk %08X diff %u\n", i, c->pc,
               (unsigned)insns[i], cyc, rec[NB_C_REF_CHK], diff_bytes[i]);
        r_calls[routine_of[i]]++;
        r_insns[routine_of[i]] += insns[i];
        r_cyc[routine_of[i]] += cyc;
    }
    for (uint32_t r = 0u; r < NB_ROUTINES; r++) {
        printf("routine %06X calls %llu insns %llu cycles %llu\n", k_entries[r],
               (unsigned long long)r_calls[r], (unsigned long long)r_insns[r],
               (unsigned long long)r_cyc[r]);
    }
    FILE *out = fopen(argv[3], "wb");
    if (out == NULL || fwrite(file, 1u, file_size, out) != file_size || fclose(out) != 0) {
        perror(argv[3]);
        return 2;
    }
    free(file);
    free(rom);
    return status;
}
