/*
 * The section's object and enemy scripts (M2.2b): called each frame from
 * $00DE6A with the script positions it keeps at $FFFCCA, $FFFCD2 and
 * $FFFCD6. Records are in the cartridge; each routine returns the first
 * record not yet done, which the caller stores back.
 */
#include "sor2_game.h"

enum {
    SECTION = 0xFFFFFC44u,         /* word; records compare its low byte */
    CAMERA_X = 0xFFFFFC22u,        /* word */
    CAMERA_LIMIT = 0xFFFFFC3Cu,    /* word: how far the camera may scroll */
    PLAYERS = 0xFFFFFC6Au,         /* word: twice the players' count, as the enemy budget */
    DELAY = 0xFFFFFCD0u,           /* word: frames before the next enemy record; negative stops them */
    PLAYER1_X = 0xFFFFEF20u,       /* word: player 1's X */
    PLAYER2_X = 0xFFFFF020u,       /* word: player 2's X */
    PLACE_RECORD = 18u,            /* an object script record */
    ENEMY_RECORD = 24u,            /* an enemy script record */
    SCRIPT_END = 0xFFu,            /* an enemy script's first byte at its end */
    ENEMY_DELAY = 0x32u,           /* frames between enemies */
};

static uint32_t hi16(uint16_t v) { return (uint32_t)v << 16; }

/*
 * The object $00E21A places from record `r`: an item object ($010F6C) or,
 * with bit 7 of the flags +2, an effect object ($00E356). False when no
 * object is free (the script waits).
 */
static bool place_object(const uint8_t *r) {
    if ((r[2] & 0x80u) != 0u) {
        const sor2_slot_t s = sor2_take_effect_slot();
        if (!s.found) return false;
        const uint32_t o = s.obj;
        sor2_w16(o + 0x0Au, sor2_be16(r + 0x0E));
        sor2_w8(o + 0x1Eu, 0x1Cu);
        sor2_w32(o + 0x02u, hi16(sor2_be16(r + 0x0A)));
        sor2_w32(o + 0x06u, hi16(sor2_be16(r + 0x0C)));
        sor2_w32(o + 0x06u, sor2_r32(o + 0x06u) + hi16(sor2_be16(r + 0x08)));
        sor2_w16(o + 0x0Cu, r[0]);
        sor2_w16(o + 0x0Eu, r[6]);
        sor2_w16(o + 0x00u, r[7]);
        return true;
    }
    const sor2_slot_t s = sor2_take_item_slot();
    if (!s.found) return false;
    const uint32_t o = s.obj;
    sor2_w16(o + 0x0Au, sor2_be16(r + 0x0E));
    sor2_w8(o + 0x1Eu, 0x1Cu);
    const uint32_t x = hi16(sor2_be16(r + 0x0A));
    sor2_w32(o + 0x02u, x);
    sor2_w32(o + 0x20u, x);
    sor2_w32(o + 0x5Au, 0u);
    const uint32_t y = hi16(sor2_be16(r + 0x0C));
    sor2_w32(o + 0x06u, y);
    sor2_w32(o + 0x24u, y);
    sor2_w32(o + 0x5Eu, hi16(sor2_be16(r + 0x08)));
    sor2_w16(o + 0x0Cu, r[0]);
    sor2_w16(o + 0x0Eu, r[6]);
    sor2_w16(o + 0x00u, r[7]);
    sor2_w16(o + 0x66u, r[3]);
    sor2_w16(o + 0x68u, r[4]);
    sor2_w16(o + 0x6Au, r[5]);
    sor2_w8(o + 0x33u, r[0x10]);
    if ((r[2] & 0x01u) != 0u) sor2_w8(o + 0x49u, (uint8_t)(sor2_r8(o + 0x49u) | 0x80u));
    if ((r[2] & 0x02u) != 0u) sor2_w8(o + 0x32u, (uint8_t)(sor2_r8(o + 0x32u) | 0x40u));
    if ((r[2] & 0x04u) != 0u) sor2_w8(o + 0x32u, (uint8_t)(sor2_r8(o + 0x32u) | 0x80u));
    sor2_w16(o + 0x72u, 3u);
    return true;
}

/*
 * @routine $00E21A
 *
 * The section's object script from record `rec` (A4; 18-byte records,
 * byte +1 the section). A record for a later section than $FFFC44's low
 * byte ends the routine; one for an earlier section is skipped. For the
 * current section the record's X +$0A plus the camera $FFFC22 is its
 * screen X (signed): below -$20 the record is skipped, above $168 the
 * routine ends (it waits); else it places an object (place_object) and
 * goes on, or ends when no object is free. Returns the record it ended
 * at (A4), which its caller ($00DED8) stores at $FFFCCA; it reads nothing
 * else.
 */
