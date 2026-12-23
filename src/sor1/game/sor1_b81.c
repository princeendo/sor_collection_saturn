/* Batch 81: a stage's script, its start and its frame. */
#include "sor1_game.h"

enum {
    MODE = 0xFFFF00, STAGE = 0xFFFF02, PART = 0xFFFF04, PLAYING = 0xFFFF18, PLAYED = 0xFFFF38,
    STATE = 0xFFFB14, /* its high byte holds flags */
    ROWS = 0xFFFC14, WAITING = 0xFFFC2C, CHOSEN = 0xFFFC28, FLAGS = 0xFFFA05, END_FLAGS = 0xFFFA72,
    LEFT = 0xFFFB1E, COUNT = 0xFFFB16, QUEUE = 0xFFDCD0, SETS = 0xFFFA60, SET_WHOLE = 0xFFFA63,
    USERS = 0xFFFA65, PALETTES = 0xFFFA6A, PALETTE_USERS = 0xFFFA6D, SOUND = 0xFFF00A,
    PLAYER_1 = 0xFFB800, PLAYER_2 = 0xFFB880, OBJECTS = 0xFFB900, OBJECTS_END = 0xFFC900, OBJECT = 0x80,
    CAMERA_X = 0xFFE002, FADE = 0xFFFB0C, VDP_CTRL = 0xC00004, ROW_SIZE = 6, ROWS_END = 0x99
};

/* Set `bits` of the byte at `at`; whether they were set. */
static bool was_set(uint32_t at, uint8_t bits) {
    const uint8_t old = sor1_r8(at);
    sor1_w8(at, old | bits);
    return (old & bits) != 0u;
}
/* Clear `bits` of the byte at `at`; whether they were set. */
static bool was_cleared(uint32_t at, uint8_t bits) {
    const uint8_t old = sor1_r8(at);
    sor1_w8(at, old & (uint8_t)~bits);
    return (old & bits) != 0u;
}
static void add8(uint32_t at, uint8_t n) { sor1_w8(at, (uint8_t)(sor1_r8(at) + n)); }
static uint32_t word_from(uint32_t table, uint32_t offset) {
    return table + (uint32_t)(int16_t)sor1_be16(sor1_data(table + offset, 2u));
}
static bool queue_busy(void) { return sor1_r32(QUEUE) != 0u; }
static bool both_played(void) { return sor1_r8(PLAYED) == 3u; }
/* A row's object only comes from the difficulty in the low two bits of its byte for +$15. */
static bool too_hard(uint8_t field) { return (field & 3u) > sor1_r8(0xFFFB5Bu); }

/* Take the row at `row` out of its list: the rest, up to the end mark, move down. */
static void row_remove(uint32_t row) {
    for (;; row += ROW_SIZE) {
        sor1_w32(row, sor1_r32(row + ROW_SIZE));
        if (sor1_r8(row) == ROWS_END) return;
        sor1_w16(row + 4u, sor1_r16(row + ROW_SIZE + 4u));
    }
}

/* @routine $000CC0
 * Put the objects of the list at $FFFC14, a count and rows of six bytes, on the street
 * $FFFB12 (its high byte), and leave $FFFC14 after them. A row with bit 7 is for two players. With no free
 * object the original starts again from the reset. */
void sor1_script_place(void) {
    uint32_t row = sor1_r32(ROWS);
    int32_t left = (int16_t)sor1_r16(row);
    row += 2u;
    for (; left >= 0; left--, row += ROW_SIZE) {
        uint32_t object;
        if (!sor1_enemy_free(&object)) sor1_reset();
        const uint8_t kind = sor1_r8(row);
        if (too_hard(sor1_r8(row + 5u)) || ((kind & 0x80u) != 0u && !both_played())) continue;
        sor1_w8(object, kind & 0x7Fu);
        sor1_w8(object + 0x40u, sor1_r8(row + 1u));
        sor1_w8(object + 0x41u, sor1_r8(row + 2u));
        sor1_w8(object + 0x49u, sor1_r8(row + 3u));
        sor1_w16(object + 0x10u, (uint16_t)((sor1_r16(0xFFFB12u) & 0xFF00u) | sor1_r8(row + 4u)));
        sor1_w8(object + 0x15u, sor1_r8(row + 5u));
        uint16_t height = 0x88u;
        if (sor1_r16(STAGE) == 4u) sor1_w8(object + 1u, sor1_r8(object + 1u) | 0x10u);
        if (sor1_r16(STAGE) != 6u) (void)sor1_ground_here(object, &height);
        sor1_w16(object + 0x18u, height);
        if ((uint8_t)((kind & 0x7Fu) - 0x20u) < 0x0Bu) {
            sor1_w8(object + 1u, sor1_r8(object + 1u) | 0x08u);
            sor1_w16(LEFT, (uint16_t)(sor1_r16(LEFT) + 1u));
        }
    }
    sor1_w32(ROWS, row);
}

