/*
 * Unpack Streets of Rage 1 streams with the cartridge's own 68000 code
 * (M3.1c): the reference tools/pack/pack_sor1.py is checked against. Also SoR3's
 * (tools/pack/verify_sor3_packs.py), whose routines take the same registers.
 *
 * Usage: sor1_unpack_ref ROM [NEM ENI] < LIST > OUT
 * NEM and ENI are the routines' addresses, SoR1's by default.
 * LIST has "nem|eni|kos HEX_ADDRESS" lines. OUT has, for each, the unpacked
 * and packed lengths (big-endian longwords), then the unpacked bytes.
 * The packed length is how far the routine read (its highest A0): with its
 * read-ahead, up to 2 bytes more than the stream has.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m68k.h"

enum {
    ROM_MAX = 0x400000, WRAM = 0xFF0000, WRAM_SIZE = 0x10000,
    OUT_BASE = 0x600000, OUT_SIZE = 0x40000, /* not a Mega Drive address: unpacked data only */
    RETURN_PC = 0x200, STACK = 0xFFFE00
};
static uint8_t g_rom[ROM_MAX], g_wram[WRAM_SIZE], g_out[OUT_SIZE];
static uint32_t g_rom_size, g_out_end;

static uint8_t *at(uint32_t addr, int write) {
    addr &= 0xFFFFFFu;
    if (addr >= WRAM) return &g_wram[addr - WRAM];
    if (addr >= OUT_BASE && addr < OUT_BASE + OUT_SIZE) {
        if (write && addr + 1u - OUT_BASE > g_out_end) g_out_end = addr + 1u - OUT_BASE;
        return &g_out[addr - OUT_BASE];
    }
    if (!write && addr < g_rom_size) return &g_rom[addr];
    fprintf(stderr, "%s outside the unpackers' memory: %06X\n", write ? "write" : "read", (unsigned)addr);
    exit(EXIT_FAILURE);
}
static uint8_t r8(void *c, uint32_t a) { (void)c; return *at(a, 0); }
static uint16_t r16(void *c, uint32_t a) { return (uint16_t)(r8(c, a) << 8 | r8(c, a + 1u)); }
static uint32_t r32(void *c, uint32_t a) { return (uint32_t)r16(c, a) << 16 | r16(c, a + 2u); }
static void w8(void *c, uint32_t a, uint8_t v) { (void)c; *at(a, 1) = v; }
static void w16(void *c, uint32_t a, uint16_t v) { w8(c, a, (uint8_t)(v >> 8)); w8(c, a + 1u, (uint8_t)v); }
static void w32(void *c, uint32_t a, uint32_t v) { w16(c, a, (uint16_t)(v >> 16)); w16(c, a + 2u, (uint16_t)v); }

static void put32(uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) putchar((int)(v >> s & 0xFFu));
}

int main(int argc, char **argv) {
    FILE *f = argc == 2 || argc == 4 ? fopen(argv[1], "rb") : NULL;
    if (f != NULL) {
        g_rom_size = (uint32_t)fread(g_rom, 1, ROM_MAX, f);
        fclose(f);
    }
    if (g_rom_size == 0u) {
        fputs("Usage: sor1_unpack_ref ROM [NEM ENI] < LIST > OUT\n", stderr);
        return EXIT_FAILURE;
    }
    const uint32_t nem_pc = argc == 4 ? (uint32_t)strtoul(argv[2], NULL, 16) : 0x81A4u;
    const uint32_t eni_pc = argc == 4 ? (uint32_t)strtoul(argv[3], NULL, 16) : 0x82D6u;
    m68k_bus_t bus;
    memset(&bus, 0, sizeof(bus));
    bus.read8 = r8; bus.read16 = r16; bus.read32 = r32;
    bus.write8 = w8; bus.write16 = w16; bus.write32 = w32;
    char kind[8];
    unsigned src;
    while (scanf("%7s %x", kind, &src) == 2) {
        m68k_t cpu;
        m68k_init(&cpu, &bus);
        memset(g_wram, 0, sizeof(g_wram));
        memset(g_out, 0, sizeof(g_out));
        g_out_end = 0u;
        cpu.sr = 0x2700u;
        cpu.a[7] = STACK;
        cpu.a[0] = src;
        const int nem = strcmp(kind, "nem") == 0;
        cpu.a[nem ? 4 : 1] = OUT_BASE;
        cpu.pc = nem ? nem_pc : strcmp(kind, "eni") == 0 ? eni_pc : 0x85A2u;
        /* The Nemesis and Enigma routines put A0 back on return: note it at its highest. */
        uint32_t source_end = src;
        w32(NULL, STACK, RETURN_PC);
        for (unsigned n = 0; cpu.pc != RETURN_PC; n++) {
            m68k_step(&cpu);
            if (cpu.faulted || n > 50000000u) {
                fprintf(stderr, "%s %06X: did not return\n", kind, src);
                return EXIT_FAILURE;
            }
            if (cpu.pc != RETURN_PC && cpu.a[0] > source_end && cpu.a[0] < g_rom_size) source_end = cpu.a[0];
        }
        put32(g_out_end);
        put32(source_end - src);
        fwrite(g_out, 1, g_out_end, stdout);
    }
    return EXIT_SUCCESS;
}
