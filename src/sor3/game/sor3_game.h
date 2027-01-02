#ifndef SOR3_GAME_H
#define SOR3_GAME_H

/*
 * Streets of Rage 3 / Bare Knuckle III game logic as native C (M4.2), for all three
 * editions in one program. Built like src/sor1/game/: the game's own data live in g_wram,
 * the Mega Drive's 64 KiB work RAM at 1:1 offsets, and cartridge data come from the packs
 * through sor3_data(). No 68000 registers, condition codes or cycle counts: a routine takes
 * what its callers pass and returns what they read. How one is lifted and checked:
 * docs/m4.2-lifting-guide.md.
 *
 * Only what every batch needs is here. A routine is declared in its own batch's header,
 * sor3_bNNN.h, which only that batch's author writes.
 */

#include <stdbool.h>
#include <stdint.h>

#include "sor3_data.h"

/* SOR3_COLD_CODE, after a file's includes: the Saturn build compiles the file for size
 * (D-115). For the queue's *_cold.c files. */
#if defined(__sh__) && defined(__GNUC__) && !defined(__clang__)
#define SOR3_COLD_CODE _Pragma("GCC optimize(\"Os\")")
#else
#define SOR3_COLD_CODE
#endif

/* --- editions --- */

enum { SOR3_US, SOR3_JP, SOR3_EU, SOR3_EDITIONS };
/* Set once, when the cartridge's packs are opened. */
extern uint8_t sor3_edition;

/* A name with a value for each edition, used as SOR3_ED(name): every address in the
 * cartridge that a routine holds, and every constant that differs. SOR3_ADDR_ALL is for an
 * address that is the same in all three. */
#define SOR3_ADDR(name, us, jp, eu) static const uint32_t name[SOR3_EDITIONS] = {us, jp, eu}
#define SOR3_VALUE(type, name, us, jp, eu) static const type name[SOR3_EDITIONS] = {us, jp, eu}
#define SOR3_ARG(...) __VA_ARGS__ /* one value with commas in it */
#define SOR3_ED(name) ((name)[sor3_edition])
#define SOR3_ADDR_ALL(name, all) enum { name = (all) }

/* --- the end of the program --- */

typedef enum {
    SOR3_STOP_DATA,   /* no open pack has the bytes: address, length */
    SOR3_STOP_STREAM, /* no such stream: its address, 0 */
    SOR3_STOP_JUMP,   /* a table's or switch's missing case: the USA's jump, the index */
    SOR3_STOP_ENTRY,  /* a routine that is not lifted yet: its address, 0 */
    SOR3_STOP_FAULT,  /* the original itself would run off here: the USA's place, 0 */
} sor3_stop_t;

/* The platform's: the Saturn stops on its diagnostic screen, a parity run fails the
 * replay. Never returns. */
_Noreturn void sor3_stop(sor3_stop_t why, uint32_t address, uint32_t value);

/* The place in a table of `count` for `offset`, which the original adds to the table's
 * address in steps of `step` bytes. `site` is the USA's jump (Japan's own code: its own).
 * An index past the table, or between two entries, stops. */
static inline uint32_t sor3_index(uint32_t site, uint32_t offset, uint32_t step, uint32_t count) {
    if (offset % step != 0u || offset / step >= count) sor3_stop(SOR3_STOP_JUMP, site, offset);
    return offset / step;
}

/* --- work RAM (big-endian, as the 68000 stores it) --- */

/* The program's work RAM: 64 KiB (sor_game_mem.c). */
extern uint8_t g_wram[];

/* Words lie at even addresses, as on the 68000. The parity build stops at an odd one, which
 * would fault on the SH-2, and at an address that is not work RAM's: most often an object's
 * that is 0, where the original reads the cartridge's vectors and the C would read other bytes. */
#if defined(SOR3_CHECKED)
void sor3_bad_address(uint32_t addr);
void sor3_note_write(uint32_t addr, uint32_t size);
static inline void sor3_check(uint32_t addr, uint32_t odd) {
    if ((addr & 0xE00000u) != 0xE00000u || (addr & odd) != 0u) sor3_bad_address(addr);
}
#else
static inline void sor3_check(uint32_t addr, uint32_t odd) { (void)addr, (void)odd; }
static inline void sor3_note_write(uint32_t addr, uint32_t size) { (void)addr, (void)size; }
#endif

