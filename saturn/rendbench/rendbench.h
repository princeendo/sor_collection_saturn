/*
 * RENDBENCH (M2.2b): one recorded frame of SoR2's VDP port traffic, for the
 * Saturn renderer bench (saturn/rendbench/main.c). Written by the host
 * reference (tools/host_ref/mdrt/run_mdrt.c built with -DMDRT_PORT_CHECK,
 * --port-record), read by the bench and by the host replay check
 * (tools/host_ref/mdrt/rendbench_check.c). Plain C, no Yaul.
 *
 * A file holds the VDP state at the start of frame F (the end of frame
 * F - 1: VRAM, CRAM, VSRAM, registers and the port decoder's state) and
 * every VDP port access the game makes during frame F, in order. Replaying
 * the accesses through the decoder (src/sor2/render/sor2_vdp_port.c) from
 * that state must give the state at the end of frame F, whose hash the
 * header keeps. The host draws frame F from that state (md_render, every
 * sprite shown) beside the file.
 *
 * Every field is big-endian. Layout:
 *   header   RB_HEADER_BYTES (RB_H_* 32-bit words)
 *   state    VRAM 65,536 bytes, CRAM 64 words, VSRAM 40 words, 24 register
 *            bytes, 8 bytes of padding (RB_STATE_BYTES)
 *   records  to the end of the file, each a multiple of 4 bytes:
 *     'W' size 0 0, address, value      a port write of `size` bytes (12 B)
 *     'S' 0 0 0, address, length, data  the DMA source the write before it
 *                                       read, padded to 4 (12 + B)
 *     'R' 0 0 0                         a control port (status) read (4 B)
 *     'E' 0 0 0                         the end (4 B)
 * The file is derived from the cartridge: keep it out of version control.
 */
#ifndef RENDBENCH_H
#define RENDBENCH_H

#include <stdbool.h>
#include <stdint.h>

#define RB_MAGIC 0x53325653u /* "S2VS" */
#define RB_VERSION 1u

enum {
    RB_H_MAGIC = 0,
    RB_H_VERSION,
    RB_H_FRAME,       /* the route frame (logic tick) recorded */
    RB_H_FILE_SIZE,
    RB_H_END_HASH,    /* rb_state_hash of the state at the end of the frame */
    RB_H_PORT_ADDR,   /* port state at the start: address << 16 | latch */
    RB_H_PORT_CODE,   /* code << 24 | pending << 16 | fill_pending << 8 */
    RB_H_WRITES,      /* 'W' records */
    RB_H_SOURCE_BYTES,
    RB_H_START_HASH,  /* rb_state_hash of the state section */
    RB_HEADER_WORDS = 16,
    RB_HEADER_BYTES = RB_HEADER_WORDS * 4,
    RB_VRAM_OFF = RB_HEADER_BYTES,
    RB_CRAM_OFF = RB_VRAM_OFF + 0x10000,
    RB_VSRAM_OFF = RB_CRAM_OFF + 128,
    RB_REG_OFF = RB_VSRAM_OFF + 80,
    RB_RECORDS_OFF = RB_REG_OFF + 24 + 8,
    RB_STATE_BYTES = RB_RECORDS_OFF - RB_VRAM_OFF,
    RB_MAX_FILE = 0x40000, /* 256 KiB */
};

static inline uint32_t rb_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static inline void rb_put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static inline uint32_t rb_fnv(uint32_t h, const uint8_t *p, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

/*
 * FNV-1a over VRAM (bytes in bus order), CRAM (64 words masked $0EEE,
 * big-endian), VSRAM (40 words masked $07FF, big-endian) and the 24
 * registers: the state section's own layout.
 */
static inline uint32_t rb_state_hash(const uint8_t *vram, const uint16_t *cram, const uint16_t *vsram,
                                     const uint8_t *reg) {
    uint8_t w[2];
    uint32_t h = rb_fnv(2166136261u, vram, 0x10000u);
    for (unsigned i = 0; i < 64u; i++) {
        w[0] = (uint8_t)((cram[i] & 0x0EEEu) >> 8);
        w[1] = (uint8_t)(cram[i] & 0x0EEEu);
        h = rb_fnv(h, w, 2u);
    }
    for (unsigned i = 0; i < 40u; i++) {
        w[0] = (uint8_t)((vsram[i] & 0x07FFu) >> 8);
        w[1] = (uint8_t)(vsram[i] & 0x07FFu);
        h = rb_fnv(h, w, 2u);
    }
    return rb_fnv(h, reg, 24u);
}

#endif
