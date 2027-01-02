/* The pads of the USA and Europe, fills and copies, the pause, a stage's way out, and who gets
 * the points for a foe. */
#include "sor3_b001.h"
#include "sor3_b002.h"
#include "sor3_b003.h"
#include "sor3_b004.h"
#include "sor3_b016.h"
#include "sor3_b023.h"

enum {
    PLAYER_1 = 0xFFDF00,
    PLAYER_2 = 0xFFE000,
    PALETTE_NEXT = 0xFFFA80, /* the colours to fade to */
    PALETTE_NEW = 0xFFF500,
    PART = 0xFFFB02,         /* of the stage */
    STAGE = 0xFFFB04,        /* from 0 */
    PAUSED = 0xFFF505,       /* bit 0 */
    PLAYERS = 0xFFF516,      /* 1, 2, or 3 for both */
    WAIT = 0xFFF662,
    WAY = 0xFF886A,
};

static void add16(uint32_t at, uint16_t n) { sor3_w16(at, (uint16_t)(sor3_r16(at) + n)); }

/* @routine $0004A2
 * Both pads' buttons for the special attack. */
void sor3_pads6_0004a2(void) {
    sor3_pad6_modes(0xFFF704u, 0xFFFF24u);
    sor3_pad6_modes(0xFFF708u, 0xFFFF2Au);
}

/* A pad's answers with its select line high (the upper byte), then low. */
static uint16_t pad_pair(uint32_t port) {
    const uint32_t high = sor3_dev_read(port, 1u) & 0xFFu;
    sor3_dev_write(port, 0u, 1u);
    const uint32_t low = sor3_dev_read(port, 1u) & 0xFFu;
    sor3_dev_write(port, 0x40u, 1u);
    return (uint16_t)(high << 8 | low);
}

typedef enum { NO_PAD, THREE, SIX } pad_kind_t;

/* Ask a pad; `up` has a 1 for a button that is up, the four that only a pad of six has in its
 * top bits. */
static pad_kind_t pad_ask(uint32_t port, uint32_t gone, uint16_t *up) {
    *up = 0xFFFFu;
    sor3_dev_write(port + 6u, 0x40u, 1u);
    sor3_dev_write(port, 0x40u, 1u);
    const uint32_t high = sor3_dev_read(port, 1u) & 0xFFu;
    if (high == 0x70u) return NO_PAD;
    sor3_dev_write(port, 0u, 1u);
    const uint32_t low = sor3_dev_read(port, 1u) & 0xFFu;
    if (low == 0x3Fu) {
        sor3_w16(gone, 0u);
        return NO_PAD;
    }
    sor3_dev_write(port, 0x40u, 1u);
    const uint16_t second = pad_pair(port);
    const uint16_t third = pad_pair(port);
    const uint16_t fourth = pad_pair(port);
    if (second != (high << 8 | low)) return NO_PAD;
    const uint32_t eight = (high & 0x3Fu) | (low & 0x30u) << 2;
    if (third == second) {
        *up = (uint16_t)eight;
        return THREE;
    }
    if ((third & 0x0Fu) != 0u) return NO_PAD;
    *up = (uint16_t)((uint32_t)(fourth >> 8 & 0x0Fu) << 12 | eight);
    return SIX;
}

/* @routine $000DDE
 * Read a pad at its port (`place` 0 or 2). One whose record says that it answers in another way
 * ($000F46) is asked so, each pad in every second frame; in a demo its first two bytes come from
 * the demo's list. */
void sor3_pad_read_000dde(uint32_t pad, uint32_t record, uint32_t demo, uint32_t gone, uint16_t place) {
    if (sor3_r8(record) == 3u) {
        if (sor3_r8(0xFFFB13) != 0u) {
            const uint32_t at = sor3_r32(demo);
            const uint8_t *const step = sor3_data(at, 2u);
            sor3_w8(record, step[0]);
            sor3_w8(record + 1u, step[1]);
            sor3_w32(demo, at + 2u);
            record += 2u;
        }
        if ((sor3_r16(0xFFF608) & 1u) != (uint32_t)((place & 0xFFu) >> 1)) sor3_w16(record + 4u, 0u);
        else (void)sor3_pad_shake(record, place);
        return;
    }
    uint16_t up;
    const pad_kind_t kind = pad_ask(0xA10003u + (uint32_t)(int32_t)(int16_t)place, gone, &up);
    if (kind == NO_PAD) sor3_w8(pad + 2u, sor3_r8(pad + 2u) | 0x10u);
    if (kind == THREE) sor3_w16(pad + 2u, 0u);
    up = sor3_pad_demo(up, demo);
    (void)sor3_pad_put(pad, (uint8_t)up);
    if (kind != SIX) return;
    (void)sor3_pad_put(pad + 2u, (uint8_t)(up >> 12));
    sor3_w8(pad + 2u, (sor3_r8(pad + 2u) & 0xEFu) | 0x20u);
}

