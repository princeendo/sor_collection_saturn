/*
 * The sound driver's internals shared by the files of src/sor2/sound: the device
 * sink, the channel state and the routines one file calls in another.
 *
 * The driver keeps its state in work RAM from $FFA000 (A5 in the 68000
 * code): a header of $14 bytes, then $A0-byte channel blocks (A6).
 *
 * Registers. The 68000 code passes a few registers from one routine to the
 * next; they are the fields of snd_ch_t. A6 is the channel block, A0 the
 * sequence pointer while commands are read, D7 the channel (FM: 0-2 or 4-5,
 * the part's channel after the entry subtracts 4; PSG: the latch bits $80,
 * $A0, $C0, or $E0 for noise; the sample channel: 6; bit 31 set on an
 * effect channel), A3 the YM2612 part's port (0 or 2; port 0 is A4, part 1,
 * where $22, $27 and $28 go). D0 is carried too: an FM channel with an
 * instrument request while an effect has its port stores the D0 it was left
 * (MOVE.W D0,8(A6) at $04198E), which may come from an earlier channel of
 * the same entry. Both entries start it at 0 (the parity harness calls them
 * with D0 = 0; the native game keeps no registers) and every routine here
 * updates it as the original does (byte, word or long).
 */
#ifndef SOR2_SND_INT_H
#define SOR2_SND_INT_H

#include <stdbool.h>
#include <stdint.h>

#include "sor2_game.h"
#include "sor2_snd.h"

enum {
    SND_HDR = 0x00FFA000u, /* A5 */
};

/* Where the driver's device traffic goes (sor2_snd_set_io). */
extern sor2_snd_io_t sor2_snd_io;

typedef struct {
    uint32_t a6;
    uint32_t a0;
    uint32_t d7;
    uint32_t d0;
    uint8_t part; /* A3 for an FM channel: YM port 0 (part 1) or 2 (part 2) */
} snd_ch_t;

/* D0's low byte or low word replaced, as MOVE.B / MOVE.W leave it. */
static inline void snd_d0_b(snd_ch_t *c, uint8_t v) { c->d0 = (c->d0 & 0xFFFFFF00u) | v; }
static inline void snd_d0_w(snd_ch_t *c, uint16_t v) { c->d0 = (c->d0 & 0xFFFF0000u) | v; }

/* D7's low byte replaced (MOVE.B, ADD.B on D7). */
static inline void snd_d7_b(snd_ch_t *c, uint8_t v) { c->d7 = (c->d7 & 0xFFFFFF00u) | v; }
static inline bool snd_effect(const snd_ch_t *c) { return (c->d7 & 0x80000000u) != 0u; }
/* Bit 6 of +$01: an effect has the channel's port; nothing is written. */
static inline bool snd_masked(const snd_ch_t *c) { return (sor2_r8(c->a6 + 0x01u) & 0x40u) != 0u; }

/* BSET / BCLR on a work RAM byte: whether the bit was set before. */
static inline bool snd_bset(uint32_t addr, uint8_t mask) {
    const uint8_t v = sor2_r8(addr);
    sor2_w8(addr, (uint8_t)(v | mask));
    return (v & mask) != 0u;
}
static inline bool snd_bclr(uint32_t addr, uint8_t mask) {
    const uint8_t v = sor2_r8(addr);
    sor2_w8(addr, (uint8_t)(v & ~mask));
    return (v & mask) != 0u;
}
/* SUBQ.B #1 on a work RAM byte: the new value. */
static inline uint8_t snd_dec8(uint32_t addr) {
    const uint8_t v = (uint8_t)(sor2_r8(addr) - 1u);
    sor2_w8(addr, v);
    return v;
}
static inline uint8_t snd_ror8(uint8_t v, unsigned n) { return (uint8_t)((v >> n) | (v << (8u - n))); }
static inline uint8_t snd_hdr(uint32_t off) { return sor2_r8(SND_HDR + off); }

/* A byte the driver reads through A0/A1: sequences and instruments (cartridge or work RAM). */
static inline uint8_t snd_rd8(uint32_t addr) { return sor2_data(addr & 0xFFFFFFu, 1u)[0]; }

/*
 * One YM2612 register write as the original makes it with the Z80 bus held:
 * the Z80's busy flag ($A01FFD) read until bit 7 is clear (the original
 * releases the bus and retries), then the register byte to `port` and the
 * value to `port` + 1.
 */
static inline void snd_ym_write(uint8_t port, uint8_t reg, uint8_t val) {
    while ((sor2_snd_io.z80_r8(sor2_snd_io.ctx, 0x1FFDu) & 0x80u) != 0u) {
    }
    sor2_snd_io.ym(sor2_snd_io.ctx, port, reg);
    sor2_snd_io.ym(sor2_snd_io.ctx, (uint8_t)(port + 1u), val);
}

/* A write to the PSG (A3 = $C00011). */
static inline void snd_psg_write(uint8_t v) { sor2_snd_io.psg(sor2_snd_io.ctx, v); }

/* --- sor2_snd_fm.c --- */
void sor2_snd_z80_load(void);                  /* $040D80: the Z80 program from $0559C2 */
void snd_fm_channel(snd_ch_t *c);              /* $040E46 */
/* $041646: release rates of the channel's operators to $FF ($80 + D7.B, step 4) on A3.
 * Leaves D0 = $0000FFFF and D1 = $FFFFFFFF; D7 as it was. */
void snd_fm_release(snd_ch_t *c);
void snd_fm_volume(snd_ch_t *c);               /* $041A9A: total levels; carriers get D0.B */
void snd_fm_sequence_end(snd_ch_t *c);         /* $041CA4 */

/* --- sor2_snd_psg.c --- */
void snd_psg_channel(snd_ch_t *c);             /* $042030 */
void snd_psg_cmd(snd_ch_t *c, uint32_t target); /* the PSG-only command handlers */

/* --- sor2_snd_dac.c --- */
void snd_dac_channel(snd_ch_t *c);             /* $04262E */
void snd_dac_cmd(snd_ch_t *c, uint32_t target); /* the sample channel's own command handlers */

/* --- sor2_snd_cmd.c --- */
void snd_mod_reset(snd_ch_t *c);               /* $040DE4 */
void snd_mod_step(snd_ch_t *c);                /* $040E08 */
uint32_t snd_psg_scale(const snd_ch_t *c, uint32_t d0); /* $041F00 */
/* The music fade from the header flags (FM $041060, sample $0426CC, PSG $0421C6, the same code
 * thrice): true when it ends at the step that reloads the wait (+$71) and asks for the volume. */
bool snd_fade(snd_ch_t *c);
/* The command byte `op` ($F0-$FF) through the word table at `table` (JSR table + word). */
void snd_command(snd_ch_t *c, uint32_t table, uint8_t op);
/* The handler at `target`, as the dispatch's JSR reaches it. */
void snd_jsr(snd_ch_t *c, uint32_t target);

/* The driver runs once a frame: on the SH-2 it is compiled for size, which
 * keeps SOR2.BIN's __end under its limit (2.2 KiB less, M2.3-audio). */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("Os")
#endif

#endif