/* The lists of three screens, $FFFB20 (its low byte) apart. */
static void place_three(void) {
    for (uint32_t i = 0u; i < 3u; i++) {
        sor1_script_place();
        add8(0xFFFB12u, sor1_r8(0xFFFB21u));
    }
}

static void next(uint16_t state) { sor1_w16(STATE, state); }
static void script_over(void) {
    sor1_w8(FLAGS, 0u);
    next(0u);
}
static void go_on(void) {
    (void)was_cleared(FLAGS, 0x02u);
    next(4u);
}
static void no_rows_left(void) {
    (void)was_set(FLAGS, 0x08u);
    next(0x0Cu);
}

/* The part of the stage's data the script goes by. */
static uint32_t part_data(uint16_t part) {
    if (!both_played()) sor1_w8(PLAYED, sor1_r8(PLAYING));
    return word_from(word_from(0x01C1C4u, sor1_r16(STAGE) * 2u), (uint16_t)(part * 2u));
}

/* State 0 ($0005F4): the next part's palettes and objects, or the stage's end. */
static void part_start(void) {
    sor1_w8(0xFFFA70u, 0u);
    sor1_stage_palettes(part_data((uint16_t)(sor1_r16(PART) + 1u)), 0xFFF400u);
    const uint16_t stage = sor1_r16(STAGE), part = sor1_r16(PART);
    if (part >= (stage < 4u ? 3u : 5u)) {
        if (stage == 6u) {
            sor1_w8(0xFFFA79u, 1u);
            sor1_w8(0xFFFA73u, 1u);
            next(0x0Cu);
            return;
        }
        if (stage != 7u) {
            next(0x0Eu);
            return;
        }
        (void)was_set(FLAGS, 0x40u);
    }
    place_three();
    next(0x12u);
}

/* State 2 ($0006A6): once the street is still ($FFE01A near $FFE01E), the enemies left
 * behind come back to the screen's edge. */
static void bring_enemies(void) {
    if ((uint16_t)(sor1_r16(0xFFE01Au) - sor1_r16(0xFFE01Eu)) >= 4u) return;
    go_on();
    const uint16_t stage = sor1_r16(STAGE);
    const int16_t edge = (int16_t)(uint16_t)(sor1_r16(CAMERA_X) - 0x20u + (stage == 7u ? 0x180u : 0u));
    for (uint32_t object = OBJECTS; object < OBJECTS_END; object += OBJECT) {
        const uint8_t kind = sor1_r8(object);
        if (sor1_not_enemy(kind)) continue;
        const int16_t x = (int16_t)sor1_r16(object + 0x10u);
        if (stage == 7u ? edge > x : edge < x) continue;
        sor1_w16(object + 0x10u, (uint16_t)edge);
        sor1_w16(object + 0x14u, stage == 3u ? 0x20u : 0x60u);
        if ((sor1_r16(object + 8u) & 0xFFFDu) != 4u) sor1_w16(object + 0x30u, 0x100u);
    }
}

