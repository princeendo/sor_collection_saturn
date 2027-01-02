/*
 * Where a byte of SoR3's cartridge lies: one list of the uncompressed spans of
 * the open packs, in High WRAM (research/m4.1e-sor3-budget.md, section 6).
 * No Yaul, so the host tests run it (tests/unit/test_spanbench.py). The span bench
 * (saturn/spanbench) times this same file: time it again after any change here.
 */
#ifndef SOR3_DATA_H
#define SOR3_DATA_H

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
/* `len` bytes (at most 2,048) at a 68000 address, for reads by byte: an address can be odd.
 * The pointer is good for these `len` bytes only, and only through three later lookups of
 * sor3_data() or sor3_stream(): in the shipping game it can lie in a slot of the late reads. */
const uint8_t *sor3_data(uint32_t addr, uint32_t len);
/* What no span holds (sor3_late.c): a stop, or in the shipping game a late read. */
const uint8_t *sor3_data_missing(uint32_t addr, uint32_t len);

/* The compressed stream that starts at `addr`, unpacked when the packs were made (sor3_late.c).
 * Its size, and a piece of it, of at most 2,048 B, good as long as sor3_data()'s. The first ask
 * for a stream counts as three lookups. An Enigma map is as if unpacked with nothing to add:
 * the caller's word is still to be added to each word. */
uint32_t sor3_stream_size(uint32_t addr);
const uint8_t *sor3_stream(uint32_t addr, uint32_t offset, uint32_t len);
/* A Nemesis stream's code table as the cartridge has it, packed, to its $FF. Good as long. */
const uint8_t *sor3_stream_table(uint32_t addr);

#endif /* SOR3_DATA_H */
