/*
 * SoR2's I/O shim on the Saturn (M2.2b): the device accesses the lifted
 * game logic makes through sor2_dev_read / sor2_dev_write (sor2_game.h),
 * answered without any Genesis hardware model.
 *
 *   $C00000-$DFFFFF (VDP: (addr & $E700E0) == $C00000, as md_bus.c; PSG at $C00011)
 *                    writes to the decoder (sor2_vdp_port_write); a control
 *                    port read is sor2_vdp_port_status(), which also cancels
 *                    a waiting first command word. Data port and HV counter
 *                    reads are not answered (no lifted routine makes one).
 *   $A10001          version: sor2_sat_io_set_version (default SOR2_SAT_VERSION, export NTSC)
 *   $A10003/5/7      pad data ports 1, 2 and the expansion port
 *   $A10009/B/D      their control ports (bit 6 set: TH is an output)
 *   $A11100          Z80 bus request: the bus is granted at once (reads 0)
 *   $A11200          Z80 reset: accepted, no Z80
 *   $A14000-$A14003  TMSS ('SEGA', written by the reset on a console whose
 *                    version register's low nibble is non-zero): accepted
 *                    and counted, nothing to unlock (md_bus.c ignores it too)
 *   $C00011 (PSG: VDP area offsets $10-$17, the reference's mirror rule)
 *                    writes counted (psg_writes), not passed on: Streamed
 *                    mode has no PSG (the music is the .ADP stream, which
 *                    holds the PSG parts); the reset's writes are the
 *                    four channel silences. Not sent to the VDP decoder.
 *   I/O long reads   ($A10008: the reset's soft-reset test) as the 68000
 *                    makes them on the reference bus: two word reads, each
 *                    giving its register's byte in the low byte (high byte
 *                    0, md_bus.c); a control register reads back what was
 *                    written (0 at power on)
 *   anything else    sor2_fault(addr, size): the halt screen, never a guess
 *
 * Pads (ports 1 and 2): a data port read answers from the buttons
 * sor2_sat_io_set_pads gave, the TH line being the data port's bit 6 when
 * the control port makes it an output (else pulled high), with the
 * reference's bit rule (md_bus.c md_io_read_port): a bit the control port
 * makes an output reads back the data register; an input bit reads the
 * pad, bit 7 reading 0.
 *   TH high: 0 1 C B R L D U   (a pressed button reads 0)
 *   TH low:  0 0 S A 0 0 D U
 * A six-button pad counts TH's rising edges since the frame began
 * (sor2_sat_io_set_pads restarts the count, standing for the pad's ~1.5 ms
 * time-out): after the second, TH low reads S A 0 0 0 0; after the third,
 * TH high reads C B M X Y Z and TH low S A 1 1 1 1; after the fourth it reads
 * as a three-button pad again. SoR2's readers ($0019DC) make one TH cycle a
 * frame, so they read the same bytes from either pad.
 *
 * Plain C, no Yaul: the host test links it (SOR2_SAT_IO_NO_BOUNDARY leaves
 * out the sor2_dev_* definitions so the test can switch between this and
 * the reference bus).
 */
#include <stddef.h>

#include "sor2_sat.h"

#include "sat_bup.h"
#include "sat_pad.h"
#include "sor2_game.h"

/* The halt for an access nothing answers (sor2_fault.c on the Saturn). */
const uint8_t *sor2_fault(uint32_t addr, uint32_t len);

enum {
    PORT_DATA1 = 0xA10003u, /* data ports, ctrl ports at +6 */
    PORT_DATA3 = 0xA10007u,
    PORT_CTRL1 = 0xA10009u,
    PORT_CTRL3 = 0xA1000Du,
    IO_VERSION = 0xA10001u,
    Z80_BUSREQ = 0xA11100u,
    Z80_RESET = 0xA11200u,
    TMSS = 0xA14000u,
    TH = 0x40u,
};

typedef struct {
    uint8_t data[3];      /* the data registers as written */
    uint8_t ctrl[3];      /* the control registers */
    uint8_t th_edges[2];  /* six-button: TH rising edges since the frame began */
    uint16_t buttons[2];  /* SOR2_PAD_* */
    bool six;
    uint16_t busreq;      /* last $A11100 word */
    uint16_t reset;       /* last $A11200 word */
} io_t;

static io_t s_io;
static uint8_t s_version = SOR2_SAT_VERSION;
static sor2_sat_io_stats_t s_stats;
static uint16_t (*s_clock)(void); /* sor2_sat_io_set_clock: NULL on the host */

