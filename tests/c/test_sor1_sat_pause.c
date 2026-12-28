/* SoR1's pause menu (sor2_sat_pause.c built with SOR1_SLICE): the audio row between the pads and
 * the way back, and what each row says and does (M3.3-audio). */
#define SOR1_SLICE
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../../src/sor2/saturn/sor2_sat_pause.c"

static sat_audio_mode_t s_mode;
sat_audio_mode_t sat_audio_mode(void) { return s_mode; }
static const char *s_fault;
const char *sat_audio_fault_line(void) { return s_fault; }

static sor2_pause_t s_p;
static uint8_t s_profile[2];
static int press(uint16_t button) {
    uint16_t none[2] = { 0u, 0u }, act[2] = { button, 0u };
    (void)sor2_pause_input(&s_p, none, s_profile);
    const int r = sor2_pause_input(&s_p, act, s_profile);
    assert(act[1] == 0u && act[0] == (r == SOR2_PAUSE_RESUME ? SAT_ACT_START : 0u));
    return r;
}

int main(void) {
    const char *lines[SOR2_PAUSE_ROWS];
    sor2_pause_after(&s_p, false, true, SOR2_PAD_START);
    assert(press(0u) == SOR2_PAUSE_HOLD && sor2_pause_lines(&s_p, s_profile, lines) == 5u);
    assert(strcmp(lines[3], "AUDIO  STREAMED") == 0 && strcmp(lines[4], "RETURN TO SHELF") == 0);
    s_mode = SAT_AUDIO_SYNTHESIZED;
    (void)sor2_pause_lines(&s_p, s_profile, lines);
    assert(strcmp(lines[3], "AUDIO  SYNTH") == 0);
    s_fault = "R1 S0"; /* a sixth line, which the cursor below never reaches */
    assert(sor2_pause_lines(&s_p, s_profile, lines) == 6u && lines[5] == s_fault);
    for (int i = 0; i < 3; i++) assert(press(SAT_ACT_DOWN) == SOR2_PAUSE_HOLD);
    assert(press(SAT_ACT_A) == SOR2_PAUSE_AUDIO && press(SAT_ACT_LEFT) == SOR2_PAUSE_AUDIO && press(SAT_ACT_RIGHT) == SOR2_PAUSE_AUDIO);
    assert(s_profile[0] == 0u && s_profile[1] == 0u); /* the pads' rows are above it */
    assert(press(SAT_ACT_UP) == SOR2_PAUSE_HOLD && press(SAT_ACT_A) == SOR2_PAUSE_HOLD && s_profile[1] != 0u);
    assert(press(SAT_ACT_DOWN) == SOR2_PAUSE_HOLD && press(SAT_ACT_DOWN) == SOR2_PAUSE_HOLD);
    assert(press(SAT_ACT_A) == SOR2_PAUSE_RETURN && press(SAT_ACT_DOWN) == SOR2_PAUSE_HOLD); /* round to the top */
    assert(press(SAT_ACT_A) == SOR2_PAUSE_RESUME);
    puts("sor1_sat_pause: ok");
    return 0;
}
