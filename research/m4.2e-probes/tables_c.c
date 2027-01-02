/* The C's side of routes.c: the lifted unpacker with the file for late reads. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sor3_b001.h"
#include "sor3_packs.h"

void tables_open(const char *all);
void tables_make(uint32_t stream, uint8_t *block);

uint8_t g_wram[0x10000], sor3_edition;
static uint8_t s_all[6u << 20];
static size_t s_size;

_Noreturn void sor3_stop(sor3_stop_t why, uint32_t address, uint32_t value) {
    fprintf(stderr, "stop %d at $%06X, %u\n", (int)why, (unsigned)address, (unsigned)value);
    exit(6);
}
void sor3_late_read(uint32_t sector, uint8_t *to) { memcpy(to, s_all + sector * 2048u, SOR3_LATE_SLOT_BYTES); }
void sor3_dev_write(uint32_t addr, uint32_t value, uint8_t size) { (void)addr, (void)value, (void)size; }
void sor3_dev_tiles(const uint8_t *from, uint32_t size) { (void)from, (void)size; }

void tables_open(const char *all) {
    static uint8_t slots[SOR3_LATE_SLOTS * SOR3_LATE_SLOT_BYTES];
    FILE *const f = all != NULL ? fopen(all, "rb") : NULL;
    if (f == NULL || (s_size = fread(s_all, 1u, sizeof s_all, f)) == 0u) exit(7);
    fclose(f);
    sor3_late_slots = slots;
}

void tables_make(uint32_t stream, uint8_t *block) {
    memcpy(&g_wram[0xF800], block, 0x200u);
    sor3_nemesis_vdp(stream);
    memcpy(block, &g_wram[0xF800], 0x200u);
}
