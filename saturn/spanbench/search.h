/*
 * Where a byte of SoR3's cartridge lies: one list of the uncompressed spans of
 * the open packs, in High WRAM (research/m4.1e-sor3-budget.md, section 6).
 * No Yaul, so the host tests run it (tests/unit/test_spanbench.py).
 */
#ifndef SPANBENCH_SEARCH_H
#define SPANBENCH_SEARCH_H

#include <stdint.h>

/* 12 bytes. Starts and ends both rise from one entry to the next. */
typedef struct {
    uint32_t address; /* in the cartridge */
    uint32_t size;
    const uint8_t *where;
} sor3_span_t;

/* The program's work RAM: 64 KiB. */
extern uint8_t g_wram[];

/* Takes the list, which must stay, and makes the table of 4 KiB pages. */
void sor3_data_open(const sor3_span_t *spans, uint32_t count);
/* Forgets the last span found, so the next lookup searches. */
void sor3_data_forget(void);
/* `len` bytes at a 68000 address. */
const uint8_t *sor3_data(uint32_t addr, uint32_t len);
/* What no span holds: the platform's. A stop, or in the shipping game a late read. */
const uint8_t *sor3_data_missing(uint32_t addr, uint32_t len);

#endif /* SPANBENCH_SEARCH_H */
