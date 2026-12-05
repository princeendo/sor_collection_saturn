/*
 * RENDBENCH replay (rendbench.h): a recorded frame back through the VDP
 * port decoder, the same way on the Saturn bench and in the host check.
 * Include once per program: it defines sor2_vdp_port_source, which hands
 * the decoder the DMA source bytes the recording kept, in order.
 */
#ifndef RENDBENCH_REPLAY_H
#define RENDBENCH_REPLAY_H

#include "rendbench.h"
#include "sor2_vdp_port.h"

static const uint8_t *g_rb_file;
static uint32_t g_rb_pos;     /* the next record */
static uint32_t g_rb_errors;  /* source records missing or not as asked */

const uint8_t *sor2_vdp_port_source(uint32_t m68k_addr, uint32_t len) {
    static const uint8_t k_zero[4];
    const uint8_t *r = g_rb_file + g_rb_pos;
    if (g_rb_file == NULL || r[0] != 'S' || rb_be32(r + 4) != m68k_addr || rb_be32(r + 8) != len) {
        g_rb_errors++;
        return k_zero;
    }
    g_rb_pos += 12u + ((len + 3u) & ~3u);
    return r + 12;
}

/*
 * Put the decoder in the recorded start state, through its own ports:
 * the 24 registers, then a command giving the address and code, then the
 * first word of a command if one was waiting. The sink sees the register
 * events. A waiting fill comes back by its command (code bit 5 with DMA
 * on, register 23 a fill). True when the decoder's state then matches the
 * recording's.
 */
static bool rb_restore_port(const uint8_t *file, const sor2_vdp_sink_t *sink) {
    const uint8_t *reg = file + RB_REG_OFF;
    const uint32_t pa = rb_be32(file + 4u * RB_H_PORT_ADDR);
    const uint32_t pc = rb_be32(file + 4u * RB_H_PORT_CODE);
    const uint16_t addr = (uint16_t)(pa >> 16);
    const uint16_t latch = (uint16_t)pa;
    const uint8_t code = (uint8_t)(pc >> 24);
    const bool pending = ((pc >> 16) & 0xFFu) != 0u;
    const bool fill_pending = ((pc >> 8) & 0xFFu) != 0u;
    sor2_vdp_port_init(sink);
    for (uint32_t r = 0; r < 24u; r++) {
        sor2_vdp_port_write(0xC00004u, 0x8000u | r << 8 | reg[r], 2u);
    }
    /* A 68000 DMA or copy would run now; neither is left waiting. */
    const uint8_t cmd = (reg[1] & 0x10u) != 0u && !fill_pending ? (uint8_t)(code & 0x1Fu) : code;
    sor2_vdp_port_write(0xC00004u, (uint32_t)(cmd & 3u) << 14 | (addr & 0x3FFFu), 2u);
    sor2_vdp_port_write(0xC00004u, (uint32_t)(cmd & 0x3Cu) << 2 | (addr >> 14), 2u);
    if (pending) {
        sor2_vdp_port_write(0xC00004u, latch, 2u);
    }
    const sor2_vdp_port_state_t *s = sor2_vdp_port_state();
    bool same = s->addr == addr && s->code == code && s->pending == pending && s->fill_pending == fill_pending &&
                (!pending || s->latch == latch);
    for (uint32_t r = 0; r < 24u; r++) {
        same = same && s->reg[r] == reg[r];
    }
    return same;
}

/* Replay the frame's records; true when they end with 'E' and every DMA
 * source was found. */
static bool rb_replay_frame(const uint8_t *file) {
    const uint32_t size = rb_be32(file + 4u * RB_H_FILE_SIZE);
    g_rb_file = file;
    g_rb_pos = RB_RECORDS_OFF;
    g_rb_errors = 0u;
    while (g_rb_pos + 4u <= size) {
        const uint8_t *r = file + g_rb_pos;
        if (r[0] == 'W') {
            g_rb_pos += 12u;
            sor2_vdp_port_write(rb_be32(r + 4), rb_be32(r + 8), r[1]);
        } else if (r[0] == 'R') {
            g_rb_pos += 4u;
            (void)sor2_vdp_port_status();
        } else if (r[0] == 'E') {
            return g_rb_errors == 0u;
        } else {
            g_rb_errors++; /* a source record no write asked for */
            return false;
        }
    }
    return false;
}

#endif
