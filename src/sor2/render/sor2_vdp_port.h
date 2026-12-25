#ifndef SOR2_VDP_PORT_H
#define SOR2_VDP_PORT_H

/*
 * The Genesis VDP's two ports as a decoder, for SoR2's Saturn build: the
 * game logic's port writes (sor2_dev_write to $C00000 and $C00004) become
 * events for the renderer, in the order the game makes them. No Genesis VDP
 * is emulated: no timing, no FIFO, no DMA time, and no VDP memory is kept
 * here. A DMA completes inside the write that starts it.
 *
 * It decodes what the host reference VDP (tools/host_ref/mdrt/md_vdp.c)
 * does with the same writes; the host check (run_mdrt built with
 * -DMDRT_PORT_CHECK, tools/host_ref/mdrt/vdp_port_check.sh) compares a shadow
 * built from these events with md_vdp's memory at the end of every frame.
 *
 * Plain C11, no Yaul: the host builds it.
 */

#include <stdbool.h>
#include <stdint.h>

/*
 * Where decoded writes go. Every pointer must be set. `ctx` is passed back.
 * Byte data is in 68000 bus order (big-endian words); it is valid only
 * during the call. Events never wrap: a VRAM run ends at $FFFF, a CRAM or
 * VSRAM run at index 63.
 */
typedef struct {
    /* A register write ($8000-$9FFF, registers 0-23), and the registers a
     * DMA leaves behind: 19 and 20 cleared, 21 and 22 the next source. */
    void (*regs)(void *ctx, uint8_t reg, uint8_t value);
    /* `len` bytes stored at VRAM `dest` (even). A data port word to an odd
     * address arrives here byte-swapped at the even address below it. */
    void (*vram)(void *ctx, uint16_t dest, const uint8_t *bytes, uint32_t len);
    /* `n` words for colours `index`..: as written, before the VDP's
     * $0EEE mask. */
    void (*cram)(void *ctx, uint8_t index, const uint8_t *words, uint32_t n);
    /* `n` words for VSRAM entries `index`..: as written, before the $07FF
     * mask. Entries 40-63 do not exist; the VDP drops them. */
    void (*vsram)(void *ctx, uint8_t index, const uint8_t *words, uint32_t n);
    /*
     * A VRAM fill, after the data port word that starts it has been passed
     * to vram() as an ordinary word: for i in 0..len-1, the byte at
     * ((dest + i * inc) & $FFFF) ^ 1 becomes `byte`.
     */
    void (*fill)(void *ctx, uint16_t dest, uint8_t byte, uint32_t len, uint8_t inc);
    /*
     * A VRAM copy, byte by byte in order: for i in 0..len-1, VRAM
     * [(dest + i * inc) & $FFFF] = VRAM[(src + i) & $FFFF], each read after
     * the stores before it.
     */
    void (*copy)(void *ctx, uint16_t dest, uint16_t src, uint32_t len, uint8_t inc);
    void *ctx;
#ifdef SOR1_RENDER
    /*
     * A 68000 DMA to VRAM at an even address and an even increment but 2
     * (SoR1's line scroll table, two DMAs of 256 words every second tick in Stage 3): word i of
     * `words` goes to dest + i * inc, which stays below $10000.
     */
    void (*vram_step)(void *ctx, uint16_t dest, uint8_t inc, const uint8_t *words, uint32_t n);
#endif
} sor2_vdp_sink_t;

/* The decoder's port state (md_vdp_t's fields of the same names). */
typedef struct {
    uint8_t reg[24];
    uint16_t addr;    /* the address register */
    uint16_t latch;   /* the first word of a two-word command */
    uint8_t code;     /* the command code, bits 0-5 (CD0-CD5) */
    bool pending;     /* a first command word is waiting for its second */
    bool fill_pending; /* a fill waits for its data port word */
} sor2_vdp_port_state_t;

/* Counts since init, for checks and profiles. */
typedef struct {
    uint32_t dma_vram;   /* 68000 to VRAM */
    uint32_t dma_cram;   /* 68000 to CRAM */
    uint32_t dma_vsram;  /* 68000 to VSRAM */
    uint32_t dma_none;   /* 68000 DMA with a read code: nothing stored */
    uint32_t fill;
    uint32_t copy;
    uint64_t dma_bytes;  /* source bytes of 68000 DMAs */
    uint32_t data_writes; /* data port words, a fill's first word included */
    uint32_t ctrl_writes; /* control port words */
} sor2_vdp_port_stats_t;

