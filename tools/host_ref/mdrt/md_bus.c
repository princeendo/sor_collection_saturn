#include "md_bus.h"
#include "mdrt_profile.h"

#include <string.h>

#ifdef MDRT_PORT_CHECK
void (*mdrt_port_write)(uint32_t addr, uint32_t value, uint8_t size);
void (*mdrt_port_read)(uint32_t addr, uint8_t size);
#define MDRT_PORT_WRITE(a, v, n) \
    do { if (mdrt_port_write != NULL && ((a) & 0x1Fu) < 0x08u) mdrt_port_write((a), (v), (n)); } while (0)
#define MDRT_PORT_READ(a, n) \
    do { if (mdrt_port_read != NULL && ((a) & 0x1Fu) < 0x08u) mdrt_port_read((a), (n)); } while (0)
#else
#define MDRT_PORT_WRITE(a, v, n) ((void)0)
#define MDRT_PORT_READ(a, n) ((void)0)
#endif

/*
 * The 68000 interrupt level follows the reference emulator's VDP model
 * (EXP-0019): VInt sets level 6, H-Int adds level 4, and an acknowledge or
 * a register write recomputes it as below.
 */
static uint8_t md_irq_level(const md_system_t *sys) {
    if (sys->vdp.vint_pending && (sys->vdp.reg[1] & 0x20u)) {
        return 6u;
    }
    if (sys->vdp.hint_pending && (sys->vdp.reg[0] & 0x10u)) {
        return 4u;
    }
    return 0u;
}

static void md_bus_sync_irq(md_system_t *sys) {
    m68k_set_irq(MD_CPU(sys), md_irq_level(sys));
}

/* A register 0/1 write that changes a pending interrupt's enable bit. */
static void md_bus_irq_enable_changed(md_system_t *sys, uint8_t old_r0, uint8_t old_r1) {
    const uint8_t *reg = sys->vdp.reg;
    if (((old_r0 ^ reg[0]) & 0x10u) != 0u && sys->vdp.hint_pending) {
        if ((reg[1] & 0x20u) && sys->vdp.vint_pending) {
            m68k_set_irq(MD_CPU(sys), 6u);
        } else if (reg[0] & 0x10u) {
            m68k_set_irq_delayed(MD_CPU(sys), 4u);
        } else {
            m68k_set_irq(MD_CPU(sys), 0u);
        }
    }
    if (((old_r1 ^ reg[1]) & 0x20u) != 0u && sys->vdp.vint_pending) {
        if (reg[1] & 0x20u) {
            m68k_set_irq_delayed(MD_CPU(sys), 6u);
        } else if ((reg[0] & 0x10u) && sys->vdp.hint_pending) {
            m68k_set_irq(MD_CPU(sys), 4u);
        } else {
            m68k_set_irq(MD_CPU(sys), 0u);
        }
    }
}

enum {
    MD_MCLK_PER_CPU = 7,
    MD_MCLK_PER_LINE = 3420,
    MD_LINES_PER_FRAME = 262,
    MD_ACTIVE_LINES = 224,
    /* 68000 power-on point in the frame, measured on hardware (see EXP-0018). */
    MD_POWER_ON_MCLK = ((262 - 192 + 159) * 3420 + 1004) / 7 * 7,
    MD_RESET_CYCLES = 40,
    MD_REFRESH_PERIOD = 128,
    MD_VINT_MCLK_H40 = 788,
    MD_VINT_MCLK_H32 = 770,
    MD_HBLANK_START_H40 = 228,
    MD_HBLANK_END_H40 = 872,
    MD_HBLANK_START_H32 = 280,
    MD_HBLANK_END_H32 = 860
};

/*
 * While the 68000 holds the Z80 bus (bus requested, reset released), each
 * access to the Z80 area waits one cycle, following the reference
 * emulator (EXP-0019).
 */
static void md_z80_bus_wait(md_system_t *sys) {
    if (sys->z80_busreq && !sys->z80_reset) {
        m68k_add_wait(MD_CPU(sys), 1u);
    }
}

_Static_assert(MD_SYSTEM_FRAME_MCLK == MD_LINES_PER_FRAME * MD_MCLK_PER_LINE,
               "md_bus.h's frame length");

static inline int32_t md_mclk_at(const md_system_t *sys, uint64_t cycles) {
    return (int32_t)(uint32_t)(cycles - sys->cycle_base) * MD_MCLK_PER_CPU + sys->mclk_base;
}

static inline int32_t md_frame_mclk(const md_system_t *sys) {
    return md_mclk_at(sys, m68k_now(MD_CPU(sys)));
}

/* Frame line index (0 = line 224) containing the current time. */
static uint16_t md_line_index_now(const md_system_t *sys) {
    int32_t mclk = md_frame_mclk(sys);
    if (mclk < 0) return 0u;
    int32_t k = (mclk < 2000000)
        ? (int32_t)(((uint64_t)(uint32_t)mclk * UINT64_C(1255839)) >> 32)
        : (mclk / 3420);
    return (uint16_t)(k > 261 ? 261 : k);
}

static void md_catch_up_lines(md_system_t *sys);
static void md_merge_break(md_system_t *sys);

/* Recompute vblank_end_at after cycle_base or mclk_base changed. */
static void md_vblank_end_update(md_system_t *sys) {
    const int32_t end = (MD_LINES_PER_FRAME - MD_ACTIVE_LINES - 1) * MD_MCLK_PER_LINE;
    const int32_t rel = end - sys->mclk_base;
    const int32_t cycles = (rel > 0) ? (rel + MD_MCLK_PER_CPU - 1) / MD_MCLK_PER_CPU : 0;
    sys->vblank_end_at = (uint32_t)sys->cycle_base + (uint32_t)cycles;
}

/*
 * During a merged slice the VBlank flag changes when line 261 starts. Code
 * that reads the flag without bringing all line events up to date calls
 * this first (EXP-0025).
 */
static inline void md_vblank_end_sync(md_system_t *sys) {
    if (sys->lazy_lines && sys->vdp.in_vblank &&
        md_frame_mclk(sys) >= (MD_LINES_PER_FRAME - MD_ACTIVE_LINES - 1) * MD_MCLK_PER_LINE) {
        md_catch_up_lines(sys);
    }
}

/* Start of the current line: tracked per line, or derived while merged. */
static int32_t md_line_start(const md_system_t *sys) {
    if (sys->lazy_lines) {
        return (int32_t)md_line_index_now(sys) * 3420;
    }
    return sys->line_mclk0;
}

enum { MD_YM_CLOCK_MCLK = 42, MD_YM_BUSY_CLOCKS = 32 };

/* The Z80 reset line: while reset, the driver model no longer owns $1FF6. */
static void md_z80_set_reset(md_system_t *sys, bool reset) {
    if (reset && !sys->z80_reset) {
        md_dac_flag_reset(&sys->dac);
    }
    sys->z80_reset = reset;
}

void md_system_set_busreq_at(md_system_t *sys, bool held, int32_t frame_mclk) {
    /* The Z80 waits while the 68000 holds its bus (EXP-0061). */
    if (md_system_set_busreq_quick(sys, held, frame_mclk)) {
        return;
    }
    md_dac_bus(&sys->dac, held,
               (int64_t)sys->frame_count * MD_LINES_PER_FRAME * MD_MCLK_PER_LINE + frame_mclk);
    sys->z80_busreq = held;
}

void md_system_set_busreq(md_system_t *sys, bool held) {
    md_system_set_busreq_at(sys, held, md_frame_mclk(sys));
}

