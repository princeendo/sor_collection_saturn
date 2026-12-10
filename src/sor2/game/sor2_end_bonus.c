/*
 * The stage clear (M2.2b): the stage title flies in, the screen fades,
 * and the bonus tally adds the stage, time and level bonuses to the
 * players' scores. One slot of the area dispatcher $0081FA's tables.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_LIVES = 0x82u,             /* word: below 0, out of the game */
    OBJ_SCORE_DIRTY = 0x99u,       /* byte: nonzero, the score is redrawn */
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    OBJECTS = 0xFFFFF100u,
    EFFECTS = 0xFFFFFA60u,         /* 13 slots of $20 bytes */
    EFFECT_SIZE = 0x20u,
    EFFECT_COUNT = 13u,
    SLOT_LINK = 0xFFFFFA1Fu,       /* byte */
    FONT_BASE = 0xFFFFFC12u,       /* word: the HUD's tile base */
    CAMERA_X = 0xFFFFFC1Au,        /* long, 16.16 */
    CAMERA_Y = 0xFFFFFC22u,        /* long, 16.16 */
    FC1E = 0xFFFFFC1Eu,
    FC26 = 0xFFFFFC26u,
    FADE_WAIT = 0xFFFFFC3Au,       /* word */
    STAGE_TIMER = 0xFFFFFC3Cu,     /* BCD byte */
    FADING = 0xFFFFFC3Fu,          /* byte */
    FC40 = 0xFFFFFC40u,
    FC41 = 0xFFFFFC41u,
    STAGE = 0xFFFFFC42u,           /* word */
    FC4E = 0xFFFFFC4Eu,
    FC64 = 0xFFFFFC64u,
    LEVEL = 0xFFFFFC6Au,           /* word: indexes the third bonus */
    TALLY = 0xFFFFFC88u,           /* three longs counted down: stage, time, level */
    BONUS = 0xFFFFFC94u,           /* three longs: the bonuses, BCD */
    LETTERS = 0xFFFFFCA0u,         /* long: the title letters' record */
    FCFD = 0xFFFFFCFDu,
    STAGE_BONUS = 0x008AEAu,       /* longs by stage / 2 */
    LEVEL_BONUS = 0x008B5Au,       /* longs by level / 2 */
    STEP_BCD = 0x008ED2u,          /* three BCD bytes 00 01 00: 100 points */
    TEXT_STAGE = 0x008F8Eu,        /* the tally's three lines */
    TEXT_TIME = 0x008FAAu,
    TEXT_LEVEL = 0x008FC4u,
    HUD_MAP_DARK = 0x00A5BEu,      /* 4 x 4 tile map */
    HUD_MAP = 0x00A59Eu,
    HUD_COLOURS = 0x00A5E0u,
    HUD_MAP_CMD = 0x50A40003u,
    CMD_STAGE = 0x46280003u,       /* VDP write commands of the three counts */
    CMD_TIME = 0x67280003u,
    CMD_LEVEL = 0x48280003u,
    SOUND_CLEAR = 0x010Bu,
    TITLE_LETTERS = 0x0000902Eu,
};

static void clear_longs(uint32_t at, uint32_t longs) {
    for (uint32_t i = 0; i < longs; i++) sor2_w32(at + 4u * i, 0u);
}

static bool in_game(uint32_t self) { return (int16_t)sor2_r16(self + OBJ_LIVES) >= 0; }

/* Each player in the game: its lives and panel ($001CC4), and its score
 * redrawn ($001B3C with +$99 set). */
static void draw_players(void) {
    for (uint32_t p = PLAYER1; p <= PLAYER2; p += 0x100u) {
        if (!in_game(p)) continue;
        sor2_draw_lives(p);
        sor2_w8(p + OBJ_SCORE_DIRTY, 0xFFu);
        sor2_draw_score(p);
    }
}

/* One count of the tally: drawn at `cmd` each frame and stepped down
 * ($008ED6) until done, then added to each player in the game
 * ($001BB8, its three bytes ending at `points`) and the scores redrawn. */
static void tally(uint32_t count, uint32_t cmd, uint32_t points) {
    do {
        sor2_draw_bcd6_at(count, cmd);
        sor2_wait_frames(0u);
    } while (sor2_tally_step(count + 3u));
    for (uint32_t p = PLAYER1; p <= PLAYER2; p += 0x100u) {
        if (!in_game(p)) continue;
        sor2_add_score(p, points);
        sor2_w8(p + OBJ_SCORE_DIRTY, 0xFFu);
        sor2_draw_score(p);
    }
}

