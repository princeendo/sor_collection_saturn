/*
 * The pads' buttons after the VBlank handler has read them (M2.2b): the
 * demo's recorded buttons, and each player's buffered A press, double tap
 * to run and held B. Work RAM only: the controller reads themselves
 * ($0019AE, $0019CC) stay outside lifted code.
 *
 * A pad is two bytes: the buttons held, then those newly pressed (bit 7
 * Start, 6 A, 5 C, 4 B, 3 right, 2 left, 1 down, 0 up).
 */
#include "sor2_game.h"

enum {
    PAD1 = 0xFFFFFC08u,      /* pad 1 (held, pressed); pad 2 at $FC0A */
    PAD2 = 0xFFFFFC0Au,
    GAME_PAD1 = 0xFFFFFC6Eu, /* the copies the players read; pad 2 at $FC70 */
    GAME_PAD2 = 0xFFFFFC70u,
    PAD_TIMERS = 0xFFFFFC60u, /* bytes: A-press timers at $FC60/$FC61, B-release at $FC62/$FC63 */
    PADS_FROZEN = 0xFFFFFC3Fu, /* nonzero: no player processing */
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    OBJ_FLAGS = 0x48u,       /* bit 4: running */
    OBJ_RUN_DIR = 0x52u,     /* byte: the buttons that started the run or released B */
    OBJ_B_HELD = 0x58u,      /* byte: frames B held, up to $3C */
    OBJ_B_RELEASED = 0x59u,  /* byte: $FF, B released after a full hold */
    OBJ_TAP_TIMER = 0xAEu,   /* word: frames left for a second left/right tap */
    BUTTON_A = 0x40u,
    BUTTON_B = 0x10u,
    BUTTONS_LR = 0x0Cu,
    BUTTONS_AC = 0x60u,
    RUNNING = 0x10u,
    HOLD_FULL = 0x3Cu,
    A_BUFFER = 0x14u,
    TAP_WINDOW = 0x10u,
    DEMO_PLAYING = 0xFFFFFD10u, /* byte: nonzero, a demo feeds the pads */
    DEMO_STATE1 = 0xFFFFFD20u,  /* buttons, frames left, word offset; pad 2 at $FD24 */
    DEMO_STATE2 = 0xFFFFFD24u,
    DEMO_INDEX = 0xFFFFFD28u,   /* word: the demo's offset in the stream tables */
    DEMO_STREAMS1 = 0x0011E6u,  /* longs: each demo's pad 1 stream (0: none) */
    DEMO_STREAMS2 = 0x001206u,
    DEMO_END = 0xFFu,
    GAME_MODE = 0xFFFFFC00u,
    MODE_DEMO_OVER = 0x0028u,
};

/*
 * @routine $000800
 *
 * One player's buttons for the frame (fallen into from $0007C8 for player
 * 2): `timers` (A0) is the A-press timer, whose B-release timer is at
 * `timers` + 2; `pressed` the pad's newly pressed byte (D0.B); `pad` (A1)
 * the player's copy of the pad; `player` (A2) its object. A press of A
 * keeps A held and pressed in the copy for $14 frames. A left or right
 * press within $10 frames of the last sets the running flag (+$48 bit 4)
 * and its direction (+$52). B held counts +$58 up to $3C; B let go after
 * a full count sets +$59 and copies the pad to +$52. The original leaves
 * A0 one past `timers` (TST.B (A0)+), which $0007C8 uses for player 2;
 * its callers read nothing else.
 */
void sor2_pad_player(uint32_t timers, uint8_t pressed, uint32_t pad, uint32_t player) {
    uint8_t t = (uint8_t)(sor2_r8(timers) - 1u);
    if ((t & 0x80u) != 0u) t = 0u;
    if ((pressed & BUTTON_A) != 0u) t = A_BUFFER;
    sor2_w8(timers, t);
    if (t != 0u) {
        sor2_w8(pad, (uint8_t)(sor2_r8(pad) | BUTTON_A));
        sor2_w8(pad + 1u, (uint8_t)(sor2_r8(pad + 1u) | BUTTON_A));
    } else {
        sor2_w8(pad + 1u, (uint8_t)(sor2_r8(pad + 1u) & ~BUTTON_A));
    }

    const uint16_t tap = sor2_r16(player + OBJ_TAP_TIMER);
    if ((int16_t)tap <= 0) {
        sor2_w8(player + OBJ_FLAGS, (uint8_t)(sor2_r8(player + OBJ_FLAGS) & ~RUNNING));
    } else {
        sor2_w16(player + OBJ_TAP_TIMER, (uint16_t)(tap - 1u));
    }
    if ((pressed & BUTTONS_LR) != 0u) {
        if (sor2_r16(player + OBJ_TAP_TIMER) != 0u) {
            sor2_w8(player + OBJ_FLAGS, (uint8_t)(sor2_r8(player + OBJ_FLAGS) | RUNNING));
            sor2_w8(player + OBJ_RUN_DIR, pressed);
        }
        sor2_w16(player + OBJ_TAP_TIMER, TAP_WINDOW);
    }

    const uint32_t release = timers + 2u;
    if ((sor2_r8(pad) & BUTTON_B) == 0u) {
        if (sor2_r8(player + OBJ_B_HELD) >= HOLD_FULL) {
            sor2_w8(player + OBJ_B_RELEASED, 0xFFu);
            sor2_w8(player + OBJ_B_HELD, 0u);
            sor2_w8(release, A_BUFFER);
            sor2_w8(player + OBJ_RUN_DIR, sor2_r8(pad));
            return;
        }
        const uint8_t r = (uint8_t)(sor2_r8(release) - 1u);
        sor2_w8(release, r);
        if ((r & 0x80u) != 0u) sor2_w8(player + OBJ_B_RELEASED, 0u);
        sor2_w8(player + OBJ_B_HELD, 0u);
        return;
    }
    if ((sor2_r8(pad + 1u) & BUTTONS_AC) != 0u) {
        sor2_w8(player + OBJ_B_HELD, 0u);
        return;
    }
    const uint8_t held = sor2_r8(player + OBJ_B_HELD);
    if (held < HOLD_FULL) sor2_w8(player + OBJ_B_HELD, (uint8_t)(held + 1u));
    sor2_w8(player + OBJ_B_RELEASED, 0u);
}

