#ifndef SAT_PAD_H
#define SAT_PAD_H

/*
 * Two-port Saturn pad input (master plan §6.2): 6-button QoL, Classic and
 * custom profiles, the L+R+Start soft return, and a build-time scripted-pad
 * hook for unattended Mednafen gates (§5.2 two-player input script).
 */

#include <stdbool.h>
#include <stdint.h>

/* Raw Saturn digital buttons, active high (Yaul's PERIPHERAL_DIGITAL_* bits). */
#define SAT_BTN_L     0x0008u
#define SAT_BTN_Z     0x0010u
#define SAT_BTN_Y     0x0020u
#define SAT_BTN_X     0x0040u
#define SAT_BTN_R     0x0080u
#define SAT_BTN_B     0x0100u
#define SAT_BTN_C     0x0200u
#define SAT_BTN_A     0x0400u
#define SAT_BTN_START 0x0800u
#define SAT_BTN_UP    0x1000u
#define SAT_BTN_DOWN  0x2000u
#define SAT_BTN_LEFT  0x4000u
#define SAT_BTN_RIGHT 0x8000u

/* Game actions (Mega Drive pad), the output of a profile. */
#define SAT_ACT_UP    0x0001u
#define SAT_ACT_DOWN  0x0002u
#define SAT_ACT_LEFT  0x0004u
#define SAT_ACT_RIGHT 0x0008u
#define SAT_ACT_A     0x0010u
#define SAT_ACT_B     0x0020u
#define SAT_ACT_C     0x0040u
#define SAT_ACT_X     0x0080u
#define SAT_ACT_Y     0x0100u
#define SAT_ACT_Z     0x0200u
#define SAT_ACT_START 0x0400u
#define SAT_ACT_MODE  0x0800u

/* boot_handoff_t.pad_profile values. */
#define SAT_PAD_PROFILE_QOL     0u /* 6-button QoL: X is a back attack (B + C) */
#define SAT_PAD_PROFILE_CLASSIC 1u /* 1:1, L and R are Mode */
#define SAT_PAD_PROFILE_CUSTOM  2u /* btn_map */

/* btn_map[port][i] for Saturn A, B, C, X, Y, Z, L, R (in that order). */
#define SAT_MAP_A    0u
#define SAT_MAP_B    1u
#define SAT_MAP_C    2u
#define SAT_MAP_X    3u
#define SAT_MAP_Y    4u
#define SAT_MAP_Z    5u
#define SAT_MAP_MODE 6u
#define SAT_MAP_BACK 7u /* B + C */
#define SAT_MAP_NONE 0xFFu

#define SAT_PAD_SOFT_RETURN_POLLS 30u /* L + R + Start held 0.5 s (§6.2) */

/* One line of a compiled input script: `ticks` polls with these raw buttons. */
typedef struct {
    uint16_t ticks;
    uint16_t raw[2];
} sat_pad_script_line_t;

typedef struct {
    uint32_t line;  /* current line */
    uint32_t used;  /* polls already spent on it */
    uint32_t tick;  /* polls consumed in all */
} sat_pad_script_cursor_t;

typedef struct {
    uint16_t raw[2];     /* this poll, after the script hook */
    uint16_t pressed[2]; /* raw buttons that went down this poll */
    uint16_t actions[2]; /* mapped through each port's profile */
    uint16_t hold;       /* polls L + R + Start has been held on either port */
    bool soft_return;    /* the hold reached SAT_PAD_SOFT_RETURN_POLLS this poll */
    bool scripted;       /* the raw state came from the script */
} sat_pad_state_t;

/* Pure logic (host-tested). */
uint16_t sat_pad_map(uint16_t raw, uint8_t profile, const uint8_t btn_map[8]);
bool sat_pad_script_step(const sat_pad_script_line_t *lines, uint32_t count,
    sat_pad_script_cursor_t *cursor, uint16_t raw[2]);
void sat_pad_update(sat_pad_state_t *state, const uint16_t raw[2], bool scripted,
    const uint8_t profile[2], const uint8_t btn_map[2][8]);

/*
 * Saturn side: read both ports from SMPC (Yaul's INTBACK results), or the
 * compiled-in script while it lasts, and update `state`. The script cursor
 * is the caller's, so it can live in Low WRAM across executables; NULL
 * disables the script.
 */
void sat_pad_poll(sat_pad_state_t *state, sat_pad_script_cursor_t *cursor,
    const uint8_t profile[2], const uint8_t btn_map[2][8]);
bool sat_pad_script_present(void);

#endif
