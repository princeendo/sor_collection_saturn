/*
 * M2.1b: run Streets of Rage 2's own LZ routine ($0030C0) on the 68000 core
 * for each stream named on stdin ("SRC DST" in hex, one per line) and write
 * "SRC PACKED UNPACKED" plus the output bytes in hex, one stream per line,
 * so tools/pack/pack_sor2.py can compare its unpacker byte for byte.
 *
 * Plain memory only: the cartridge at $000000 and 64 KiB of work RAM at
 * $FF0000 (cleared before each stream); nothing else is mapped.
 *
 *   clang -std=c11 -O2 -Itools/host_ref/mdrt tools/host_ref/mdrt/lz_ref.c \
 *       tools/host_ref/mdrt/m68k.c -o lz_ref
 *   lz_ref ROM < streams.txt > out.txt
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m68k.h"

static uint8_t *s_rom;
static uint32_t s_rom_size;
static uint8_t s_wram[0x10000];

static uint8_t rd8(void *ctx, uint32_t a) {
    (void)ctx;
    a &= 0xFFFFFFu;
    if (a < s_rom_size) return s_rom[a];
    if (a >= 0xFF0000u) return s_wram[a - 0xFF0000u];
    return 0xFFu;
}
static uint16_t rd16(void *ctx, uint32_t a) { return (uint16_t)(rd8(ctx, a) << 8 | rd8(ctx, a + 1u)); }
static uint32_t rd32(void *ctx, uint32_t a) { return (uint32_t)rd16(ctx, a) << 16 | rd16(ctx, a + 2u); }
static void wr8(void *ctx, uint32_t a, uint8_t v) {
    (void)ctx;
    a &= 0xFFFFFFu;
    if (a >= 0xFF0000u) s_wram[a - 0xFF0000u] = v;
}
static void wr16(void *ctx, uint32_t a, uint16_t v) { wr8(ctx, a, (uint8_t)(v >> 8)); wr8(ctx, a + 1u, (uint8_t)v); }
static void wr32(void *ctx, uint32_t a, uint32_t v) { wr16(ctx, a, (uint16_t)(v >> 16)); wr16(ctx, a + 2u, (uint16_t)v); }

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s ROM < streams\n", argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (f == NULL) { perror(argv[1]); return 1; }
    fseek(f, 0, SEEK_END);
    s_rom_size = (uint32_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    s_rom = malloc(s_rom_size);
    if (s_rom == NULL || fread(s_rom, 1, s_rom_size, f) != s_rom_size) { perror(argv[1]); return 1; }
    fclose(f);

    m68k_bus_t bus;
    memset(&bus, 0, sizeof(bus));
    bus.read8 = rd8; bus.read16 = rd16; bus.read32 = rd32;
    bus.write8 = wr8; bus.write16 = wr16; bus.write32 = wr32;
    static m68k_t cpu;
    unsigned src, dst;
    while (scanf("%x %x", &src, &dst) == 2) {
        memset(s_wram, 0, sizeof(s_wram));
        m68k_init(&cpu, &bus);
        cpu.a[0] = src;
        cpu.a[1] = dst;
        cpu.a[7] = 0xFFFFFE00u;
        cpu.sr = 0x2700u;
        m68k_call(&cpu, 0x0030C0u);
        if (cpu.faulted) {
            printf("%06X FAULT\n", src);
            continue;
        }
        const uint32_t n = cpu.a[1] - dst;
        printf("%06X %u %u ", src, cpu.a[0] - src, n);
        for (uint32_t i = 0; i < n; i++) printf("%02X", rd8(NULL, dst + i));
        putchar('\n');
    }
    return 0;
}
