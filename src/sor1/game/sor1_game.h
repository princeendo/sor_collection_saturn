#ifndef SOR1_GAME_H
#define SOR1_GAME_H

/*
 * Streets of Rage (World) game logic as native C (M3.2), built like
 * src/sor2/game/: the game's own data structures live in g_wram, the Mega
 * Drive's 64 KiB work RAM at 1:1 offsets, and cartridge data comes from the
 * packs of tools/pack/pack_sor1.py through sor1_data(). No 68000 registers,
 * condition codes or cycle counts: a routine takes what its callers pass and
 * returns what they read. Each lifted routine is tagged "@routine $XXXXXX".
 */

#include <stdbool.h>
#include <stdint.h>

#include "sat_pak.h"
#include "sor_game_mem.h"

/* --- work RAM (big-endian, as the 68000 stores it) --- */

/* Words sit at even addresses, as on the 68000; SOR1_CHECK_ALIGN (the host
 * parity tests) stops on an odd one, which would fault on the SH-2. */
#if defined(SOR1_CHECK_ALIGN)
#include <stdio.h>
#include <stdlib.h>
static inline void sor1_check_even(uint32_t addr) {
    if ((addr & 1u) != 0u) {
        fprintf(stderr, "sor1: word access at odd address $%06X\n", (unsigned)(addr & 0xFFFFFFu));
        abort();
    }
}
#else
static inline void sor1_check_even(uint32_t addr) { (void)addr; }
#endif

static inline uint8_t sor1_r8(uint32_t addr) { return g_wram[addr & 0xFFFFu]; }
static inline void sor1_w8(uint32_t addr, uint8_t v) { g_wram[addr & 0xFFFFu] = v; }

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
typedef uint16_t __attribute__((may_alias)) sor1_word_t;
static inline uint16_t sor1_r16(uint32_t addr) {
    sor1_check_even(addr);
    return *(const sor1_word_t *)(const void *)&g_wram[addr & 0xFFFFu];
}
static inline void sor1_w16(uint32_t addr, uint16_t v) {
    sor1_check_even(addr);
    *(sor1_word_t *)(void *)&g_wram[addr & 0xFFFFu] = v;
}
#else
static inline uint16_t sor1_r16(uint32_t addr) {
    sor1_check_even(addr);
    const uint8_t *p = &g_wram[addr & 0xFFFFu];
    return (uint16_t)((uint16_t)p[0] << 8 | p[1]);
}
static inline void sor1_w16(uint32_t addr, uint16_t v) {
    sor1_check_even(addr);
    uint8_t *p = &g_wram[addr & 0xFFFFu];
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}
#endif

static inline uint32_t sor1_r32(uint32_t addr) {
    return (uint32_t)sor1_r16(addr) << 16 | sor1_r16(addr + 2u);
}
static inline void sor1_w32(uint32_t addr, uint32_t v) {
    sor1_w16(addr, (uint16_t)(v >> 16));
    sor1_w16(addr + 2u, (uint16_t)v);
}
static inline uint16_t sor1_be16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] << 8 | p[1]); }
static inline uint32_t sor1_be32(const uint8_t *p) {
    return (uint32_t)sor1_be16(p) << 16 | sor1_be16(p + 2);
}

/* --- cartridge data (sor1_data.c) --- */

/* Open CORE.PAK, then PLAYERS.PAK and ART.PAK. Each stays where it is for
 * the whole game (research/m3.1b-sor1-census.md). */
sat_spak_result_t sor1_open_core(const void *blob, uint32_t size);
sat_spak_result_t sor1_open_pack(const void *blob, uint32_t size);

/* `len` bytes at a 68000 address: work RAM for $FF0000 and up, else cartridge
 * bytes. Never NULL: an address no pack holds is a fault, sor1_fault(). */
const uint8_t *sor1_data(uint32_t addr, uint32_t len);

/* The compressed stream that starts at `addr`, unpacked at build time: its
 * bytes, their count in `size`, its packed length in `packed`; NULL if none. */
const uint8_t *sor1_unpacked(uint32_t addr, uint32_t *size, uint32_t *packed);

/* --- platform boundary: provided by the build, not lifted --- */

/* The platform's report of a read outside the packs. The Saturn halts on its
 * diagnostic screen; the host tests record it and return zeros. */
const uint8_t *sor1_fault(uint32_t addr, uint32_t len);
/* Code at `pc` that no lifted routine holds yet: reaching it is an error. */
void sor1_outside_slice(uint32_t pc);
/* The poll of $FFFA00 at $01050C and $01051E, until the VBlank handler
 * clears it. */
void sor1_wait_vblank(void);
/* $072914, the 68000 sound driver's per-frame entry (from $01A0A2 and $01A0A8). */
void sor1_sound_driver(uint32_t entry);
/* A device access the original makes, in its order and size (1, 2 or 4). */
void sor1_dev_write(uint32_t addr, uint32_t value, uint8_t size);
uint32_t sor1_dev_read(uint32_t addr, uint8_t size);

/* --- lifted routines --- */

/* $010502 / $010514: wait for the next frame (the handler's full or short work). */
void sor1_frame_wait(void);
void sor1_frame_wait_short(void);
/* $01069E: put a sound request in the queue at $FFF00A-$FFF00C. */
void sor1_sound_queue(uint8_t request);

#endif
