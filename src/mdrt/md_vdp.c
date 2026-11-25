#include "md_vdp.h"

#include <string.h>

static void vdp_mark_vram_word(md_vdp_t *vdp, uint16_t even_addr) {
    uint16_t tile = even_addr >> 5;
    uint16_t satb = md_vdp_satb(vdp);
    uint16_t sat_size = (vdp->reg[12] & 0x01u) ? 0x400u : 0x200u;

    vdp->dirty_tiles[tile >> 5] |= (uint32_t)1u << (tile & 31u);
    if (even_addr >= satb && (uint32_t)even_addr < (uint32_t)satb + sat_size) {
        uint16_t sat_idx = (uint16_t)((even_addr - satb) >> 1);
        vdp->sat[sat_idx] =
            (uint16_t)(((uint16_t)vdp->vram[even_addr] << 8) | vdp->vram[even_addr + 1u]);
        vdp->sat_dirty = true;
    }
}

static void vdp_write_target16(md_vdp_t *vdp, uint16_t val) {
    switch (vdp->code & 0x0Fu) {
        case 0x01u: {
            uint16_t even = vdp->addr & 0xFFFEu;
            uint16_t stored = (vdp->addr & 1u)
                                  ? (uint16_t)(((val & 0xFFu) << 8) | (val >> 8))
                                  : val;
            vdp->vram[even] = (uint8_t)(stored >> 8);
            vdp->vram[even + 1u] = (uint8_t)(stored & 0xFFu);
            vdp_mark_vram_word(vdp, even);
            break;
        }
        case 0x03u:
            vdp->cram[(vdp->addr >> 1) & 0x3Fu] = val & 0x0EEEu;
            vdp->cram_dirty = true;
            break;
        case 0x05u: {
            uint16_t idx = (vdp->addr >> 1) & 0x3Fu;
            if (idx < 40u) {
                vdp->vsram[idx] = val & 0x07FFu;
            }
            break;
        }
        default:
            break;
    }
}

static void vdp_run_dma_68k(md_vdp_t *vdp) {
    uint32_t len = ((uint32_t)vdp->reg[20] << 8) | vdp->reg[19];
    uint32_t base = ((uint32_t)(vdp->reg[23] & 0x7Fu)) << 17;
    uint32_t src_lo = (((uint32_t)vdp->reg[22] << 8) | vdp->reg[21]) << 1;

    if (len == 0u) {
        len = 0x10000u;
    }
    vdp->dma_started = true;
    vdp->dma_started_type = ((vdp->code & 0x06u) != 0u) ? 0u : 1u;
    vdp->dma_started_len = len;

    if ((vdp->code & 0x0Fu) == 0x01u && vdp->reg[15] == 2u && (vdp->addr & 1u) == 0u &&
        ((base >= 0xE00000u && vdp->dma_wram != NULL) ||
         (base < 0x400000u && vdp->dma_rom != NULL))) {
        /* VRAM from ROM or work RAM in word steps: the same result, no calls. */
        const bool from_wram = base >= 0xE00000u;
        const uint8_t *rom = vdp->dma_rom;
        const uint32_t rom_size = vdp->dma_rom_size;
        const uint16_t satb = md_vdp_satb(vdp);
        const uint32_t sat_end = (uint32_t)satb + ((vdp->reg[12] & 0x01u) ? 0x400u : 0x200u);
        uint8_t *vram = vdp->vram;
        uint16_t addr = vdp->addr;
        for (uint32_t i = 0; i < len; i++) {
            const uint32_t src = base | src_lo;
            uint8_t hi;
            uint8_t lo;
            if (from_wram) {
                const uint8_t *p = vdp->dma_wram + (src & 0xFFFEu);
                hi = p[0];
                lo = p[1];
            } else if (src + 1u < rom_size) {
                hi = rom[src];
                lo = rom[src + 1u];
            } else {
                hi = (src < rom_size) ? rom[src] : 0xFFu;
                lo = 0xFFu;
            }
            src_lo = (src_lo + 2u) & 0x1FFFEu;
            vram[addr] = hi;
            vram[addr + 1u] = lo;
            const uint16_t tile = addr >> 5;
            vdp->dirty_tiles[tile >> 5] |= (uint32_t)1u << (tile & 31u);
            if (addr >= satb && (uint32_t)addr < sat_end) {
                vdp->sat[(addr - satb) >> 1] = (uint16_t)(((uint16_t)hi << 8) | lo);
                vdp->sat_dirty = true;
            }
            addr = (uint16_t)(addr + 2u);
        }
        vdp->addr = addr;
        vdp->dma_bytes_total += 2u * (uint64_t)len;
        vdp->reg[19] = 0u;
        vdp->reg[20] = 0u;
        vdp->reg[21] = (uint8_t)((src_lo >> 1) & 0xFFu);
        vdp->reg[22] = (uint8_t)((src_lo >> 9) & 0xFFu);
        vdp->code &= 0x0Fu;
        return;
    }

    for (uint32_t i = 0; i < len; i++) {
        uint32_t src_addr = base | (src_lo & 0x1FFFEu);
        uint16_t word = vdp->dma_read16 ? vdp->dma_read16(vdp->dma_ctx, src_addr) : 0u;
        src_lo = (src_lo + 2u) & 0x1FFFEu;
        vdp_write_target16(vdp, word);
        vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
        vdp->dma_bytes_total += 2u;
    }

    vdp->reg[19] = 0u;
    vdp->reg[20] = 0u;
    vdp->reg[21] = (uint8_t)((src_lo >> 1) & 0xFFu);
    vdp->reg[22] = (uint8_t)((src_lo >> 9) & 0xFFu);
    vdp->code &= 0x0Fu;
}

