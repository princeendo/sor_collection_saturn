/*
 * Function replay harness (EXP-0036): replay captured routine entries on the
 * interpreter (the reference) and on a candidate, and report differences.
 *
 * Usage: replay_run ROM CAPTURES {aot|fault}
 *   aot    the translated code (m68k_aot_run), with the interpreter for
 *          anything it leaves, as the runtime runs it
 *   fault  aot with one work RAM byte flipped at the end (a harness check)
 *
 * Build with the generated translation unit (tools/mdrt/replay.sh). Define
 * REPLAY_NO_MAIN to include only the reference and the comparison.
 */
#include <string.h>

#include "m68k.h"
#include "replay.h"

/* The Mega Drive bus refresh period and master clocks per CPU cycle. */
enum { REPLAY_REFRESH_PERIOD = 128, REPLAY_MCLK_PER_CPU = 7 };

typedef struct {
    replay_result_t *out;
    bool bad; /* an unsupported read, or too many writes to log */
} replay_bus_t;

/* Only accesses the CPU's fast ROM and work RAM paths do not serve land here. */
static uint8_t replay_read8(void *ctx, uint32_t addr) {
    (void)addr;
    ((replay_bus_t *)ctx)->bad = true;
    return 0u;
}
static uint16_t replay_read16(void *ctx, uint32_t addr) {
    (void)addr;
    ((replay_bus_t *)ctx)->bad = true;
    return 0u;
}
static uint32_t replay_read32(void *ctx, uint32_t addr) {
    (void)addr;
    ((replay_bus_t *)ctx)->bad = true;
    return 0u;
}
static void replay_log(void *ctx, uint32_t addr, uint32_t value, uint8_t size) {
    replay_bus_t *bus = ctx;
    if (bus->out->write_count >= sizeof(bus->out->writes) / sizeof(bus->out->writes[0])) {
        bus->bad = true;
        return;
    }
    bus->out->writes[bus->out->write_count++] =
        (replay_write_t){ addr & 0x00FFFFFFu, value, size };
}
static void replay_write8(void *ctx, uint32_t addr, uint8_t val) { replay_log(ctx, addr, val, 1u); }
static void replay_write16(void *ctx, uint32_t addr, uint16_t val) { replay_log(ctx, addr, val, 2u); }
static void replay_write32(void *ctx, uint32_t addr, uint32_t val) { replay_log(ctx, addr, val, 4u); }

static uint32_t replay_wram32(const uint8_t *wram, uint32_t addr) {
    uint32_t v = 0u;
    for (uint32_t i = 0u; i < 4u; i++) {
        v = (v << 8) | wram[(addr + i) & 0xFFFFu];
    }
    return v;
}

static bool replay_in_wram(uint32_t addr) {
    return (addr & 0x00FFFFFFu) >= 0xE00000u;
}

/* Copy `in` to out->end and set up a CPU over that copy. */
static void replay_begin(m68k_t *cpu, replay_bus_t *bus, const uint8_t *rom, uint32_t rom_size,
                         const replay_state_t *in, replay_result_t *out) {
    out->end = *in;
    out->cycles = 0u;
    out->write_count = 0u;
    out->supported = false;
    bus->out = out;
    bus->bad = false;

    m68k_bus_t b = { 0 };
    b.read8 = replay_read8;
    b.read16 = replay_read16;
    b.read32 = replay_read32;
    b.write8 = replay_write8;
    b.write16 = replay_write16;
    b.write32 = replay_write32;
    b.bus_ctx = bus;
    b.fast_rom = rom;
    b.fast_rom_size = rom_size;
    b.fast_wram = out->end.wram;
    m68k_init(cpu, &b);
    memcpy(cpu->d, in->d, sizeof(cpu->d));
    memcpy(cpu->a, in->a, sizeof(cpu->a));
    cpu->sr = in->sr;
    cpu->ssp = in->a[7];
    cpu->usp = in->a[7];
    cpu->pc = in->pc;
    cpu->irq_on_run_only = true;
    cpu->refresh_period = REPLAY_REFRESH_PERIOD;
    cpu->refresh_at = REPLAY_REFRESH_PERIOD;
    cpu->refresh_adjusted_at = UINT64_MAX;
    cpu->subcycle_units = REPLAY_MCLK_PER_CPU;
}