/* State 4 ($000784): the rows that come one by one, each after its time. */
static void timed_rows(void) {
    if (!was_set(FLAGS, 0x02u)) {
        uint32_t row = sor1_r32(ROWS);
        uint16_t time;
        for (;; row += ROW_SIZE) {
            time = sor1_r16(row);
            row += 2u;
            sor1_w32(ROWS, row);
            if (time == ROWS_END) {
                const uint8_t flags = sor1_r8(END_FLAGS);
                next((flags & 0x40u) == 0u && (flags & 0x10u) != 0u ? 0x16u : 6u);
                return;
            }
            if (!too_hard(sor1_r8(row + 4u)) && (!was_cleared(row, 0x80u) || both_played())) break;
        }
        sor1_w16(COUNT, time & 0x7FFFu);
    }
    const uint16_t time = (uint16_t)(sor1_r16(COUNT) - 1u);
    sor1_w16(COUNT, time);
    if (time != 0u) return;
    sor1_w16(COUNT, 1u);
    uint32_t object;
    if (!sor1_enemy_free(&object)) return;
    (void)was_cleared(FLAGS, 0x02u);
    const uint32_t row = sor1_r32(ROWS);
    sor1_w32(ROWS, sor1_enemy_put(row, object));
}

/* State 6 ($000810): count the enemies' sets and palettes in use, then take from the next
 * list the rows that this difficulty and these players leave out. */
static void rows_start(void) {
    (void)was_set(FLAGS, 0x04u);
    for (uint32_t object = OBJECTS; object < OBJECTS_END; object += OBJECT) {
        const uint8_t kind = sor1_r8(object);
        if (kind < 0x20u || kind >= 0x2Bu) continue;
        const uint8_t set = sor1_data(0x000A4Eu + kind - 0x20u, 1u)[0]; /* bit 7: none */
        if ((set & 0x80u) != 0u) continue;
        uint32_t i = 0u;
        while (i < 5u && sor1_r8(SETS + i) != set) i++;
        if (i == 5u) sor1_reset();
        add8(USERS + i, 1u);
        const uint16_t line = sor1_r16(object + 0x0Eu) & 0xF000u;
        if (line != 0x4000u && line != 0x2000u) sor1_reset();
        add8(PALETTE_USERS + (line == 0x4000u ? 1u : kind == 0x26u || kind == 0x27u ? 2u : 0u), 1u);
    }
    uint32_t row = sor1_r32(ROWS);
    const uint32_t first = row + 2u;
    sor1_w32(WAITING, first);
    sor1_w32(ROWS, first + (uint32_t)(int16_t)sor1_r16(row));
    row = first;
    if (sor1_r8(row) == ROWS_END) {
        if (sor1_r16(LEFT) == 0u && (sor1_r8(FLAGS) & 0x40u) == 0u) script_over();
        else no_rows_left();
        return;
    }
    do {
        if (too_hard(sor1_r8(row + 4u)) || (!both_played() && (sor1_r8(row) & 0x80u) != 0u)) row_remove(row);
        else row += ROW_SIZE;
    } while (sor1_r8(row) != ROWS_END);
    if (sor1_r16(LEFT) == 0u) sor1_w8(0xFFFA70u, 2u);
    if (sor1_r16(first) == 0x9900u) no_rows_left();
    else next(8u);
}

/* State 8 ($000936): the first row whose patterns and palette there is room for. */
static void row_choose(void) {
    if (sor1_r8(0xFFFA70u) == 0u) return;
    uint32_t row = sor1_r32(WAITING);
    do {
        if (sor1_next_patterns(row) && sor1_next_colours(row)) {
            sor1_w32(CHOSEN, row);
            next(0x0Au);
            return;
        }
        (void)was_cleared(FLAGS, 0x20u);
        row += ROW_SIZE;
    } while (sor1_r8(row) != ROWS_END);
}

/* State $A ($000B76): load them, then make the row's object and take the row out. */
static void row_make(void) {
    bool loaded = false;
    if (!was_set(FLAGS, 0x10u)) {
        (void)sor1_palette_load(sor1_r32(0xFFFC30u));
        loaded = was_cleared(FLAGS, 0x20u);
        if (!loaded) sor1_patterns_add(sor1_r16(0xFFFB38u));
    }
    if (!loaded && queue_busy()) return;
    uint32_t object;
    if (!sor1_enemy_free(&object)) return;
    add8(0xFFFA70u, 0xFFu);
    const uint32_t row = sor1_r32(CHOSEN);
    row_remove(sor1_enemy_put(row, object) - ROW_SIZE);
    const uint32_t set = 0xFFFA62u - (uint32_t)(int8_t)sor1_r8(0xFFFB3Au);
    sor1_w8(set, sor1_r8(0xFFFB3Bu));
    add8(set + 5u, 1u);
    const uint32_t palette = PALETTES + sor1_r8(0xFFFB3Cu);
    sor1_w8(palette, sor1_r8(0xFFFB3Du));
    add8(palette + 3u, 1u);
    if (sor1_r8(sor1_r32(WAITING)) != ROWS_END) {
        (void)was_cleared(FLAGS, 0x10u);
        next(8u);
    } else if (sor1_r16(LEFT) == 0u) script_over();
    else no_rows_left();
}