static void vdp_run_dma_copy(md_vdp_t *vdp) {
    uint32_t len = ((uint32_t)vdp->reg[20] << 8) | vdp->reg[19];
    uint16_t src = (uint16_t)(((uint16_t)vdp->reg[22] << 8) | vdp->reg[21]);

    if (len == 0u) {
        len = 0x10000u;
    }
    vdp->dma_started = true;
    vdp->dma_started_type = 3u;
    vdp->dma_started_len = len;

    for (uint32_t i = 0; i < len; i++) {
        uint16_t dst = vdp->addr;
        vdp->vram[dst] = vdp->vram[src];
        vdp_mark_vram_word(vdp, dst & 0xFFFEu);
        src = (uint16_t)(src + 1u);
        vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
    }

    vdp->reg[19] = 0u;
    vdp->reg[20] = 0u;
    vdp->reg[21] = (uint8_t)(src & 0xFFu);
    vdp->reg[22] = (uint8_t)((src >> 8) & 0xFFu);
    vdp->dma_bytes_total += len;
    vdp->code &= 0x0Fu;
}

static void vdp_run_dma_fill(md_vdp_t *vdp, uint16_t val) {
    uint32_t len = ((uint32_t)vdp->reg[20] << 8) | vdp->reg[19];
    uint8_t fill_byte = (uint8_t)(val >> 8);

    if (len == 0u) {
        len = 0x10000u;
    }
    vdp->dma_started = true;
    vdp->dma_started_type = 2u;
    vdp->dma_started_len = len;

    vdp_write_target16(vdp, val);
    if ((vdp->code & 0x0Fu) == 0x01u) {
        for (uint32_t i = 0; i < len; i++) {
            uint16_t dst = (uint16_t)(vdp->addr ^ 1u);
            vdp->vram[dst] = fill_byte;
            vdp_mark_vram_word(vdp, dst & 0xFFFEu);
            vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
        }
    }

    vdp->reg[19] = 0u;
    vdp->reg[20] = 0u;
    vdp->dma_bytes_total += len;
    vdp->code &= 0x0Fu;
}

void md_vdp_init(md_vdp_t *vdp, uint8_t vram[static MD_VRAM_SIZE],
                 md_vdp_dma_read16_fn dma_read16, void *dma_ctx) {
    vdp->vram = vram;
    vdp->dma_rom = NULL;
    vdp->dma_rom_size = 0u;
    vdp->dma_wram = NULL;
    vdp->dma_read16 = dma_read16;
    vdp->dma_ctx = dma_ctx;
    md_vdp_reset(vdp);
}

void md_vdp_reset(md_vdp_t *vdp) {
    md_vdp_dma_read16_fn dma_read16 = vdp->dma_read16;
    void *dma_ctx = vdp->dma_ctx;
    uint8_t *vram = vdp->vram;
    const uint8_t *dma_rom = vdp->dma_rom;
    uint32_t dma_rom_size = vdp->dma_rom_size;
    const uint8_t *dma_wram = vdp->dma_wram;

    memset(vdp, 0, sizeof(*vdp));
    memset(vram, 0, MD_VRAM_SIZE);
    vdp->vram = vram;
    vdp->dma_rom = dma_rom;
    vdp->dma_rom_size = dma_rom_size;
    vdp->dma_wram = dma_wram;
    vdp->dma_read16 = dma_read16;
    vdp->dma_ctx = dma_ctx;
    vdp->status = 0x3600u;
}

uint16_t md_vdp_ctrl_read16(md_vdp_t *vdp) {
    uint16_t st = 0x3600u;

    vdp->pending = false;
    if (vdp->vint_pending) {
        st |= 0x0080u;
    }
    if (vdp->in_vblank) {
        st |= 0x0008u;
    }
    if (vdp->in_hblank) {
        st |= 0x0004u;
    }
    if (vdp->pal_mode) {
        st |= 0x0001u;
    }
    vdp->status = st;
    return st;
}