uint32_t sor2_place_script(uint32_t rec) {
    for (;; rec += PLACE_RECORD) {
        const uint8_t section = (uint8_t)sor2_r16(SECTION);
        const uint8_t rec_section = sor2_data(rec + 1u, 1u)[0];
        if (section != rec_section) {
            if (section < rec_section) return rec;
            continue;
        }
        const uint8_t *r = sor2_data(rec, PLACE_RECORD);
        const int16_t screen_x = (int16_t)(sor2_r16(CAMERA_X) + sor2_be16(r + 0x0A));
        if (screen_x < -0x20) continue;
        if (screen_x > 0x168) return rec;
        if (!place_object(r)) return rec;
    }
}

/*
 * Does the enemy record `r` fire (from $00DFC6 on, with `trigger` its
 * flags' bits 0-2, 1 to 3)? Trigger 1 waits for a player in play right of
 * the word +6 (player 1 first, $00E610, then player 2, $00E624); trigger
 * 2 for the camera limit $FFFC3C to reach +6's high byte (as $xx00), or
 * for at most +6's low byte of enemies in use ($00E508); a word +6 below
 * 7 is only that count. Trigger 3 sets the delay to twice +6 and skips
 * the record (SKIP).
 */
typedef enum { WAIT, FIRE, SKIP } trigger_t;

static trigger_t enemy_trigger(const uint8_t *r, uint8_t trigger, uint8_t *d3) {
    const uint16_t arg = sor2_be16(r + 6);
    if (trigger == 1u) {
        if (sor2_player1_in_play() && arg < sor2_r16(PLAYER1_X)) return FIRE;
        if (!sor2_player2_in_play()) return WAIT;
        return arg < sor2_r16(PLAYER2_X) ? FIRE : WAIT;
    }
    if (trigger == 2u) {
        if (arg < 7u) return sor2_count_enemies() <= arg ? FIRE : WAIT;
        *d3 = (uint8_t)arg; /* $00E030: D3.W = arg & $FF, left to the caller */
        if ((uint16_t)(arg & 0xFF00u) >= sor2_r16(CAMERA_LIMIT)) return FIRE;
        return sor2_count_enemies() <= (uint16_t)(arg & 0x00FFu) ? FIRE : WAIT;
    }
    if (trigger == 3u) sor2_w16(DELAY, (uint16_t)(arg * 2u));
    return SKIP;
}

/*
 * The enemy record `r` spawns its enemy ($00E05C on; `at` its position,
 * 16.16 X and Y): the object $FFF100 ($00E44C) when bit 3 of +2 or bit 7
 * of +4 is set, else a free enemy object ($00E410). False when none is
 * free (the script waits).
 */
static bool spawn_enemy(const uint8_t *r, sor2_pos_t at) {
    const sor2_slot_t s = ((r[2] & 0x08u) != 0u || (r[4] & 0x80u) != 0u) ? sor2_take_last_enemy_slot()
                                                                         : sor2_take_enemy_slot();
    if (!s.found) return false;
    const uint32_t o = s.obj;
    sor2_w32(o + 0x20u, at.x);
    sor2_w32(o + 0x24u, at.y);
    sor2_w16(o + 0x0Cu, r[0]);

    /* Health: +$0C's low nibble plus 12 times its high one, scaled by the
     * players' word $FFFC6A (0: half, 2: 3/4, 4: as is, 6: 5/4, 8: 3/2,
     * else twice), then as bars of 12: lives +$82 (at most 4) and the
     * rest +$90 (a full bar of 12 and one life less when it divides). */
    uint16_t health = (uint16_t)((r[0x0C] & 0x0Fu) + (r[0x0C] >> 4) * 12u);
    switch (sor2_r16(PLAYERS)) {
    case 0u: health = (uint16_t)(health >> 1); break;
    case 2u: health = (uint16_t)(health - (health >> 2)); break;
    case 4u: break;
    case 6u: health = (uint16_t)(health + (health >> 2)); break;
    case 8u: health = (uint16_t)(health + (health >> 1)); break;
    default: health = (uint16_t)(health * 2u); break;
    }
    uint16_t lives = (uint16_t)(health / 12u);
    uint16_t rest = (uint16_t)(health % 12u);
    if (lives != 0u && rest == 0u) {
        rest = 12u;
        lives--;
    }
    if (lives > 4u) lives = 4u;
    sor2_w16(o + 0x82u, lives);
    sor2_w16(o + 0x90u, rest);

    /* +$DF: +3's low nibble plus half $FFFC6A ($14 for 5), plus 2 with
     * both players in play (as a byte); +$CE keeps that sum's high byte. */
    uint16_t level = (uint16_t)(sor2_r16(PLAYERS) >> 1);
    if (level == 5u) level = 0x14u;
    level = (uint16_t)((r[3] & 0x0Fu) + level);
    if (sor2_player1_in_play() && sor2_player2_in_play()) {
        level = (uint16_t)((level & 0xFF00u) | (uint8_t)(level + 2u));
    }
    sor2_w8(o + 0xDFu, (uint8_t)level);
    sor2_w16(o + 0xCEu, (uint16_t)((level & 0xFF00u) | r[5]));
    sor2_w32(o + 0x96u, (uint32_t)sor2_be16(r + 0x10) << 12);
    sor2_w16(o + 0x0Eu, 0u);
    sor2_w8(o + 0x1Eu, r[4]);
    sor2_w16(o + 0x0Au, (uint16_t)(sor2_be16(r + 0x16) | (uint16_t)((r[3] & 0x30u) << 9)));
    sor2_w16(o + 0x00u, 0x14u);
    sor2_w8(o + 0x49u, 0x80u);
    sor2_w32(o + 0x02u, sor2_r32(o + 0x20u));
    sor2_w32(o + 0x06u, sor2_r32(o + 0x24u));
    const uint16_t bar = (uint16_t)((sor2_r16(o + 0x90u) + 1u) << 3);
    sor2_w16(o + 0x80u, bar);
    sor2_w16(o + 0xA8u, bar);
    sor2_w16(o + 0x9Cu, 0u);
    sor2_w16(o + 0xAEu, 0u);
    sor2_w32(o + 0x86u, 0u);
    sor2_w32(o + 0x8Au, 0u);
    sor2_w8(o + 0x4Au, 0u);
    sor2_w8(o + 0xA6u, 0u);
    sor2_w8(o + 0x9Au, 0xFFu);
    sor2_w8(o + 0x32u, 0u);
    sor2_w8(o + 0x1Fu, 0u);
    sor2_w16(o + 0x66u, r[0x0D]);
    sor2_w16(o + 0x68u, r[0x0E]);
    sor2_w16(o + 0x6Au, r[0x0F]);
    sor2_w8(o + 0xDEu, 1u);
    sor2_w16(o + 0xD0u, 0u);
    sor2_w16(o + 0xD2u, 0u);
    sor2_w16(o + 0xD4u, 0u);
    sor2_w16(o + 0xD6u, 0u);
    sor2_w16(o + 0xDCu, 0u);
    const uint8_t *anim = sor2_data(sor2_be32(r + 0x12), 8u);
    sor2_w32(o + 0x78u, sor2_be32(anim));
    sor2_w32(o + 0x7Cu, sor2_be32(anim + 4));
    if ((int16_t)sor2_r16(DELAY) >= 0) sor2_w16(DELAY, ENEMY_DELAY);
    return true;
}