uint8_t md_system_zram_read(md_system_t *sys, uint32_t zoff) {
    const uint32_t z = zoff & 0x1FFFu;
    if (z == MD_DAC_FLAG && sys->dac.flag_live) {
        /* The driver's flag as the Z80 would have written it by now (EXP-0061). */
        sys->zram[z] = md_dac_flag(&sys->dac, md_system_abs_mclk(sys));
    }
    return sys->zram[z];
}

/* Z80 area as the 68000 sees it: RAM (mirrored), YM2612 and open bus. */
static uint8_t md_z80_area_read8(md_system_t *sys, uint32_t zoff) {
    if (zoff < 0x4000u) {
        sys->z80_ram_reads++;
        return md_system_zram_read(sys, zoff);
    }
    if (zoff < 0x6000u) {
        /* A discrete YM2612 reports status only at address 0. */
        if ((zoff & 3u) != 0u) {
            return 0x00u;
        }
        return (md_frame_mclk(sys) < sys->ym_busy_mclk) ? 0x80u : 0x00u;
    }
    return 0xFFu;
}

static void md_z80_area_write8(md_system_t *sys, uint32_t zoff, uint8_t val) {
    if (zoff < 0x4000u) {
        sys->z80_ram_writes++;
        sys->zram[zoff & 0x1FFFu] = val;
        if ((zoff & 0x1FFFu) == 0x1FFFu && (val & 0x80u) != 0u && !sys->z80_reset) {
            /* A sample request for the Z80 driver, modelled without a Z80. */
            md_dac_request(&sys->dac, sys->zram, sys->rom, sys->rom_size, val, md_system_abs_mclk(sys));
            if (sys->sound_write != NULL) {
                sys->sound_write(sys->sound_ctx, MD_SOUND_DAC_REQUEST, val);
            }
        }
    } else if (zoff < 0x6000u) {
        sys->ym_writes++;
        if (sys->sound_write != NULL) {
            sys->sound_write(sys->sound_ctx, (uint8_t)(zoff & 3u), val);
        }
        if ((zoff & 1u) != 0u) {
            /* A data write keeps the chip busy for 32 FM clocks. */
            const int32_t now = md_frame_mclk(sys);
            const int32_t num = now + MD_YM_CLOCK_MCLK - 1;
            const int32_t q = (num >= 0 && num < 4000000)
                ? (int32_t)(((uint64_t)(uint32_t)num * UINT64_C(102261127)) >> 32)
                : (num / MD_YM_CLOCK_MCLK);
            sys->ym_busy_mclk = (q + MD_YM_BUSY_CLOCKS) * MD_YM_CLOCK_MCLK;
        }
    }
}

static bool md_h40(const md_system_t *sys) {
    return (sys->vdp.reg[12] & 0x01u) != 0u;
}

/* CPU cycles since the current line started, for the H counter. */
static uint16_t md_line_cycle(const md_system_t *sys) {
    int32_t pos = md_frame_mclk(sys) - md_line_start(sys);
    if (pos < 0) return 0u;
    pos /= MD_MCLK_PER_CPU;
    return (uint16_t)((pos > 487) ? 487 : pos);
}

/* The VDP with its scanline brought up to date for an HV counter read. */
static const md_vdp_t *md_hv_vdp(md_system_t *sys) {
    if (sys->lazy_lines) {
        uint16_t k = md_line_index_now(sys);
        sys->vdp.scanline = (uint16_t)((224u + k) % 262u);
    }
    return &sys->vdp;
}

static uint16_t md_bus_status_read(md_system_t *sys) {
    md_vblank_end_sync(sys);
    const int32_t now = md_frame_mclk(sys);
    int32_t pos = now - md_line_start(sys);
    bool h40 = md_h40(sys);
    int32_t start = h40 ? MD_HBLANK_START_H40 : MD_HBLANK_START_H32;
    int32_t end = h40 ? MD_HBLANK_END_H40 : MD_HBLANK_END_H32;
    sys->vdp.in_hblank = pos >= start && pos < end;
    uint16_t st = md_vdp_ctrl_read16(&sys->vdp);
    if (sys->dma_busy && sys->dma_remaining == 0u && now >= sys->dma_end_mclk) {
        sys->dma_busy = false;
    }
    if (sys->dma_busy) {
        st |= 0x0002u;
    }
    st &= (uint16_t)~0x0300u;
    if (now >= sys->fifo_mclk[(sys->fifo_idx + 3u) & 3u]) {
        st |= 0x0200u; /* FIFO empty */
    } else if (now < sys->fifo_mclk[sys->fifo_idx]) {
        st |= 0x0100u; /* FIFO full */
    }
    if ((sys->vdp.reg[1] & 0x40u) == 0u) {
        st |= 0x0008u; /* VBlank reads set while the display is disabled. */
    }
    return st;
}

static uint16_t md_bus_dma_read16(void *ctx, uint32_t addr) {
    md_system_t *sys = (md_system_t *)ctx;
    uint32_t a = addr & 0xFFFFFEu;

    if (a < 0x400000u) {
        uint8_t hi = (a < sys->rom_size) ? sys->rom[a] : 0xFFu;
        uint8_t lo = ((a + 1u) < sys->rom_size) ? sys->rom[a + 1u] : 0xFFu;
        return (uint16_t)(((uint16_t)hi << 8) | lo);
    }
    if (a >= 0xE00000u) {
        uint16_t off = (uint16_t)(a & 0xFFFEu);
        return (uint16_t)(((uint16_t)sys->wram[off] << 8) | sys->wram[off + 1u]);
    }
    return 0u;
}

void (*g_md_pad_read_hook)(uint64_t frame, int32_t mclk) = NULL;
static uint64_t s_pad_read_frame = UINT64_MAX;

enum { MD_PAD_RESET_MCLK = 80000 }; /* about 1.5 ms */

/* How many times TH has fallen in this read of a six-button pad. */
static uint8_t md_pad_falls(const md_system_t *sys, uint8_t port) {
    return md_system_abs_mclk(sys) - sys->pad_th_mclk[port] > MD_PAD_RESET_MCLK
        ? 0u : sys->pad_th_falls[port];
}

static bool md_pad_th(const md_system_t *sys, uint8_t port) {
    return (sys->io_ctrl[port] & 0x40u) == 0u || (sys->io_data[port] & 0x40u) != 0u;
}

/* After a write to a pad's data or control port: th is TH before it. */
static void md_pad_th_moved(md_system_t *sys, uint8_t port, bool th) {
    if (!sys->six_button || th == md_pad_th(sys, port)) {
        return;
    }
    const uint8_t falls = md_pad_falls(sys, port);
    sys->pad_th_falls[port] = th ? (uint8_t)(falls % 4u + 1u) : falls;
    sys->pad_th_mclk[port] = md_system_abs_mclk(sys);
}

