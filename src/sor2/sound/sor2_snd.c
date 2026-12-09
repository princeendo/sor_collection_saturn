/*
 * SoR2's sound driver entries (sor2_snd.h). M2.3-audio step 2 fills them
 * from tools/host_ref/sor2_lifted_seed/sor2/sor2_snd*.c and the listing.
 */
#include "sor2_snd.h"

#include "sor2_game.h"

static sor2_snd_io_t s_io;

void sor2_snd_set_io(const sor2_snd_io_t *io) { s_io = *io; }

/* shortcut: empty until step 2 lifts them; the host A/B fails on any enabled entry. */
void sor2_snd_frame(void) {}
void sor2_snd_effects(void) {}
void sor2_snd_request(uint16_t request) { (void)request; }
void sor2_snd_reset(void) {}