/* State $C ($000C28): when something asks ($FFFA53) and no enemy is left, the next part. */
static void enemies_out(void) {
    if (!was_cleared(0xFFFA53u, 0x01u) || (sor1_r8(FLAGS) & 0x40u) != 0u) return;
    for (uint32_t object = OBJECTS; object < OBJECTS_END; object += OBJECT) {
        const uint8_t kind = sor1_r8(object);
        if (!sor1_not_enemy(kind)) return;
    }
    script_over();
}

/* State $E ($00059C): the stage's last enemy: its palette, its patterns and a wait. */
static void boss_load(void) {
    if (!was_set(FLAGS, 0x40u)) {
        sor1_w8(SOUND, 0xE0u);
        sor1_w16(0xFFE01Au, sor1_r16(CAMERA_X));
        sor1_w16(0xFFE01Eu, sor1_r16(CAMERA_X));
        const uint8_t list = sor1_data(sor1_stage_palette(), 1u)[0];
        if (list != 0u) {
            sor1_w8(SET_WHOLE, list);
            sor1_patterns_add(list);
            sor1_w8(0xFFFA4Du, 1u);
            sor1_w16(COUNT, 0x20u);
            if (queue_busy()) return;
        }
    } else if (queue_busy()) return;
    const uint16_t left = (uint16_t)(sor1_r16(COUNT) - 1u);
    sor1_w16(COUNT, left);
    if (left != 0u) return;
    sor1_w8(SOUND, 0x87u);
    sor1_w8(0xFFFA4Du, 0u);
    next(0x12u);
}

/* State $10 ($000748): 16 frames, then until something sets $FFFA27. */
static void wait_clear(void) {
    if (!was_set(STATE, 0x01u)) sor1_w16(COUNT, 0x10u);
    if ((sor1_r8(STATE) & 0x02u) == 0u) {
        const uint16_t left = (uint16_t)(sor1_r16(COUNT) - 1u);
        sor1_w16(COUNT, left);
        if (left != 0u) return;
        (void)was_set(STATE, 0x02u);
        sor1_w8(0xFFFA27u, 0u);
    }
    if (sor1_r8(0xFFFA27u) != 0u) go_on();
}

/* The patterns queued by state $12 have gone out. */
static void queue_wait(bool empty) {
    if (!empty && queue_busy()) return;
    sor1_w8(0xFFFA4Du, 0u);
    (void)was_cleared(STATE, 0x02u);
}

/* @inside $000D70: state $12, the part's sets of patterns, one after the other. */
static void sets_load(void) {
    if (!was_set(STATE, 0x01u)) sor1_w8(0xFFFA4Eu, 3u);
    if (was_set(STATE, 0x02u)) {
        queue_wait(false);
        return;
    }
    const uint8_t i = (uint8_t)(sor1_r8(0xFFFA4Eu) - 1u);
    sor1_w8(0xFFFA4Eu, i);
    if ((i & 0x80u) == 0u) {
        const uint8_t set = sor1_r8(SETS + i);
        if (set != 0u) {
            sor1_patterns_add((uint8_t)((set - 1u) * 3u + (2u - i) + 0x0Bu));
            if ((sor1_r8(STATE) & 0x04u) == 0u) sor1_w8(0xFFFA4Du, 1u);
        }
        queue_wait(set == 0u);
        return;
    }
    if (!was_set(STATE, 0x08u) && sor1_r8(SET_WHOLE) != 0u) {
        sor1_w8(0xFFFA4Eu, (uint8_t)(i + 1u));
        sor1_patterns_add(sor1_r8(SET_WHOLE));
        queue_wait(false);
        return;
    }
    const uint16_t stage = sor1_r16(STAGE);
    if ((sor1_r8(FLAGS) & 0x40u) == 0u) {
        if ((sor1_r8(STATE) & 0x04u) == 0u) sor1_w8(0xFFFA0Du, 1u);
        next(stage == 6u ? 0x10u : 2u);
    } else if (stage == 7u) {
        sor1_w8(END_FLAGS, 0u);
        next(0x14u);
    } else go_on();
}