static inline uint8_t sor3_r8(uint32_t addr) {
    sor3_check(addr, 0u);
    return g_wram[addr & 0xFFFFu];
}
static inline void sor3_w8(uint32_t addr, uint8_t v) {
    sor3_check(addr, 0u);
    sor3_note_write(addr, 1u);
    g_wram[addr & 0xFFFFu] = v;
}

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
typedef uint16_t __attribute__((may_alias)) sor3_word_t;
static inline uint16_t sor3_r16(uint32_t addr) {
    return *(const sor3_word_t *)(const void *)&g_wram[addr & 0xFFFFu];
}
static inline void sor3_w16(uint32_t addr, uint16_t v) {
    *(sor3_word_t *)(void *)&g_wram[addr & 0xFFFFu] = v;
}
#else
static inline uint16_t sor3_r16(uint32_t addr) {
    sor3_check(addr, 1u);
    const uint8_t *p = &g_wram[addr & 0xFFFFu];
    return (uint16_t)((uint16_t)p[0] << 8 | p[1]);
}
static inline void sor3_w16(uint32_t addr, uint16_t v) {
    sor3_check(addr, 1u);
    sor3_note_write(addr, 2u);
    uint8_t *p = &g_wram[addr & 0xFFFFu];
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}
#endif

/* A word that holds an address, as MOVEA.W reads it: $E100 is $FFFFE100, and 0 stays 0. */
static inline uint32_t sor3_r16_address(uint32_t addr) {
    return (uint32_t)(int32_t)(int16_t)sor3_r16(addr);
}

static inline uint32_t sor3_r32(uint32_t addr) {
    return (uint32_t)sor3_r16(addr) << 16 | sor3_r16(addr + 2u);
}
static inline void sor3_w32(uint32_t addr, uint32_t v) {
    sor3_w16(addr, (uint16_t)(v >> 16));
    sor3_w16(addr + 2u, (uint16_t)v);
}

/* --- cartridge data (sor3_data.c, sor3_packs.c, sor3_late.c) --- */

/* sor3_data() gives bytes; these read numbers out of them, at any address. */
static inline uint16_t sor3_be16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] << 8 | p[1]); }
static inline uint32_t sor3_be32(const uint8_t *p) {
    return (uint32_t)sor3_be16(p) << 16 | sor3_be16(p + 2);
}

/* The parity build gives each lookup's bytes in memory of their own, which it takes back at
 * the fourth later lookup: a read past them, or too late, is an error there. */
#if defined(SOR3_CHECKED) && !defined(SOR3_DATA_ITSELF)
const uint8_t *sor3_checked_data(uint32_t addr, uint32_t len);
const uint8_t *sor3_checked_stream(uint32_t addr, uint32_t offset, uint32_t len);
uint32_t sor3_checked_stream_size(uint32_t addr);
const uint8_t *sor3_checked_stream_table(uint32_t addr);
#define sor3_data(addr, len) sor3_checked_data(addr, len)
#define sor3_stream(addr, offset, len) sor3_checked_stream(addr, offset, len)
#define sor3_stream_size(addr) sor3_checked_stream_size(addr)
#define sor3_stream_table(addr) sor3_checked_stream_table(addr)
#endif

/* --- the platform: provided by the build, not lifted --- */

/* $0011B8 (Japan $002202): the wait for the next frame is sor3_wait_frame(), in sor3_b002.h. */
#include "sor_fiber.h"

/* A device access that the original makes, in its order and size (1, 2 or 4 bytes). */
void sor3_dev_write(uint32_t addr, uint32_t value, uint8_t size);
uint32_t sor3_dev_read(uint32_t addr, uint8_t size);
/* `size` bytes (a multiple of 4) to the VDP's data port, a longword at a time. */
void sor3_dev_tiles(const uint8_t *from, uint32_t size);
/* `n` words to the VDP's data port, one at a time. */
void sor3_dev_cells(const uint8_t *from, uint32_t n);

/* The sound driver, which is not in the lift queue: $1A8008 starts it, $1A8000 is its tick and
 * $1A8004 takes a request, all 32 bits of D0. It answers 0xFFFFFFFF for one that it refuses. */
void sor3_sound_start(void);
void sor3_sound_tick(void);
uint32_t sor3_sound_request(uint32_t request);

#define SOR3_VDP_DATA 0xC00000u
#define SOR3_VDP_CTRL 0xC00004u

#endif /* SOR3_GAME_H */
