#ifndef MDRT_MD_VDP_H
#define MDRT_MD_VDP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint16_t (*md_vdp_dma_read16_fn)(void *ctx, uint32_t addr);

enum { MD_VRAM_SIZE = 0x10000 };

/*
 * Host census of how a game uses the VDP (EXP-0097): data port reads by
 * target, and register 0 writes that turn horizontal interrupts on.
 */
typedef struct {
    uint32_t vram_reads;
    uint32_t vsram_reads;
    uint32_t cram_reads;
    uint32_t hint_on;
} md_vdp_census_t;

/*
 * The take hook (EXP-0098): a renderer can claim 68000 transfers into
 * VRAM, VSRAM or CRAM (EXP-0099). It is offered the source bytes in bus
 * order (VSRAM and CRAM words as written, before the VDP's masks) with the
 * destination address (for CRAM, the color's byte address 0-0x7E);
 * when it returns true they are not stored in the VDP's memory. Registers,
 * addresses and DMA timing end exactly as without the hook.
 */
/*
 * MD_VDP_TAKE_STORED (EXP-0099): a report, not an offer. VRAM bytes stored
 * without being offered (a ROM-sourced or open-bus DMA run, a fill, a VRAM
 * copy, a display-off burst) are passed with src pointing at them in VRAM,
 * so a renderer can refresh a copy it keeps; the return value is ignored.
 */
enum { MD_VDP_TAKE_VRAM = 0u, MD_VDP_TAKE_VSRAM = 1u, MD_VDP_TAKE_CRAM = 2u, MD_VDP_TAKE_STORED = 3u };
typedef bool (*md_vdp_take_fn)(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes);

typedef struct md_vdp_t {
    /* Caller-provided 64 KiB VRAM, so ports can place it (EXP-0023). */
    uint8_t *vram;
    uint16_t cram[64];
    uint16_t vsram[40];
    uint16_t sat[512];
    uint8_t reg[24];

    /* Control port state */
    bool pending;
    uint8_t code;
    uint16_t addr;
    uint16_t cmd_latch;
    bool dma_fill_pending;

    /* Display and IRQ state */
    uint16_t status;
    uint16_t scanline;
    bool vint_pending;
    bool hint_pending;
    uint8_t hint_counter;
    bool in_vblank;
    bool in_hblank;
    bool pal_mode;

    /* Dirty tracking */
    uint32_t dirty_tiles[64];
    /*
     * A clear bit in mixed_tiles means the 32-byte tile holds fill_byte in
     * every byte, so a VRAM fill can skip or overwrite it without reading
     * the (slow, Low WRAM on the Saturn) VRAM copy first (EXP-0027).
     */
    uint32_t mixed_tiles[64];
    uint8_t fill_byte[MD_VRAM_SIZE / 32];
    bool cram_dirty;
    bool sat_dirty;
    uint64_t dma_bytes_total;
    /*
     * The VDP moves DMA data at once and reports each start here so the bus
     * can model its duration: type 0 is 68000 to CRAM/VSRAM, 1 is 68000 to
     * VRAM (both halt the 68000), 2 is VRAM fill and 3 is VRAM copy. The length
     * counts words for 68000 DMA and bytes for fill and copy.
     */
    bool dma_started;
    uint8_t dma_started_type;
    uint32_t dma_started_len;

    /* 68k DMA source callback */
    md_vdp_dma_read16_fn dma_read16;
    void *dma_ctx;
    /*
     * Optional direct DMA sources with the same mapping as the callback:
     * ROM below 0x400000 (0xFF past rom_size), 64 KiB work RAM mirrored from
     * 0xE00000. When set, VRAM DMA runs as a tight loop (EXP-0023).
     */
    const uint8_t *dma_rom;
    uint32_t dma_rom_size;
    const uint8_t *dma_wram;

    /* Optional census (EXP-0097); NULL after md_vdp_init: nothing counted. */
    md_vdp_census_t *census;
    /*
     * Optional take hook (EXP-0098), NULL after md_vdp_init. Offered: each
     * contiguous run of a 68000 DMA from work RAM to VRAM (word steps), a
     * 68000 DMA from work RAM to VSRAM whose source does not wrap, a
     * work RAM DMA to CRAM wrapping neither its source nor CRAM (otherwise
     * word by word), and each data port word to VRAM, VSRAM or CRAM.
     */
    md_vdp_take_fn take;
    void *take_ctx;
    /*
     * The VRAM bytes [take_lo, take_hi) the hook claims (EXP-0100): VRAM
     * words and stores outside are neither offered nor reported to it.
     * All of VRAM after md_vdp_init and md_vdp_reset; the hook's owner
     * narrows it.
     */
    uint32_t take_lo, take_hi;
} md_vdp_t;

void md_vdp_init(md_vdp_t *vdp, uint8_t vram[static MD_VRAM_SIZE],
                 md_vdp_dma_read16_fn dma_read16, void *dma_ctx);

#ifdef MDRT_TRACE_HOOK
/*
 * Census hook (M2.1a), NULL when unused: a 68000-bus DMA as it starts, with
 * its first source byte address, its length in bytes, the VDP code (target)
 * and the destination address. The source wraps within its 128 KiB window.
 */
extern void (*mdrt_trace_dma)(uint32_t src, uint32_t bytes, uint8_t code, uint16_t dst);
#endif
void md_vdp_reset(md_vdp_t *vdp);

uint16_t md_vdp_ctrl_read16(md_vdp_t *vdp);
void md_vdp_ctrl_write16(md_vdp_t *vdp, uint16_t val);

uint16_t md_vdp_data_read16(md_vdp_t *vdp);
void md_vdp_data_write16(md_vdp_t *vdp, uint16_t val);
/*
 * The common data port write alone: a word to an even VRAM address with no
 * fill pending. Returns false, changing nothing, in any other state; the
 * result is that of md_vdp_data_write16 (EXP-0025).
 */
bool md_vdp_data_write_vram(md_vdp_t *vdp, uint16_t val);
/* Stores into VRAM past the take hook, with a DMA run's tile and sprite
 * cache bookkeeping (EXP-0099); wraps at 64 KiB. */
void md_vdp_store_vram(md_vdp_t *vdp, uint16_t addr, const uint8_t *src, uint32_t bytes);

bool md_vdp_write_stream(md_vdp_t *vdp, const uint8_t *from, uint32_t bytes);

uint16_t md_vdp_hv_read16(const md_vdp_t *vdp, uint16_t line_cycle);

uint16_t md_vdp_width(const md_vdp_t *vdp);
uint16_t md_vdp_height(const md_vdp_t *vdp);
uint16_t md_vdp_ntab(const md_vdp_t *vdp);
uint16_t md_vdp_ntbb(const md_vdp_t *vdp);
uint16_t md_vdp_ntwb(const md_vdp_t *vdp);
uint16_t md_vdp_satb(const md_vdp_t *vdp);
uint16_t md_vdp_hscb(const md_vdp_t *vdp);

#endif /* MDRT_MD_VDP_H */
