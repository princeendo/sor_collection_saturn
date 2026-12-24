#ifndef VDP_PORT_SHADOW_H
#define VDP_PORT_SHADOW_H

/*
 * Host checks only: a sink for the SoR2 VDP port decoder
 * (src/sor2/render/sor2_vdp_port.h) that keeps the Genesis VDP's memory and
 * registers as md_vdp_t does (VRAM bytes in bus order, CRAM masked $0EEE,
 * VSRAM masked $07FF), so the two can be compared byte for byte.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "md_vdp.h"
#include "../../../src/sor2/render/sor2_vdp_port.h"

typedef struct {
    uint8_t vram[MD_VRAM_SIZE];
    uint16_t cram[64];
    uint16_t vsram[40];
    uint8_t reg[24];
} vdp_shadow_t;

static void vdp_shadow_regs(void *ctx, uint8_t reg, uint8_t value) {
    ((vdp_shadow_t *)ctx)->reg[reg] = value;
}

static void vdp_shadow_vram(void *ctx, uint16_t dest, const uint8_t *bytes, uint32_t len) {
    memcpy(((vdp_shadow_t *)ctx)->vram + dest, bytes, len);
}

static void vdp_shadow_cram(void *ctx, uint8_t index, const uint8_t *words, uint32_t n) {
    vdp_shadow_t *sh = (vdp_shadow_t *)ctx;
    for (uint32_t i = 0; i < n; i++) {
        sh->cram[index + i] = (uint16_t)(((words[2 * i] << 8) | words[2 * i + 1]) & 0x0EEEu);
    }
}

static void vdp_shadow_vsram(void *ctx, uint8_t index, const uint8_t *words, uint32_t n) {
    vdp_shadow_t *sh = (vdp_shadow_t *)ctx;
    for (uint32_t i = 0; i < n; i++) {
        if (index + i < 40u) {
            sh->vsram[index + i] = (uint16_t)(((words[2 * i] << 8) | words[2 * i + 1]) & 0x07FFu);
        }
    }
}

static void vdp_shadow_fill(void *ctx, uint16_t dest, uint8_t byte, uint32_t len, uint8_t inc) {
    vdp_shadow_t *sh = (vdp_shadow_t *)ctx;
    for (uint32_t i = 0; i < len; i++) {
        sh->vram[(uint16_t)(dest + i * inc) ^ 1u] = byte;
    }
}

static void vdp_shadow_copy(void *ctx, uint16_t dest, uint16_t src, uint32_t len, uint8_t inc) {
    vdp_shadow_t *sh = (vdp_shadow_t *)ctx;
    for (uint32_t i = 0; i < len; i++) {
        sh->vram[(uint16_t)(dest + i * inc)] = sh->vram[(uint16_t)(src + i)];
    }
}

#ifdef SOR1_RENDER
static void vdp_shadow_step(void *ctx, uint16_t dest, uint8_t inc, const uint8_t *words, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) memcpy(((vdp_shadow_t *)ctx)->vram + dest + i * inc, words + 2u * i, 2u);
}
#endif

static inline sor2_vdp_sink_t vdp_shadow_sink(vdp_shadow_t *sh) {
    memset(sh, 0, sizeof(*sh));
    const sor2_vdp_sink_t sink = { vdp_shadow_regs, vdp_shadow_vram, vdp_shadow_cram, vdp_shadow_vsram,
                                   vdp_shadow_fill, vdp_shadow_copy, sh
#ifdef SOR1_RENDER
                                   , vdp_shadow_step
#endif
    };
    return sink;
}

/* Bytes of the shadow that differ from `vdp` (VRAM, then CRAM and VSRAM as
 * big-endian words, then the 24 registers). */
static inline uint32_t vdp_shadow_diff(const vdp_shadow_t *sh, const md_vdp_t *vdp) {
    uint32_t diff = 0u;
    for (uint32_t i = 0; i < MD_VRAM_SIZE; i++) diff += sh->vram[i] != vdp->vram[i];
    for (uint32_t i = 0; i < 64u; i++) {
        diff += (sh->cram[i] >> 8) != (vdp->cram[i] >> 8);
        diff += (sh->cram[i] & 0xFFu) != (vdp->cram[i] & 0xFFu);
    }
    for (uint32_t i = 0; i < 40u; i++) {
        diff += (sh->vsram[i] >> 8) != (vdp->vsram[i] >> 8);
        diff += (sh->vsram[i] & 0xFFu) != (vdp->vsram[i] & 0xFFu);
    }
    for (uint32_t i = 0; i < 24u; i++) diff += sh->reg[i] != vdp->reg[i];
    return diff;
}

/* Bytes compared by vdp_shadow_diff. */
enum { VDP_SHADOW_BYTES = MD_VRAM_SIZE + 128 + 80 + 24 };

#endif
