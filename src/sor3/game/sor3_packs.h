#ifndef SOR3_PACKS_H
#define SOR3_PACKS_H

/*
 * For the loader, not for lifted code: which packs are open, and late reads. No Yaul.
 */
#include <stdbool.h>
#include <stdint.h>

/* The core, two players, the songs and a place's four. (The parity run opens all.) */
#ifndef SOR3_PACKS_MAX
#define SOR3_PACKS_MAX 8u
#endif
/* Japan's 4.7 with Axel and Blaze (research/m4.1e-sor3-budget.md, section 6). */
#ifndef SOR3_SPANS_MAX
#define SOR3_SPANS_MAX 1002u
#endif

/* Opens one pack of US.PAK, JP.PAK or EU.PAK, which must stay where it is until it is
 * closed. False: not a pack, or too many. */
bool sor3_pack_open(const void *blob, uint32_t size);
void sor3_pack_close(const void *blob);
/* After opening and closing: makes the list that sor3_data() searches. False: too long. */
bool sor3_packs_ready(void);

/* The stream at `addr` in the open packs: its unpacked bytes, or NULL. */
const uint8_t *sor3_pack_stream(uint32_t addr, uint32_t *size);

/* Late reads, in the shipping game only (SOR3_LATE_READS): what no open pack has comes from
 * the edition's *_ALL.PAK (tools/pack/pack_sor3.py), 4 KiB at a time, into four slots. */
#define SOR3_LATE_SLOTS      4u
#define SOR3_LATE_SLOT_BYTES 4096u
/* The slots: 0x002CB000 on the Saturn (`late` in tools/pack/sor3_layout.json). */
extern uint8_t *sor3_late_slots;
/* The platform's: 4,096 B of the file from 2,048 B sector `sector`; past the file's end
 * anything. Before it the loader ends a pack read under way that holds the address, and
 * waits as section 8 of the budget says. */
void sor3_late_read(uint32_t sector, uint8_t *to);
/* For the gate, which must find 0: how many reads, and the last four offsets in the file. */
extern uint32_t sor3_late_count, sor3_late_last[4];

#endif /* SOR3_PACKS_H */
