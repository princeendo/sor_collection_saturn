/*
 * Three area ends that move the players before the fade (M2.2c): slots of
 * the area flow $008188's tables at $0081B2 (sor2_area_flow). Each ends at
 * $008512 (the screen faded out and the objects cleared).
 *
 * The registers these handlers leave at $008512: $008812 keeps D6.W, D7.W
 * and A6 at $FFFC36, $FFFC38 and $FFFC32, and nothing reads them before
 * $001824 or $001884 writes them again (as for $00845C, sor2_flow_area.c;
 * the specs leave them out of the compare, @dead, D-121).
 * Their values are what the loops' last callees leave, which no lifted
 * callee returns; each handler passes the values the route has there
 * (its comment; a capture at $008512 on 2p-ab-brawl). The same capture
 * shows A6 = $FFEC86, not $FFEC80, where $008452 runs at stage/area
 * words $04/$06, $06/$14 ($00841A's), $0A/$02 and $0C/$04, which
 * $00845C's lift does not keep; as nothing reads it, no replay sees it.
 * The D3.B the loops pass on is the handler's `d3` each frame, as
 * $00845C's lift does; on the 68000 it is what the last frame's callees
 * left.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    BUTTONS1 = 0xFFFFFC6Eu,  /* word: player 1's buttons for the frame */
    BUTTONS2 = 0xFFFFFC70u,  /* word: player 2's */
    CAMERA_X = 0xFFFFFC1Eu,  /* long: the camera's X, 16.16 */
    GLIDE = 0xFFFFFC74u,     /* long: the camera's glide, 16.16 */
    SCRIPT = 0xFFFFFA40u,    /* the stage script's state */
    EFFECTS = 0xFFFFFA60u,   /* thirteen effect objects, $20 apart */
    EFFECT_COUNT = 13u,
    EFFECT_STEPS = 0xFFFFFCA0u, /* bytes: each effect's x and y step, used up */
    EFFECT_PULLS = 0x0086D0u,   /* bytes: what each step loses or gains a frame */
    WALK_DONE = 0xFFFFFCFCu,  /* byte */
    WALK_DONE2 = 0xFFFFFCFDu, /* byte */
    OBJ_SCREEN_X = 0x02u,     /* word */
    OBJ_SCREEN_Y = 0x06u,     /* word */
    OBJ_FLAGS_1E = 0x1Eu,
    PAD_LEFT = 0x0400u,
    PAD_RIGHT = 0x0800u,
};

/* $008512 (copied from $008510's tail, sor2_end_area.c): the screen faded
 * out ($008812, with the D6, D7 and A6 it gets), $FFF100-$FFFBFF cleared,
 * and the stage script's state at $FFFA40 set. */
static void fade_and_clear(uint16_t d6, uint16_t d7, uint32_t a6) {
    (void)sor2_screen_fade_out(d6, d7, a6, 0u);
    for (uint32_t i = 0; i < 0x2C0u; i++) sor2_w32(0xFFFFF100u + 4u * i, 0u);
    sor2_w16(SCRIPT + 0x0Au, 0x05A0u);
    sor2_w16(SCRIPT + 0x0Cu, 0x009Cu);
    sor2_w16(SCRIPT + 0x0Eu, 0u);
    sor2_w16(SCRIPT + 0x10u, 0xFFFFu);
    sor2_w16(SCRIPT + 0x02u, 0x0100u);
    sor2_w16(SCRIPT + 0x06u, 0x0050u);
    sor2_w8(SCRIPT + 0x1Eu, 0u);
}

/*
 * @routine $00841A
 *
 * An area's end where the camera glides on: while the glide $FFFC74 (a
 * long) is not negative, a frame ($001A18 with 0), both players' buttons
 * cleared, the players walk in freely ($008790, with `d3`), and the glide
 * added to the camera X $FFFC1E (a long); while the sum is not 0 the
 * glide loses $1000 a frame. Then the glide = $FFFFFFFF and $008452 (the
 * sound 1, then the walk off). Its caller, the area flow $008188 (its call
 * at $0081FA), reads no register it leaves.
 */
void sor2_area_end_glide(uint8_t d3) {
    while ((sor2_r32(GLIDE) & 0x80000000u) == 0u) {
        sor2_wait_frames(0u);
        sor2_w16(BUTTONS1, 0u);
        sor2_w16(BUTTONS2, 0u);
        sor2_walk_in_start(d3);
        const uint32_t x = sor2_r32(CAMERA_X) + sor2_r32(GLIDE);
        sor2_w32(CAMERA_X, x);
        if (x != 0u) sor2_w32(GLIDE, sor2_r32(GLIDE) - 0x1000u);
    }
    sor2_w32(GLIDE, 0xFFFFFFFFu);
    (void)sor2_area_walk_off_sound(d3, 0u);
}

/* A player's buttons toward `target` (its screen X +$02 & $FF0): none
 * there, else left ($0400) when +$02 is above it, right ($0800) when not. */
static uint16_t toward(uint32_t self, uint16_t target) {
    const uint16_t x = sor2_r16(self + OBJ_SCREEN_X);
    if ((x & 0x0FF0u) == target) return 0u;
    return x > target ? PAD_LEFT : PAD_RIGHT;
}