static uint8_t md_io_read_port(const md_system_t *sys, uint8_t port) {
    if (g_md_pad_read_hook != NULL && port < 2u && sys->frame_count != s_pad_read_frame) {
        s_pad_read_frame = sys->frame_count;
        g_md_pad_read_hook(sys->frame_count, md_frame_mclk(sys));
    }
    uint8_t ctrl = sys->io_ctrl[port];
    uint8_t out = sys->io_data[port];
    uint8_t in_bits = 0x7Fu;

    if (port < 2u) {
        uint16_t pad = sys->pad_state[port];
        bool th = md_pad_th(sys, port);

        in_bits = 0u;
        const uint8_t falls = md_pad_falls(sys, port);
        if (th && falls == 3u) {
            /* C and B as usual, then Mode, X, Y, Z. */
            pad = (uint16_t)((pad & (MD_BTN_B | MD_BTN_C)) | ((pad >> 8) & 0x0Fu));
        }
        if (th) {
            in_bits |= 0x40u;
            if (!(pad & MD_BTN_C)) {
                in_bits |= 0x20u;
            }
            if (!(pad & MD_BTN_B)) {
                in_bits |= 0x10u;
            }
            if (!(pad & MD_BTN_RIGHT)) {
                in_bits |= 0x08u;
            }
            if (!(pad & MD_BTN_LEFT)) {
                in_bits |= 0x04u;
            }
            if (!(pad & MD_BTN_DOWN)) {
                in_bits |= 0x02u;
            }
            if (!(pad & MD_BTN_UP)) {
                in_bits |= 0x01u;
            }
        } else {
            if (!(pad & MD_BTN_START)) {
                in_bits |= 0x20u;
            }
            if (!(pad & MD_BTN_A)) {
                in_bits |= 0x10u;
            }
            if (falls == 4u) {
                in_bits |= 0x0Fu;
            } else if (falls != 3u) {
                if (!(pad & MD_BTN_DOWN)) {
                    in_bits |= 0x02u;
                }
                if (!(pad & MD_BTN_UP)) {
                    in_bits |= 0x01u;
                }
            }
        }
    }

    return (uint8_t)((out & ctrl) | (in_bits & (uint8_t)(~ctrl)));
}

static uint8_t md_io_read8(md_system_t *sys, uint32_t addr) {
    uint32_t reg = addr & 0x1Eu;

    switch (reg) {
        case 0x00u:
            return sys->region_reg;
        case 0x02u:
            return md_io_read_port(sys, 0u);
        case 0x04u:
            return md_io_read_port(sys, 1u);
        case 0x06u:
            return md_io_read_port(sys, 2u);
        case 0x08u:
            return sys->io_ctrl[0];
        case 0x0Au:
            return sys->io_ctrl[1];
        case 0x0Cu:
            return sys->io_ctrl[2];
        default:
            return 0u;
    }
}

static void md_io_write8(md_system_t *sys, uint32_t addr, uint8_t val) {
    uint32_t reg = addr & 0x1Eu;
    const bool th[2] = { md_pad_th(sys, 0u), md_pad_th(sys, 1u) };

    switch (reg) {
        case 0x02u:
            sys->io_data[0] = val;
            break;
        case 0x04u:
            sys->io_data[1] = val;
            break;
        case 0x06u:
            sys->io_data[2] = val;
            break;
        case 0x08u:
            sys->io_ctrl[0] = val;
            break;
        case 0x0Au:
            sys->io_ctrl[1] = val;
            break;
        case 0x0Cu:
            sys->io_ctrl[2] = val;
            break;
        default:
            break;
    }
    md_pad_th_moved(sys, 0u, th[0]);
    md_pad_th_moved(sys, 1u, th[1]);
}

static uint8_t md_bus_read8(void *ctx, uint32_t addr) {
    md_system_t *sys = (md_system_t *)ctx;
    uint32_t a = addr & 0xFFFFFFu;

    if (a < 0x400000u) {
        return (a < sys->rom_size) ? sys->rom[a] : 0xFFu;
    }
    if (a >= 0xE00000u) {
        return sys->wram[a & 0xFFFFu];
    }
    if (a >= 0xA00000u && a <= 0xA0FFFFu) {
        md_z80_bus_wait(sys);
        return md_z80_area_read8(sys, a & 0xFFFFu);
    }
    if (a >= 0xA10000u && a <= 0xA1001Fu) {
        return md_io_read8(sys, a);
    }
    if (a == 0xA11100u) {
        return (sys->z80_busreq || sys->z80_reset) ? 0x00u : 0x01u;
    }
    if (a == 0xA11101u) {
        return 0x00u;
    }
    if ((a & 0xE700E0u) == 0xC00000u) {
        uint32_t voff = a & 0x1Fu;
        uint16_t word = 0u;
        MDRT_PORT_READ(a, 1u);
        if (voff < 0x04u) {
            word = md_vdp_data_read16(&sys->vdp);
        } else if (voff < 0x08u) {
            word = md_bus_status_read(sys);
        } else if (voff < 0x0Au) {
            word = md_vdp_hv_read16(md_hv_vdp(sys), md_line_cycle(sys));
        }
        return (a & 1u) ? (uint8_t)(word & 0xFFu) : (uint8_t)(word >> 8);
    }
    return 0xFFu;
}

static uint16_t md_bus_read16(void *ctx, uint32_t addr) {
    md_system_t *sys = (md_system_t *)ctx;
    uint32_t a = addr & 0xFFFFFFu;

    if (a < 0x400000u) {
        uint8_t hi = (a < sys->rom_size) ? sys->rom[a] : 0xFFu;
        uint8_t lo = ((a + 1u) < sys->rom_size) ? sys->rom[a + 1u] : 0xFFu;
        return (uint16_t)(((uint16_t)hi << 8) | lo);
    }
    if (a >= 0xE00000u) {
        uint16_t off = (uint16_t)(a & 0xFFFFu);
        uint16_t next = (uint16_t)((off + 1u) & 0xFFFFu);
        return (uint16_t)(((uint16_t)sys->wram[off] << 8) | sys->wram[next]);
    }
    if (a >= 0xA00000u && a <= 0xA0FFFFu) {
        /* The Z80 bus is 8-bit: one access, mirrored to both bytes. */
        md_z80_bus_wait(sys);
        uint8_t v = md_z80_area_read8(sys, a & 0xFFFFu);
        return (uint16_t)(((uint16_t)v << 8) | v);
    }
    if (a >= 0xA10000u && a <= 0xA1001Fu) {
        return (uint16_t)md_io_read8(sys, a);
    }
    if (a >= 0xA11100u && a <= 0xA11101u) {
        return (sys->z80_busreq || sys->z80_reset) ? 0x0000u : 0x0100u;
    }
    if ((a & 0xE700E0u) == 0xC00000u) {
        uint32_t voff = a & 0x1Fu;
        MDRT_PORT_READ(a, 2u);
        if (voff < 0x04u) {
            return md_vdp_data_read16(&sys->vdp);
        }
        if (voff < 0x08u) {
            return md_bus_status_read(sys);
        }
        if (voff < 0x0Au) {
            return md_vdp_hv_read16(md_hv_vdp(sys), md_line_cycle(sys));
        }
        return 0u;
    }
    return 0xFFFFu;
}

static uint32_t md_bus_read32(void *ctx, uint32_t addr) {
    uint32_t hi = md_bus_read16(ctx, addr);
    uint32_t lo = md_bus_read16(ctx, addr + 2u);
    return (hi << 16) | lo;
}

/*
 * Halt the 68000 until frame master clock end_mclk. The frame origin absorbs
 * any sub-cycle remainder so later line boundaries stay exact, and the bus
 * refresh deadline keeps its master clock position.
 */
static void md_cpu_wait_until(md_system_t *sys, int32_t end_mclk) {
    if (end_mclk <= md_frame_mclk(sys)) {
        return;
    }
    int32_t rel = end_mclk - sys->mclk_base;
    uint32_t steps = (uint32_t)(rel + MD_MCLK_PER_CPU - 1) / MD_MCLK_PER_CPU;
    uint64_t cycles = sys->cycle_base + steps;
    int32_t shift = (int32_t)steps * MD_MCLK_PER_CPU - rel;
    m68k_halt_until(MD_CPU(sys), cycles, (uint32_t)shift);
    sys->mclk_base -= shift;
    md_vblank_end_update(sys);
}

