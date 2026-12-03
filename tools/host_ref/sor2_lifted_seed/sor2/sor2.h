/*
 * Native routines for the second game (Streets of Rage 2, USA cartridge,
 * SHA-256 4a314edb...1369b1), EXP-0043. Each routine replaces the 68000
 * routine at the address in its name; see its file for what it does, its
 * inputs and the registers it leaves.
 *
 * Work RAM the routines share (as far as the code shows):
 *   $FFEC80  sprite buffer: 80 Mega Drive sprite table entries, 8 bytes each
 *            (Y, size << 8 | link, tile attributes, X), filled in this order
 *   $FFFC14  word: sprites in the buffer; the builders stop at $50
 *   $FFFC1A  two camera records 8 bytes apart (bit 3 of an object's flags
 *            selects one): X scroll at +0, Y scroll at +4
 *   $FFFC3F  byte: nonzero while the game is paused (animation stops)
 *   $FFFC5E  word: added to every sprite's tile attributes (priority)
 *   $FFFC64  word: Y offset subtracted from scrolled objects
 *   $FFFCE0  14 words: draw order, object offsets (+$24) sorted by depth
 *   $FFEF00  8 objects of $100 bytes; $FFF700 6 objects of $80 bytes;
 *            $FFFA00 and $FFFA60 small objects of $20 bytes
 *
 * Object fields used here (A5 is the object):
 *   +$00 word  nonzero when the object is in use
 *   +$02 word  X position; +$06 word Y position (screen units, see 020D0E)
 *   +$0A word  tile attributes base (palette, pattern)
 *   +$0C word  animation set (index into the table at $020EAC, even)
 *   +$0E word  requested animation (bit 0 ignored); +$10 current animation
 *   +$0F byte  bit 0: facing left (sprites mirrored)
 *   +$12 long  current animation script; +$16 word frame timer;
 *   +$18 word  frames left in the script; +$1A word script position;
 *   +$1C word  offset of the current frame in the script
 *   +$1E byte  flags: 0 last frame shown, 1 animation held, 2 scrolls with
 *              the camera, 3 camera select, 4 visible, 5 script event
 *              pending, 7 frames carry extra data
 *   +$1F byte  (small objects) nonzero: not drawn by 020D0E's last pass
 *   +$20/+$24  word  a second position (X, Y) used for the shadow (021E98)
 *   +$3C long  pointer into the script past an event frame
 *   +$49 byte  bit 1 cleared on a new frame; bit 3 effect sprite active
 *   +$5E word  nonzero: draw the marker of 021DD8
 *   +$6C/+$6D  bytes: effect sprite frame and lifetime (021E98)
 *   +$6E/+$70  words: effect sprite X and Y offsets
 *   +$B4 long  extra frame data (frames with flag 7)
 * The names are guesses from use; the code is the authority.
 */
#ifndef NATIVE_SOR2_H
#define NATIVE_SOR2_H

#include <stdint.h>

#include "m68k.h"