void md_vdp_ctrl_write16(md_vdp_t *vdp, uint16_t val) {
    if (!vdp->pending && (val & 0xC000u) == 0x8000u) {
        uint8_t r = (uint8_t)((val >> 8) & 0x1Fu);
        uint8_t d = (uint8_t)(val & 0xFFu);
        if (r < 24u) {
            vdp->reg[r] = d;
        }
        vdp->code &= 0x0Fu;
        return;
    }

    if (!vdp->pending) {
        vdp->cmd_latch = val;
        vdp->pending = true;
        vdp->code = (uint8_t)((vdp->code & 0x3Cu) | ((val >> 14) & 0x03u));
        vdp->addr = (uint16_t)((vdp->addr & 0xC000u) | (val & 0x3FFFu));
        return;
    }

    vdp->pending = false;
    vdp->code = (uint8_t)(((val >> 2) & 0x3Cu) | ((vdp->cmd_latch >> 14) & 0x03u));
    vdp->addr = (uint16_t)(((val & 0x0003u) << 14) | (vdp->cmd_latch & 0x3FFFu));

    if ((vdp->reg[1] & 0x10u) && (vdp->code & 0x20u)) {
        uint8_t mode = (uint8_t)((vdp->reg[23] >> 6) & 0x03u);
        if (mode == 0u || mode == 1u) {
            vdp_run_dma_68k(vdp);
        } else if (mode == 2u) {
            vdp->dma_fill_pending = true;
        } else {
            vdp_run_dma_copy(vdp);
        }
    }
}

uint16_t md_vdp_data_read16(md_vdp_t *vdp) {
    uint16_t val = 0u;

    vdp->pending = false;
    switch (vdp->code & 0x0Fu) {
        case 0x00u: {
            uint16_t even = vdp->addr & 0xFFFEu;
            val = (uint16_t)(((uint16_t)vdp->vram[even] << 8) | vdp->vram[even + 1u]);
            break;
        }
        case 0x08u:
            val = vdp->cram[(vdp->addr >> 1) & 0x3Fu];
            break;
        case 0x04u: {
            uint16_t idx = (vdp->addr >> 1) & 0x3Fu;
            if (idx < 40u) {
                val = vdp->vsram[idx];
            }
            break;
        }
        default:
            break;
    }
    vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
    return val;
}

void md_vdp_data_write16(md_vdp_t *vdp, uint16_t val) {
    vdp->pending = false;
    if (vdp->dma_fill_pending) {
        vdp->dma_fill_pending = false;
        vdp_run_dma_fill(vdp, val);
        return;
    }

    vdp_write_target16(vdp, val);
    vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
}

uint16_t md_vdp_hv_read16(const md_vdp_t *vdp, uint16_t line_cycle) {
    uint16_t line = vdp->scanline;
    uint8_t vc;
    uint8_t hc;

    if (vdp->pal_mode) {
        vc = (line <= 0x102u) ? (uint8_t)line : (uint8_t)(line - 0x39u);
    } else {
        vc = (line <= 0xEAu) ? (uint8_t)line : (uint8_t)(line - 6u);
    }

    if (line_cycle >= 488u) {
        line_cycle = 487u;
    }
    if (line_cycle < 380u) {
        uint16_t h_max = (vdp->reg[12] & 0x01u) ? 0xB6u : 0x93u;
        hc = (uint8_t)((line_cycle * h_max) / 380u);
    } else {
        uint16_t h_blank = (vdp->reg[12] & 0x01u) ? 0xE4u : 0xE9u;
        uint16_t span = (uint16_t)(0x100u - h_blank);
        hc = (uint8_t)(h_blank + (((line_cycle - 380u) * span) / 108u));
    }

    return (uint16_t)(((uint16_t)vc << 8) | hc);
}

uint16_t md_vdp_width(const md_vdp_t *vdp) {
    return (vdp->reg[12] & 0x01u) ? 320u : 256u;
}

uint16_t md_vdp_height(const md_vdp_t *vdp) {
    return (vdp->reg[1] & 0x08u) ? 240u : 224u;
}

uint16_t md_vdp_ntab(const md_vdp_t *vdp) {
    return (uint16_t)(((uint16_t)(vdp->reg[2] & 0x38u)) << 10);
}

uint16_t md_vdp_ntwb(const md_vdp_t *vdp) {
    uint16_t mask = (vdp->reg[12] & 0x01u) ? 0x3Cu : 0x3Eu;
    return (uint16_t)(((uint16_t)(vdp->reg[3] & mask)) << 10);
}

uint16_t md_vdp_ntbb(const md_vdp_t *vdp) {
    return (uint16_t)(((uint16_t)(vdp->reg[4] & 0x07u)) << 13);
}

uint16_t md_vdp_satb(const md_vdp_t *vdp) {
    uint16_t mask = (vdp->reg[12] & 0x01u) ? 0x7Eu : 0x7Fu;
    return (uint16_t)(((uint16_t)(vdp->reg[5] & mask)) << 9);
}

uint16_t md_vdp_hscb(const md_vdp_t *vdp) {
    return (uint16_t)(((uint16_t)(vdp->reg[13] & 0x3Fu)) << 10);
}