/*
 * Advance the DMA timeline from frame master clock `cycles` to the end of the
 * current window: the rest of VBlank, or the rest of the current line. Rates
 * are bytes (or words) per line, following the reference emulator (EXP-0018).
 */
static void md_dma_update(md_system_t *sys, int32_t cycles, bool fill_start) {
    static const uint16_t k_rate[2][2] = { { 16u, 18u }, { 166u, 204u } };
    const md_vdp_t *vdp = &sys->vdp;
    bool blank = vdp->in_vblank || (vdp->reg[1] & 0x40u) == 0u;
    /* 32-bit: times are below 2^21 and rates below 2^8 (EXP-0025). */
    int32_t rate = (int32_t)(k_rate[blank ? 1 : 0][md_h40(sys) ? 1 : 0] >> (sys->dma_type & 1u));
    if (sys->dma_type == 0u) {
        if (rate == 166) rate = 161; /* refresh slots lost with the display off */
        else if (rate == 204) rate = 198;
    } else if (fill_start) {
        cycles += 2 * (MD_MCLK_PER_LINE / rate); /* initial data port write */
    }

    int32_t dma_cycles = vdp->in_vblank
        ? (int32_t)(MD_LINES_PER_FRAME - MD_ACTIVE_LINES - 1) * MD_MCLK_PER_LINE - cycles
        : md_line_start(sys) + MD_MCLK_PER_LINE - cycles;
    int32_t units = dma_cycles * rate / MD_MCLK_PER_LINE;
    if ((int32_t)sys->dma_remaining < units) {
        units = (int32_t)sys->dma_remaining;
        dma_cycles = units * MD_MCLK_PER_LINE / rate;
    }
    sys->dma_end_mclk = cycles + dma_cycles;
    if (sys->dma_type < 2u) {
        md_cpu_wait_until(sys, sys->dma_end_mclk);
    } else {
        sys->dma_busy = true;
    }
    if (units > 0) {
        sys->dma_remaining -= (uint32_t)units;
    }
}

/* DMA progress at a line start, outside any instruction: apply a halt at once. */
static void md_dma_line_update(md_system_t *sys, int32_t cycles) {
    md_dma_update(sys, cycles, false);
    MD_CPU(sys)->cycles += MD_CPU(sys)->io_cycles;
    MD_CPU(sys)->io_cycles = 0u;
    MD_CPU(sys)->io_halt_cycles = 0u;
}

/*
 * VDP access slots (master clocks from line start) available to FIFO
 * writes during active display, repeated for the next line, following the
 * reference emulator (EXP-0019).
 */
static const int16_t k_fifo_slots_h32[] = {
    230, 510, 810, 970, 1130, 1450, 1610, 1770, 2090, 2250, 2410, 2730, 2890, 3050, 3350, 3370,
    3420 + 230, 3420 + 510, 3420 + 810, 3420 + 970, 3420 + 1130, 3420 + 1450,
    3420 + 1610, 3420 + 1770, 3420 + 2090, 3420 + 2250, 3420 + 2410, 3420 + 2730
};
static const int16_t k_fifo_slots_h40[] = {
    352, 820, 948, 1076, 1332, 1460, 1588, 1844, 1972, 2100, 2356, 2484, 2612, 2868, 2996, 3124,
    3364, 3380,
    3420 + 352, 3420 + 820, 3420 + 948, 3420 + 1076, 3420 + 1332, 3420 + 1460,
    3420 + 1588, 3420 + 1844, 3420 + 1972, 3420 + 2100, 3420 + 2356, 3420 + 2484
};

/*
 * A data port write takes the next open FIFO slot during active display.
 * VRAM entries need two byte slots. When all four entries are pending, the
 * 68000 waits until the oldest is written out.
 */
static void md_fifo_write_active(md_system_t *sys) {
    const md_vdp_t *vdp = &sys->vdp;
    uint8_t idx = sys->fifo_idx;
    bool h40 = md_h40(sys);
    const int16_t *slots = h40 ? k_fifo_slots_h40 : k_fifo_slots_h32;
    size_t count = h40 ? sizeof(k_fifo_slots_h40) / sizeof(k_fifo_slots_h40[0])
                       : sizeof(k_fifo_slots_h32) / sizeof(k_fifo_slots_h32[0]);
    int32_t cycles = md_frame_mclk(sys);
    int32_t last = sys->fifo_mclk[(idx + 3u) & 3u];
    if (cycles < last) {
        if (cycles < sys->fifo_mclk[idx]) {
            md_cpu_wait_until(sys, (sys->fifo_mclk[idx] + MD_MCLK_PER_CPU - 1) /
                                   MD_MCLK_PER_CPU * MD_MCLK_PER_CPU);
        }
        cycles = last;
    }
    const int32_t line_start = md_line_start(sys);
    cycles -= line_start;
    size_t slot = 0u;
    while (slot + 1u < count && cycles >= slots[slot]) {
        slot++;
    }
    size_t out = slot + (((vdp->code & 0x06u) == 0u) ? 1u : 0u);
    if (out >= count) {
        out = count - 1u;
    }
    sys->fifo_mclk[idx] = line_start + slots[out];
    sys->fifo_idx = (uint8_t)((idx + 1u) & 3u);
}

/*
 * Outside active display a write only takes the next FIFO entry (EXP-0025).
 * So does every write in the relaxed timing modes (EXP-0050): they do not
 * model the access slots of active display or the wait of a full FIFO, a
 * deliberate difference from the Mega Drive that the exact mode keeps.
 */
static inline bool md_fifo_untimed(const md_system_t *sys) {
    return M68K_TIMING_OF(MD_CPU(sys)) != M68K_TIMING_EXACT;
}

static inline void md_fifo_write(md_system_t *sys) {
    md_vblank_end_sync(sys);
    const md_vdp_t *vdp = &sys->vdp;
    if (vdp->in_vblank || (vdp->reg[1] & 0x40u) == 0u || md_fifo_untimed(sys)) {
        sys->fifo_idx = (uint8_t)((sys->fifo_idx + 1u) & 3u);
    } else {
        MDRT_PROF_EVENT(MDRT_EV_VDP_ACTIVE, 1u);
        md_fifo_write_active(sys);
    }
}

static void md_bus_after_vdp_write(md_system_t *sys) {
    if (!sys->vdp.dma_started) {
        return;
    }
    sys->vdp.dma_started = false;
    md_catch_up_lines(sys);
    md_merge_break(sys);
    sys->dma_type = sys->vdp.dma_started_type;
    sys->dma_remaining = sys->vdp.dma_started_len;
    md_dma_update(sys, md_frame_mclk(sys), sys->dma_type == 2u);
}