/* A player of a kind other than 1 leaves the last fight. */
static void player_leaves(uint32_t player, uint32_t out, uint8_t bit) {
    if (sor1_r8(player) <= 1u) return;
    sor1_w8(out, 1u);
    sor1_w8(player, 0u);
    (void)was_cleared(PLAYING, bit);
}

/* State $14 ($0004CA): the last fight's palette and who is in it, then the wait for bits
 * 0 and 2 of $FFFA72. `drawn` is A0 here. */
static void last_fight(uint32_t drawn) {
    if (!was_set(END_FLAGS, 0x10u)) {
        (void)sor1_stage_palette();
        player_leaves(PLAYER_1, 0xFFFF22u, 1u);
        player_leaves(PLAYER_2, 0xFFFF25u, 2u);
        if (sor1_r8(PLAYING) == 0u) {
            sor1_w8(PLAYER_2, 0x0Fu);
            sor1_w8(PLAYER_2 + 0x30u, 1u);
            if (drawn != 0u) sor1_w8(drawn + 0x60u, 0xFAu);
        }
        sor1_w8(0xFFFA56u, 1u);
        sor1_w8(SETS, 0x0Fu);
        sor1_w8(SET_WHOLE, 0u);
        sor1_w8(USERS, 1u);
    }
    const uint8_t flags = sor1_r8(END_FLAGS);
    if ((flags & 0x20u) == 0u) {
        if ((flags & 0x01u) == 0u) return;
        sor1_w8(SOUND, 0x87u);
        (void)was_set(END_FLAGS, 0x20u);
    } else if ((flags & 0x04u) == 0u) return;
    go_on();
}

/* State $16 ($000464): the rows of the last fight are over: the second time, once no enemy is
 * left, two lists of patterns, one after the other. */
static void last_rows_over(void) {
    if ((sor1_r8(END_FLAGS) & 0x40u) == 0u) {
        if (sor1_r16(LEFT) != 0u) return;
        if (!was_set(END_FLAGS, 0x02u)) {
            next(0x14u);
            return;
        }
        sor1_w8(SOUND, 0xE0u);
        sor1_w8(USERS, 0u);
        sor1_w8(SET_WHOLE, 0x0Fu);
        sor1_patterns_add(6u);
        (void)was_set(END_FLAGS, 0x40u);
    }
    if (queue_busy()) return;
    if (was_set(END_FLAGS, 0x80u)) {
        next(0x14u);
        return;
    }
    (void)was_set(END_FLAGS, 0x08u);
    sor1_w8(SOUND, 0x90u);
    sor1_w8(SETS, 1u);
    sor1_patterns_add(0x0Du);
}

/* @routine $000436
 * A frame of the stage's script, in the state of $FFFB15, unless $FFFA1A stops it. `drawn` is
 * A0 on entry, which state $14 writes through: the object drawn last, or 0 when A0 is a
 * stream in the cartridge, where the write does nothing. */
void sor1_stage_script(uint32_t drawn) {
    if (sor1_r8(0xFFFA1Au) != 0u) return;
    switch (sor1_r8(STATE + 1u)) {
    case 0x00u: part_start(); break;
    case 0x02u: bring_enemies(); break;
    case 0x04u: timed_rows(); break;
    case 0x06u: rows_start(); break;
    case 0x08u: row_choose(); break;
    case 0x0Au: row_make(); break;
    case 0x0Cu: enemies_out(); break;
    case 0x0Eu: boss_load(); break;
    case 0x10u: wait_clear(); break;
    case 0x12u: sets_load(); break;
    case 0x14u: last_fight(drawn); break;
    case 0x16u: last_rows_over(); break;
    default: sor1_outside_slice(0x000446u); break; /* past the table at $00044C */
    }
}

