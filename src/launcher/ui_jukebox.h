#ifndef UI_JUKEBOX_H
#define UI_JUKEBOX_H

/*
 * The Sound Room's screen and its sound (M1.3-sound, master plan §4.2). What it
 * lists and when it refuses is in jukebox_model.c; the songs play through
 * sat_sound_provider.c.
 *
 * It shares the CD block and the sound CPU with nothing while it is open:
 * opening loads the sound program and SFX.PAK, leaving stops the stream and
 * starts the launcher's idle sound program again, so a launch finds both as at
 * boot. COVERS.PAK is not touched (the audio's Low WRAM begins where its room
 * ends).
 */

#include <stdbool.h>
#include <stdint.h>

/* NULL, or why the room stays shut. */
const char *ui_jukebox_open(const uint8_t *manifest, uint32_t size);
/* A frame: the new presses of both ports, the sound, the picture, the VBlank.
 * True when the room was left (B, or `leave`: L + R + Start). */
bool ui_jukebox_frame(uint16_t pressed, bool leave);

#endif