/*
 * @routine $00DF6E
 *
 * One of the section's two enemy scripts from record `rec` (A4; 24-byte
 * records). While the delay $FFFCD0 is positive it is counted down and
 * the routine ends. Else for each record (a first byte $FF ends the
 * script): byte +1 is its section; a later section than $FFFC44's low
 * byte ends the routine, an earlier one is skipped. For the current
 * section the flags +2 give the enemy budget the record needs (bits 4-7,
 * doubled, 2 less with both players in play), compared with $FFFC6A: a
 * record that needs more is skipped. Trigger 0 (bits 0-2) spawns at +8,
 * +$0A as given; with a negative delay the routine ends; else
 * enemy_trigger decides, and a firing record spawns at +8, +$0A, moved by
 * $00E5CA when +6 is nonzero. A spawn sets the delay ($32 unless
 * negative) and goes on to the next record; a spawn with no free enemy
 * object ends the routine. Returns the record it ended at (A4), which its
 * callers ($00DEE4, $00DEF0) store at $FFFCD2 and $FFFCD6. `d3` is the
 * D3.B in and out: a trigger 2 count test with +6 at 7 or more leaves +6's
 * low byte there ($00E030), which $00DE6A passes on to the enemy pass.
 */
uint32_t sor2_enemy_script(uint32_t rec, uint8_t *d3) {
    for (;; rec += ENEMY_RECORD) {
        const uint16_t delay = sor2_r16(DELAY);
        if ((int16_t)delay > 0) {
            sor2_w16(DELAY, (uint16_t)(delay - 1u));
            return rec;
        }
        const uint8_t *head = sor2_data(rec, 2u);
        if (head[0] == SCRIPT_END) return rec;
        const uint8_t section = (uint8_t)sor2_r16(SECTION);
        if (section != head[1]) {
            if (section < head[1]) return rec;
            continue;
        }
        const uint8_t *r = sor2_data(rec, ENEMY_RECORD);
        uint16_t need = (uint16_t)((r[2] >> 4) << 1);
        if (need != 0u && sor2_player1_in_play() && sor2_player2_in_play()) need = (uint16_t)(need - 2u);
        if (need > sor2_r16(PLAYERS)) continue;
        const uint8_t trigger = (uint8_t)(r[2] & 7u);
        sor2_pos_t at = {hi16(sor2_be16(r + 8)), hi16(sor2_be16(r + 0x0A))};
        if (trigger != 0u) {
            if ((int16_t)sor2_r16(DELAY) < 0) return rec;
            const trigger_t t = enemy_trigger(r, trigger, d3);
            if (t == WAIT) return rec;
            if (t == SKIP) continue;
            if (sor2_be16(r + 6) != 0u) at = sor2_spawn_position(at.x, at.y);
        }
        if (!spawn_enemy(r, at)) return rec;
    }
}