static void md_bus_write8(void *ctx, uint32_t addr, uint8_t val) {
    md_system_t *sys = (md_system_t *)ctx;
    uint32_t a = addr & 0xFFFFFFu;

    if (a >= 0xE00000u) {
        sys->wram[a & 0xFFFFu] = val;
        return;
    }
    if (a >= 0xA00000u && a <= 0xA0FFFFu) {
        md_z80_bus_wait(sys);
        md_z80_area_write8(sys, a & 0xFFFFu, val);
        return;
    }
    if (a >= 0xA10000u && a <= 0xA1001Fu) {
        md_io_write8(sys, a, val);
        return;
    }
    if (a == 0xA11100u) {
        md_system_set_busreq(sys, (val & 0x01u) != 0u);
        return;
    }
    if (a == 0xA11200u) {
        md_z80_set_reset(sys, (val & 0x01u) == 0u);
        return;
    }
    if (a >= 0xA14000u && a <= 0xA14003u) {
        return;
    }
    if ((a & 0xE700E0u) == 0xC00000u) {
        uint32_t voff = a & 0x1Fu;
        uint16_t dup = (uint16_t)(((uint16_t)val << 8) | val);
        MDRT_PORT_WRITE(a, val, 1u);
        if (voff < 0x04u) {
            MDRT_PROF_EVENT(MDRT_EV_VDP_DATA, 1u);
            md_fifo_write(sys);
            md_vdp_data_write16(&sys->vdp, dup);
        } else if (voff < 0x08u) {
            uint8_t old_r0 = sys->vdp.reg[0];
            uint8_t old_r1 = sys->vdp.reg[1];
            uint8_t old_r10 = sys->vdp.reg[10];
            uint8_t old_r12 = sys->vdp.reg[12];
            MDRT_PROF_EVENT(MDRT_EV_VDP_CTRL, 1u);
            md_catch_up_lines(sys);
            md_vdp_ctrl_write16(&sys->vdp, dup);
            md_bus_irq_enable_changed(sys, old_r0, old_r1);
            if (sys->vdp.reg[0] != old_r0 || sys->vdp.reg[1] != old_r1 ||
                sys->vdp.reg[10] != old_r10 ||
                (sys->dma_remaining != 0u && sys->vdp.reg[12] != old_r12)) {
                md_merge_break(sys);
            }
        } else if (voff == 0x11u) {
            sys->psg_writes++;
            if (sys->sound_write != NULL) {
                sys->sound_write(sys->sound_ctx, MD_SOUND_PSG, val);
            }
        }
        md_bus_after_vdp_write(sys);
    }
}

static void md_bus_write16_inner(void *ctx, uint32_t addr, uint16_t val);

/*
 * A VRAM word through the data port while no FIFO slot timing applies:
 * during VBlank, checked against the time because a merged slice applies
 * the end of VBlank late, or with the display off. See m68k_quick_write16_fn.
 */
static bool md_bus_quick_write16(void *ctx, uint32_t addr, uint16_t val, uint32_t now) {
    md_system_t *sys = (md_system_t *)ctx;
    md_vdp_t *vdp = &sys->vdp;
    if ((addr & 0xE700FCu) == 0xC00004u) {
        /* Address commands alone change neither line events nor IRQ state.
         * Leave register writes and possible DMA starts to the timed path. */
        if (sys->dma_remaining != 0u || (vdp->pending ? (val & 0x0080u) != 0u :
                                              (val & 0xc000u) == 0x8000u)) return false;
        MDRT_PORT_WRITE(addr & 0xFFFFFFu, val, 2u);
        md_vdp_ctrl_write16(vdp, val);
        MDRT_PROF_EVENT(MDRT_EV_VDP_CTRL, 1u);
        return true;
    }
    if ((addr & 0xE700FCu) != 0xC00000u) return false;
    if (vdp->in_vblank) {
        if ((int32_t)(now - sys->vblank_end_at) >= 0) {
            return false;
        }
    } else if ((vdp->reg[1] & 0x40u) != 0u && !md_fifo_untimed(sys)) {
        return false;
    }
    if (!md_vdp_data_write_vram(vdp, val)) {
        return false;
    }
    MDRT_PORT_WRITE(addr & 0xFFFFFFu, val, 2u);
    MDRT_PROF_EVENT(MDRT_EV_VDP_DATA, 1u);
    sys->fifo_idx = (uint8_t)((sys->fifo_idx + 1u) & 3u);
    return true;
}

bool md_bus_write_stream(md_system_t *sys, uint32_t port, const uint8_t *src,
                         uint32_t bytes, uint32_t latest) {
    if ((port & 0xe700ffu) != 0xc00000u) return false;
    if (sys->vdp.in_vblank ? (int32_t)(latest - sys->vblank_end_at) >= 0 :
                             ((sys->vdp.reg[1] & 0x40u) != 0u && !md_fifo_untimed(sys))) return false;
    if (!md_vdp_write_stream(&sys->vdp, src, bytes)) return false;
#ifdef MDRT_PORT_CHECK
    for (uint32_t i = 0; i + 1u < bytes; i += 2u) {
        MDRT_PORT_WRITE(port & 0xFFFFFFu, (uint32_t)((src[i] << 8) | src[i + 1u]), 2u);
    }
#endif
    MDRT_PROF_EVENT(MDRT_EV_VDP_DATA, bytes / 2u);
    sys->fifo_idx = (uint8_t)((sys->fifo_idx + bytes / 2u) & 3u);
    return true;
}

bool md_bus_can_write_vram_pairs(const md_system_t *sys, uint32_t ctrl_port,
                                 uint32_t data_port, uint16_t ctrl_hi, uint32_t latest) {
    const md_vdp_t *vdp = &sys->vdp;
    if ((ctrl_port & 0xE700FFu) != 0xC00004u || (data_port & 0xE700FFu) != 0xC00000u) {
        return false;
    }
    if (sys->dma_remaining != 0u || vdp->pending || vdp->dma_fill_pending ||
        vdp->reg[15] != 2u || (ctrl_hi & 0x00F0u) != 0u) {
        return false;
    }
    return vdp->in_vblank ? (int32_t)(latest - sys->vblank_end_at) < 0
                          : ((vdp->reg[1] & 0x40u) == 0u || md_fifo_untimed(sys));
}

void md_bus_write_vram_pair32(md_system_t *sys, uint16_t ctrl_lo,
                              uint16_t ctrl_hi, uint32_t data) {
    md_vdp_t *vdp = &sys->vdp;
    MDRT_PORT_WRITE(0xC00004u, ctrl_lo, 2u);
    MDRT_PORT_WRITE(0xC00004u, ctrl_hi, 2u);
    MDRT_PORT_WRITE(0xC00000u, data >> 16, 2u);
    MDRT_PORT_WRITE(0xC00000u, data & 0xFFFFu, 2u);
    vdp->cmd_latch = ctrl_lo;
    vdp->code = 0x01u;
    vdp->addr = (uint16_t)(((ctrl_hi & 3u) << 14) | (ctrl_lo & 0x3FFFu));
    (void)md_vdp_data_write_vram(vdp, (uint16_t)(data >> 16));
    (void)md_vdp_data_write_vram(vdp, (uint16_t)data);
    sys->fifo_idx = (uint8_t)((sys->fifo_idx + 2u) & 3u);
    MDRT_PROF_EVENT(MDRT_EV_VDP_CTRL, 2u);
    MDRT_PROF_EVENT(MDRT_EV_VDP_DATA, 2u);
}

static void md_bus_write16(void *ctx, uint32_t addr, uint16_t val) {
#ifdef MDRT_PROFILE
    if (((addr & 0xFFFFFFu) & 0xE700E0u) == 0xC00000u) {
        const md_system_t *prof_sys = (const md_system_t *)ctx;
        const uint64_t prof_dma = prof_sys->vdp.dma_bytes_total;
        MDRT_PROF_BEGIN(prof_vdp);
        md_bus_write16_inner(ctx, addr, val);
        MDRT_PROF_END(prof_vdp, MDRT_PROF_VDPW);
        /* The same span again under its part (the end reading is a little later). */
        if ((addr & 0x1Fu) < 0x04u) {
            MDRT_PROF_END(prof_vdp, MDRT_PROF_VDPD);
        } else if (prof_sys->vdp.dma_bytes_total != prof_dma) {
            MDRT_PROF_END(prof_vdp, MDRT_PROF_DMA);
        }
        return;
    }
#endif
    md_bus_write16_inner(ctx, addr, val);
}

