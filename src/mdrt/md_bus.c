#include "md_bus.h"

#include <string.h>

static void md_bus_sync_irq(md_system_t *sys) {
    uint8_t level = 0u;

    if (sys->vdp.vint_pending && (sys->vdp.reg[1] & 0x20u)) {
        level = 6u;
    } else if (sys->vdp.hint_pending && (sys->vdp.reg[0] & 0x10u)) {
        level = 4u;
    }
    m68k_set_irq(&sys->cpu, level);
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

static uint8_t md_io_read_port(const md_system_t *sys, uint8_t port) {
    uint8_t ctrl = sys->io_ctrl[port];
    uint8_t out = sys->io_data[port];
    uint8_t in_bits = 0x7Fu;

    if (port < 2u) {
        uint16_t pad = sys->pad_state[port];
        bool th = (ctrl & 0x40u) ? ((out & 0x40u) != 0u) : true;

        in_bits = 0u;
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
            if (!(pad & MD_BTN_DOWN)) {
                in_bits |= 0x02u;
            }
            if (!(pad & MD_BTN_UP)) {
                in_bits |= 0x01u;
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
        uint32_t zoff = a & 0xFFFFu;
        if (zoff < 0x2000u) {
            sys->z80_ram_reads++;
            return sys->zram[zoff];
        }
        if (zoff >= 0x4000u && zoff <= 0x4003u) {
            return 0x00u;
        }
        return 0xFFu;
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
        if (voff < 0x04u) {
            word = md_vdp_data_read16(&sys->vdp);
        } else if (voff < 0x08u) {
            word = md_vdp_ctrl_read16(&sys->vdp);
            md_bus_sync_irq(sys);
        } else if (voff < 0x0Au) {
            word = md_vdp_hv_read16(&sys->vdp, sys->line_cycle);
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
        uint8_t hi = md_bus_read8(ctx, a);
        uint8_t lo = md_bus_read8(ctx, a + 1u);
        return (uint16_t)(((uint16_t)hi << 8) | lo);
    }
    if (a >= 0xA10000u && a <= 0xA1001Fu) {
        return (uint16_t)md_io_read8(sys, a);
    }
    if (a >= 0xA11100u && a <= 0xA11101u) {
        return (sys->z80_busreq || sys->z80_reset) ? 0x0000u : 0x0100u;
    }
    if ((a & 0xE700E0u) == 0xC00000u) {
        uint32_t voff = a & 0x1Fu;
        if (voff < 0x04u) {
            return md_vdp_data_read16(&sys->vdp);
        }
        if (voff < 0x08u) {
            uint16_t st = md_vdp_ctrl_read16(&sys->vdp);
            md_bus_sync_irq(sys);
            return st;
        }
        if (voff < 0x0Au) {
            return md_vdp_hv_read16(&sys->vdp, sys->line_cycle);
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

static void md_bus_charge_dma_stall(md_system_t *sys, uint64_t dma_before) {
    uint64_t delta = sys->vdp.dma_bytes_total - dma_before;
    if (delta == 0u) {
        return;
    }
    bool h40 = (sys->vdp.reg[12] & 0x01u) != 0u;
    bool blanking = sys->vdp.in_vblank || !(sys->vdp.reg[1] & 0x40u);
    uint64_t stall;
    if (blanking) {
        stall = h40 ? (delta * 488u) / 204u : (delta * 488u) / 166u;
    } else {
        stall = h40 ? (delta * 488u) / 18u : (delta * 488u) / 16u;
    }
    sys->cpu.cycles += stall;
}

static void md_bus_write8(void *ctx, uint32_t addr, uint8_t val) {
    md_system_t *sys = (md_system_t *)ctx;
    uint32_t a = addr & 0xFFFFFFu;

    if (a >= 0xE00000u) {
        sys->wram[a & 0xFFFFu] = val;
        return;
    }
    if (a >= 0xA00000u && a <= 0xA0FFFFu) {
        uint32_t zoff = a & 0xFFFFu;
        if (zoff < 0x2000u) {
            sys->z80_ram_writes++;
            sys->zram[zoff] = val;
        } else if (zoff >= 0x4000u && zoff <= 0x4003u) {
            sys->ym_writes++;
        }
        return;
    }
    if (a >= 0xA10000u && a <= 0xA1001Fu) {
        md_io_write8(sys, a, val);
        return;
    }
    if (a == 0xA11100u) {
        sys->z80_busreq = (val & 0x01u) != 0u;
        return;
    }
    if (a == 0xA11200u) {
        sys->z80_reset = (val & 0x01u) == 0u;
        return;
    }
    if (a >= 0xA14000u && a <= 0xA14003u) {
        return;
    }
    if ((a & 0xE700E0u) == 0xC00000u) {
        uint32_t voff = a & 0x1Fu;
        uint16_t dup = (uint16_t)(((uint16_t)val << 8) | val);
        uint64_t dma_before = sys->vdp.dma_bytes_total;
        if (voff < 0x04u) {
            md_vdp_data_write16(&sys->vdp, dup);
        } else if (voff < 0x08u) {
            md_vdp_ctrl_write16(&sys->vdp, dup);
            md_bus_sync_irq(sys);
        } else if (voff == 0x11u) {
            sys->psg_writes++;
        }
        md_bus_charge_dma_stall(sys, dma_before);
    }
}

static void md_bus_write16(void *ctx, uint32_t addr, uint16_t val) {
    md_system_t *sys = (md_system_t *)ctx;
    uint32_t a = addr & 0xFFFFFFu;

    if (a >= 0xE00000u) {
        uint16_t off = (uint16_t)(a & 0xFFFFu);
        uint16_t next = (uint16_t)((off + 1u) & 0xFFFFu);
        sys->wram[off] = (uint8_t)(val >> 8);
        sys->wram[next] = (uint8_t)(val & 0xFFu);
        return;
    }
    if (a >= 0xA00000u && a <= 0xA0FFFFu) {
        md_bus_write8(ctx, a, (uint8_t)(val >> 8));
        md_bus_write8(ctx, a + 1u, (uint8_t)(val & 0xFFu));
        return;
    }
    if (a >= 0xA10000u && a <= 0xA1001Fu) {
        md_io_write8(sys, a, (uint8_t)(val & 0xFFu));
        return;
    }
    if (a >= 0xA11100u && a <= 0xA11101u) {
        sys->z80_busreq = (val & 0x0100u) != 0u;
        return;
    }
    if (a >= 0xA11200u && a <= 0xA11201u) {
        sys->z80_reset = (val & 0x0100u) == 0u;
        return;
    }
    if (a >= 0xA14000u && a <= 0xA14003u) {
        return;
    }
    if ((a & 0xE700E0u) == 0xC00000u) {
        uint32_t voff = a & 0x1Fu;
        uint64_t dma_before = sys->vdp.dma_bytes_total;
        if (voff < 0x04u) {
            md_vdp_data_write16(&sys->vdp, val);
        } else if (voff < 0x08u) {
            md_vdp_ctrl_write16(&sys->vdp, val);
            md_bus_sync_irq(sys);
        } else if (voff == 0x10u || voff == 0x11u) {
            sys->psg_writes++;
        }
        md_bus_charge_dma_stall(sys, dma_before);
    }
}

static void md_bus_write32(void *ctx, uint32_t addr, uint32_t val) {
    md_bus_write16(ctx, addr, (uint16_t)(val >> 16));
    md_bus_write16(ctx, addr + 2u, (uint16_t)(val & 0xFFFFu));
}

static void md_bus_irq_ack(void *ctx, uint8_t level) {
    md_system_t *sys = (md_system_t *)ctx;

    if (level == 6u) {
        sys->vdp.vint_pending = false;
    } else if (level == 4u) {
        sys->vdp.hint_pending = false;
    }
    md_bus_sync_irq(sys);
}

void md_system_init(md_system_t *sys, uint8_t wram[static MD_WRAM_SIZE],
                    const uint8_t *rom, uint32_t rom_size, bool is_japan) {
    m68k_bus_t bus;

    memset(sys, 0, sizeof(*sys));
    memset(wram, 0, MD_WRAM_SIZE);
    sys->wram = wram;
    sys->rom = rom;
    sys->rom_size = rom_size;
    sys->region_reg = is_japan ? 0x20u : 0xA0u;
    sys->z80_reset = true;

    md_vdp_init(&sys->vdp, md_bus_dma_read16, sys);

    memset(&bus, 0, sizeof(bus));
    bus.read8 = md_bus_read8;
    bus.read16 = md_bus_read16;
    bus.read32 = md_bus_read32;
    bus.write8 = md_bus_write8;
    bus.write16 = md_bus_write16;
    bus.write32 = md_bus_write32;
    bus.irq_ack = md_bus_irq_ack;
    bus.bus_ctx = sys;
    bus.fast_rom = rom;
    bus.fast_rom_size = rom_size;
    bus.fast_wram = sys->wram;

    m68k_init(&sys->cpu, &bus);
    m68k_reset(&sys->cpu);
}

void md_system_reset(md_system_t *sys) {
    memset(sys->wram, 0, MD_WRAM_SIZE);
    memset(sys->zram, 0, sizeof(sys->zram));
    memset(sys->io_data, 0, sizeof(sys->io_data));
    memset(sys->io_ctrl, 0, sizeof(sys->io_ctrl));
    sys->z80_busreq = false;
    sys->z80_reset = true;
    sys->frame_count = 0u;
    sys->z80_ram_reads = 0u;
    sys->z80_ram_writes = 0u;
    sys->ym_writes = 0u;
    sys->psg_writes = 0u;
    sys->line_cycle = 0u;
    md_vdp_reset(&sys->vdp);
    m68k_reset(&sys->cpu);
}

void md_system_set_pad(md_system_t *sys, uint8_t port, uint16_t mask) {
    if (port < 2u) {
        sys->pad_state[port] = mask;
    }
}

static void md_run_slice(md_system_t *sys, uint32_t budget, int32_t *carry) {
    int32_t target = (int32_t)budget - *carry;
    uint64_t start = sys->cpu.cycles;
    if (target > 0) {
        m68k_run(&sys->cpu, (uint32_t)target);
    }
    int32_t ran = (int32_t)(sys->cpu.cycles - start);
    *carry = ran - target;
}

void md_system_step_frame(md_system_t *sys) {
    int32_t carry = 0;
    for (uint16_t step = 0u; step < 262u; step++) {
        uint16_t line = (uint16_t)((224u + step) % 262u);
        sys->vdp.scanline = line;
        sys->vdp.in_hblank = false;

        if (line == 0u) {
            sys->vdp.in_vblank = false;
            sys->vdp.vint_pending = false;
            sys->vdp.hint_pending = false;
            sys->vdp.hint_counter = sys->vdp.reg[10];
            md_bus_sync_irq(sys);
        } else if (line == 224u) {
            sys->vdp.in_vblank = true;
            sys->vdp.vint_pending = true;
            md_bus_sync_irq(sys);
        }

        sys->line_cycle = 0u;
        md_run_slice(sys, 380u, &carry);

        sys->vdp.in_hblank = true;
        sys->line_cycle = 380u;
        if (line < 224u) {
            if (sys->vdp.hint_counter == 0u) {
                sys->vdp.hint_counter = sys->vdp.reg[10];
                if (sys->vdp.reg[0] & 0x10u) {
                    sys->vdp.hint_pending = true;
                    md_bus_sync_irq(sys);
                }
            } else {
                sys->vdp.hint_counter--;
            }
        }
        md_run_slice(sys, 108u, &carry);
        sys->vdp.in_hblank = false;
    }

    sys->frame_count++;
}
