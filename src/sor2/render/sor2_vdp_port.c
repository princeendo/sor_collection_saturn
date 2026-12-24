/*
 * The Genesis VDP port decoder (sor2_vdp_port.h). Semantics follow the host
 * reference VDP, tools/host_ref/mdrt/md_vdp.c, function for function:
 * control words (md_vdp_ctrl_write16), data words (md_vdp_data_write16,
 * vdp_write_target16), 68000 DMA (vdp_run_dma_68k), fill
 * (vdp_run_dma_fill) and copy (vdp_run_dma_copy). Only what lands in VDP
 * memory and registers is reproduced; none of md_vdp's timing is.
 *
 * SOR2_VDP_PORT_MUTANT (host check failure cases only, never in a build):
 *   1  the auto-increment is always 2, whatever register 15 says
 *   2  a DMA length of 0 moves nothing (the hardware moves $10000)
 *   3  a fill runs at its command word, before the data port word
 *   4  a 68000 DMA's source does not wrap in its 128 KiB window
 *   5  a data port word to an odd VRAM address is not byte-swapped
 *   6  a stretch of data port words (sor2_vdp_port_data_words) goes on
 *      with the run whatever register 15 says
 *   7  (SOR1_RENDER) a DMA at another stride does not stop at VRAM's end
 */
#include "sor2_vdp_port.h"

#include <string.h>

#ifndef SOR2_VDP_PORT_MUTANT
#define SOR2_VDP_PORT_MUTANT 0
#endif

enum {
    CODE_VRAM = 0x01u,
    CODE_CRAM = 0x03u,
    CODE_VSRAM = 0x05u,
    CODE_DMA = 0x20u,
    MODE2_DMA_ON = 0x10u,
};

static sor2_vdp_port_state_t s;
static sor2_vdp_port_stats_t s_stats;
static sor2_vdp_sink_t s_sink;

/*
 * Runs (sor2_vdp_port_set_runs): VRAM words stored at consecutive addresses
 * are held here and handed to vram() as one event, before any other event
 * and at sor2_vdp_port_flush. The sink sees the same bytes land in the same
 * order, in fewer calls: on the Saturn each call from the lifted logic
 * mostly costs cache misses, so a run of words costs about what one did.
 */
#define RUN_BYTES 1024u /* a 64-cell plane row is 128: an area change's rows go as one event per 8 */
static bool s_runs;
static uint8_t s_run[RUN_BYTES] __attribute__((aligned(4))); /* word loads in the sink (sor2_rnd's store_plane) */
static uint32_t s_run_dest, s_run_len;

static __attribute__((noinline)) void run_flush(void) {
    if (s_run_len != 0u) {
        const uint32_t len = s_run_len;
        s_run_len = 0u;
        s_sink.vram(s_sink.ctx, (uint16_t)s_run_dest, s_run, len);
    }
}

/* Two bytes for VRAM `dest` (even), into the run or straight to the sink. */
static void vram_word(uint16_t dest, const uint8_t b[2]) {
    if (!s_runs) {
        s_sink.vram(s_sink.ctx, dest, b, 2u);
        return;
    }
    if (s_run_len == 0u || dest != s_run_dest + s_run_len || s_run_len == RUN_BYTES) {
        run_flush();
        s_run_dest = dest;
    }
    s_run[s_run_len] = b[0];
    s_run[s_run_len + 1u] = b[1];
    s_run_len += 2u;
}
#if SOR2_VDP_PORT_MUTANT == 3
static uint16_t s_last_data;
#endif

static uint8_t auto_inc(void) {
#if SOR2_VDP_PORT_MUTANT == 1
    return 2u;
#else
    return s.reg[15];
#endif
}

/* Registers 19-23 as a DMA reads them: the length in words or bytes, 0 for
 * $10000. */
static uint32_t dma_length(void) {
    const uint32_t len = ((uint32_t)s.reg[20] << 8) | s.reg[19];
#if SOR2_VDP_PORT_MUTANT == 2
    return len;
#else
    return len != 0u ? len : 0x10000u;
#endif
}