static void md_bus_write16_inner(void *ctx, uint32_t addr, uint16_t val) {
    md_system_t *sys = (md_system_t *)ctx;
    uint32_t a = addr & 0xFFFFFFu;

    if (a >= 0xE00000u) {
        uint16_t off = (uint16_t)(a & 0xFFFFu);
        uint16_t next = (uint16_t)((off + 1u) & 0xFFFFu);
        sys->wram[off] = (uint8_t)(val >> 8);
        sys->wram[next] = (uint8_t)(val & 0xFFu);
        return;
    }
    /* The VDP ports come first: they take most MMIO writes (EXP-0025). */
    if ((a & 0xE700E0u) == 0xC00000u) {
        uint32_t voff = a & 0x1Fu;
        MDRT_PORT_WRITE(a, val, 2u);
        if (voff < 0x04u) {
            MDRT_PROF_EVENT(MDRT_EV_VDP_DATA, 1u);
            md_fifo_write(sys);
            md_vdp_data_write16(&sys->vdp, val);
        } else if (voff < 0x08u) {
            uint8_t old_r0 = sys->vdp.reg[0];
            uint8_t old_r1 = sys->vdp.reg[1];
            uint8_t old_r10 = sys->vdp.reg[10];
            uint8_t old_r12 = sys->vdp.reg[12];
            MDRT_PROF_EVENT(MDRT_EV_VDP_CTRL, 1u);
            md_catch_up_lines(sys);
            md_vdp_ctrl_write16(&sys->vdp, val);
            md_bus_irq_enable_changed(sys, old_r0, old_r1);
            if (sys->vdp.reg[0] != old_r0 || sys->vdp.reg[1] != old_r1 ||
                sys->vdp.reg[10] != old_r10 ||
                (sys->dma_remaining != 0u && sys->vdp.reg[12] != old_r12)) {
                md_merge_break(sys);
            }
        } else if (voff == 0x10u || voff == 0x11u) {
            sys->psg_writes++;
            if (sys->sound_write != NULL) {
                sys->sound_write(sys->sound_ctx, MD_SOUND_PSG, (uint8_t)val);
            }
        }
        md_bus_after_vdp_write(sys);
        return;
    }
    if (a >= 0xA00000u && a <= 0xA0FFFFu) {
        /* The Z80 bus is 8-bit: one access with the high byte. */
        md_z80_bus_wait(sys);
        md_z80_area_write8(sys, a & 0xFFFFu, (uint8_t)(val >> 8));
        return;
    }
    if (a >= 0xA10000u && a <= 0xA1001Fu) {
        md_io_write8(sys, a, (uint8_t)(val & 0xFFu));
        return;
    }
    if (a >= 0xA11100u && a <= 0xA11101u) {
        md_system_set_busreq(sys, (val & 0x0100u) != 0u);
        return;
    }
    if (a >= 0xA11200u && a <= 0xA11201u) {
        md_z80_set_reset(sys, (val & 0x0100u) == 0u);
        return;
    }
    if (a >= 0xA14000u && a <= 0xA14003u) {
        return;
    }
}

static void md_bus_write32(void *ctx, uint32_t addr, uint32_t val) {
    md_bus_write16(ctx, addr, (uint16_t)(val >> 16));
    md_bus_write16(ctx, addr + 2u, (uint16_t)(val & 0xFFFFu));
}

static void md_bus_irq_ack(void *ctx, uint8_t level) {
    md_system_t *sys = (md_system_t *)ctx;
    (void)level;
    md_catch_up_lines(sys);

    /* VInt has priority when it is enabled and pending. */
    if ((sys->vdp.reg[1] & 0x20u) && sys->vdp.vint_pending) {
        sys->vdp.vint_pending = false;
    } else {
        sys->vdp.hint_pending = false;
    }
    md_bus_sync_irq(sys);
}

/*
 * The autovector acknowledge waits for the 68000 E clock (CPU / 10). The
 * reference emulator takes 50..59 cycles in total by the frame cycle count
 * modulo 10 (EXP-0019).
 */
static uint32_t md_bus_irq_wait(void *ctx, uint64_t at) {
    static const uint8_t k_total[10] = { 50u, 59u, 58u, 57u, 56u, 55u, 54u, 53u, 52u, 51u };
    const md_system_t *sys = (const md_system_t *)ctx;
    int32_t mclk = md_mclk_at(sys, at);
    int32_t phase = (mclk / MD_MCLK_PER_CPU) % 10;
    if (phase < 0) phase += 10;
    return (uint32_t)k_total[phase] - 44u;
}

/*
 * Place the 68000 at its power-on point in the first frame, charge the reset
 * exception and align the first bus refresh to the 128-cycle grid.
 */
static void md_power_on_timing(md_system_t *sys) {
    sys->cycle_base = MD_CPU(sys)->cycles;
    sys->mclk_base = MD_POWER_ON_MCLK;
    md_vblank_end_update(sys);
    sys->line_mclk0 = 0;
    sys->vint_armed = false;
    sys->dma_remaining = 0u;
    sys->dma_type = 0u;
    sys->dma_busy = false;
    sys->dma_end_mclk = 0;
    for (unsigned i = 0u; i < 4u; i++) {
        sys->fifo_mclk[i] = 0;
    }
    sys->fifo_idx = 0u;
    sys->ym_busy_mclk = 0;
    md_dac_init(&sys->dac);
    MD_CPU(sys)->cycles += MD_RESET_CYCLES;
    const int32_t grid = MD_REFRESH_PERIOD * MD_MCLK_PER_CPU;
    int32_t refresh_mclk = ((int32_t)md_frame_mclk(sys) / grid) * grid + grid;
    MD_CPU(sys)->refresh_at = sys->cycle_base +
        (uint32_t)((refresh_mclk - sys->mclk_base) / MD_MCLK_PER_CPU);
}

void md_system_init(md_system_t *sys, uint8_t wram[static MD_WRAM_SIZE],
                    uint8_t vram[static MD_VRAM_SIZE],
                    const uint8_t *rom, uint32_t rom_size, bool is_japan) {
    m68k_bus_t bus;

    memset(sys, 0, sizeof(*sys));
    memset(wram, 0, MD_WRAM_SIZE);
    sys->wram = wram;
    sys->rom = rom;
    sys->rom_size = rom_size;
    sys->region_reg = is_japan ? 0x20u : 0xA0u;
    sys->z80_reset = true;

    md_vdp_init(&sys->vdp, vram, md_bus_dma_read16, sys);
    sys->vdp.dma_rom = rom;
    sys->vdp.dma_rom_size = rom_size;
    sys->vdp.dma_wram = sys->wram;

    memset(&bus, 0, sizeof(bus));
    bus.read8 = md_bus_read8;
    bus.read16 = md_bus_read16;
    bus.read32 = md_bus_read32;
    bus.write8 = md_bus_write8;
    bus.write16 = md_bus_write16;
    bus.write32 = md_bus_write32;
    bus.irq_ack = md_bus_irq_ack;
    bus.irq_wait = md_bus_irq_wait;
    bus.quick_write16 = md_bus_quick_write16;
    bus.bus_ctx = sys;
    bus.fast_rom = rom;
    bus.fast_rom_size = rom_size;
    bus.fast_wram = sys->wram;
    bus.fast_md = sys;

    m68k_init(MD_CPU(sys), &bus);
    MD_CPU(sys)->refresh_period = MD_REFRESH_PERIOD;
    MD_CPU(sys)->irq_on_run_only = true;
    MD_CPU(sys)->subcycle_units = MD_MCLK_PER_CPU;
    m68k_reset(MD_CPU(sys));
    md_power_on_timing(sys);
}