/* A long of a table of longs at `table`, by the word at `index` & $E
 * (twice that, in bytes). */
static uint32_t by_index(uint32_t table, uint32_t index) {
    const uint16_t i = (uint16_t)((sor2_r16(index) & 0x0Eu) * 2u);
    return sor2_be32(sor2_data(table + i, 4u));
}

/* The camera eased home over 30 frames: each frame X and Y (16.16 longs)
 * lose an eighth (an arithmetic shift of the negated long), then their
 * high words cleared. */
static void ease_camera(void) {
    sor2_w16(FADE_WAIT, 0x1Eu);
    do {
        sor2_wait_frames(0u);
        uint32_t d = (uint32_t)((int32_t)(0u - sor2_r32(CAMERA_X)) >> 3);
        sor2_w32(CAMERA_X, sor2_r32(CAMERA_X) + d);
        d = (uint32_t)((int32_t)(0u - sor2_r32(CAMERA_Y)) >> 3);
        sor2_w32(CAMERA_Y, sor2_r32(CAMERA_Y) + d);
        sor2_w16(FADE_WAIT, (uint16_t)(sor2_r16(FADE_WAIT) - 1u));
    } while (sor2_r16(FADE_WAIT) != 0u);
    sor2_w16(CAMERA_X, 0u);
    sor2_w16(CAMERA_Y, 0u);
}

/*
 * @routine $00897E
 *
 * The stage clear. Each player in the game (+$82 not below 0) at the
 * area's end ($0083E8, its C unread); $FFF100-$FFF6FF cleared and
 * $FFFA1F; the sound request $010B; $FFFC3F set, the title letters'
 * record $902E at $FFFCA0 and their flight ($008D9A); 30 frames. Then
 * the tile base $A760, the HUD map $A5BE (4 x 4 at $50A40003), the
 * timer, each player's lives, panel and score, and the screen faded out
 * ($008812, with the D6.W = $FFFF, D7.W = 3 and A6 = $A5DE that the map
 * leaves). The players' flags +$1E, +$32, +$49 cleared, a frame,
 * $FFF100-$FFF9FF cleared, the scroll state reset ($FFFC4E, $FFFC64,
 * $FFFC1E, $FFFC26 = 0, X $FF00, Y $0100); each frame the 13 effect
 * slots at $FFFA60 count +6 down until the last reaches $40. Planes A and
 * B cleared, the three lines of text, the bonuses: by stage ($008AEA),
 * the timer's seconds times 100 (BCD) and by level $FFFC6A ($008B5A),
 * each drawn; the camera eased home; each count tallied down and added
 * to the scores. 180 frames, the effects cleared, the HUD colours faded
 * out ($001884), the players' bit 4 of +$1E cleared and health $68, the
 * tile base $8760 and the HUD drawn again from $A59E.
 *
 * It returns the D2 it leaves, whose upper word the next stage's first
 * set-up reads ($00910C, $009BD4): the letters leave $01080108
 * ($008D9A's ADDI.L loop at $008E9A); the frame waits after them may set
 * it while a player still holds an object (the linked placement
 * $01101A); once the players' +$32 are cleared, after the fade, no large
 * object is linked ($FFF100-$FFF6FF were cleared first), so the later
 * waits leave its upper word, and nothing else here writes it ($0030C0
 * and $001BB8 restore D2). The dispatcher reads no other register it
 * leaves.
 */
