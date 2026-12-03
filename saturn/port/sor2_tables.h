#ifndef SATURN_PORT_SOR2_TABLES_H
#define SATURN_PORT_SOR2_TABLES_H

/*
 * SoR2's per-frame VDP tables as the renderer's own copies (EXP-0098): the
 * VDP take hook hands them over instead of the emulated VDP storing them,
 * so the conversion reads them here, not from the guest VRAM.
 *
 * Claimed: the sprite table (register 5's base; 640 bytes in H40, 512 in
 * H32), the line scroll table (register 13's base, 1 KiB) and all of
 * VSRAM, by the register values at each call. A run inside a claim is
 * kept and taken; a run that overlaps a claim but is not inside it keeps
 * the overlap and is declined, so the emulated VDP stores all of it too.
 * No Yaul dependency: the host tests build it.
 */

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t sat[0x280];     /* sprite table, bus order */
    uint8_t hscroll[0x400]; /* line scroll table, bus order */
    uint16_t vsram[40];     /* 11-bit values, as the VDP keeps them */
    bool sat_changed;
    bool hs_changed;
    bool vs_changed;
} sor2_tables_t;

extern sor2_tables_t sor2_tables;

/* Empty tables, no flags set (the conversion converts everything on its
 * first frame anyway). A guest reset needs it too: md_vdp_reset keeps the
 * hook but the VDP's memory starts empty. */
void sor2_tables_reset(void);

/* md_vdp_take_fn; ctx is the md_vdp_t * the hook is set on. */
bool sor2_tables_take(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes);

#endif