static void replay_end(const m68k_t *cpu, replay_result_t *out) {
    memcpy(out->end.d, cpu->d, sizeof(out->end.d));
    memcpy(out->end.a, cpu->a, sizeof(out->end.a));
    out->end.sr = cpu->sr;
    out->end.pc = cpu->pc & 0x00FFFFFFu;
    out->cycles = cpu->cycles;
}

void replay_reference(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                      uint32_t max_insns, replay_result_t *out) {
    static m68k_t cpu;
    replay_bus_t bus;
    replay_begin(&cpu, &bus, rom, rom_size, in, out);
    if (!replay_in_wram(in->a[7])) {
        return;
    }
    const uint32_t ret = replay_wram32(in->wram, in->a[7]) & 0x00FFFFFFu;
    const uint32_t sp = in->a[7] + 4u;
    for (uint32_t n = 0u; n < max_insns; n++) {
        (void)m68k_step(&cpu);
        if (cpu.faulted || bus.bad) {
            break;
        }
        if ((cpu.pc & 0x00FFFFFFu) == ret && cpu.a[7] == sp) {
            out->supported = true;
            break;
        }
    }
    replay_end(&cpu, out);
}

unsigned replay_compare(const replay_result_t *ref, const replay_result_t *got) {
    unsigned mask = 0u;
    if (memcmp(ref->end.d, got->end.d, sizeof(ref->end.d)) != 0 ||
        memcmp(ref->end.a, got->end.a, sizeof(ref->end.a)) != 0 ||
        ref->end.pc != got->end.pc || ref->supported != got->supported) {
        mask |= 1u;
    }
    if (ref->end.sr != got->end.sr) {
        mask |= 2u;
    }
    if (memcmp(ref->end.wram, got->end.wram, sizeof(ref->end.wram)) != 0) {
        mask |= 4u;
    }
    if (ref->cycles != got->cycles) {
        mask |= 8u;
    }
    bool writes_equal = ref->write_count == got->write_count;
    for (uint32_t i = 0u; writes_equal && i < ref->write_count; i++) {
        const replay_write_t *x = &ref->writes[i];
        const replay_write_t *y = &got->writes[i];
        writes_equal = x->addr == y->addr && x->value == y->value && x->size == y->size;
    }
    if (!writes_equal) {
        mask |= 16u;
    }
    return mask;
}

#ifndef REPLAY_NO_MAIN
#include <stdio.h>
#include <stdlib.h>

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);

enum { REPLAY_MAX_INSNS = 10000000 };
/*
 * The candidate returns here instead of to its caller. Translated code keeps
 * running across a return into the caller's block when both are in one
 * region, so it must not see the real return address. No block starts here.
 */
#define REPLAY_SENTINEL 0x00FFFFFEu

static uint64_t g_insns;     /* candidate instructions in all */
static uint64_t g_stepped;   /* of those, run by the interpreter */