uint16_t sor2_sat_pad_from_actions(uint16_t actions) {
    static const struct {
        uint16_t act, pad;
    } k_map[] = {
        { SAT_ACT_UP, SOR2_PAD_UP },       { SAT_ACT_DOWN, SOR2_PAD_DOWN },
        { SAT_ACT_LEFT, SOR2_PAD_LEFT },   { SAT_ACT_RIGHT, SOR2_PAD_RIGHT },
        { SAT_ACT_A, SOR2_PAD_A },         { SAT_ACT_B, SOR2_PAD_B },
        { SAT_ACT_C, SOR2_PAD_C },         { SAT_ACT_START, SOR2_PAD_START },
        { SAT_ACT_X, SOR2_PAD_X },         { SAT_ACT_Y, SOR2_PAD_Y },
        { SAT_ACT_Z, SOR2_PAD_Z },         { SAT_ACT_MODE, SOR2_PAD_MODE },
    };
    uint16_t pad = 0u;
    for (size_t i = 0; i < sizeof(k_map) / sizeof(k_map[0]); i++) {
        if ((actions & k_map[i].act) != 0u) pad |= k_map[i].pad;
    }
    return pad;
}

void sor2_sat_io_reset(void) {
    s_io = (io_t){ .six = true };
    s_stats = (sor2_sat_io_stats_t){ 0 };
}

void sor2_sat_io_set_pads(const uint16_t buttons[2]) {
    for (unsigned p = 0; p < 2u; p++) {
        s_io.buttons[p] = buttons[p];
        s_io.th_edges[p] = 0u;
    }
}

void sor2_sat_io_set_six_button(bool six) { s_io.six = six; }

uint8_t sor2_sat_version_for(uint8_t edition_id) {
    return edition_id == ED_SOR2_JP ? SOR2_SAT_VERSION_JP : SOR2_SAT_VERSION;
}

void sor2_sat_io_set_version(uint8_t version) { s_version = version; }

const sor2_sat_io_stats_t *sor2_sat_io_stats(void) { return &s_stats; }

void sor2_sat_io_set_clock(uint16_t (*clock)(void)) { s_clock = clock; }

static bool th_high(unsigned port) {
    return (s_io.ctrl[port] & TH) != 0u ? (s_io.data[port] & TH) != 0u : true;
}

/* A pressed button reads 0: `bit` set when `button` is not held. */
static uint8_t line(uint16_t buttons, uint16_t button, uint8_t bit) {
    return (buttons & button) != 0u ? 0u : bit;
}

/* The pad's input lines (bits 0-6) for port 0 or 1. */
static uint8_t pad_lines(unsigned port) {
    const uint16_t b = s_io.buttons[port];
    const unsigned edges = s_io.six ? s_io.th_edges[port] : 0u;
    if (th_high(port)) {
        if (edges == 3u) {
            return (uint8_t)(TH | line(b, SOR2_PAD_C, 0x20u) | line(b, SOR2_PAD_B, 0x10u) |
                             line(b, SOR2_PAD_MODE, 0x08u) | line(b, SOR2_PAD_X, 0x04u) |
                             line(b, SOR2_PAD_Y, 0x02u) | line(b, SOR2_PAD_Z, 0x01u));
        }
        return (uint8_t)(TH | line(b, SOR2_PAD_C, 0x20u) | line(b, SOR2_PAD_B, 0x10u) |
                         line(b, SOR2_PAD_RIGHT, 0x08u) | line(b, SOR2_PAD_LEFT, 0x04u) |
                         line(b, SOR2_PAD_DOWN, 0x02u) | line(b, SOR2_PAD_UP, 0x01u));
    }
    const uint8_t sa = (uint8_t)(line(b, SOR2_PAD_START, 0x20u) | line(b, SOR2_PAD_A, 0x10u));
    if (edges == 2u) return sa;
    if (edges == 3u) return (uint8_t)(sa | 0x0Fu);
    return (uint8_t)(sa | line(b, SOR2_PAD_DOWN, 0x02u) | line(b, SOR2_PAD_UP, 0x01u));
}

static uint8_t port_read(unsigned port) {
    const uint8_t in = port < 2u ? pad_lines(port) : 0x7Fu; /* nothing on the expansion port */
    const uint8_t ctrl = s_io.ctrl[port];
    return (uint8_t)((s_io.data[port] & ctrl) | (in & (uint8_t)~ctrl));
}

/* A write that may move TH: count a rising edge (six-button pads). */
static void port_write(unsigned port, bool is_ctrl, uint8_t value) {
    const bool before = port < 2u && th_high(port);
    if (is_ctrl) {
        s_io.ctrl[port] = value;
    } else {
        s_io.data[port] = value;
    }
    if (port < 2u && !before && th_high(port) && s_io.th_edges[port] < 0xFFu) {
        s_io.th_edges[port]++;
        if (s_io.th_edges[port] == 5u) s_io.th_edges[port] = 1u; /* the pad's count wraps */
    }
}