static void set_reg(uint8_t r, uint8_t v) {
    run_flush();
    s.reg[r] = v;
    s_sink.regs(s_sink.ctx, r, v);
}

/* One word to the target at the address register (vdp_write_target16). */
static void store_word(uint16_t val) {
    uint8_t b[2] = { (uint8_t)(val >> 8), (uint8_t)val };
    switch (s.code & 0x0Fu) {
        case CODE_VRAM:
#if SOR2_VDP_PORT_MUTANT != 5
            if ((s.addr & 1u) != 0u) {
                b[0] = (uint8_t)val;
                b[1] = (uint8_t)(val >> 8);
            }
#endif
            vram_word((uint16_t)(s.addr & 0xFFFEu), b);
            break;
        case CODE_CRAM:
            run_flush();
            s_sink.cram(s_sink.ctx, (uint8_t)((s.addr >> 1) & 0x3Fu), b, 1u);
            break;
        case CODE_VSRAM:
            run_flush();
            s_sink.vsram(s_sink.ctx, (uint8_t)((s.addr >> 1) & 0x3Fu), b, 1u);
            break;
        default:
            break;
    }
}

/* 68000 to VRAM, CRAM or VSRAM (vdp_run_dma_68k). The source address is
 * register 23's bits 6-0 above a 128 KiB window that registers 21-22 step
 * through by words, wrapping inside it. */
static void dma_68k(void) {
    run_flush();
    const uint8_t target = s.code & 0x0Fu;
    const uint8_t inc = auto_inc();
    const uint32_t base = (uint32_t)(s.reg[23] & 0x7Fu) << 17;
    uint32_t src_lo = (((uint32_t)s.reg[22] << 8) | s.reg[21]) << 1;
    uint32_t left = dma_length();

    s_stats.dma_bytes += 2u * (uint64_t)left;
    if (target == CODE_VRAM) {
        s_stats.dma_vram++;
    } else if (target == CODE_CRAM) {
        s_stats.dma_cram++;
    } else if (target == CODE_VSRAM) {
        s_stats.dma_vsram++;
    } else {
        /* A read code: the VDP stores nothing, the registers still step. */
        s_stats.dma_none++;
        s.addr = (uint16_t)(s.addr + (uint32_t)inc * left);
        src_lo = (src_lo + 2u * left) & 0x1FFFEu;
        left = 0u;
    }
    while (left != 0u) {
        const uint32_t src = base | src_lo;
        uint32_t run = left;
#if SOR2_VDP_PORT_MUTANT != 4
        if (run > ((0x20000u - src_lo) >> 1)) {
            run = (0x20000u - src_lo) >> 1; /* the window wraps */
        }
#endif
        if (run > ((0x10000u - (src & 0xFFFFu)) >> 1)) {
            run = (0x10000u - (src & 0xFFFFu)) >> 1; /* one source block */
        }
        if (target == CODE_VRAM && inc == 2u && (s.addr & 1u) == 0u) {
            if (run > ((0x10000u - s.addr) >> 1)) {
                run = (0x10000u - s.addr) >> 1;
            }
            s_sink.vram(s_sink.ctx, s.addr, sor2_vdp_port_source(src, 2u * run), 2u * run);
            s.addr = (uint16_t)(s.addr + 2u * run);
        } else if (target != CODE_VRAM && inc == 2u) {
            const uint32_t room = (0x80u - (s.addr & 0x7Eu)) >> 1;
            if (run > room) {
                run = room;
            }
            const uint8_t index = (uint8_t)((s.addr >> 1) & 0x3Fu);
            const uint8_t *words = sor2_vdp_port_source(src, 2u * run);
            if (target == CODE_CRAM) {
                s_sink.cram(s_sink.ctx, index, words, run);
            } else {
                s_sink.vsram(s_sink.ctx, index, words, run);
            }
            s.addr = (uint16_t)(s.addr + 2u * run);
#ifdef SOR1_RENDER
        } else if (target == CODE_VRAM && ((s.addr | inc) & 1u) == 0u && inc != 0u) {
            const uint32_t room = (0x10000u - s.addr + inc - 1u) / inc;
            if (run > room && SOR2_VDP_PORT_MUTANT != 7) {
                run = room;
            }
            s_sink.vram_step(s_sink.ctx, s.addr, inc, sor2_vdp_port_source(src, 2u * run), run);
            s.addr = (uint16_t)(s.addr + inc * run);
#endif
        } else {
            /* Any other stride, or VRAM from an odd address: word by word. */
            const uint8_t *w = sor2_vdp_port_source(src, 2u);
            run = 1u;
            store_word((uint16_t)(((uint16_t)w[0] << 8) | w[1]));
            s.addr = (uint16_t)(s.addr + inc);
        }
#if SOR2_VDP_PORT_MUTANT == 4
        src_lo = src_lo + 2u * run;
#else
        src_lo = (src_lo + 2u * run) & 0x1FFFEu;
#endif
        left -= run;
    }
    set_reg(19u, 0u);
    set_reg(20u, 0u);
    set_reg(21u, (uint8_t)(src_lo >> 1));
    set_reg(22u, (uint8_t)(src_lo >> 9));
    s.code &= 0x0Fu;
}