/* Reset the port state (all zero, as md_vdp_reset) and set the sink. */
void sor2_vdp_port_init(const sor2_vdp_sink_t *sink);

/*
 * A 68000 write of `size` (1, 2 or 4) bytes at `addr`. $C00000-$C00003
 * (mirrored every $20 in $C00000-$DFFFFF) is the data port, $C00004-$C00007
 * the control port; anything else there (the PSG at $C00011, the HV counter)
 * is ignored. A byte write reaches the port as the byte in both halves of
 * the word; a long write is two word writes, the high word to `addr` first,
 * then the low word to `addr` + 2.
 */
void sor2_vdp_port_write(uint32_t addr, uint32_t value, uint8_t size);

/*
 * One word to the data port ($C00000): sor2_vdp_port_write(0xC00000, val,
 * 2), with a short path for the common case (a VRAM write with runs on, no
 * fill waiting, the word going on with the run) adds it to the run with no
 * call. On the Saturn each call level stores its registers through the
 * write-through cache: the decoder's call chain cost a word about 230
 * cycles (M2.2b, research/m2.2b-sor2-slice.md).
 */
void sor2_vdp_port_data(uint16_t val);

/*
 * `n` words to the data port, big-endian at `be`: sor2_vdp_port_data on
 * each in turn, except that the words that go on with the current VRAM run
 * at an increment of 2 are copied into it a stretch at a time (M2.2b: a
 * whole-plane redraw's words cost about 170 cycles each one by one).
 */
void sor2_vdp_port_data_words(const uint8_t *be, uint32_t n);

/*
 * Runs on: VRAM words stored at consecutive addresses (data port words, and
 * a 68000 DMA's word-by-word stores) reach vram() as one event of up to 128
 * bytes, sent before any other event or at sor2_vdp_port_flush, so the sink
 * sees the same stores in the same order. Off after init. A caller that
 * reads what the sink holds must flush first.
 */
void sor2_vdp_port_set_runs(bool on);
void sor2_vdp_port_flush(void);

/*
 * The control port read: a fixed $3600 (FIFO empty, no DMA busy, no VBlank,
 * no VInt pending, NTSC). Like the hardware, it cancels a waiting first
 * command word. The only status bit SoR2's lifted code tests is bit 1, DMA
 * busy ($0016F6, sor2_vram_fill's wait after a fill): 0, since a fill
 * completes in the data port write that starts it.
 */
uint16_t sor2_vdp_port_status(void);

const sor2_vdp_port_state_t *sor2_vdp_port_state(void);
const sor2_vdp_port_stats_t *sor2_vdp_port_stats(void);

/*
 * Provided by the build: `len` bytes of 68000 memory at `m68k_addr`, for a
 * 68000 DMA's source. The decoder never asks across a 64 KiB boundary, so
 * work RAM ($E00000-$FFFFFF, a 64 KiB mirror) is one block. The Saturn
 * build maps work RAM to g_wram and cartridge addresses to sor2_data()
 * (sor2_vdp_port_source.c). Never NULL.
 */
const uint8_t *sor2_vdp_port_source(uint32_t m68k_addr, uint32_t len);

/*
 * What a VRAM address holds, from the registers: the sprite table
 * (register 5; 80 entries in H40, 64 in H32), the line scroll table
 * (register 13, 1 KiB), plane A (register 2), plane B (register 4), the
 * window (register 3, only while registers 17 or 18 show it), else tiles.
 * Where they overlap the earlier in that list wins. The renderer claims
 * ranges through it.
 */
typedef enum {
    SOR2_VRAM_TILES = 0,
    SOR2_VRAM_SPRITES,
    SOR2_VRAM_HSCROLL,
    SOR2_VRAM_PLANE_A,
    SOR2_VRAM_PLANE_B,
    SOR2_VRAM_WINDOW,
} sor2_vram_area_t;

/* The area holding `addr`; *end gets the first address past it where the
 * area may change (at most $10000), so a run can be split there. */
sor2_vram_area_t sor2_vdp_port_classify(const uint8_t reg[24], uint16_t addr, uint32_t *end);

#endif