/*
 * @routine $008550
 *
 * An area's end where the players line up: their health topped up
 * ($0084C0); 121 frames ($001A18 with 0) of player 1 then player 2 moving
 * freely ($00B44E) toward screen X $0780 and $07C0, then the items
 * ($010AF0); bit 3 of +$1E cleared on the fourteen objects from $FFEF00
 * (the last, $FFFC00, is no object: its +$1E is the camera X's high byte);
 * then, until the camera X's high word $FFFC1E steps down to $FFF0, a
 * frame of both players on their own buttons ($FFFC6E, $FFFC70) and the
 * items; then $008512, with D6.W as the last frame leaves it (the
 * object pass's $FFFF, its low byte a jumping player's s, $00C0F2; $FF00
 * on 2p-ms-air at tick 58032), D7.W = player 2's buttons $FFFC70 (as its
 * state handler leaves them) and A6 =
 * $FFEC80 (the 2p-ab-brawl route's values there, stage word $06, area
 * $08). `d3` goes to $00B44E and $010AF0. Its caller,
 * the area flow $008188 (its call at $0081FA), reads no register it
 * leaves.
 */
void sor2_area_end_line_up(uint8_t d3) {
    (void)sor2_end_health();
    for (unsigned i = 0; i <= 0x78u; i++) {
        sor2_wait_frames(0u);
        sor2_player_tick_free(PLAYER1, PLAYER2, toward(PLAYER1, 0x0780u), d3);
        sor2_player_tick_free(PLAYER2, PLAYER1, toward(PLAYER2, 0x07C0u), d3);
        sor2_item_pass(d3);
    }
    for (uint32_t o = PLAYER1; o < PLAYER1 + 14u * 0x100u; o += 0x100u) {
        sor2_w8(o + OBJ_FLAGS_1E, (uint8_t)(sor2_r8(o + OBJ_FLAGS_1E) & ~0x08u));
    }
    uint16_t d6 = 0u, d7;
    do {
        d6 = sor2_wait_frames_left(0u, (sor2_left_t){0u, d6, 0u, 0u, 0u, 0u}).d6;
        d6 = sor2_player_tick_free_d6(PLAYER1, PLAYER2, sor2_r16(BUTTONS1), d3, d6, &d7);
        d6 = sor2_player_tick_free_d6(PLAYER2, PLAYER1, sor2_r16(BUTTONS2), d3, d6, &d7);
        sor2_item_pass(d3);
        sor2_w16(CAMERA_X, (uint16_t)(sor2_r16(CAMERA_X) - 1u));
    } while (sor2_r16(CAMERA_X) != 0xFFF0u);
    fade_and_clear(d6, d7, 0xFFFFEC80u);
}

/* $008662: the thirteen effect objects at $FFFA60 ($20 apart). Each
 * running one (+$00 not 0) takes the next two step bytes at $FFFCA0 (x,
 * y), the x step losing and the y step gaining the next two bytes of
 * $0086D0 (the steps' old values are used): +$02 += the x step / 4
 * (signed; the original shifts D0 twice), +$06 += the y step (signed),
 * and it stops (+$00 = 0) when +$06 reaches $0100. The step and pull
 * pointers move on only for running objects. */
static void effects_step(void) {
    uint32_t steps = EFFECT_STEPS;
    uint32_t pulls = EFFECT_PULLS;
    for (uint32_t o = EFFECTS; o < EFFECTS + EFFECT_COUNT * 0x20u; o += 0x20u) {
        if (sor2_r16(o) == 0u) continue;
        const uint8_t sx = sor2_r8(steps);
        sor2_w8(steps, (uint8_t)(sx - sor2_data(pulls, 1u)[0]));
        const uint8_t sy = sor2_r8(steps + 1u);
        sor2_w8(steps + 1u, (uint8_t)(sy + sor2_data(pulls + 1u, 1u)[0]));
        steps += 2u;
        pulls += 2u;
        const uint16_t dx = (uint16_t)((int16_t)(int8_t)sx >> 2);
        const uint16_t dy = (uint16_t)(int16_t)(int8_t)sy;
        sor2_w16(o + OBJ_SCREEN_X, (uint16_t)(sor2_r16(o + OBJ_SCREEN_X) + dx));
        sor2_w16(o + OBJ_SCREEN_Y, (uint16_t)(sor2_r16(o + OBJ_SCREEN_Y) + dy));
        if (sor2_r16(o + OBJ_SCREEN_Y) >= 0x0100u) sor2_w16(o, 0u);
    }
}

/*
 * @routine $008626
 *
 * An area's end where the players walk out to the right: their health
 * topped up ($0084C0), the effect objects $FFFA60-$FFFBFF cleared and
 * $FFFCFC cleared; then, until both players' X (+$20) reach $0280, a
 * frame ($001A18 with 0), each player's walk out ($0086EA, player 1 with
 * $FFFC6E, player 2 with $FFFC70), their frame walking in freely
 * ($0087A8, with `d3`) and the effects (effects_step); then the effect
 * objects cleared again, $FFFCFD cleared and $008512, with D6.W = $FFFF,
 * D7.W = $FFFF (the effects loop's DBF) and A6 = $FFEC80 (the 2p-ab-brawl
 * route's values there, stage word $02, area $08). Its caller, the
 * area flow $008188, reads no register it leaves.
 */
void sor2_area_end_walk_out(uint8_t d3) {
    (void)sor2_end_health();
    for (uint32_t i = 0; i < 0x68u; i++) sor2_w32(EFFECTS + 4u * i, 0u);
    sor2_w8(WALK_DONE, 0u);
    do {
        sor2_wait_frames(0u);
        sor2_stage_walk_out(BUTTONS1, PLAYER1);
        sor2_stage_walk_out(BUTTONS2, PLAYER2);
        sor2_walk_in_frame(d3);
        effects_step();
    } while (sor2_r16(PLAYER1 + 0x20u) < 0x0280u || sor2_r16(PLAYER2 + 0x20u) < 0x0280u);
    for (uint32_t i = 0; i < 0x68u; i++) sor2_w32(EFFECTS + 4u * i, 0u);
    sor2_w8(WALK_DONE2, 0u);
    fade_and_clear(0xFFFFu, 0xFFFFu, 0xFFFFEC80u);
}