void md_system_set_pal(md_system_t *sys) {
    sys->region_reg = 0xE0u;
    sys->vdp.pal_mode = true;
}

void md_system_set_timing(md_system_t *sys, m68k_timing_t mode) {
    /* A relaxed mode also clears the refresh period md_system_init set. */
    m68k_set_timing(MD_CPU(sys), mode);
}

void md_system_reset(md_system_t *sys) {
    memset(sys->wram, 0, MD_WRAM_SIZE);
    memset(sys->zram, 0, sizeof(sys->zram));
    memset(sys->io_data, 0, sizeof(sys->io_data));
    memset(sys->io_ctrl, 0, sizeof(sys->io_ctrl));
    sys->z80_busreq = false;
    sys->z80_reset = true;
    md_dac_flag_reset(&sys->dac);
    sys->frame_count = 0u;
    sys->z80_ram_reads = 0u;
    sys->z80_ram_writes = 0u;
    sys->ym_writes = 0u;
    sys->psg_writes = 0u;
    md_vdp_reset(&sys->vdp);
    m68k_reset(MD_CPU(sys));
    md_power_on_timing(sys);
}

void md_system_set_pad(md_system_t *sys, uint8_t port, uint16_t mask) {
    if (port < 2u) {
        sys->pad_state[port] = mask;
    }
}

/* Run the 68000 until the frame-relative master clock reaches target. */
static void md_run_to(md_system_t *sys, int32_t target) {
    int32_t now = md_frame_mclk(sys);
    if (now < target) {
        m68k_run(MD_CPU(sys), (uint32_t)(target - now + MD_MCLK_PER_CPU - 1) / MD_MCLK_PER_CPU);
    }
}

static void md_hint_line(md_system_t *sys) {
    md_vdp_t *vdp = &sys->vdp;
    if (vdp->hint_counter == 0u) {
        vdp->hint_counter = vdp->reg[10];
        vdp->hint_pending = true;
        md_bus_sync_irq(sys);
    } else {
        vdp->hint_counter--;
    }
}

/*
 * One frame starts at line 224 (VBlank) and ends after active line 223,
 * matching the line schedule of the reference emulator (EXP-0018).
 */
static void md_system_step_frame_inner(md_system_t *sys);

void md_system_step_frame(md_system_t *sys) {
    MDRT_PROF_BEGIN(prof_frame);
    md_system_step_frame_inner(sys);
    MDRT_PROF_END(prof_frame, MDRT_PROF_FRAME);
}

/* Line-start events for frame line index k (1..261; 0 = line 224 is separate). */
static void md_line_events(md_system_t *sys, uint16_t k) {
    md_vdp_t *vdp = &sys->vdp;
    sys->line_mclk0 = (int32_t)k * MD_MCLK_PER_LINE;
    vdp->scanline = (uint16_t)((MD_ACTIVE_LINES + k) % MD_LINES_PER_FRAME);
    if (k == MD_LINES_PER_FRAME - MD_ACTIVE_LINES - 1u) {
        /* Line 261: the H-Int counter reloads and VBlank ends. */
        vdp->hint_counter = vdp->reg[10];
        vdp->in_vblank = false;
        if (sys->dma_remaining != 0u) {
            md_dma_line_update(sys, sys->line_mclk0);
        }
    } else if (k >= MD_LINES_PER_FRAME - MD_ACTIVE_LINES) {
        /* Active display: DMA progress, then the H-Int counter. */
        if (sys->dma_remaining != 0u) {
            md_dma_line_update(sys, sys->line_mclk0);
        }
        md_hint_line(sys);
    }
}

/* The active-line rate is constant while a fill/copy runs with display
 * disabled. Never merge the line that can finish the transfer: its last
 * busy status read still needs the exact fractional-line deadline. */
static uint32_t md_blank_dma_rate(const md_system_t *sys) {
    if ((sys->vdp.reg[1] & 0x40u) || sys->dma_type < 2u ||
        (sys->vdp.reg[0] & 0x10u)) return 0u;
    return (md_h40(sys) ? 204u : 166u) >> (sys->dma_type & 1u);
}

/* Apply line-start events for lines that began during a merged run. */
static void md_catch_up_lines(md_system_t *sys) {
    if (!sys->lazy_lines) {
        return;
    }
    uint16_t now = md_line_index_now(sys);
    if (now >= sys->lazy_end) {
        now = (uint16_t)(sys->lazy_end - 1u);
    }
    if (sys->lines_done >= now) {
        return;
    }
    if (sys->dma_remaining != 0u && sys->lines_done >= MD_LINES_PER_FRAME - MD_ACTIVE_LINES - 1u &&
        md_blank_dma_rate(sys) != 0u) {
        uint32_t units = (uint32_t)(now - sys->lines_done) * md_blank_dma_rate(sys);
        /* md_merge_end bounded this interval to complete lines. */
        sys->dma_remaining -= units;
        sys->dma_end_mclk = (int32_t)(now + 1u) * MD_MCLK_PER_LINE;
        sys->dma_busy = true;
    } else if (sys->dma_remaining != 0u) {
        while (sys->lines_done < now) {
            sys->lines_done++;
            md_line_events(sys, sys->lines_done);
        }
        return;
    }
    /*
     * No DMA in progress: the events of lines (lines_done, now] reduce to
     * the end of VBlank at line 261 and the H-Int counter, which runs one
     * step per active line (EXP-0025).
     */
    md_vdp_t *vdp = &sys->vdp;
    const uint16_t last_vblank = MD_LINES_PER_FRAME - MD_ACTIVE_LINES - 1u;
    const uint16_t first = (uint16_t)(sys->lines_done + 1u);
    if (first <= last_vblank && now >= last_vblank) {
        vdp->hint_counter = vdp->reg[10];
        vdp->in_vblank = false;
    }
    const uint16_t first_active = (first > last_vblank) ? first : (uint16_t)(last_vblank + 1u);
    if (now >= first_active) {
        const uint32_t steps = (uint32_t)(now - first_active) + 1u;
        uint32_t counter = vdp->hint_counter;
        if (steps <= counter) {
            counter -= steps;
        } else {
            /* Runs out, reloads (raising H-Int), then repeats every reg[10] + 1 lines. */
            const uint32_t reload = vdp->reg[10];
            counter = reload - (steps - counter - 1u) % (reload + 1u);
            vdp->hint_pending = true;
            md_bus_sync_irq(sys);
        }
        vdp->hint_counter = (uint8_t)counter;
    }
    sys->lines_done = now;
    sys->line_mclk0 = (int32_t)now * MD_MCLK_PER_LINE;
    vdp->scanline = (uint16_t)((MD_ACTIVE_LINES + now) % MD_LINES_PER_FRAME);
}

static void md_merge_break(md_system_t *sys) {
    if (sys->lazy_lines) {
        MD_CPU(sys)->run_break = true;
    }
}

/*
 * End (exclusive) of the lines that can run as one slice from line k: no
 * line between needs an event or an interrupt sample of its own.
 */