/* @routine $001072
 * 32 bytes of work RAM: `value` eight times. */
void sor3_fill32_001072(uint32_t to, uint32_t value) {
    sor3_fill16(to, value);
    sor3_fill16(to + 16u, value);
}

/* @routine $001084
 * @routine JP $0020EE
 * `value` again and again to the VDP's data. */
void sor3_vdp_fill_001084(uint32_t value, uint32_t bytes) {
    for (uint32_t at = 0u; at < bytes; at += 32u) sor3_vdp_fill32(value);
}

/* @routine $0010EA
 * 56 bytes to work RAM. */
void sor3_copy56_0010ea(uint32_t src, uint32_t dst) {
    const uint8_t *const from = sor3_data(src, 24u);
    for (uint32_t i = 0u; i < 24u; i += 4u) sor3_w32(dst + i, sor3_be32(from + i));
    sor3_copy32(src + 24u, dst + 24u);
}

/* @routine $001108
 * 128 bytes to the VDP. */
void sor3_vdp_copy128_001108(uint32_t src) { sor3_dev_tiles(sor3_data(src, 128u), 128u); }

/* @routine $00117A
 * As $001180, but to the colours that the palette is to fade to. */
uint32_t sor3_colours_next_00117a(uint32_t src) {
    uint16_t colour;
    do {
        colour = sor3_be16(sor3_data(src, 2u));
        const uint32_t place = (colour & 0x10u) | colour >> 12 | (colour & 0x100u) >> 3;
        sor3_w8(PALETTE_NEW, 1u);
        sor3_w16(PALETTE_NEXT + 2u * place, colour & 0x0EEEu);
        src += 2u;
    } while ((colour & 1u) == 0u);
    return src;
}

/* @routine $002638
 * A player's start button stops the game or lets it go on, but not while the stage ends. */
void sor3_pause_002638(void) {
    const uint16_t way = sor3_r16(WAY);
    if (way != 0xFFFEu && way != 0x40u) return;
    const bool first = sor3_pause_asked(0xFFF705u, PLAYER_1);
    const bool second = sor3_pause_asked(0xFFF709u, PLAYER_2);
    if (!first && !second) return;
    const uint8_t paused = sor3_r8(PAUSED);
    sor3_w8(PAUSED, paused ^ 1u);
    (void)sor3_sound_request((paused & 1u) != 0u ? 2u : 0u);
}

/* @routine $002706
 * In two parts of stage 6 (from 0) the floor has edges for the players and the six slots from
 * $FFE700 on; in the later part only after a while. */
void sor3_floor_edges_002706(void) {
    if (sor3_r16(STAGE) != 6u) return;
    const uint16_t part = sor3_r16(PART);
    if (part != 2u) {
        if (part != 3u) return;
        const uint16_t wait = sor3_r16(0xFFF678);
        if (wait != 0u) {
            sor3_w16(0xFFF678, (uint16_t)(wait - 1u));
            return;
        }
    }
    sor3_floor_edge(0xFFFFDF00u);
    sor3_floor_edge(0xFFFFE000u);
    for (uint32_t slot = 0xFFFFE700u; slot < 0xFFFFEA00u; slot += 0x80u) sor3_floor_edge(slot);
}

/* @routine $002A82
 * @routine JP $0039E2
 * The stage's ways out: a player at the back who stands at one and presses up leaves by it. The
 * list has a count less one, then for each its place and the byte that $FF88E3 gets. */
