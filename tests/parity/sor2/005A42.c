/*
 * $005A42 sor2_title_screen: no inputs (a main-loop mode handler); its
 * caller reads no register it leaves. Work RAM and the port writes are
 * compared up to the first frame wait: the first call turns the display
 * off and waits before its set-up, a later call waits first, so the
 * set-up and a frame's work after those waits are not replayed here.
 * Checked once out of the suite, with captures at the points after the
 * waits: a frame's work ($005A56, 179 captures, the press of start
 * among them) passes; the set-up ($005BE8) passes up to its fade in's
 * first wait with an overseas version byte. With a Japanese one it
 * unpacks $036EB4, which CORE_US.PAK does not hold.
 * Since D-118, run through the waits (the through-waits and through-dma
 * tags, 2026-12-08), 179 of the 180 replays pass; the one that fails is
 * the set-up (frame 901), which reads $036EB4 outside the packs, not a
 * sound request. So the replays stay up to the first wait until the
 * harness holds that data (M2.3-region).
 *
 * @from 900
 * @every 1
 * @mutant s/(uint8_t)(now | 0x80u)/(uint8_t)(now | 0x40u)/
 * @mutant s/if ((now \& 0x80u) == 0u) {/if ((now \& 0x80u) != 0u) {/
 * @mutant s/MODE2_DISPLAY = 0x40u,/MODE2_DISPLAY = 0x20u,/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_title_screen();
    return true;
}

SOR2_PARITY_ENTRY(0x005A42u, call, "sor2_title_screen", 0u)
