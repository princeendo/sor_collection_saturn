/* The cartridge's unpackers (docs/m3.2-lifting-guide.md#unpackers). The packs hold
 * every stream unpacked, so these copy; kosinski is in sor1_b01.c. */
#include <string.h>

#include "sor1_game.h"

enum {
    STREAM = 0xFFDCD0,    /* the queue: a stream's address (4) and its VRAM address (2) */
    TILES_LEFT = 0xFFDD28,
    TILES_NOW = 0xFFDD2A, /* of the five a VBlank */
    TILE = 32,
};

static const uint8_t *unpacked(uint32_t src, uint32_t *size) {
    uint32_t packed;
    const uint8_t *out = sor1_unpacked(src, size, &packed);
    if (out == 0) (void)sor1_fault(src, 1u);
    return out;
}

/* sor1_game.h's defaults: a longword or a word at a time, as the original; the Saturn's
 * build (sor1_sat_main.c) replaces them. */
__attribute__((weak)) void sor1_dev_cells(const uint8_t *from, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) sor1_dev_write(0xC00000u, sor1_be16(from + i * 2u), 2u);
}
__attribute__((weak)) void sor1_dev_tiles(const uint8_t *from, uint32_t size) {
    for (uint32_t i = 0; i < size; i += 4u) sor1_dev_write(0xC00000u, sor1_be32(from + i), 4u);
}

/* @routine $008192
 * @inside $0081DC
 * @inside $00821E
 * @inside $008254
 * @inside $00825E
 * @inside $00826A
 * @inside $008274
 * @inside $008280
 * Unpack a Nemesis stream to the VDP, at the address set before. */
void sor1_nemesis_vdp(uint32_t src) {
    uint32_t size;
    const uint8_t *out = unpacked(src, &size);
    if (out != 0) sor1_dev_tiles(out, size);
}

/* @routine $0081A4
 * Unpack a Nemesis stream to work RAM. */
void sor1_nemesis(uint32_t src, uint32_t dst) {
    uint32_t size;
    const uint8_t *out = unpacked(src, &size);
    if (out == 0) return;
    if ((dst & 0xFFFFu) + size > 0x10000u) {
        (void)sor1_fault(dst, size);
        return;
    }
    memcpy(&g_wram[dst & 0xFFFFu], out, size);
}

/* @routine $0082D6
 * @inside $008394
 * @inside $008444
 * Unpack an Enigma map to work RAM, with `add` added to each word. */
void sor1_enigma(uint32_t src, uint32_t dst, uint16_t add) {
    uint32_t size;
    const uint8_t *out = unpacked(src, &size);
    if (out == 0) return;
    for (uint32_t i = 0; i < size; i += 2u) sor1_w16(dst + i, (uint16_t)(sor1_be16(out + i) + add));
}

/* @routine $0084BA
 * Start the first queued Nemesis stream, if none runs. The stream's address stays in
 * the queue while it runs (D-141). */
void sor1_nemesis_start(void) {
    uint32_t size;
    if (sor1_r32(STREAM) == 0u || sor1_r16(TILES_LEFT) != 0u) return;
    if (unpacked(sor1_r32(STREAM), &size) != 0) sor1_w16(TILES_LEFT, (uint16_t)(size / TILE));
}

/* @routine $008510
 * Send the next tiles of the running stream, at most five; after its last, move the
 * queue up. */
void sor1_nemesis_send(void) {
    uint32_t size;
    uint16_t left = sor1_r16(TILES_LEFT);
    if (left == 0u) return;
    const uint16_t vram = sor1_r16(STREAM + 4u);
    sor1_dev_write(0xC00004u, (0x4000u | (vram & 0x3FFFu)) << 16 | (uint32_t)(vram >> 14), 4u);
    const uint8_t *out = unpacked(sor1_r32(STREAM), &size);
    if (out == 0) return;
    const uint16_t now = left < 5u ? left : 5u;
    sor1_dev_tiles(out + size - (uint32_t)left * TILE, (uint32_t)now * TILE);
    left = (uint16_t)(left - now);
    sor1_w16(TILES_LEFT, left);
    if (left != 0u) {
        sor1_w16(TILES_NOW, 0u);
        sor1_w16(STREAM + 4u, (uint16_t)(vram + 5u * TILE));
        return;
    }
    sor1_w16(TILES_NOW, (uint16_t)(6u - now));
    for (uint32_t at = STREAM; at < STREAM + 48u; at += 4u) sor1_w32(at, sor1_r32(at + 6u));
}
