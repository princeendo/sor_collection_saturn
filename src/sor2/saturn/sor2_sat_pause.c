/*
 * The collection's pause menu over SoR2's own pause (M2.3-user step 4):
 * Resume, each port's pad profile (QoL/Classic), in SoR1 the audio mode, and
 * Return to the shelf; under them, once the disc or the music had a fault, a line that says which.
 * SoR2 pauses itself ($FFFC3F set by a player's Start, $00B4CC) and
 * unpauses on a Start press ($007802); the menu holds the pads at zero
 * while it is up and resumes by feeding that Start. The game's code is
 * unchanged.
 */
#include "sat_audio.h"
#include "sat_pad.h"
#include "sor2_game.h"
#include "sor2_sat.h"

enum {
    PAUSED = 0xFFFFFC3Fu,     /* byte: also set by fades and the game over */
    SCRIPT = 0xFFFFFA40u,     /* the stage script's object: its limit +$0A, its mode +$0E */
    MODE_FLAGS = 0xFFFFFC02u, /* word: & $7C indexes the table at $00118C */
    MODE_TABLE = 0x00118Cu,
    STAGE_FRAME = 0x00762Cu,
#ifdef SOR1_SLICE
    ROWS = 5u,
    AUDIO = 3u,
#else
    ROWS = 4u,
#endif
    PICK = SAT_ACT_A | SAT_ACT_B | SAT_ACT_C,
};

#ifndef SOR1_SLICE /* SoR1 has the rest over its own flag (sor1_sat_user.c) */
/* The byte alone does not tell: a Start in the time over ($007986) sets it up to 121 frames early. Of
 * the stage's frames only the paused one ($007802) gives the script's object this limit and mode. */
bool sor2_pause_flag(void) {
    const uint32_t h = sor2_be32(sor2_data(MODE_TABLE + (sor2_r16(MODE_FLAGS) & 0x7Cu), 4u));
    return h == STAGE_FRAME && sor2_r8(PAUSED) != 0u && sor2_r16(SCRIPT + 0x0Au) == 0x0780u && sor2_r16(SCRIPT + 0x0Eu) == 0u;
}
#endif

void sor2_pause_after(sor2_pause_t *p, bool flag_before, bool flag) {
    if (!flag) p->up = false;
    else if (!flag_before) p->up = true;
}

static uint8_t other_profile(uint8_t profile) {
    return profile == SAT_PAD_PROFILE_QOL ? SAT_PAD_PROFILE_CLASSIC : SAT_PAD_PROFILE_QOL;
}

int sor2_pause_input(sor2_pause_t *p, uint16_t actions[2], uint8_t profile[2]) {
    if (!p->up) {
        /* Buttons held through a resume are not presses for the game. */
        p->mask &= (uint16_t)(actions[0] | actions[1]);
        actions[0] &= (uint16_t)~p->mask;
        actions[1] &= (uint16_t)~p->mask;
        p->open = false;
        return SOR2_PAUSE_PLAY;
    }
    const uint16_t e = (uint16_t)((actions[0] & ~p->prev[0]) | (actions[1] & ~p->prev[1]));
    p->prev[0] = actions[0];
    p->prev[1] = actions[1];
    const uint16_t held = (uint16_t)(actions[0] | actions[1]);
    actions[0] = actions[1] = 0u;
    if (!p->open) { /* the Start that paused is still down: not a press */
        p->open = true;
        p->row = 0u;
        return SOR2_PAUSE_HOLD;
    }
    if ((e & SAT_ACT_UP) != 0u) p->row = (uint8_t)((p->row + ROWS - 1u) % ROWS);
    if ((e & SAT_ACT_DOWN) != 0u) p->row = (uint8_t)((p->row + 1u) % ROWS);
    int r = SOR2_PAUSE_HOLD;
    if ((e & SAT_ACT_START) != 0u || ((e & PICK) != 0u && p->row == 0u)) {
        r = SOR2_PAUSE_RESUME;
    } else if ((e & PICK) != 0u && p->row == ROWS - 1u) {
        r = SOR2_PAUSE_RETURN;
#ifdef SOR1_SLICE
    } else if ((e & (PICK | SAT_ACT_LEFT | SAT_ACT_RIGHT)) != 0u && p->row == AUDIO) {
        r = SOR2_PAUSE_AUDIO;
#endif
    } else if ((e & (PICK | SAT_ACT_LEFT | SAT_ACT_RIGHT)) != 0u && p->row != 0u && p->row != ROWS - 1u) {
        profile[p->row - 1u] = other_profile(profile[p->row - 1u]);
    }
    if (r == SOR2_PAUSE_RESUME) {
        actions[0] = SAT_ACT_START; /* the game's own unpause, as a plain Start */
        p->mask = held;
        p->up = p->open = false;
    }
    return r;
}

unsigned sor2_pause_lines(const sor2_pause_t *p, const uint8_t profile[2], const char *lines[]) {
    static const char *const k_pad[2][3] = {
        { "1P PAD  QOL", "1P PAD  CLASSIC", "1P PAD  CUSTOM" },
        { "2P PAD  QOL", "2P PAD  CLASSIC", "2P PAD  CUSTOM" },
    };
    if (!p->open) return 0u;
    lines[0] = "RESUME";
    lines[1] = k_pad[0][profile[0] < 3u ? profile[0] : 0u];
    lines[2] = k_pad[1][profile[1] < 3u ? profile[1] : 0u];
#ifdef SOR1_SLICE
    lines[AUDIO] = sat_audio_mode() == SAT_AUDIO_STREAMED ? "AUDIO  STREAMED" : "AUDIO  SYNTH";
#endif
    lines[ROWS - 1u] = "RETURN TO SHELF";
    lines[ROWS] = sat_audio_fault_line(); /* never the chosen row */
    return lines[ROWS] != NULL ? ROWS + 1u : ROWS;
}