uint32_t sor2_0007c8_player_buttons(m68k_t *cpu);
uint32_t sor2_000800_button_timers(m68k_t *cpu);
uint32_t sor2_00191c_palette_dma(m68k_t *cpu);
uint32_t sor2_0019ae_read_pads_z80_off(m68k_t *cpu);
uint32_t sor2_0019cc_read_pads(m68k_t *cpu);
uint32_t sor2_0019dc_read_pad(m68k_t *cpu);
uint32_t sor2_001af2_draw_text_at(m68k_t *cpu);
uint32_t sor2_001afc_draw_text(m68k_t *cpu);
uint32_t sor2_001b3c_score_check(m68k_t *cpu);
uint32_t sor2_001dae_life_bars(m68k_t *cpu);
uint32_t sor2_001dcc_life_bar(m68k_t *cpu);
bool sor2_001dcc_needs_vdp(m68k_t *cpu, uint32_t player);
/* $0030C0: LZ decompress A0 to A1 (EXP-0100). */
uint32_t sor2_0030c0_decompress(m68k_t *cpu);
/* Its resume point at $0030D2 for translated code (EXP-0100). */
uint32_t sor2_0030c0_resume(m68k_t *cpu);
uint32_t sor2_003162_background_scroll(m68k_t *cpu);
uint32_t sor2_00385c_scroll_camera(m68k_t *cpu);
uint32_t sor2_003be0_draw_column(m68k_t *cpu);
uint32_t sor2_003cca_draw_row(m68k_t *cpu);
uint32_t sor2_004b18_find_touching(m68k_t *cpu);
uint32_t sor2_0052b4_find_grab(m68k_t *cpu);
uint32_t sor2_00541a_hit_check(m68k_t *cpu);
uint32_t sor2_00552c_grab_check(m68k_t *cpu);
uint32_t sor2_0053ea_depth_overlap(m68k_t *cpu);
uint32_t sor2_0077d4_life_step(m68k_t *cpu);
uint32_t sor2_007b20_type6c_timer(m68k_t *cpu);
uint32_t sor2_008188_sound_timer(m68k_t *cpu);
uint32_t sor2_00b4cc_player(m68k_t *cpu);
uint32_t sor2_00b558_start_prompt(m68k_t *cpu);
uint32_t sor2_00bd06_player_walk(m68k_t *cpu);
uint32_t sor2_00dd8a_run_group(m68k_t *cpu);
uint32_t sor2_00de6a_run_scripts(m68k_t *cpu);
uint32_t sor2_00df6e_enemy_script(m68k_t *cpu);
uint32_t sor2_00e21a_place_script(m68k_t *cpu);
uint32_t sor2_00e508_count_group(m68k_t *cpu);
uint32_t sor2_00e610_player1_in_play(m68k_t *cpu);
uint32_t sor2_00e624_player2_in_play(m68k_t *cpu);
uint32_t sor2_00eddc_move_in_area(m68k_t *cpu);
uint32_t sor2_00efa0_walk_step(m68k_t *cpu);
uint32_t sor2_00f06a_face_target(m68k_t *cpu);
uint32_t sor2_00f234_pick_target(m68k_t *cpu);
uint32_t sor2_00f342_pick_target_strict(m68k_t *cpu);
uint32_t sor2_00f496_direction8(m68k_t *cpu);
uint32_t sor2_00f520_step_direction(m68k_t *cpu);
uint32_t sor2_00f5b2_keep_distance(m68k_t *cpu);
uint32_t sor2_010af0_run_group_f700(m68k_t *cpu);
uint32_t sor2_010f0c_move_by_speed(m68k_t *cpu);
uint32_t sor2_01101a_place_linked(m68k_t *cpu);
uint32_t sor2_013daa_enemy_walk(m68k_t *cpu);
uint32_t sor2_0165b2_enemy_walk2(m68k_t *cpu);
uint32_t sor2_020bdc_object_pass(m68k_t *cpu);
uint32_t sor2_020d0e_build_sprites(m68k_t *cpu);
uint32_t sor2_020df4_animate(m68k_t *cpu);
uint32_t sor2_021dd8_marker_sprite(m68k_t *cpu);
uint32_t sor2_021e98_effect_sprite(m68k_t *cpu);
uint32_t sor2_021f6a_sort_draw_order(m68k_t *cpu);
uint32_t sor2_040000_sound_frame(m68k_t *cpu);
uint32_t sor2_040004_sound_effects(m68k_t *cpu);
uint32_t sor2_nearest_player(m68k_t *cpu, bool strict);
uint32_t sor2_player_in_play(m68k_t *cpu, uint32_t player);

/*
 * A replay check of the interpreter paths (SOR2_FORCE_INTERPRETER, replay
 * candidate `forced`, never in a real build): routines that hand a path to
 * the interpreter (nat_call) take that path whenever it is equivalent.
 */
#ifdef SOR2_FORCE_INTERPRETER
#define SOR2_FORCE true
#else
#define SOR2_FORCE false
#endif

extern const m68k_native_entry_t sor2_natives[];
extern const uint32_t sor2_native_count;

#endif