/* The fill a data port word starts (vdp_run_dma_fill): the word is stored
 * as usual, then the fill; only a VRAM fill moves the address. */
static void dma_fill(uint16_t val) {
    const uint32_t len = dma_length();
    const uint8_t inc = auto_inc();
    s_stats.fill++;
    store_word(val);
    if ((s.code & 0x0Fu) == CODE_VRAM && len != 0u) {
        run_flush();
        s_sink.fill(s_sink.ctx, s.addr, (uint8_t)(val >> 8), len, inc);
        s.addr = (uint16_t)(s.addr + (uint32_t)inc * len);
    }
    set_reg(19u, 0u);
    set_reg(20u, 0u);
    s.code &= 0x0Fu;
}

/* VRAM to VRAM (vdp_run_dma_copy): length in bytes, source in registers
 * 21-22, stepping by one byte. */
static void dma_copy(void) {
    const uint32_t len = dma_length();
    const uint8_t inc = auto_inc();
    uint16_t src = (uint16_t)(((uint16_t)s.reg[22] << 8) | s.reg[21]);
    s_stats.copy++;
    run_flush();
    if (len != 0u) {
        s_sink.copy(s_sink.ctx, s.addr, src, len, inc);
    }
    s.addr = (uint16_t)(s.addr + (uint32_t)inc * len);
    src = (uint16_t)(src + len);
    set_reg(19u, 0u);
    set_reg(20u, 0u);
    set_reg(21u, (uint8_t)src);
    set_reg(22u, (uint8_t)(src >> 8));
    s.code &= 0x0Fu;
}

static void ctrl_word(uint16_t val) {
    s_stats.ctrl_writes++;
    if (!s.pending && (val & 0xC000u) == 0x8000u) {
        const uint8_t r = (uint8_t)((val >> 8) & 0x1Fu);
        if (r < 24u) {
            set_reg(r, (uint8_t)val);
        }
        s.code &= 0x0Fu;
        return;
    }
    if (!s.pending) {
        s.latch = val;
        s.pending = true;
        s.code = (uint8_t)((s.code & 0x3Cu) | ((val >> 14) & 0x03u));
        s.addr = (uint16_t)((s.addr & 0xC000u) | (val & 0x3FFFu));
        return;
    }
    s.pending = false;
    s.code = (uint8_t)(((val >> 2) & 0x3Cu) | ((s.latch >> 14) & 0x03u));
    s.addr = (uint16_t)(((val & 0x0003u) << 14) | (s.latch & 0x3FFFu));
    if ((s.reg[1] & MODE2_DMA_ON) == 0u || (s.code & CODE_DMA) == 0u) {
        return;
    }
    switch ((s.reg[23] >> 6) & 0x03u) {
        case 2u:
#if SOR2_VDP_PORT_MUTANT == 3
            dma_fill(s_last_data);
#else
            s.fill_pending = true;
#endif
            break;
        case 3u:
            dma_copy();
            break;
        default:
            dma_68k();
            break;
    }
}