static void candidate_aot(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                          replay_result_t *out) {
    static m68k_t cpu;
    replay_bus_t bus;
    replay_begin(&cpu, &bus, rom, rom_size, in, out);
    m68k_set_aot(&cpu, m68k_aot_run);
    if (!replay_in_wram(in->a[7])) {
        return;
    }
    uint8_t *slot = out->end.wram;
    const uint32_t at = in->a[7] & 0xFFFFu;
    const uint32_t ret = replay_wram32(in->wram, in->a[7]) & 0x00FFFFFFu;
    const uint32_t sp = in->a[7] + 4u;
    for (uint32_t i = 0u; i < 4u; i++) {
        slot[(at + i) & 0xFFFFu] = (uint8_t)(REPLAY_SENTINEL >> (24u - 8u * i));
    }
    while (!cpu.faulted && !bus.bad && cpu.instructions < REPLAY_MAX_INSNS) {
        if ((cpu.pc & 0x00FFFFFFu) == REPLAY_SENTINEL && cpu.a[7] == sp) {
            out->supported = true;
            break;
        }
        if (cpu.aot_run(&cpu, UINT32_C(1) << 24) == 0u) {
            const uint64_t before = cpu.instructions;
            (void)m68k_step(&cpu);
            g_stepped += cpu.instructions - before;
        }
    }
    g_insns += cpu.instructions;
    replay_end(&cpu, out);
    if (out->supported) {
        out->end.pc = ret;
        if (replay_wram32(slot, at) == REPLAY_SENTINEL) {
            for (uint32_t i = 0u; i < 4u; i++) {
                slot[(at + i) & 0xFFFFu] = in->wram[(at + i) & 0xFFFFu];
            }
        }
    }
}

static void candidate_fault(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                            replay_result_t *out) {
    candidate_aot(rom, rom_size, in, out);
    out->end.wram[0] ^= 0x01u;
}

static uint8_t *read_rom(const char *path, size_t *out_size) {
    const size_t max = 4u * 1024u * 1024u;
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        return NULL;
    }
    uint8_t *buf = malloc(max);
    size_t n = buf != NULL ? fread(buf, 1, max, fp) : 0u;
    if (buf == NULL || ferror(fp) || n == 0u || (n == max && fgetc(fp) != EOF)) {
        fprintf(stderr, "%s: cannot read a ROM of at most %zu bytes\n", path, max);
        free(buf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_size = n;
    return buf;
}

int main(int argc, char **argv) {
    replay_candidate_fn candidate = NULL;
    if (argc == 4 && strcmp(argv[3], "aot") == 0) {
        candidate = candidate_aot;
    } else if (argc == 4 && strcmp(argv[3], "fault") == 0) {
        candidate = candidate_fault;
    }
    if (candidate == NULL) {
        fprintf(stderr, "Usage: %s ROM CAPTURES {aot|fault}\n", argv[0]);
        return 2;
    }
    size_t rom_size = 0u;
    uint8_t *rom = read_rom(argv[1], &rom_size);
    if (rom == NULL) {
        return 2;
    }
    FILE *caps = fopen(argv[2], "rb");
    if (caps == NULL) {
        perror(argv[2]);
        free(rom);
        return 2;
    }
    static replay_state_t in;
    static replay_result_t ref;
    static replay_result_t got;
    size_t count = 0u;
    size_t unsupported = 0u;
    size_t different = 0u;
    size_t got_bytes;
    while ((got_bytes = fread(&in, 1, sizeof(in), caps)) == sizeof(in)) {
        replay_reference(rom, (uint32_t)rom_size, &in, REPLAY_MAX_INSNS, &ref);
        if (!ref.supported) {
            unsupported++;
        } else {
            candidate(rom, (uint32_t)rom_size, &in, &got);
            unsigned mask = replay_compare(&ref, &got);
            if (mask != 0u) {
                printf("capture %zu frame %u mask %u\n", count, (unsigned)in.frame, mask);
                different++;
            }
        }
        count++;
    }
    const bool bad_file = ferror(caps) || got_bytes != 0u;
    fclose(caps);
    free(rom);
    if (bad_file) {
        fprintf(stderr, "%s: read error or a partial capture record\n", argv[2]);
        return 2;
    }
    printf("candidate %s insns %llu interpreted %llu\n", argv[3],
           (unsigned long long)g_insns, (unsigned long long)g_stepped);
    printf("captures %zu unsupported %zu different %zu\n", count, unsupported, different);
    return different > 0u ? 1 : 0;
}
#endif
