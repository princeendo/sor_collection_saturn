#ifndef SATURN_PORT_SOUND_H
#define SATURN_PORT_SOUND_H

#include "md_bus.h"

/*
 * Game sound on the SCSP (EXP-0030). saturn_sound_init prepares the SCSP for
 * src/audio/ym_scsp.c, starts the sound CPU's register sequencer
 * (EXP-0031) and connects the emulated
 * system's sound writes to it; call it after md_system_init. Call
 * saturn_sound_frame after every md_system_step_frame, shown or not: it
 * passes the frame's modelled DAC samples on and applies the frame's
 * register changes.
 */
void saturn_sound_init(md_system_t *sys);
void saturn_sound_frame(md_system_t *sys);

#endif /* SATURN_PORT_SOUND_H */