static void data_word(uint16_t val) {
    s_stats.data_writes++;
#if SOR2_VDP_PORT_MUTANT == 3
    s_last_data = val;
#endif
    s.pending = false;
    if (s.fill_pending) {
        s.fill_pending = false;
        dma_fill(val);
        return;
    }
    store_word(val);
    s.addr = (uint16_t)(s.addr + auto_inc());
}

static void port_word(uint32_t addr, uint16_t val) {
    if ((addr & 0xE700E0u) != 0xC00000u) {
        return;
    }
    const uint32_t off = addr & 0x1Fu;
    if (off < 0x04u) {
        data_word(val);
    } else if (off < 0x08u) {
        ctrl_word(val);
    }
}

void sor2_vdp_port_init(const sor2_vdp_sink_t *sink) {
    const sor2_vdp_port_state_t zero_state = { { 0 }, 0, 0, 0, false, false };
    const sor2_vdp_port_stats_t zero_stats = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    s = zero_state;
    s_stats = zero_stats;
    s_sink = *sink;
    s_runs = false;
    s_run_len = 0u;
#if SOR2_VDP_PORT_MUTANT == 3
    s_last_data = 0u;
#endif
}

void sor2_vdp_port_write(uint32_t addr, uint32_t value, uint8_t size) {
    addr &= 0xFFFFFFu;
    if (size == 1u) {
        const uint8_t b = (uint8_t)value;
        port_word(addr, (uint16_t)(((uint16_t)b << 8) | b));
    } else if (size == 2u) {
        port_word(addr, (uint16_t)value);
    } else {
        port_word(addr, (uint16_t)(value >> 16));
        port_word((addr + 2u) & 0xFFFFFFu, (uint16_t)value);
    }
}

/* sor2_vdp_port_data's other cases: a VRAM word that starts a run, or
 * anything port_word does. */
static __attribute__((noinline)) void port_data_slow(uint16_t val) {
#if SOR2_VDP_PORT_MUTANT == 0
    if (!s.fill_pending && (s.code & 0x0Fu) == CODE_VRAM && s_runs) {
        /* data_word, store_word and vram_word for this case. */
        s_stats.data_writes++;
        s.pending = false;
        const uint16_t addr = s.addr;
        run_flush();
        s_run_dest = (uint16_t)(addr & 0xFFFEu);
        if ((addr & 1u) != 0u) {
            s_run[0] = (uint8_t)val;
            s_run[1] = (uint8_t)(val >> 8);
        } else {
            s_run[0] = (uint8_t)(val >> 8);
            s_run[1] = (uint8_t)val;
        }
        s_run_len = 2u;
        s.addr = (uint16_t)(addr + s.reg[15]);
        return;
    }
#endif
    port_word(0xC00000u, val);
}

void sor2_vdp_port_data(uint16_t val) {
#if SOR2_VDP_PORT_MUTANT == 0
    /* The word goes on with the run: data_word, store_word and vram_word
     * for that case, with no call (no registers stored). */
    const uint32_t len = s_run_len;
    const uint16_t addr = s.addr;
    if (!s.fill_pending && (s.code & 0x0Fu) == CODE_VRAM && s_runs && len != 0u && len != RUN_BYTES &&
        (uint32_t)(addr & 0xFFFEu) == s_run_dest + len) {
        s_stats.data_writes++;
        s.pending = false;
        if ((addr & 1u) != 0u) {
            s_run[len] = (uint8_t)val;
            s_run[len + 1u] = (uint8_t)(val >> 8);
        } else {
            s_run[len] = (uint8_t)(val >> 8);
            s_run[len + 1u] = (uint8_t)val;
        }
        s_run_len = len + 2u;
        s.addr = (uint16_t)(addr + s.reg[15]);
        return;
    }
#endif
    port_data_slow(val);
}