/* @routine $000E5C
 * Start the stage's script: its lists unpacked at $FF6800, the difficulty, the palettes and
 * the first objects. */
void sor1_stage_script_start(void) {
    const uint16_t stage = sor1_r16(STAGE);
    sor1_nemesis(word_from(0x01B036u, stage * 2u), 0xFF6800u);
    sor1_w16(0xFFFB5Au, sor1_r8(0xFFFA32u) != 0u ? 1u : sor1_r16(0xFFFFC6u));
    const uint32_t part = part_data(sor1_r16(PART));
    const uint8_t *data = sor1_data(part, 6u);
    sor1_w32(ROWS, sor1_be32(data));
    const uint8_t *street = sor1_data(0x01C1BCu + sor1_be16(data + 4), 4u);
    sor1_w16(0xFFFB20u, sor1_be16(street));
    sor1_w16(0xFFFB12u, sor1_be16(street + 2));
    sor1_stage_palettes(part + 6u, 0xFFF480u);
    place_three();
    if (stage == 2u) {
        uint32_t object;
        (void)sor1_enemy_free(&object);
        sor1_w8(object, 0x4Eu);
        sor1_w16(object + 0x10u, 0x288u);
        (void)sor1_enemy_free(&object);
        sor1_w8(object, 0x4Eu);
        sor1_w16(object + 0x10u, 0x2B8u);
    }
    if (stage == 6u) {
        for (uint32_t i = 0u; i < 4u; i++) sor1_w8(OBJECTS + i * OBJECT, (uint8_t)(0x53u - i));
    }
    sor1_w16(STATE, 0x0412u);
    sets_load();
}

/* $0106EA, not an accepted entry yet: it reaches the object types that sor1_objects_frame() has no routine for.
 * Start a stage with the display off: work RAM, the Z80, the planes, tiles, panel and
 * script, then the players and a first frame, with eleven sprites before its own. */
void sor1_play_open(void) {
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);
    sor1_vdp_clear();
    for (uint32_t to = 0xFF0000u; to < 0xFFFD00u; to += 128u) (void)sor1_fill128(to, 0u);
    sor1_w16(0xFFFF06u, 0u);
    sor1_w16(PART, 0u);
    sor1_w16(0xFFFB58u, 0x5Au);
    sor1_w8(0xFFFA1Fu, 1u);
    sor1_w16(FADE, 0x40u);
    sor1_w8(0xFFFA04u, 1u);
    sor1_time_start();
    sor1_z80_load();
    sor1_demo_start();
    sor1_planes_load();
    sor1_stage_tiles();
    sor1_cycles_start();
    sor1_panel_tiles();
    sor1_panel_palette();
    sor1_stage_script_start();
    sor1_picture_start();
    sor1_pads_ignore();
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);
    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u));
    sor1_players_start();
    sor1_objects_frame();
    sor1_sprites_before(0x01079Au, 11u, 11u);
    add8(0xFFFA03u, 0xF5u);
    add8(0xFFFA02u, 0x0Bu);
}

/* $010840, not an accepted entry yet: it reaches the object types that sor1_objects_frame() has no routine for.
 * The mode before a stage's frames. A demonstration ($FFFF2A) starts its stage here. */
void sor1_play_start(void) {
    if (sor1_r8(0xFFFF2Au) != 0u) {
        sor1_play_open();
        sor1_players_start();
        sor1_stage_music();
        sor1_kosinski(0x01CAECu, 0xFF7000u);
        sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) - 2u));
    }
    sor1_w16(FADE, 0x40u);
    sor1_w16(0xFFFB58u, 0x5Au);
    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u));
}

/* A sign of `count` sprites before the frame's own: stage 8 has its own, by the console's region. */
static void sign(uint32_t count, uint32_t usual, uint32_t last, uint32_t last_abroad) {
    uint32_t sprites = usual;
    if (sor1_r16(STAGE) == 7u) sprites = (sor1_r8(0xFFFF44u) & 0x80u) != 0u ? last_abroad : last;
    sor1_sprites_before(sprites, count, (uint8_t)count);
}