void sor3_way_out_002a82(uint32_t player, uint32_t list, bool six, uint16_t pad6, uint8_t pad) {
    bool up = (pad & 1u) != 0u;
    if (six) up = (pad6 & ((sor3_r8(player + 0x0Fu) & 1u) != 0u ? 0x0002u : 0x0200u)) != 0u;
    if (!up) return;
    const int32_t last = (int16_t)sor3_be16(sor3_data(list, 2u));
    if (sor3_r16(player) >= 0x58u || sor3_r16(player + 0x44u) >= 0xA8u) return;
    const uint16_t x = sor3_r16(player + 0x40u);
    const uint16_t left = (uint16_t)(x - 0x10u), right = (uint16_t)(x + 0x10u);
    for (int32_t i = 0; i <= last; i++) {
        const uint8_t *const way = sor3_data(list + 2u + 4u * (uint32_t)i, 4u);
        const uint16_t at = sor3_be16(way);
        if (left >= at || right < at) continue;
        const uint8_t to = way[3];
        (void)sor3_sound_request(1u);
        sor3_w8(0xFFF508, 1u);
        sor3_w8(0xFFF512, 0xFFu);
        sor3_w8(0xFF88E3, to);
        sor3_w8(0xFFF50F, 1u);
        sor3_w16(WAY, 0xFFC0u);
        sor3_w32(0xFF88CC, 0u);
        sor3_w32(0xFF88D0, 0u);
        sor3_palette_keep();
        return;
    }
}

/* For each value of +$1F a word. */
SOR3_ADDR(k_foe_points, 0x004416, 0x005316, 0x004416);

/* @routine $0043C4
 * The player who beat a foe (+$60) gets its points, more for a stronger one (+$DF), and one more in
 * each of his three counts. */
void sor3_foe_points_0043c4(uint32_t object) {
    const uint16_t who = sor3_r16(object + 0x60u);
    if (who == 0u || who > 0xE000u) return;
    const uint32_t player = (uint32_t)(int32_t)(int16_t)who;
    uint32_t points = sor3_be16(sor3_data(SOR3_ED(k_foe_points) + 2u * sor3_r8(object + 0x1Fu), 2u));
    const uint8_t strength = sor3_r8(object + 0xDFu);
    if (strength > 3u) points += 200u;
    if (strength > 6u) points += 200u;
    sor3_w32(player + 0x80u, sor3_r32(player + 0x80u) + points);
    sor3_w8(player + 0x86u, sor3_r8(player + 0x86u) | 1u);
    add16(player + 0x94u, 1u);
    add16(player + 0x96u, 1u);
    add16(player + 0xCCu, 1u);
    sor3_points_life(player);
}

/* @routine $004526
 * The wave a quarter of a turn on. */
int32_t sor3_wave_004526(uint16_t angle) { return sor3_wave((uint16_t)(angle + 0x0400u)); }

/* Eight bytes for each letter. */
SOR3_ADDR(k_letters_004c10, 0x0049BE, 0x0058AC, 0x0049BE);

/* @routine $004C10
 * A letter at a level's start waits, then goes on to its state $0C; while $FFF72A is not 0 the wait
 * begins anew. */
void sor3_letter_004c10(uint32_t object) {
    if (sor3_r16(0xFFF72A) != 0u) {
        sor3_w16(WAIT, 990u);
        return;
    }
    const uint16_t left = (uint16_t)(sor3_r16(WAIT) - 1u);
    sor3_w16(WAIT, left);
    if ((left & 0x8000u) == 0u) return;
    (void)sor3_letter_start(object, SOR3_ED(k_letters_004c10) + (uint16_t)(sor3_r16(object + 0x0Eu) << 3));
    sor3_w16(object, 0x0Cu);
}

/* @routine $0050B2
 * After a level, for each player who plays: his bonus at once, and his lives for the points. With
 * two the stage's bonus (+$4C) too. */
void sor3_bonus_all_0050b2(void) {
    const uint8_t players = sor3_r8(PLAYERS);
    if (players != 3u) {
        const uint32_t player = players == 2u ? 0xFFFFE000u : 0xFFFFDF00u;
        sor3_bonus_add(player);
        sor3_points_life(player);
        return;
    }
    for (uint32_t player = 0xFFFFDF00u; player <= 0xFFFFE000u; player += 0x100u) {
        sor3_bonus_add(player);
        const uint32_t bonus = sor3_r32(player + 0x4Cu);
        sor3_w32(player + 0x4Cu, 0u);
        sor3_w32(player + 0x80u, sor3_r32(player + 0x80u) + bonus);
        sor3_points_life(player);
    }
}
