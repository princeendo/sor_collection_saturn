/* M4.2e-nemesis: after every Nemesis stream of an edition, is $FFF800-$FFF9FF the same from the
 * cartridge's own 68000 code and from the C? Each stream through both unpackers and the queue's
 * start, on a block of other random bytes each time; from the packs, and (built with
 * -DSOR3_LATE_READS, which opens no pack) from the file for late reads. Host only.
 *
 * tables EDITION.PAK EDITION_ALL.PAK NEM_VDP NEM_RAM QUEUE   (the routines' addresses, hex)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m68k.h"
#include "sat_pak.h"
#include "sor3_b001.h"
#include "sor3_packs.h"

uint8_t g_wram[0x10000], sor3_edition;
static uint8_t g_ref[0x10000], *g_whole;
static size_t g_size;

_Noreturn void sor3_stop(sor3_stop_t why, uint32_t address, uint32_t value) {
    printf("stop %d at $%06X, %u\n", (int)why, (unsigned)address, (unsigned)value);
    exit(1);
}
void sor3_late_read(uint32_t sector, uint8_t *to) {
    const size_t at = (size_t)sector * 2048u, left = g_size - at;
    memcpy(to, g_whole + at, left < SOR3_LATE_SLOT_BYTES ? left : SOR3_LATE_SLOT_BYTES);
}
void sor3_dev_write(uint32_t addr, uint32_t value, uint8_t size) { (void)addr, (void)value, (void)size; }
void sor3_dev_tiles(const uint8_t *from, uint32_t size) { (void)from, (void)size; }

static uint8_t r8(void *c, uint32_t a) {
    (void)c;
    a &= 0xFFFFFFu;
    return a >= 0xFF0000u ? g_ref[a & 0xFFFFu] : a < 0x300000u ? g_whole[a] : 0u;
}
static uint16_t r16(void *c, uint32_t a) { return (uint16_t)(r8(c, a) << 8 | r8(c, a + 1u)); }
static uint32_t r32(void *c, uint32_t a) { return (uint32_t)r16(c, a) << 16 | r16(c, a + 2u); }
static void w8(void *c, uint32_t a, uint8_t v) { /* the VDP and what lies at $600000 go nowhere */
    (void)c;
    if ((a & 0xFF0000u) == 0xFF0000u) g_ref[a & 0xFFFFu] = v;
}
static void w16(void *c, uint32_t a, uint16_t v) { w8(c, a, (uint8_t)(v >> 8)), w8(c, a + 1u, (uint8_t)v); }
static void w32(void *c, uint32_t a, uint32_t v) { w16(c, a, (uint16_t)(v >> 16)), w16(c, a + 2u, (uint16_t)v); }

static uint8_t *load(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) exit(2);
    fseek(f, 0, SEEK_END);
    *size = (size_t)ftell(f);
    rewind(f);
    uint8_t *p = malloc(*size);
    if (p == NULL || fread(p, 1u, *size, f) != *size) exit(2);
    fclose(f);
    return p;
}

static void original(uint32_t pc, uint32_t src) {
    static m68k_bus_t bus = {.read8 = r8, .read16 = r16, .read32 = r32, .write8 = w8, .write16 = w16, .write32 = w32};
    m68k_t cpu;
    m68k_init(&cpu, &bus);
    cpu.sr = 0x2700u;
    cpu.a[7] = 0xFFFE00u;
    cpu.a[0] = src;
    cpu.a[4] = 0x600000u;
    w32(NULL, 0xFFF490u, src);
    w16(NULL, 0xFFF4E8u, 0u);
    w32(NULL, cpu.a[7], 0x200u);
    cpu.pc = pc;
    for (unsigned n = 0u; cpu.pc != 0x200u; n++) {
        m68k_step(&cpu);
        if (cpu.faulted || n > 50000000u) exit(3);
    }
}

int main(int argc, char **argv) {
    if (argc != 6) return 2;
    size_t size;
    g_whole = load(argv[2], &g_size);
#if defined(SOR3_LATE_READS)
    static uint8_t slots[SOR3_LATE_SLOTS * SOR3_LATE_SLOT_BYTES];
    sor3_late_slots = slots;
    (void)size;
#else
    const uint8_t *const file = load(argv[1], &size);
    sat_spak_t all;
    if (sat_spak_open(&all, file, (uint32_t)size) != SAT_SPAK_OK) return 4;
    for (uint32_t i = 0u; i < all.count; i++) {
        const uint8_t *const e = all.index + 16u * i;
        if (!sor3_pack_open(all.data + sor3_be32(e + 8), sor3_be32(e + 12))) return 4;
    }
#endif
    /* The index does not say which streams are maps: there the header's tiles are not the size. */
    unsigned streams = 0u, none = 0u, wrong = 0u, words = 0u, most = 0u, rows = 0u;
    for (const uint8_t *e = g_whole + 0x300000u; e[0] != 0xFFu; e += 6) {
        const uint32_t src = (uint32_t)e[0] << 16 | sor3_be16(e + 1);
        const uint8_t *const head = g_whole + 0x301000u + ((uint32_t)e[3] << 16 | sor3_be16(e + 4));
        if ((sor3_be16(g_whole + src) & 0x7FFFu) * 32u != sor3_be32(head)) continue; /* a map */
#if !defined(SOR3_LATE_READS)
        if (sor3_pack_stream(src, &(uint32_t){0u}) == NULL) {
            none++;
            continue;
        }
#endif
        streams++;
        unsigned mine = 0u;
        for (unsigned way = 0u; way < 3u; way++) {
            for (unsigned i = 0u; i < 0x200u; i++) g_wram[0xF800u + i] = (uint8_t)(rand() >> 7);
            uint8_t before[0x200];
            memcpy(before, &g_wram[0xF800], sizeof before);
            memcpy(g_ref, g_wram, sizeof g_ref);
            original((uint32_t)strtoul(argv[3u + way], NULL, 16), src);
            sor3_w32(0xFFF490u, src);
            sor3_w16(0xFFF4E8u, 0u);
            if (way == 0u) sor3_nemesis_vdp(src);
            if (way == 1u) sor3_nemesis(src, 0xFF0000u);
            if (way == 2u) sor3_queue_start();
            wrong += memcmp(&g_wram[0xF800], &g_ref[0xF800], 0x200u) != 0;
            unsigned changed = 0u;
            for (unsigned i = 0u; i < 0x200u; i += 2u) changed += memcmp(&before[i], &g_ref[0xF800u + i], 2u) != 0;
            if (changed > mine) mine = changed;
        }
        words += mine;
        if (mine > most) most = mine;
        unsigned here = 0u;
        for (const uint8_t *p = g_whole + src + 2u; *p != 0xFFu; p++) here += *p < 0x80u ? (p++, 1u) : 0u;
        if (here > rows) rows = here;
    }
    printf("%u streams three ways: %u wrong; %u in no pack; words changed %u at most, %u in the mean; %u codes at most\n",
           streams, wrong, none, most, words / (streams != 0u ? streams : 1u), rows);
    return wrong != 0u || streams == 0u;
}