/* $0108CC: the picture goes out, then the mode after the stage or the demonstration. */
static void play_out(void) {
    if (sor1_fade_out() != 0u) return;
    sor1_sound_queue(0xE1u);
    sor1_w8(0xFFFA71u, 0u);
    const uint8_t demo = sor1_r8(0xFFFF2Au);
    if (demo != 0u || was_cleared(0xFFFA4Bu, 0x01u)) {
        sor1_w16(MODE, (demo & 0x80u) != 0u ? 0u : 0x0Cu);
        sor1_w8(0xFFFF2Au, 0u);
    } else if (sor1_r8(0xFFFF34u) != 0u) {
        sor1_w8(0xFFFF34u, 0u);
        sor1_w16(STAGE, 5u);
        sor1_w16(MODE, 0x28u);
    } else {
        sor1_w16(MODE, 0x18u);
    }
}

/* $010976: the time is up: a sign for $FFFA4A frames, then the players still in lose $50. */
static void time_up(void) {
    if (was_cleared(0xFFFA52u, 0x01u)) sor1_w8(SOUND, 0xBFu);
    if (was_cleared(0xFFFA49u, 0x02u)) {
        sign(8u, 0x010A6Eu, 0x010AEEu, 0x010AAEu);
        return;
    }
    const uint8_t left = (uint8_t)(sor1_r8(0xFFFA4Au) - 1u);
    sor1_w8(0xFFFA4Au, left);
    if (left != 0u) return;
    sor1_w8(0xFFFA49u, 0u);
    sor1_stage_music();
    sor1_w16(0xFFFB00u, 0x55u);
    const uint8_t playing = sor1_r8(PLAYING);
    if ((playing & 2u) != 0u) sor1_second_strength_off();
    if ((playing & 1u) != 0u) sor1_strength_add(PLAYER_1, 0xFFB0u);
}

/* The object that $00AD8E drew last: the last of the lowest depth's list at $FFE200, which
 * keeps its order after the frame. */
static uint32_t drawn_last(void) {
    uint32_t lowest = 0x200u, count = 0u;
    for (uint32_t object = PLAYER_1; object < 0xFFDA00u; object += OBJECT) {
        if (sor1_r8(object) == 0u || (sor1_r8(object + 1u) & 1u) != 0u) continue;
        const uint32_t row = ((uint32_t)sor1_r16(object + 0x14u) << 3) & 0xFFE0u;
        if (row < lowest) count = 0u;
        if (row <= lowest) {
            lowest = row;
            if (count < 15u) count++;
        }
    }
    return count == 0u ? 0u : 0xFF0000u | sor1_r16(0xFFE200u + lowest + count * 2u);
}

/* $01087A, not an accepted entry yet: it reaches the object types that sor1_objects_frame() has no routine for.
 * A frame of a stage: the picture coming in or going out, the time up, a pause, or play. */
void sor1_play_frame(void) {
    if (sor1_r8(0xFFFA1Fu) != 0u) {
        if (sor1_r16(STAGE) != 7u || sor1_r16(FADE) >= 0x3Fu) sor1_planes_step();
        sor1_stage_script(0u);
        if (sor1_fade_in_all() == 0u) sor1_w8(0xFFFA1Fu, 0u);
        return;
    }
    if (sor1_r8(0xFFFA71u) != 0u) {
        play_out();
        return;
    }
    sor1_demo_time();
    if (sor1_r8(0xFFFA49u) != 0u) {
        time_up();
        return;
    }
    if (sor1_pause()) {
        if (was_cleared(0xFFFA46u, 0x02u)) sign(5u, 0x0109F6u, 0x010A46u, 0x010A1Eu);
        return;
    }
    sor1_time_step();
    sor1_panel_join();
    sor1_scene_step();
    sor1_boss_bars();
    sor1_stage_sounds();
    sor1_cycles_step();
    sor1_objects_frame();
    sor1_flash_step();
    sor1_dma_next();
    const bool starts = queue_busy() && sor1_r16(0xFFDD28u) == 0u; /* $0084BA leaves A0 in the stream */
    const uint32_t drawn = starts ? 0u : drawn_last();
    sor1_nemesis_start();
    sor1_stage_script(drawn);
}