uint32_t sor2_stage_clear(void) {
    if (in_game(PLAYER1)) (void)sor2_end_life(PLAYER1);
    if (in_game(PLAYER2)) (void)sor2_end_life(PLAYER2);
    clear_longs(OBJECTS, 0x180u);
    sor2_w8(SLOT_LINK, 0u);
    sor2_sound_request(SOUND_CLEAR);
    sor2_w8(FADING, 0xFFu);
    sor2_w32(LETTERS, TITLE_LETTERS);
    uint32_t d2 = sor2_title_letters_in();
    d2 = sor2_wait_frames_left(0x1Du, (sor2_left_t){0u, 0u, 0u, 0u, d2, 0u}).d2;

    sor2_w16(FONT_BASE, 0xA760u);
    const uint32_t a6 = sor2_draw_tile_map(HUD_MAP_DARK, HUD_MAP_CMD, 3u, 3u);
    sor2_draw_timer();
    draw_players();
    d2 = sor2_screen_fade_out(0xFFFFu, 3u, a6, d2);
    for (uint32_t p = PLAYER1; p <= PLAYER2; p += 0x100u) {
        sor2_w8(p + 0x1Eu, 0u);
        sor2_w8(p + 0x32u, 0u);
        sor2_w8(p + 0x49u, 0u);
    }
    sor2_wait_frames(0u);
    clear_longs(OBJECTS, 0x240u);
    sor2_w16(FC4E, 0u);
    sor2_w16(FC64, 0u);
    sor2_w16(FC1E, 0u);
    sor2_w16(FC26, 0u);
    sor2_w16(CAMERA_X, 0xFF00u);
    sor2_w16(CAMERA_Y, 0x0100u);
    do {
        sor2_wait_frames(0u);
        for (uint32_t i = 0; i < EFFECT_COUNT; i++) {
            const uint32_t at = EFFECTS + EFFECT_SIZE * i + 6u;
            sor2_w16(at, (uint16_t)(sor2_r16(at) - 1u));
        }
    } while (sor2_r16(EFFECTS + EFFECT_SIZE * (EFFECT_COUNT - 1u) + 6u) != 0x40u);

    sor2_w8(FC40, 0u);
    sor2_w8(FC41, 0u);
    sor2_clear_plane_a();
    sor2_clear_plane_b();
    if (g_sor2_jpeu) sor2_wait_frames(0u); /* JP/EU $008AD4 */
    sor2_draw_text_at(TEXT_STAGE);
    sor2_draw_text_at(TEXT_TIME);
    sor2_draw_text_at(TEXT_LEVEL);
    sor2_w32(BONUS, by_index(STAGE_BONUS, STAGE));
    sor2_w32(BONUS + 4u, 0u);
    const uint8_t t = sor2_r8(STAGE_TIMER);
    const uint16_t seconds = (uint16_t)((t >> 4) * 10u + (t & 0x0Fu));
    for (uint16_t s = 0; s < seconds; s++) {
        unsigned x = 0u;
        for (unsigned i = 0; i < 3u; i++) {
            const uint32_t at = BONUS + 6u - i;
            sor2_w8(at, sor2_bcd_add(sor2_r8(at), *sor2_data(STEP_BCD + 2u - i, 1u), &x));
        }
    }
    sor2_w32(BONUS + 8u, by_index(LEVEL_BONUS, LEVEL));
    sor2_draw_bcd6_at(BONUS, CMD_STAGE);
    sor2_draw_bcd6_at(BONUS + 4u, CMD_TIME);
    sor2_draw_bcd6_at(BONUS + 8u, CMD_LEVEL);
    ease_camera();
    for (uint32_t i = 0; i < 12u; i += 4u) sor2_w32(TALLY + i, sor2_r32(BONUS + i));
    tally(TALLY, CMD_STAGE, BONUS + 3u);
    tally(TALLY + 4u, CMD_TIME, BONUS + 7u);
    tally(TALLY + 8u, CMD_LEVEL, BONUS + 11u);

    sor2_wait_frames(0xB3u);
    clear_longs(EFFECTS, 0x68u);
    sor2_w8(FCFD, 0u);
    sor2_fade_out(HUD_COLOURS, 0x20u, 0x0Fu, 4u);
    sor2_w8(PLAYER1 + 0x1Eu, (uint8_t)(sor2_r8(PLAYER1 + 0x1Eu) & ~0x10u));
    sor2_w8(PLAYER2 + 0x1Eu, (uint8_t)(sor2_r8(PLAYER2 + 0x1Eu) & ~0x10u));
    sor2_w16(PLAYER1 + 0x80u, 0x68u);
    sor2_w16(PLAYER1 + 0xA8u, 0u);
    sor2_w16(PLAYER2 + 0x80u, 0x68u);
    sor2_w16(PLAYER2 + 0xA8u, 0u);
    sor2_w16(FONT_BASE, 0x8760u);
    (void)sor2_draw_tile_map(HUD_MAP, HUD_MAP_CMD, 3u, 3u);
    sor2_draw_timer();
    draw_players();
    return d2;
}