static uint16_t md_merge_end(const md_system_t *sys, uint16_t k) {
    const uint16_t last_vblank = MD_LINES_PER_FRAME - MD_ACTIVE_LINES - 1u; /* 37 */
    /*
     * With H-Int off and no DMA in progress the slice runs to the end of
     * the frame, across the end of VBlank at line 261: that event is
     * applied on demand like the others (md_vblank_end_sync, EXP-0025).
     */
    if ((sys->vdp.reg[0] & 0x10u) == 0u && sys->dma_remaining == 0u) {
        return MD_LINES_PER_FRAME;
    }
    if (k < last_vblank) {
        return last_vblank;
    }
    uint32_t rate = md_blank_dma_rate(sys);
    if (rate != 0u && sys->dma_remaining > rate) {
        uint32_t end = k + 1u + (sys->dma_remaining - 1u) / rate;
        return (uint16_t)(end < MD_LINES_PER_FRAME ? end : MD_LINES_PER_FRAME);
    }
    return (uint16_t)(k + 1u);
}

/*
 * One frame starts at line 224 (VBlank) and ends after active line 223,
 * matching the line schedule of the reference emulator (EXP-0018). Lines
 * without events run as merged slices (EXP-0023).
 */
void md_system_set_no_lag(md_system_t *sys, bool on) {
    sys->no_lag = on;
    sys->no_lag_reads_flag = md_rom_is_sor3(sys->rom, sys->rom_size);
}

/* The 68000 is where the no-lag reference may start a frame. */
static bool md_no_lag_waits(const md_system_t *sys) {
    const m68k_t *cpu = &sys->cpu;
    return m68k_at_idle_poll(cpu) && !(sys->no_lag_reads_flag && m68k_idle_poll_done(cpu));
}

/*
 * No-lag reference (M2.2a): run the 68000 with the frame clock held until it is
 * in a work RAM poll loop. Raising cycle_base by the cycles run keeps
 * md_frame_mclk where it was, so no line, interrupt or frame deadline
 * passes meanwhile. Hardware the code may wait on finishes at once instead
 * (the data of a DMA, fill or copy is already written; only its busy time
 * is modelled): DMA busy, the VDP write FIFO and the YM2612 busy flag.
 */
static void md_no_lag_finish(md_system_t *sys) {
    m68k_t *cpu = MD_CPU(sys);
    if (cpu->stopped || cpu->faulted || md_no_lag_waits(sys)) {
        return;
    }
    sys->no_lag_catchups++;
    uint64_t spent = 0u;
    while (!md_no_lag_waits(sys) && !cpu->faulted && !cpu->stopped) {
        if (spent >= MD_NO_LAG_LIMIT) {
            sys->no_lag_giveups++;
            sys->no_lag_last = sys->frame_count + 1u;
            sys->no_lag_pc = cpu->pc & 0x00FFFFFFu;
            break;
        }
        const uint64_t c0 = m68k_now(cpu);
        (void)m68k_run(cpu, 16u);
        const uint64_t ran = m68k_now(cpu) - c0;
        sys->cycle_base += ran;
        md_vblank_end_update(sys);
        sys->dma_remaining = 0u;
        sys->dma_busy = false;
        sys->dma_end_mclk = 0;
        for (unsigned i = 0u; i < 4u; i++) {
            sys->fifo_mclk[i] = 0;
        }
        sys->ym_busy_mclk = 0;
        spent += ran;
        if (ran == 0u) {
            break;
        }
    }
    sys->no_lag_cycles += spent;
}

void md_system_finish_logic(md_system_t *sys) {
    if (sys->no_lag) {
        md_no_lag_finish(sys);
    }
}

static void md_system_step_frame_inner(md_system_t *sys) {
    md_vdp_t *vdp = &sys->vdp;

    if (sys->no_lag) {
        md_no_lag_finish(sys);
    }

    /* Line 224: VBlank starts, VInt follows a fixed delay into the line. */
    sys->line_mclk0 = 0;
    sys->lines_done = 0u;
    vdp->scanline = MD_ACTIVE_LINES;
    vdp->in_vblank = true;
    sys->dma_busy = false;
    for (unsigned i = 0u; i < 4u; i++) {
        sys->fifo_mclk[i] = 0;
    }
    if (sys->dma_remaining != 0u) {
        md_dma_line_update(sys, 0);
    }
    if (vdp->hint_counter == 0u) {
        vdp->hint_pending = true;
        md_bus_sync_irq(sys);
    }
    if (sys->vint_armed) {
        md_run_to(sys, md_h40(sys) ? MD_VINT_MCLK_H40 : MD_VINT_MCLK_H32);
        vdp->vint_pending = true;
        md_bus_sync_irq(sys);
    }
    sys->vint_armed = true;

    /*
     * The rest of line 224 merges with the VBlank lines after it: none of
     * them has an event, and the interrupt sample a line start would take
     * finds nothing the sample above did not (EXP-0025).
     */
    uint16_t k = 0u;
    while (k < MD_LINES_PER_FRAME) {
        if (sys->lines_done < k) {
            sys->lines_done = k;
            md_line_events(sys, k);
        }
        uint16_t end = md_merge_end(sys, k);
        if (end <= k + 1u) {
            md_run_to(sys, (int32_t)(k + 1u) * MD_MCLK_PER_LINE);
            k++;
            continue;
        }
        sys->lazy_lines = true;
        sys->lazy_end = end;
        md_run_to(sys, (int32_t)end * MD_MCLK_PER_LINE);
        md_catch_up_lines(sys);
        sys->lazy_lines = false;
        if (!MD_CPU(sys)->run_break) {
            k = end;
            continue;
        }
        /*
         * A register write or DMA ended the slice. Finish the current line
         * without the interrupt sample a new line would take, then go on
         * line by line.
         */
        MD_CPU(sys)->run_break = false;
        uint16_t cur = sys->lines_done;
        sys->line_mclk0 = (int32_t)cur * MD_MCLK_PER_LINE;
        vdp->scanline = (uint16_t)((MD_ACTIVE_LINES + cur) % MD_LINES_PER_FRAME);
        MD_CPU(sys)->skip_entry_sample = true;
        md_run_to(sys, (int32_t)(cur + 1u) * MD_MCLK_PER_LINE);
        MD_CPU(sys)->skip_entry_sample = false;
        k = (uint16_t)(cur + 1u);
    }

    /* Rebase so frame time stays small: same instant, next frame's origin. */
    uint64_t now_cycles = m68k_now(MD_CPU(sys));
    sys->mclk_base = md_mclk_at(sys, now_cycles) - MD_LINES_PER_FRAME * MD_MCLK_PER_LINE;
    sys->cycle_base = now_cycles;
    md_vblank_end_update(sys);
    sys->dma_end_mclk = 0;
    sys->ym_busy_mclk -= MD_LINES_PER_FRAME * MD_MCLK_PER_LINE;
    if (sys->ym_busy_mclk < 0) sys->ym_busy_mclk = 0;
    sys->frame_count++;
}

int64_t md_system_frame_mclk(const md_system_t *sys) {
    return md_frame_mclk(sys);
}

int64_t md_system_abs_mclk(const md_system_t *sys) {
    return (int64_t)sys->frame_count * MD_LINES_PER_FRAME * MD_MCLK_PER_LINE + md_frame_mclk(sys);
}

size_t md_system_dac_drain(md_system_t *sys, md_dac_write_t *out, size_t cap) {
    int64_t until = (int64_t)sys->frame_count * MD_LINES_PER_FRAME * MD_MCLK_PER_LINE;
    return md_dac_run(&sys->dac, until, out, cap);
}