void sor2_vdp_port_data_words(const uint8_t *be, uint32_t n) {
    while (n != 0u) {
#if SOR2_VDP_PORT_MUTANT == 0 || SOR2_VDP_PORT_MUTANT == 6
        /* sor2_vdp_port_data's short path for a stretch of words: each goes
         * on with the run (an even address and an increment of 2, so the
         * next one does too), up to the run's end and the address's wrap. */
        const uint32_t len = s_run_len;
        const uint16_t addr = s.addr;
        if (!s.fill_pending && (s.code & 0x0Fu) == CODE_VRAM && s_runs && len != 0u && len != RUN_BYTES &&
            (addr & 1u) == 0u && (SOR2_VDP_PORT_MUTANT == 6 || s.reg[15] == 2u) && (uint32_t)addr == s_run_dest + len) {
            uint32_t k = (RUN_BYTES - len) >> 1;
            if (k > n) k = n;
            if (k > (0x10000u - addr) >> 1) k = (0x10000u - addr) >> 1;
            memcpy(&s_run[len], be, 2u * k);
            s_stats.data_writes += k;
            s.pending = false;
            s_run_len = len + 2u * k;
            s.addr = (uint16_t)(addr + 2u * k);
            be += 2u * k;
            n -= k;
            continue;
        }
#endif
        sor2_vdp_port_data((uint16_t)((uint16_t)be[0] << 8 | be[1]));
        be += 2u;
        n--;
    }
}

void sor2_vdp_port_set_runs(bool on) {
    run_flush();
    s_runs = on;
}

void sor2_vdp_port_flush(void) { run_flush(); }

uint16_t sor2_vdp_port_status(void) {
    s.pending = false;
    return 0x3600u;
}

const sor2_vdp_port_state_t *sor2_vdp_port_state(void) { return &s; }
const sor2_vdp_port_stats_t *sor2_vdp_port_stats(void) { return &s_stats; }

/* Plane size in bytes from register 16 (32, 64 or 128 cells; 2 reads as 32). */
static uint32_t plane_bytes(uint8_t r16) {
    static const uint8_t cells[4] = { 32u, 64u, 32u, 128u };
    return (uint32_t)cells[r16 & 3u] * cells[(r16 >> 4) & 3u] * 2u;
}

sor2_vram_area_t sor2_vdp_port_classify(const uint8_t reg[24], uint16_t addr, uint32_t *end) {
    const bool h40 = (reg[12] & 0x01u) != 0u;
    const bool window = (reg[17] & 0x9Fu) != 0u || (reg[18] & 0x9Fu) != 0u;
    const uint32_t plane = plane_bytes(reg[16]);
    /* In priority order, as sor2_vram_area_t lists them after TILES. */
    const uint32_t lo[5] = {
        (uint32_t)(reg[5] & (h40 ? 0x7Eu : 0x7Fu)) << 9,
        (uint32_t)(reg[13] & 0x3Fu) << 10,
        (uint32_t)(reg[2] & 0x38u) << 10,
        (uint32_t)(reg[4] & 0x07u) << 13,
        (uint32_t)(reg[3] & (h40 ? 0x3Cu : 0x3Eu)) << 10,
    };
    const uint32_t size[5] = {
        h40 ? 80u * 8u : 64u * 8u,
        0x400u,
        plane,
        plane,
        window ? (h40 ? 0x1000u : 0x800u) : 0u,
    };
    sor2_vram_area_t area = SOR2_VRAM_TILES;
    uint32_t stop = 0x10000u;
    unsigned k = 0u;
    for (; k < 5u; k++) {
        const uint32_t hi = lo[k] + size[k] < 0x10000u ? lo[k] + size[k] : 0x10000u;
        if (addr >= lo[k] && addr < hi) {
            area = (sor2_vram_area_t)(SOR2_VRAM_SPRITES + k);
            stop = hi;
            break;
        }
    }
    /* Clip at the start of anything that would win past here: every area
     * for tiles, the earlier ones for an area. */
    const unsigned limit = area == SOR2_VRAM_TILES ? 5u : k;
    for (unsigned j = 0u; j < limit; j++) {
        if (size[j] != 0u && lo[j] > addr && lo[j] < stop) {
            stop = lo[j];
        }
    }
    *end = stop;
    return area;
}