static bool is_vdp(uint32_t addr) { return (addr & 0xE700E0u) == 0xC00000u; }

static uint32_t fault(uint32_t addr, uint8_t size) {
    s_stats.faults++;
    s_stats.last_fault = addr;
    (void)sor2_fault(addr, size);
    return 0u;
}

uint32_t sor2_sat_io_read(uint32_t addr, uint8_t size) {
    addr &= 0xFFFFFFu;
    if (is_vdp(addr)) {
        const uint32_t reg = addr & 0x1Fu;
        if (reg >= 4u && reg < 8u) {
            s_stats.vdp_status++;
            const uint16_t t = s_clock != NULL ? s_clock() : 0u;
            const uint16_t st = sor2_vdp_port_status();
            if (s_clock != NULL) s_stats.vdp_ticks += (uint16_t)(s_clock() - t);
            if (size == 1u) return (addr & 1u) != 0u ? (uint8_t)st : (uint8_t)(st >> 8);
            if (size == 4u) return (uint32_t)st << 16 | st;
            return st;
        }
        return fault(addr, size);
    }
    if (size == 4u && addr >= (IO_VERSION & ~1u) && addr + 3u <= PORT_CTRL3) {
        /* Two word reads, as the 68000 splits a long on the 16-bit bus. */
        return sor2_sat_io_read(addr, 2u) << 16 | sor2_sat_io_read(addr + 2u, 2u);
    }
    if (size <= 2u && (addr | 1u) >= IO_VERSION && (addr | 1u) <= PORT_CTRL3) {
        const uint32_t reg = addr | 1u; /* the odd byte; a word read gives it in the low byte */
        if (reg == IO_VERSION) {
            s_stats.version_reads++;
            return s_version;
        }
        if (reg <= PORT_DATA3) {
            s_stats.pad_reads++;
            return port_read((reg - PORT_DATA1) >> 1);
        }
        return s_io.ctrl[(reg - PORT_CTRL1) >> 1];
    }
    if (size <= 2u && (addr & ~1u) == Z80_BUSREQ) {
        return 0u; /* granted: bit 0 of the byte (bit 8 of the word) clear */
    }
    return fault(addr, size);
}

void sor2_sat_io_write(uint32_t addr, uint32_t value, uint8_t size) {
    addr &= 0xFFFFFFu;
    if (is_vdp(addr) && (addr & 0x18u) == 0x10u) {
        s_stats.psg_writes++; /* the PSG: no Streamed-mode use (header) */
        return;
    }
    if (addr >= TMSS && addr <= TMSS + 3u) {
        s_stats.tmss_writes++; /* nothing to unlock */
        return;
    }
    if (is_vdp(addr)) {
        s_stats.vdp_writes++;
        if (s_clock != NULL) {
            const uint16_t t = s_clock();
            sor2_vdp_port_write(addr, value, size);
            s_stats.vdp_ticks += (uint16_t)(s_clock() - t);
        } else {
            sor2_vdp_port_write(addr, value, size);
        }
        return;
    }
    if (size <= 2u && (addr | 1u) >= PORT_DATA1 && (addr | 1u) <= PORT_CTRL3) {
        const uint32_t reg = addr | 1u;
        const bool is_ctrl = reg >= PORT_CTRL1;
        port_write((reg - (is_ctrl ? PORT_CTRL1 : PORT_DATA1)) >> 1, is_ctrl, (uint8_t)value);
        return;
    }
    if (size == 2u && addr == Z80_BUSREQ) {
        s_stats.z80_requests++;
        s_io.busreq = (uint16_t)value;
        return;
    }
    if (size == 2u && addr == Z80_RESET) {
        s_stats.z80_resets++;
        s_io.reset = (uint16_t)value;
        return;
    }
    (void)fault(addr, size);
}

#ifndef SOR2_SAT_IO_NO_BOUNDARY
uint32_t sor2_dev_read(uint32_t addr, uint8_t size) { return sor2_sat_io_read(addr, size); }

void sor2_dev_write(uint32_t addr, uint32_t value, uint8_t size) {
    if (size == 2u && (addr & 0xFFFFFFu) == 0xC00000u) {
        /* The data port's own address (the lifted code's sor2_vdp_data):
         * sor2_sat_io_write's VDP case, through the decoder's short path,
         * counted but not timed (sor2_sat_io_set_clock). */
        s_stats.vdp_writes++;
        sor2_vdp_port_data((uint16_t)value);
        return;
    }
    sor2_sat_io_write(addr, value, size);
}

/* The data port words of a stretch (sor2_game.h): counted, then to the
 * decoder a stretch at a time. */
void sor2_vdp_data_words(const uint8_t *be, uint32_t n) {
    s_stats.vdp_writes += n;
    sor2_vdp_port_data_words(be, n);
}
#endif
