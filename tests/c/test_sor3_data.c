/* Host test of SoR3's data access (M4.2d): src/sor3/game/sor3_{data,packs,late}.c.
 * argv: "list" PACK...  opens the packs and prints each span of the list; then reads lines
 *                       "ADDRESS LENGTH" and prints whether the bytes are the made-up cartridge's.
 *       "late" FILE     no pack: every read through the slots, against FILE (a *_ALL.PAK).
 *       "codes" HOW STREAM FILE  a Nemesis stream through an unpacker (sor3_sys_b001.c): "ram",
 *                       "vdp" or "queue"; prints what is then at $FFF800-$FFF9FF, $5A before. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SOR3_DATA_ITSELF
#include "sor3_b001.h"
#include "sor3_packs.h"

uint8_t g_wram[0x10000];
uint8_t sor3_edition;
static jmp_buf s_out;
static uint8_t *s_file;
static size_t s_size;

_Noreturn void sor3_stop(sor3_stop_t why, uint32_t address, uint32_t value) {
    (void)address;
    (void)value;
    longjmp(s_out, 1 + (int)why);
}
void sor3_late_read(uint32_t sector, uint8_t *to) {
    memset(to, 0xEE, SOR3_LATE_SLOT_BYTES);
    const size_t at = (size_t)sector * 2048u;
    if (at < s_size) memcpy(to, s_file + at, s_size - at < 4096u ? s_size - at : 4096u);
}

void sor3_dev_write(uint32_t addr, uint32_t value, uint8_t size) { (void)addr, (void)value, (void)size; }
void sor3_dev_tiles(const uint8_t *from, uint32_t size) { (void)from, (void)size; }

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

/* The made-up cartridge's byte (tests/unit/test_sor3_data.py). */
static uint8_t made(uint32_t a) { return (uint8_t)((a * 7u) ^ (a >> 8) ^ (a >> 16)); }

#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); return 1; } } while (0)

#if defined(SOR3_LATE_READS)
static int late(void) {
    static uint8_t slots[SOR3_LATE_SLOTS * SOR3_LATE_SLOT_BYTES];
    sor3_late_slots = slots;
    CHECK(sor3_packs_ready());
    /* Three later lookups leave a pointer's bytes; the fourth takes the slot. */
    const uint8_t *p[5];
    for (uint32_t i = 0; i < 5u; i++) p[i] = sor3_data(0x10000u * (i + 1u) + 2047u, 2048u);
    for (uint32_t i = 1; i < 5u; i++) CHECK(memcmp(p[i], s_file + 0x10000u * (i + 1u) + 2047u, 2048u) == 0);
    CHECK(memcmp(p[0], s_file + 0x10000u + 2047u, 2048u) != 0);
    CHECK(sor3_late_count == 5u && sor3_late_last[0] == 0x507FFu && sor3_late_last[1] == 0x207FFu);
    /* One that is asked again is not the oldest, and is not read again. */
    (void)sor3_data(0x20000u + 2047u, 1u);
    CHECK(sor3_late_count == 5u);
    (void)sor3_data(0x60000u, 1u);
    CHECK(memcmp(p[1], s_file + 0x20000u + 2047u, 2048u) == 0);
    CHECK(sor3_late_count == 6u);
    CHECK(sor3_data(0x2FFFFFu, 1u)[0] == s_file[0x2FFFFFu]);
    /* Streams, in pieces, by the file's index. */
    const uint8_t *const index = s_file + 0x300000u;
    for (uint32_t i = 0; i < 3u; i++) {
        const uint32_t addr = (uint32_t)index[6u * i] << 16 | sor3_be16(index + 6u * i + 1u);
        const uint8_t *const head = s_file + 0x301000u + ((uint32_t)index[6u * i + 3u] << 16 | sor3_be16(index + 6u * i + 4u));
        CHECK(sor3_stream_size(addr) == sor3_be32(head));
        for (uint32_t at = 0; at < sor3_be32(head); at += 1000u) {
            const uint32_t n = sor3_be32(head) - at < 1000u ? sor3_be32(head) - at : 1000u;
            CHECK(memcmp(sor3_stream(addr, at, n), head + 8 + at, n) == 0);
        }
    }
    /* What nobody has stops. */
    static volatile int which;
    static volatile int stops;
    for (which = 0; which < 5; which++) {
        const int why = setjmp(s_out);
        if (why != 0) {
            stops += why == 1 + (int)(which < 3 ? SOR3_STOP_DATA : SOR3_STOP_STREAM);
            continue;
        }
        if (which == 0) (void)sor3_data(0x1000u, 2049u);
        if (which == 1) (void)sor3_data(0x2FFFFFu, 2u);
        if (which == 2) (void)sor3_data(0xA10001u, 1u);
        if (which == 3) (void)sor3_stream_size(0x123455u);
        if (which == 4) (void)sor3_stream((uint32_t)index[0] << 16 | sor3_be16(index + 1), 100000u, 1u);
    }
    CHECK(stops == 5);
    return 0;
}
#else
static int late(void) { return s_file == NULL || s_size == 0u; }
#endif

static int codes(const char *how, uint32_t stream, const char *file) {
    uint8_t *const blob = load(file, &s_size);
#if defined(SOR3_LATE_READS)
    static uint8_t slots[SOR3_LATE_SLOTS * SOR3_LATE_SLOT_BYTES];
    sor3_late_slots = slots;
    s_file = blob;
    (void)sor3_data(stream - 2048u, 1u); /* this slot ends with the stream's sector */
#else
    if (!sor3_pack_open(blob, (uint32_t)s_size)) return 3;
#endif
    if (setjmp(s_out) != 0) return 5;
    memset(&g_wram[0xF800], 0x5A, 0x200u);
    if (strcmp(how, "ram") == 0) sor3_nemesis(stream, 0xFF0000u);
    if (strcmp(how, "vdp") == 0) sor3_nemesis_vdp(stream);
    if (strcmp(how, "queue") == 0) {
        sor3_w32(0xFFF490u, stream);
        sor3_queue_start();
    }
    return fwrite(&g_wram[0xF800], 1u, 0x200u, stdout) == 0x200u ? 0 : 6;
}

int main(int argc, char **argv) {
    if (argc == 5 && strcmp(argv[1], "codes") == 0) return codes(argv[2], (uint32_t)strtoul(argv[3], NULL, 0), argv[4]);
    if (argc == 3 && strcmp(argv[1], "late") == 0) {
        s_file = load(argv[2], &s_size);
        return late();
    }
    for (int i = 2; i < argc; i++) {
        size_t size;
        const uint8_t *const blob = load(argv[i], &size);
        if (!sor3_pack_open(blob, (uint32_t)size)) return 3;
    }
    if (!sor3_packs_ready()) return 4;
    unsigned address, len;
    while (scanf("%u %u", &address, &len) == 2) {
        if (setjmp(s_out) != 0) {
            printf("stop\n");
            continue;
        }
        const uint8_t *const p = sor3_data(address, len);
        uint32_t i = 0;
        while (i < len && p[i] == made(address + i)) i++;
        printf("%s\n", i == len ? "same" : "other");
    }
    return 0;
}