/*
 * @routine $0008C2
 *
 * One pad's frame of a demo: `pad` (A1), its playback state `state` (A2:
 * buttons, frames left, word offset into the stream) and its stream table
 * `streams` (A3). Start (bit 7) stays the pad's own. Its caller $00089E
 * (the BSR at $0008B2, then the fall into it for pad 2) reads no register
 * it leaves.
 */
void sor2_demo_pad_feed(uint32_t pad, uint32_t state, uint32_t streams) {
    const uint32_t entry = streams + (uint32_t)(int32_t)(int16_t)sor2_r16(DEMO_INDEX);
    const uint32_t stream = sor2_be32(sor2_data(entry, 4u));
    if (stream == 0u) {
        sor2_w8(pad, (uint8_t)(sor2_r8(pad) & 0x80u));
        return;
    }
    const uint8_t left = (uint8_t)(sor2_r8(state + 1u) - 1u);
    sor2_w8(state + 1u, left);
    if (left != 0u) {
        sor2_w8(pad, (uint8_t)((sor2_r8(pad) & 0x80u) | sor2_r8(state)));
        sor2_w8(pad + 1u, (uint8_t)(sor2_r8(pad + 1u) & 0x80u));
        return;
    }
    const uint16_t offset = sor2_r16(state + 2u);
    const uint32_t at = stream + (uint32_t)(int32_t)(int16_t)offset;
    const uint8_t before = sor2_r8(state);
    const uint8_t buttons = (uint8_t)((sor2_r8(pad) & 0x80u) | *sor2_data(at, 1u));
    sor2_w8(state, buttons);
    sor2_w8(pad, buttons);
    if (buttons == DEMO_END) {
        sor2_w16(GAME_MODE, MODE_DEMO_OVER);
        sor2_w8(DEMO_PLAYING, 0u);
        return;
    }
    sor2_w8(state + 1u, *sor2_data(at + 1u, 1u));
    sor2_w8(pad + 1u, (uint8_t)((before ^ buttons) & buttons));
    sor2_w16(state + 2u, (uint16_t)(offset + 2u));
}

/*
 * @routine $00089E
 *
 * While a demo plays ($FFFD10 set), feed both pads from its recorded
 * streams: for each pad, the stream $0011E6 (pad 1) or $001206 (pad 2)
 * names at the demo's offset $FFFD28; a pad with no stream keeps only
 * Start. Each stream is (buttons, frames) byte pairs ending in $FF, which
 * sets the game mode $FFFC00 to $28 and clears $FFFD10 (pad 2 is still
 * fed that frame). Its caller $0007C8 reads no register it leaves.
 */
void sor2_demo_input(void) {
    if (sor2_r8(DEMO_PLAYING) == 0u) return;
    sor2_demo_pad_feed(PAD1, DEMO_STATE1, DEMO_STREAMS1);
    sor2_demo_pad_feed(PAD2, DEMO_STATE2, DEMO_STREAMS2);
}

/*
 * @routine $0007C8
 *
 * The pads for the frame, after the VBlank handler has read them: the
 * demo's buttons ($00089E), the copies at $FFFC6E and $FFFC70 the players
 * read, and unless $FFFC3F is set each player's buffered presses
 * ($000800, the second time fallen into). Its callers ($00093E, $023564)
 * read no register it leaves.
 */
void sor2_pad_frame(void) {
    sor2_demo_input();
    sor2_w16(GAME_PAD1, sor2_r16(PAD1));
    sor2_w16(GAME_PAD2, sor2_r16(PAD2));
    if (sor2_r8(PADS_FROZEN) != 0u) return;
    sor2_pad_player(PAD_TIMERS, sor2_r8(PAD1 + 1u), GAME_PAD1, PLAYER1);
    sor2_pad_player(PAD_TIMERS + 1u, sor2_r8(PAD2 + 1u), GAME_PAD2, PLAYER2);
}
