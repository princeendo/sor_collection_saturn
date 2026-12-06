/*
 * $006264 sor2_best_players_screen: a main-loop mode handler with no
 * inputs; its caller reads no register it leaves. Replays run through the
 * frame waits to the return: work RAM, the port writes and the device
 * reads, in order, and the number of waits are compared. The route
 * captures it after the ending too.
 *
 * Sweeps: the set-up ($FFFC02 bit 7 clear, with $FFFBFF, the last byte it
 * clears, set); either player's A (with the K.O. counts shown or not), C
 * held, start; the countdown at 1; and with A, the first row's score 0,
 * round 8 and a negative round byte, name bytes 0 and 6 (SKATE or SAMMY),
 * level bytes 2 and $0A (the last), and K.O. counts 0, 999, $8000 and
 * $8001. Name and level bytes beyond the game's (kind 0-6, level 0-$0A)
 * would read cartridge bytes outside CORE_US.PAK.
 *
 * @every 1
 * @nohold-every 8
 * @device-reads
 * @through-waits
 * @sweep FFFC22 0 0 --set8 FFFC02 28 --set8 FFFBFF 01
 * @sweep FFFC22 0 0 --set8 FFFC09 40
 * @sweep FFFC22 0 0 --set8 FFFC0B 40 --set8 FFFCA0 FF
 * @sweep FFFC22 0 0 --set8 FFFC08 10
 * @sweep FFFC22 0 0 --set8 FFFC0A 10 --set8 FFFC09 80
 * @sweep FFFC22 0 0 --set8 FFFC09 80
 * @sweep FFFC22 0 0 --set8 FFFC0B 80
 * @sweep FFFC04 0 0 --set8 FFFC04 00 --set8 FFFC05 01
 * @sweep FFFC22 0 0 --set8 FFFC09 40 --set8 FFFCA0 FF --set8 FFFD30 00 --set8 FFFD31 00 --set8 FFFD32 00 --set8 FFFD33 10 --set8 FFFD34 06 --set8 FFFD38 0A
 * @sweep FFFC22 0 0 --set8 FFFC09 40 --set8 FFFCA0 FF --set8 FFFD33 F0 --set8 FFFD34 00 --set8 FFFD38 02
 * @sweep FFFC22 0 0 --set8 FFFC09 40 --set8 FFFCA0 00 --set8 FFFD3A 80 --set8 FFFD3B 00 --set8 FFFD4A 80 --set8 FFFD4B 01 --set8 FFFD5A 00 --set8 FFFD5B 00 --set8 FFFD6A 03 --set8 FFFD6B E7
 * @mutant s/if ((flags \& MODE_SET_UP) == 0u) {/if ((flags \& MODE_SET_UP) != 0u) {/
 * @mutant s/COUNTDOWN_FRAMES = 0x0278u/COUNTDOWN_FRAMES = 0x0279u/
 * @mutant s/if ((pressed \& 0x40u) != 0u) {/if ((pressed \& 0x20u) != 0u) {/
 * @mutant s/if ((held \& 0x10u) != 0u) return;/if ((held \& 0x20u) != 0u) return;/
 * @mutant s/MODE_MENU = 0x0004u/MODE_MENU = 0x0008u/
 * @mutant s/if (sor2_r16(COUNTDOWN) == 0u) sor2_w16(SCREEN_MODE, MODE_TITLE);/if (sor2_r16(COUNTDOWN) == 1u) sor2_w16(SCREEN_MODE, MODE_TITLE);/
 * @mutant s/put_char(round == 0x39u ? 0x3Au : round);/put_char(round);/
 * @mutant s/(int8_t)sor2_r8(r + 3u) >> 1/(uint8_t)sor2_r8(r + 3u) >> 1/
 * @mutant s/(uint8_t)(sor2_r8(r + 8u) << 3)/(uint8_t)(sor2_r8(r + 8u) << 2)/
 * @mutant s/(uint8_t)(sor2_r8(r + 4u) << 2)/(uint8_t)(sor2_r8(r + 4u) << 3)/
 * @mutant s/uint32_t n = (int16_t)(uint16_t)(count - 1u) < 0 ? 0u : count;/uint32_t n = count;/
 * @mutant s/export ? NAMES_EXPORT : NAMES_JAPAN/export ? NAMES_JAPAN : NAMES_EXPORT/
 * @mutant s/i < 0x340u/i < 0x33Fu/
 * @mutant s/sor2_w8(SHOW_KOS, 0u);/sor2_w8(SHOW_KOS, 1u);/
 * @mutant s/sor2_sound_request(SOUND_SCREEN);/sor2_sound_request(SOUND_DONE);/
 * @mutant s/sor2_fade_in(COLOURS, 0u, 0x3Fu, 4u);/sor2_fade_in(COLOURS, 0u, 0x3Fu, 3u);/
 * @mutant s/sor2_w8(KO_BCD + 2u - i/sor2_w8(KO_BCD + 3u - i/
 * @mutant s/rank = text_record(rank);/(void)text_record(rank);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_best_players_screen();
    return true;
}

SOR2_PARITY_ENTRY(0x006264u, call, "sor2_best_players_screen", 0u)
