#ifndef SOR1_GAME_H
#define SOR1_GAME_H

/*
 * Streets of Rage (World) game logic as native C (M3.2), built like
 * src/sor2/game/: the game's own data structures live in g_wram, the Mega
 * Drive's 64 KiB work RAM at 1:1 offsets, and cartridge data comes from the
 * packs of tools/pack/pack_sor1.py through sor1_data(). No 68000 registers,
 * condition codes or cycle counts: a routine takes what its callers pass and
 * returns what they read. Each lifted routine is tagged "@routine $XXXXXX".
 */

#include <stdbool.h>
#include <stdint.h>

#include "sat_pak.h"
#include "sor_game_mem.h"

/* SOR1_COLD_CODE, after a file's includes: the Saturn build compiles the file for
 * size (D-115). For files holding only the queue's cold entries. */
#if defined(__sh__) && defined(__GNUC__) && !defined(__clang__)
#define SOR1_COLD_CODE _Pragma("GCC optimize(\"Os\")")
#else
#define SOR1_COLD_CODE
#endif

/* What the original leaves in D2 where a boss of type $58 reads it: sor1_boss_choose() takes
 * the high byte for player 2's distance. On the recorded routes such a boss comes after the
 * players' part or after another one of type $58, and D2 is then the last of these:
 *   sor1_player_edges()   $20
 *   sor1_ground()         the place in the ground's map
 *   sor1_boss_choose()    player 2's distance
 *   sor1_boxes_meet()     the box
 *   sor1_player_touch()   the two heights' difference
 *   sor1_type_offsets()   the height
 *   sor1_boss_strength()  the strength
 *   sor1_b53.c            the height kept at +$4C, or its low word +$4E (state 3 with bounces),
 *                         a held player's step aside, 0 (the original leaves 1 for the second
 *                         of two bosses thrown; nothing reads the low byte)
 * shortcut: D2 from other object types and from the planes' step is not kept; add them if a
 * boss of type $58 ever comes after one. */
extern uint16_t sor1_left_d2;

/* --- work RAM (big-endian, as the 68000 stores it) --- */

/* Words sit at even addresses, as on the 68000; SOR1_CHECK_ALIGN (the host
 * parity tests) stops on an odd one, which would fault on the SH-2. */
#if defined(SOR1_CHECK_ALIGN)
#include <stdio.h>
#include <stdlib.h>
static inline void sor1_check_even(uint32_t addr) {
    if ((addr & 1u) != 0u) {
        fprintf(stderr, "sor1: word access at odd address $%06X\n", (unsigned)(addr & 0xFFFFFFu));
        abort();
    }
}
#else
static inline void sor1_check_even(uint32_t addr) { (void)addr; }
#endif

static inline uint8_t sor1_r8(uint32_t addr) { return g_wram[addr & 0xFFFFu]; }
static inline void sor1_w8(uint32_t addr, uint8_t v) { g_wram[addr & 0xFFFFu] = v; }

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
typedef uint16_t __attribute__((may_alias)) sor1_word_t;
static inline uint16_t sor1_r16(uint32_t addr) {
    sor1_check_even(addr);
    return *(const sor1_word_t *)(const void *)&g_wram[addr & 0xFFFFu];
}
static inline void sor1_w16(uint32_t addr, uint16_t v) {
    sor1_check_even(addr);
    *(sor1_word_t *)(void *)&g_wram[addr & 0xFFFFu] = v;
}
#else
static inline uint16_t sor1_r16(uint32_t addr) {
    sor1_check_even(addr);
    const uint8_t *p = &g_wram[addr & 0xFFFFu];
    return (uint16_t)((uint16_t)p[0] << 8 | p[1]);
}
static inline void sor1_w16(uint32_t addr, uint16_t v) {
    sor1_check_even(addr);
    uint8_t *p = &g_wram[addr & 0xFFFFu];
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}
#endif

static inline uint32_t sor1_r32(uint32_t addr) {
    return (uint32_t)sor1_r16(addr) << 16 | sor1_r16(addr + 2u);
}
static inline void sor1_w32(uint32_t addr, uint32_t v) {
    sor1_w16(addr, (uint16_t)(v >> 16));
    sor1_w16(addr + 2u, (uint16_t)v);
}
static inline uint16_t sor1_be16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] << 8 | p[1]); }
static inline uint32_t sor1_be32(const uint8_t *p) {
    return (uint32_t)sor1_be16(p) << 16 | sor1_be16(p + 2);
}

/* --- cartridge data (sor1_data.c) --- */

/* Open CORE.PAK, then PLAYERS.PAK and ART.PAK. Each stays where it is for
 * the whole game (research/m3.1b-sor1-census.md). */
sat_spak_result_t sor1_open_core(const void *blob, uint32_t size);
sat_spak_result_t sor1_open_pack(const void *blob, uint32_t size);

/* `len` bytes at a 68000 address: work RAM for $FF0000 and up, else cartridge
 * bytes. Never NULL: an address no pack holds is a fault, sor1_fault(). */
const uint8_t *sor1_data(uint32_t addr, uint32_t len);

/* The compressed stream that starts at `addr`, unpacked at build time: its
 * bytes, their count in `size`, its packed length in `packed`; NULL if none. */
const uint8_t *sor1_unpacked(uint32_t addr, uint32_t *size, uint32_t *packed);

/* --- platform boundary: provided by the build, not lifted --- */

/* The platform's report of a read outside the packs. The Saturn halts on its
 * diagnostic screen; the host tests record it and return zeros. */
const uint8_t *sor1_fault(uint32_t addr, uint32_t len);
/* A state or step at `pc` that has no routine, or is past its table: reaching it is an error. */
void sor1_outside_slice(uint32_t pc);
/* The poll of $FFFA00 at $01050C and $01051E, until the VBlank handler
 * clears it. */
void sor1_wait_vblank(void);
/* $072914, the 68000 sound driver's per-frame entry (from $01A0A2 and $01A0A8). */
void sor1_sound_driver(uint32_t entry);
/* A device access the original makes, in its order and size (1, 2 or 4). */
void sor1_dev_write(uint32_t addr, uint32_t value, uint8_t size);
uint32_t sor1_dev_read(uint32_t addr, uint8_t size);
/* `size` bytes (a multiple of 4) to the VDP's data port, in longwords. */
void sor1_dev_tiles(const uint8_t *from, uint32_t size);
/* `n` words to the VDP's data port, one at a time. */
void sor1_dev_cells(const uint8_t *from, uint32_t n);

/* --- lifted routines --- */

/* $010502 / $010514: wait for the next frame (the handler's full or short work). */
void sor1_frame_wait(void);
void sor1_frame_wait_short(void);
/* $01069E: put a sound request in the queue at $FFF00A-$FFF00C. */
void sor1_sound_queue(uint8_t request);

/* batch 01 */
void sor1_vdp_registers(void);                                       /* $007F6C */
uint32_t sor1_tilemap(uint32_t map);                                 /* $008064 */
void sor1_pad_read(uint32_t port, uint32_t state, uint32_t demo);    /* $00813C */
void sor1_kosinski(uint32_t src, uint32_t dst);                      /* $0085A2 */
uint16_t sor1_palette_slide(void);                                   /* $008F98 */
uint32_t sor1_fill12(uint32_t dst, uint32_t value);                  /* $01040A */
void sor1_pads_ignore(void);                                         /* $010526 */
uint32_t sor1_palette_words(uint32_t src, uint32_t palette);         /* $010542 */
uint32_t sor1_palette_load(uint32_t src);                            /* $01053E */
void sor1_options_default(void);                                     /* $01199E */
void sor1_dma_waiting(void);                                         /* $0181BC */

/* batch 02 */
void sor1_cells_send(uint32_t rows, uint32_t blocks);                 /* $019800 */
void sor1_player_cells(uint32_t player, uint32_t body, uint32_t part); /* $01A0D6 */
uint16_t sor1_fade_out(void);                                        /* $010576 */
void sor1_draw_list_add(uint32_t object);                            /* $00AE4C */
uint32_t sor1_tile_send(uint32_t tile);                              /* $0104C6 */
bool sor1_object_find(uint32_t group, uint8_t type, uint32_t *object); /* $012B0A */
void sor1_vdp_story(void);                                           /* $03F284 */
void sor1_text_settings(uint32_t row);                               /* $03F65E */
uint32_t sor1_story_palette(uint32_t index);                         /* $00B736 */
void sor1_palette_level(uint32_t line, int16_t level, uint16_t skip); /* $00B884 */
void sor1_story_map(uint32_t index, uint16_t add, uint32_t row);     /* $00B9BA */
void sor1_byte_map(uint32_t cells, uint16_t place, uint32_t last_column, uint32_t last_row); /* $00BA02 */
void sor1_scroll_b_add(uint16_t delta, uint32_t lines);              /* $00BA40 */
void sor1_scroll_set(uint32_t value, uint32_t lines);                /* $00BA5C */

/* batch 03 */
void sor1_vdp_fill(uint32_t value);                                  /* $010412 */
void sor1_draw_list_sort(uint32_t list);                             /* $00AEEE */
bool sor1_piece_off_y(uint16_t y);                                   /* $00B0E8 */
bool sor1_piece_off_x(uint16_t x);                                   /* $00B0FE */
uint32_t sor1_frame_cells(uint32_t object, uint32_t frame);          /* $00B118 */
void sor1_animation_start(uint32_t object, uint32_t animations, uint16_t offset); /* $00B1A2 */
void sor1_menu_cursor(void);                                         /* $001564 */
void sor1_select_blink(void);                                        /* $0017DA */
void sor1_select_cells(uint32_t object, uint32_t body, uint32_t part); /* $001844 */
uint16_t sor1_fade_in(uint32_t last);                                /* $0105CE */
uint32_t sor1_text_send(uint32_t text, uint32_t command, uint16_t add, uint32_t last); /* $01290A */
void sor1_frame_time(uint32_t object);                               /* $003A14 */
void sor1_byte_map_add(uint32_t cells, uint32_t command, uint32_t last_column, uint32_t last_row,
                       uint16_t add);                                /* $0080E4 */
void sor1_gravity(uint32_t object);                                  /* $00389A */
void sor1_move_height(uint32_t object);                              /* $00B21E */
bool sor1_enemy_free(uint32_t *object);                              /* $000E46 */

/* batch 04 */
void sor1_stage_palettes(uint32_t list, uint32_t palette);           /* $000F46 */
void sor1_state_7d(uint32_t player);                                 /* $0032D8 */
void sor1_state_speed(uint32_t player);                              /* $003614 */
void sor1_fall_limit(uint32_t object);                               /* $003886 */
void sor1_state_flags(uint32_t player);                              /* $003936 */
void sor1_flags_expire(uint32_t player);                             /* $0039C6 */
void sor1_frame_box(uint32_t object);                                /* $003B12 */
bool sor1_solid_find(uint32_t object, uint32_t *solid);              /* $003B8A */
bool sor1_solid_stops(uint32_t object, uint32_t solid, uint16_t x, uint16_t z); /* $003BAE */
void sor1_hit_data(uint32_t player);                                 /* $0041EA */
void sor1_player_move(uint32_t player);                              /* $00442C */

/* batch 05 */
void sor1_held_place(uint32_t player);                               /* $00479C */
uint32_t sor1_panel_cells(uint32_t from, uint32_t to);               /* $004D1E */
void sor1_panel_counts(uint32_t player);                             /* $004E14 */
void sor1_flag_expire(uint32_t player);                              /* $004F4C */
void sor1_flag_start(uint32_t player);                               /* $004F62 */
void sor1_state_partner(uint32_t player);                            /* $004F72 */
void sor1_player_buttons(uint32_t player);                           /* $00568A */
void sor1_patterns_add(uint16_t list);                               /* $008454 */
bool sor1_near_screen(uint32_t object);                              /* $0097E6 */
void sor1_screen_place(uint32_t object);                             /* $00A56C */

/* batch 06 */
uint8_t sor1_ground(uint32_t object, uint16_t dx, uint16_t dz, uint16_t dy, uint16_t *height); /* $00AD30 */
void sor1_copy16(uint32_t from, uint32_t to);                        /* $01048C */
void sor1_players_start(void);                                       /* $0107F2 */
void sor1_digit_cells(uint32_t to, uint16_t digit, uint16_t first);  /* $010CE6 */
void sor1_decimal_add(uint32_t end, uint16_t index);                 /* $010DCA */
uint8_t sor1_colour_kept(uint8_t colour);                            /* $010F6A */
void sor1_bar_tile(uint32_t slot, uint32_t source);                  /* $011072 */
void sor1_bar_tile_plain(uint32_t value);                            /* $011090 */
void sor1_cycles_start(void);                                        /* $01119E */
uint32_t sor1_plane_block(uint32_t plane, uint32_t map, int16_t x, int16_t y, int16_t width, int16_t height, uint16_t row,
                          uint16_t *place); /* $019656 */
void sor1_strips_start(uint32_t plane);                              /* $019CC6 */
void sor1_stage_music(void);                                         /* $011B12 */
void sor1_camera_follow(uint32_t plane);                             /* $018F5C */
void sor1_camera_move_x(uint32_t plane);                             /* $019074 */
void sor1_camera_shake(uint32_t plane);                              /* $019282 */
void sor1_camera_release(uint32_t plane);                            /* $0192A4 */

/* batch 07 */
void sor1_player_edges(uint32_t player, uint32_t states);            /* $0043D2 */
bool sor1_free_c900(uint32_t *object);                               /* $007EA8 */
bool sor1_free_d100(uint32_t *object);                               /* $007EBE */
bool sor1_free_d980(uint32_t *object);                               /* $007ED4 */
bool sor1_pause(void);                                               /* $010D2E */
void sor1_cycles_step(void);                                         /* $011210 */
void sor1_stage_sounds(void);                                        /* $0112F2 */
void sor1_demo_time(void);                                           /* $011A36 */
uint16_t sor1_pickup_tile(void);                                     /* $006A9E */
void sor1_stage_flags(uint32_t object);                              /* $006AA6 */
void sor1_dma_next(void);                                            /* $017FC2 */
void sor1_box(uint32_t object, uint32_t to, uint32_t boxes, uint32_t depths, uint16_t box); /* $004192 */
uint32_t sor1_column_add(uint32_t queue, uint16_t place, uint32_t plane, uint32_t map, uint32_t last); /* $01953A */
void sor1_stop(uint32_t object);                                     /* $00B228 */
void sor1_list_leave(uint32_t object);                               /* $0095E8 */

/* the unpackers (sor1_unpack.c) */
void sor1_nemesis_vdp(uint32_t src);                                 /* $008192 */
void sor1_nemesis(uint32_t src, uint32_t dst);                       /* $0081A4 */
void sor1_enigma(uint32_t src, uint32_t dst, uint16_t add);          /* $0082D6 */
void sor1_nemesis_start(void);                                       /* $0084BA */
void sor1_nemesis_send(void);                                        /* $008510 */

/* batch 08 */
void sor1_player_blow(uint32_t by, uint32_t other, uint8_t move, uint8_t other_move); /* $00450C */
void sor1_enemy_39(uint32_t enemy, uint16_t kind);                   /* $0093B4 */
void sor1_enemy_strength(uint32_t enemy, uint16_t kind);             /* $0093CE */
uint16_t sor1_enemy_tile(uint32_t enemy, uint16_t kind);             /* $009406 */
void sor1_enemy_reach(uint32_t enemy);                               /* $00945A */
bool sor1_aim(uint32_t object);                                      /* $0096EC */
uint8_t sor1_direction(uint16_t to_x, uint16_t to_y, uint16_t x, uint16_t y, uint8_t *slope); /* $009842 */
bool sor1_step_x(uint32_t object);                                   /* $009F96 */
bool sor1_step_depth(uint32_t object);                               /* $00A00E */
bool sor1_span_meets(uint32_t span, uint32_t size, uint16_t at);     /* $00AB88 */
bool sor1_player_in(uint32_t player);                                /* $010D1A */
void sor1_jump_speed(uint32_t player);                               /* $003832 */
void sor1_jump_steer(uint32_t player);                               /* $0038C0 */
void sor1_player_cry(uint32_t player);                               /* $0035DC */
bool sor1_blow_holds(uint32_t player);                               /* $0021B4 */

/* batch 09 */
void sor1_tilemaps(uint32_t list);                                   /* $00A5F4 */
void sor1_fill16(uint32_t dst, uint32_t value);                      /* $010408 */
void sor1_pads_read(void);                                           /* $00810C */
void sor1_tilemap_waiting(uint32_t map);                             /* $0125E6 */
void sor1_planes_send(void);                                         /* $0196A4 */
void sor1_players_cells(void);                                       /* $01A0B4 */
void sor1_companion(uint32_t object);                                /* $00B132 */
void sor1_ports_start(void);                                         /* $007F50 */
void sor1_options_reset(void);                                       /* $011992 */
void sor1_script_step(void);                                         /* $00B6DE */
void sor1_story_unpack(uint16_t index);                              /* $00B748 */

/* batch 10 */
uint32_t sor1_tile_send2(uint32_t tile);                             /* $0104B6 */
void sor1_palette_full(uint32_t src);                                /* $010538 */
void sor1_animation_set(uint32_t object, uint32_t animations, uint16_t offset, uint16_t tile); /* $00B19A */
uint16_t sor1_fade_in_all(void);                                     /* $0105CC */
void sor1_players_edges(void);                                       /* $0043AA */
void sor1_frame_step(uint32_t player);                               /* $0039E8 */
void sor1_gravity_slow_fall(uint32_t object);                        /* $0038AE */
void sor1_move(uint32_t object);                                     /* $00B20E */
void sor1_state_animation(uint32_t player, uint32_t animations, uint16_t offset); /* $0035D0 */
void sor1_wall_stop(uint32_t player);                                /* $003C92 */
void sor1_player_boxes(uint32_t player);                             /* $004140 */
void sor1_blow_mark(uint32_t player);                                /* $004650 */
void sor1_panel_score(uint32_t player);                              /* $004D60 */
void sor1_strength_add(uint32_t player, uint16_t amount);            /* $004E6C */
void sor1_story_darken(uint32_t object);                             /* $00D5C8 */
void sor1_planes_clear(void);                                        /* $00B7F8 */
void sor1_byte_map_block(uint32_t block);                            /* $0080DC */
void sor1_animation_own(uint32_t object, uint16_t offset);           /* $001C2E */

/* batch 11 */
void sor1_player_lead(uint32_t player);                              /* $0050A6 */
bool sor1_appear(uint32_t object);                                   /* $00A59C */
uint8_t sor1_ground_here(uint32_t object, uint16_t *height);         /* $00AD2A */
void sor1_copy32(uint32_t from, uint32_t to);                        /* $010484 */
void sor1_panel_number(uint32_t number);                             /* $010CCC */
void sor1_tile_rows_send(uint32_t list, uint32_t tiles, uint16_t last, uint16_t last_tile); /* $010F32 */
void sor1_demo_start(void);                                          /* $0119AC */
void sor1_strips_map(uint32_t plane, uint16_t offset, uint32_t to);  /* $0199C6 */
void sor1_opening(void);                                             /* $01077C */
void sor1_state_gravity(uint32_t player);                            /* $002ADC */

/* batch 15 */
void sor1_beaten_cry(uint32_t object);                               /* $0166D4 */
void sor1_link_clear(uint32_t object);                               /* $017F9C */
void sor1_score_send(bool second);                                   /* $018ABC */
void sor1_digits_cells(uint8_t digits, uint32_t to, uint16_t add);   /* $018516 */
uint32_t sor1_line_queue(uint32_t text, uint16_t palette);           /* $018532 */
void sor1_bonus_sound(void);                                         /* $01881C */
void sor1_digits_send(uint8_t digits, uint16_t add);                 /* $0188A8 */
void sor1_score_add(uint32_t end, uint32_t from_end);                /* $0189A4 */
uint32_t sor1_lines_send(uint32_t list, uint32_t last);              /* $018A52 */
bool sor1_free_d080(uint32_t *object);                               /* $007E92 */
uint8_t sor1_ground_under(uint32_t object, uint16_t dy, uint16_t *height); /* $00AD24 */
void sor1_make_28(uint32_t object);                                  /* $00F544 */
void sor1_move_street(uint32_t object);                              /* $0100A4 */
void sor1_note_state(uint32_t object, uint8_t state);                /* $0162A4 */
uint16_t sor1_player_apart(uint32_t object, uint32_t player, uint16_t x, uint16_t *depth, bool *facing); /* $0162C4 */
void sor1_state_clear(uint32_t object);                              /* $0163B0 */
void sor1_part_follow(uint32_t part, uint32_t of);                   /* $016C6E */
void sor1_type_offsets(uint32_t object, uint16_t row, uint16_t *x, uint16_t *height); /* $016886 */
void sor1_sea_start(void);                                           /* $019D08 */
void sor1_bands_scroll(uint32_t plane, uint32_t lines, uint16_t x);  /* $0190EA */
void sor1_object_idle(uint32_t object);                              /* $007250 */
void sor1_pickup_sound(void);                                        /* $006A60 */
void sor1_wait_state_3(uint32_t object);                             /* $0072E2 */
bool sor1_side_changed(uint32_t object);                             /* $00F996 */

/* batch 16 */
void sor1_side_place(uint32_t object);                               /* $00F93C */
void sor1_five_colours(void);                                        /* $00708A */
void sor1_aim_word(uint32_t object);                                 /* $0129F8 */
int16_t sor1_aim_way(uint32_t object, int16_t *depth);               /* $012A4E */
void sor1_pair_strength(uint32_t enemy);                             /* $01455C */
void sor1_find_30(uint32_t object);                                  /* $0145B6 */
void sor1_other_with(uint32_t object, uint16_t pair);                /* $01569C */
void sor1_both_face(uint32_t object);                                /* $0156E0 */
uint8_t sor1_aim_far(uint32_t object, uint16_t x, uint16_t depth, uint16_t *far_x); /* $012A78 */
void sor1_throw_step(uint32_t object);                               /* $014E5E */
void sor1_place_3e(uint32_t object);                                 /* $012AEA */
void sor1_thrown_speed(uint32_t object);                             /* $015604 */
void sor1_wait_state_a(uint32_t object);                             /* $0129DE */
void sor1_held_offset(uint32_t object, uint16_t row, int16_t way);   /* $015220 */
void sor1_ripple_step(void);                                         /* $0191E0 */
void sor1_life_take(uint32_t player);                                /* $003448 */
void sor1_player_cry_2(uint32_t player);                             /* $0106DA */

/* batch 17 */
uint32_t sor1_goes_for(uint32_t object);                             /* $01753A */
void sor1_part_before(uint32_t part, uint32_t of);                   /* $0178D0 */
void sor1_enemy_off(void);                                           /* $0092F0 */
bool sor1_near_state_7(uint32_t object);                             /* $00F482 */
void sor1_speed_60(uint32_t object, uint16_t pixels);                /* $01792C */
void sor1_speed_60_back(uint32_t object, uint16_t pixels);           /* $017942 */
void sor1_speed_61(uint32_t object);                                 /* $017954 */
void sor1_floor_shake(uint32_t plane);                               /* $018ECA */
void sor1_camera_follow_y(uint32_t plane);                           /* $018FE8 */
void sor1_camera_move_y(uint32_t plane);                             /* $0190AA */
void sor1_camera_stop_y(uint32_t plane);                             /* $0194E4 */
uint32_t sor1_row_add(uint32_t queue, uint16_t place, uint32_t plane, uint32_t map); /* $01951A */
void sor1_flag_1_7(uint32_t object);                                 /* $00763C */
void sor1_hit_45(uint32_t object, uint32_t other);                   /* $007424 */
void sor1_tile_animation(uint32_t object, uint16_t tile, uint16_t offset); /* $0140CE */
uint32_t sor1_text_line(uint32_t text, uint32_t to, uint32_t count, uint16_t first, uint16_t fill); /* $01221E */
void sor1_text_time(uint32_t object);                                /* $012D9E */
void sor1_cells_fill(uint32_t command, uint32_t last_column, uint32_t last_row, uint16_t cell); /* $00808C */
void sor1_strength_13ebc(uint32_t enemy);                            /* $013EBC */
void sor1_aim_turn(uint32_t object);                                 /* $014048 */

/* batch 12 */
void sor1_player_blows(void);                                        /* $004478 */
void sor1_flash_step(void);                                          /* $011346 */
void sor1_side_object(uint32_t object, uint8_t side);                /* $006652 */
uint32_t sor1_enemy_make(uint32_t enemy, uint16_t *tile);            /* $00938C */
bool sor1_animation_face(uint32_t object, uint16_t offset);          /* $0096C0 */
void sor1_speed_to(uint16_t to_x, uint16_t to_y, uint16_t x, uint16_t y, uint16_t speed, uint32_t *speed_x,
                   uint32_t *speed_y); /* $00982C */
bool sor1_box_meets(uint32_t object, uint32_t spans, uint16_t box);  /* $00AB24 */
bool sor1_players_in(void);                                          /* $010CF4 */
uint8_t sor1_ground_x(uint32_t object, uint16_t dx, uint16_t *height); /* $00AD18 */
uint16_t sor1_random(void);                                          /* $0104D8 */
void sor1_turn(uint32_t player);                                     /* $00399A */
void sor1_frame1_sound(uint32_t player);                             /* $004462 */
bool sor1_off_screen(uint32_t object);                               /* $0092AC */
void sor1_enemy_cry(uint32_t enemy);                                 /* $00997E */
void sor1_place_by_target(uint32_t enemy, uint16_t *x);              /* $009654 */
void sor1_face_target(uint32_t object);                              /* $009E4C */
void sor1_score_add_entry(uint32_t end, uint16_t index);             /* $010DA6 */

/* batch 13 */
void sor1_hold_place(uint32_t object, uint16_t offset, uint8_t way, uint8_t frame, uint16_t ahead); /* $00A0C2 */
uint8_t sor1_ground_z(uint32_t object, uint16_t dz, uint16_t *height); /* $00AD1E */
bool sor1_on_screen(uint32_t object);                                /* $0097CE */
uint32_t sor1_target_distance(uint32_t object);                      /* $0098E8 */
bool sor1_blocked_ahead(uint32_t player);                            /* $0027CE */
void sor1_player_frame_sound(uint32_t player);                       /* $0035E2 */
bool sor1_not_enemy(uint8_t type);                                   /* $009350 */
void sor1_let_go(uint32_t player);                                   /* $003504 */
void sor1_clear_4c(uint32_t player);                                 /* $00357C */
bool sor1_behind_target(uint32_t object);                            /* $00DA6C */
void sor1_enemy_leave(uint32_t enemy);                               /* $009DC0 */
void sor1_make_48(void);                                             /* $019646 */
uint16_t sor1_pickup_tile_4(uint32_t object);                        /* $006A98 */
void sor1_state_next_cf(uint32_t object);                            /* $0067F8 */
void sor1_place_copy(uint32_t from, uint32_t to);                    /* $009328 */
void sor1_state_gravity_2b10(uint32_t player);                       /* $002B10 */
void sor1_sound_queue_6aca(uint8_t request);                         /* $006ACA */
bool sor1_free_cd00(uint32_t *object);                               /* $007EEA */
void sor1_state_4_after(uint32_t object);                            /* $006C52 */
void sor1_shake_start(void);                                         /* $004D40 */
void sor1_list_join(uint32_t object);                                /* $0095CE */
bool sor1_spans_meet(uint16_t a, uint32_t a_size, uint16_t b, uint32_t b_size); /* $00AC78 */
bool sor1_enemy_arm(uint32_t enemy, uint8_t type);                   /* $00D64C */
void sor1_state_none_69ca(uint32_t object);                          /* $0069CA */
void sor1_gravity_weak(uint32_t object);                             /* $0038A6 */
void sor1_weapon_animation(uint32_t player);                         /* $002E32 */

/* batch 14 */
void sor1_take_34(uint32_t player);                                  /* $00354E */
void sor1_state_gravity_2a10(uint32_t player);                       /* $002A10 */
uint32_t sor1_stage_palette(void);                                   /* $000576 */
uint32_t sor1_boss_target(uint32_t boss);                            /* $016D40 */
void sor1_boss_strength(uint32_t boss);                              /* $017EDC */
void sor1_boss_enter(uint32_t boss);                                 /* $017F2E */
void sor1_bar_tile_from(uint32_t source);                            /* $01108E */
void sor1_animations_set(uint32_t object, uint32_t animations, uint16_t offset); /* $01724C */
void sor1_boss_target_safe(uint32_t boss, uint32_t target);          /* $0179F8 */
void sor1_boss_move(uint32_t boss);                                  /* $017AB8 */
void sor1_boss_depth_to(uint32_t boss, uint32_t target);             /* $017B2C */
void sor1_boss_animation(uint32_t boss);                             /* $015898 */
void sor1_boss_stop(uint32_t boss);                                  /* $017B42 */
uint32_t sor1_boss_beside(uint32_t boss, uint32_t table);            /* $017E3A */
void sor1_boss_x_to(uint32_t boss, uint32_t target);                 /* $017A94 */
void sor1_boss_depth_keep(uint32_t boss);                            /* $0179AC */
void sor1_object_clear(uint32_t object);                             /* $0171F8 */
void sor1_boss_depth_close(uint32_t boss);                           /* $01797E */
void sor1_boss_sway(uint32_t boss, uint16_t above);                  /* $017A6E */

/* batch 18 */
typedef struct { uint32_t text, to; } sor1_text_cells_t;             /* $011708 */
void sor1_scores_sort(void);                                         /* $0127BA */
sor1_text_cells_t sor1_text_cells(uint32_t text, uint32_t to);       /* $011708 */
void sor1_state_fall(uint32_t player);                               /* $002B38 */
uint32_t sor1_block_four(uint32_t blocks, uint16_t block, uint32_t to, uint16_t row); /* $0078AE */
void sor1_score_cells(uint32_t player);                              /* $01177A */
void sor1_player_label(uint32_t player);                             /* $0117BC */
void sor1_cell_send(uint32_t place, uint16_t cell);                  /* $00BAFE */
uint32_t sor1_make_82(uint8_t value);                                /* $00C31E */
void sor1_story_map_next(uint32_t object);                           /* $00C336 */
void sor1_story_palette_next(uint32_t object);                       /* $00BE2E */
void sor1_restart_check(void);                                       /* $009152 */
uint32_t sor1_number_send(uint32_t digits, uint32_t command, uint32_t last, uint16_t first); /* $012888 */
void sor1_scroll_a_add(uint16_t delta, uint32_t lines);              /* $00BA38 */
void sor1_colour_446(uint32_t colour);                               /* $00CFA4 */
void sor1_letter_start(uint32_t text);                               /* $0088F2 */
void sor1_letter_fade(uint32_t text);                                /* $008942 */
void sor1_letters_wait_start(void);                                  /* $0089BC */
void sor1_letters_wait(void);                                        /* $0089C8 */
void sor1_letters_again(void);                                       /* $0089D4 */
void sor1_letter_fade_out(void);                                     /* $008A0C */

/* batch 19 */
void sor1_credits_roll(void);                                        /* $008A62 */
void sor1_ending_hold(void);                                         /* $008D74 */
void sor1_ending_fade_start(void);                                   /* $008D76 */
void sor1_ending_fade(void);                                         /* $008D82 */
void sor1_ending_start_wait(void);                                   /* $008DF6 */
void sor1_ending_fade_out(void);                                     /* $008E1E */
void sor1_options_name(uint16_t add);                                /* $0011D4 */
void sor1_vram_d000_clear(void);                                     /* $007F30 */
bool sor1_options_move(void);                                        /* $0014F2 */
void sor1_player_lives_start(uint32_t player, uint32_t cell);        /* $00565C */
void sor1_options_lives(uint16_t add);                               /* $0013E6 */
void sor1_options_stage(uint16_t add);                               /* $00145A */
void sor1_wait_state_6(uint32_t object);                             /* $0072F4 */
void sor1_wait_state_8(uint32_t object);                             /* $00733A */
void sor1_object_none(uint32_t object);                              /* $00B36A */
uint8_t sor1_count_round(uint32_t counter, uint8_t first, uint8_t last); /* $010690 */

/* batch 23 */
uint32_t sor1_enemy_put(uint32_t record, uint32_t object);           /* $000C60 */
bool sor1_player_hurt(uint32_t player, uint16_t amount);             /* $00352E */
bool sor1_held_follow(uint32_t object, uint32_t list);               /* $00A378 */
void sor1_state_to_frame_4(uint32_t player);                         /* $0023D6 */
void sor1_fall_land(uint32_t object);                                /* $005CE4 */
void sor1_state_gravity_slow_fall(uint32_t player);                  /* $002AA0 */
void sor1_bonus_send(void);                                          /* $018824 */
void sor1_bonus_skip(void);                                          /* $0188BE */
void sor1_bonus_add_second(void);                                    /* $018970 */
void sor1_scores_send(void);                                         /* $018A96 */
void sor1_bonus_digits(uint32_t end, uint32_t bonus, uint16_t add);  /* $01850C */
void sor1_bonus_cells(uint32_t end, uint32_t bonus);                 /* $018500 */
uint32_t sor1_line_queue_2(uint32_t text);                           /* $01852C */

/* batch 24 */
uint32_t sor1_player_pick(uint32_t object, uint8_t over);            /* $016294 */
void sor1_bands_scroll_own(uint32_t plane);                          /* $0190E0 */
void sor1_tile_rows6_send(uint16_t tiles, uint32_t command);         /* $011518 */
void sor1_air_blow(uint32_t player);                                 /* $002198 */
void sor1_both_toward(uint32_t object);                              /* $01566E */
void sor1_both_animation(uint32_t object, uint16_t tile, uint16_t offset); /* $01572A */
void sor1_both_look(uint32_t object);                                /* $015704 */
void sor1_hurt_thrown(uint32_t object, uint16_t amount);             /* $015632 */
void sor1_bounce(uint32_t object);                                   /* $01296A */
void sor1_speed_60_2(uint32_t object);                               /* $017924 */
void sor1_speed_60_3(uint32_t object);                               /* $017928 */
void sor1_fall_break(uint32_t object);                               /* $006312 */
void sor1_tilemap_2(void);                                           /* $0125FA */
void sor1_tilemap_8(void);                                           /* $012604 */
void sor1_text_lines(uint32_t text, uint32_t to, uint32_t count);    /* $0121F2 */
void sor1_text_narrow(uint32_t text);                                /* $0121B0 */
void sor1_toward(uint32_t object);                                   /* $01401E */
void sor1_make_36_37(uint32_t object);                               /* $013CFA */
bool sor1_screen_part(uint32_t object, bool *low);                   /* $013FFC */
void sor1_hurt_by(uint32_t object, uint32_t by);                     /* $013F9A */
void sor1_thrown_away(uint32_t object);                              /* $013FB4 */
void sor1_marks_clear(uint32_t player);                              /* $012766 */

/* batch 25 */
void sor1_panel_name(uint32_t player);                               /* $005768 */
void sor1_panel_letter(uint32_t player);                             /* $0058E0 */
void sor1_fall_rest(uint32_t object);                                /* $005DEA */
void sor1_state_air_frames(uint32_t player);                         /* $00211C */
void sor1_to_depth_30(uint32_t object);                              /* $007312 */
void sor1_to_depth_58(uint32_t object);                              /* $007356 */
void sor1_second_strength_off(void);                                 /* $0109EA */
uint32_t sor1_line_send(uint32_t list);                              /* $018A50 */
void sor1_fade_in_next(void);                                        /* $0088D2 */

/* batch 26 */
void sor1_panel_send(void);                                          /* $010F80 */
void sor1_player_push_out(uint32_t player);                          /* $0051D6 */
void sor1_enemies_end(void);                                         /* $009566 */
bool sor1_go_to_place(uint32_t enemy);                               /* $009604 */
void sor1_place_beside(uint32_t enemy, uint16_t side);               /* $009648 */
uint8_t sor1_player_touch(uint32_t object, uint32_t player);         /* $00AAA0 */
bool sor1_target_meets(uint32_t object, uint16_t box);               /* $00AD04 */
bool sor1_animation_face_from(uint32_t object, uint16_t offset);     /* $00969E */
bool sor1_fall(uint32_t object, uint8_t *kind);                      /* $00973E */
void sor1_step_x_ground(uint32_t object);                            /* $009F56 */
void sor1_enemy_score(uint32_t enemy);                               /* $009E26 */

/* batch 27 */
bool sor1_next_patterns(uint32_t record);                            /* $000966 */
bool sor1_next_colours(uint32_t record);                             /* $000A66 */
void sor1_drop_held(uint32_t object);                                /* $007E54 */
bool sor1_boxes_meet(uint32_t object, uint32_t other, uint16_t other_box, uint16_t box); /* $00ABF8 */
void sor1_state_fall_3(uint32_t object);                             /* $0069B6 */
void sor1_go_by_target(uint32_t object, uint16_t beyond, uint16_t speed); /* $009800 */
void sor1_state_go(uint32_t player, uint8_t state);                  /* $002DF0 */
void sor1_pickup_give(uint32_t pickup, uint32_t player);             /* $0069E6 */
void sor1_boss_animation_face(uint32_t boss, uint16_t offset);       /* $01588A */

/* batch 28 */
void sor1_part_join(uint32_t boss, uint32_t part, uint32_t animations, uint16_t offset); /* $017238 */
void sor1_boss_face(uint32_t boss, uint32_t target);                 /* $017B0C */
void sor1_boss_stand(uint32_t boss, uint32_t target, uint32_t table); /* $017DFA */
void sor1_boss_score(uint32_t boss);                                 /* $016542 */
void sor1_enemies_beat(void);                                        /* $00949E */
void sor1_bonus_one(void);                                           /* $018804 */
void sor1_part_step(uint32_t part);                                  /* $016C60 */
void sor1_boss_animation_away(uint32_t boss, uint16_t offset);       /* $015878 */
void sor1_boss_copy(uint32_t boss);                                  /* $016BC6 */
void sor1_state_drift(uint32_t object);                              /* $00728A */
void sor1_boss_distances(uint32_t boss, uint32_t target);            /* $017AF6 */
uint32_t sor1_boss_choose(uint32_t boss, uint16_t above);            /* $015946 */
void sor1_shaker(uint32_t object);                                   /* $00B384 */
bool sor1_bounce_floor(uint32_t object);                             /* $014214 */

/* batch 29 */
void sor1_burst_step(uint32_t object);                               /* $013A7A */
void sor1_score_add_times(uint32_t end, uint16_t index, uint16_t times); /* $018324 */
void sor1_state_drift_on(uint32_t object);                           /* $007252 */

/* batch 20 */
void sor1_enigma_map(uint32_t src, uint32_t dst, uint16_t add);      /* $0082D2 */
void sor1_tiles_unpack(uint32_t list);                               /* $00A63A */
uint32_t sor1_fill32(uint32_t dst, uint32_t value);                  /* $010400 */
void sor1_planes_vblank(void);                                       /* $019DA6 */
void sor1_cells_send72(uint32_t from);                               /* $0104B2 */
void sor1_state_next(uint32_t object, uint32_t animations, uint16_t offset, uint16_t tile); /* $00B196 */
void sor1_select_send(void);                                         /* $001802 */
void sor1_state_set_kept(uint32_t player, uint8_t state);            /* $002EF2 */
void sor1_depth_stop(uint32_t player);                               /* $003B4E */
void sor1_ground_flag(uint32_t player);                              /* $003FA2 */
void sor1_frame_mark(uint32_t player);                               /* $004620 */
void sor1_player_leave(uint32_t player);                             /* $00502C */
void sor1_copy80(uint32_t from, uint32_t to);                        /* $01046C */
void sor1_time_add(uint16_t index);                                  /* $010CA8 */
void sor1_tile_rows_send4(uint32_t list, uint32_t tiles, uint16_t last); /* $010F30 */
void sor1_picture_start(void);                                       /* $0112C0 */
void sor1_time_start(void);                                          /* $0195F6 */
uint32_t sor1_plane_start(uint32_t plane, uint32_t list, uint32_t map); /* $019922 */
void sor1_table_ff4a(void);                                          /* $012832 */
void sor1_story_fade(uint32_t object, uint32_t colours);             /* $00B82C */
void sor1_colours_turn(uint32_t object);                             /* $00C58C */
void sor1_select_change(uint32_t object);                            /* $001BDC */
void sor1_byte_maps(uint32_t list);                                  /* $00A8B8 */

/* batch 21 */
void sor1_plane_draw(uint32_t plane, uint32_t map, uint32_t queue);  /* $019AF4 */
void sor1_ground_start(void);                                        /* $019BD8 */
void sor1_plane_edges(uint32_t plane, uint32_t map, uint32_t rows, uint32_t columns); /* $018B3C */
void sor1_player_clear(uint32_t player);                             /* $004104 */

/* batch 22 */
void sor1_state_air(uint32_t player);                                /* $002000 */
void sor1_state_set(uint32_t player, uint8_t state);                 /* $002C7E */

/* batch 60 */
bool sor1_enemy_walk(uint32_t object);                               /* $009E68 */
void sor1_step_x_stage(uint32_t object);                             /* $009F22 */
bool sor1_enemy_rest(uint32_t object);                               /* $0092D0 */
void sor1_ground_carry(uint32_t object);                             /* $0092C8 */
bool sor1_enemy_walk_x(uint32_t object);                             /* $009F6A */
bool sor1_enemy_walk_depth(uint32_t object);                         /* $009FE6 */
void sor1_go_to_target(uint32_t object, uint16_t speed);             /* $0097FE */
void sor1_enemies_throw(void);                                       /* $009494 */
void sor1_players_push_out(void);                                    /* $0051CC */
void sor1_vram_c000_clear(void);                                     /* $007F18 */
void sor1_vram_e000_clear(void);                                     /* $007F24 */
void sor1_letter_start_first(void);                                  /* $0088DE */
void sor1_letter_fade_first(void);                                   /* $0088E8 */
void sor1_letter_white_first(void);                                  /* $0089DE */
void sor1_letter_white_second(void);                                 /* $0089F8 */
void sor1_letter_fade_out_first(void);                               /* $0089F2 */
void sor1_credits_start(void);                                       /* $008A4C */
void sor1_ending_b930(void);                                         /* $008D6A */
void sor1_letter_start_last(void);                                   /* $008DD4 */
void sor1_letter_fade_last(void);                                    /* $008DDC */
void sor1_ending_start_wait_first(void);                             /* $008DF2 */
void sor1_vram_planes_clear(void);                                   /* $007F00 */

/* batch 50 */
void sor1_fill36(uint32_t dst, uint32_t value);                      /* $0103FE */
void sor1_fill64(uint32_t dst, uint32_t value);                      /* $0103F0 */
uint32_t sor1_fill128(uint32_t dst, uint32_t value);                 /* $0103D0 */
void sor1_object_clear_12b02(uint32_t object);                       /* $012B02 */
void sor1_copy112(uint32_t from, uint32_t to);                       /* $01045C */
void sor1_copy128(uint32_t from, uint32_t to);                       /* $010454 */
uint32_t sor1_tile_send4(uint32_t tiles);                            /* $010496 */
void sor1_sprites_before(uint32_t sprites, uint32_t count, uint8_t links); /* $010B2E */
uint32_t sor1_message_sprites(uint32_t next);                        /* $010B70 */
void sor1_panel_tiles(void);                                         /* $010E42 */
void sor1_panel_palette(void);                                       /* $011564 */
void sor1_blocks_send(void);                                         /* $01152A */
void sor1_boxes_send(void);                                          /* $012576 */
void sor1_stage_send(void);                                          /* $0114DA */
void sor1_time_step(void);                                           /* $010C88 */
void sor1_boss_bar(uint32_t slot, uint32_t cells, uint32_t table, uint8_t type); /* $011876 */
void sor1_boss_bars(void);                                           /* $0117FC */
void sor1_blink_cells(uint32_t count, uint32_t cells);               /* $0116DC */
void sor1_score_cells_1(void);                                       /* $011774 */
bool sor1_score_best(uint32_t player, uint32_t score);               /* $012730 */
void sor1_bonus_line_2(void);                                        /* $018A90 */
void sor1_bonus_lines(void);                                         /* $018A02 */

/* batch 40 */
void sor1_enigma_maps(uint32_t list);                                /* $00A82A */
uint8_t sor1_object_touch(uint32_t object, uint32_t other);          /* $00ABA4 */
uint8_t sor1_touch_find(uint32_t object, uint32_t *other);           /* $00AA34 */
uint8_t sor1_touch(uint32_t object);                                 /* $00AA22 */
uint8_t sor1_touch_other(uint32_t object);                           /* $00A932 */
int8_t sor1_enemy_hit(uint32_t enemy, uint8_t *kind);                /* $00A9BA */
void sor1_object_end(uint32_t object);                               /* $00B17E */
void sor1_object_draw(uint32_t object);                              /* $00AF46 */
void sor1_state_next_0(uint32_t object, uint32_t animations, uint16_t tile); /* $00B1D6 */
void sor1_state_next_2(uint32_t object, uint32_t animations, uint16_t tile); /* $00B1DA */
void sor1_state_next_4(uint32_t object, uint32_t animations, uint16_t tile); /* $00B1DE */
void sor1_state_next_6(uint32_t object, uint32_t animations, uint16_t tile); /* $00B1E2 */
void sor1_object_33b(uint32_t object);                               /* $00B372 */

/* batch 41 */
void sor1_story_level(uint32_t object, uint8_t line, int16_t level, uint16_t skip); /* $00B838 */
void sor1_palette_line_clear(uint16_t line);                         /* $00B7D8 */
void sor1_objects_clear(void);                                       /* $00B818 */
void sor1_title_build(void);                                         /* $00B558 */
void sor1_title_6e(uint32_t object);                                 /* $00C6E0 */
void sor1_title_6f(uint32_t object);                                 /* $00C756 */
void sor1_title_75(uint32_t object);                                 /* $00C7D0 */
void sor1_title_76(uint32_t object);                                 /* $00C846 */
void sor1_title_80(uint32_t object);                                 /* $00C89C */
void sor1_title_88(uint32_t object);                                 /* $00C8F2 */
void sor1_title_8e(uint32_t object);                                 /* $00BB58 */
void sor1_title_78(uint32_t object);                                 /* $00C924 */
void sor1_title_7a(uint32_t object);                                 /* $00C97A */
void sor1_title_7b(uint32_t object);                                 /* $00C9D0 */
void sor1_title_7c(uint32_t object);                                 /* $00CA26 */
void sor1_title_tiles(uint32_t object);                              /* $00C618 */
void sor1_title_texts(uint32_t object);                              /* $00C36E */
void sor1_title_77(uint32_t object);                                 /* $00C394 */
void sor1_title_81(uint32_t object);                                 /* $00C492 */

/* batch 30 */
void sor1_state_kept(uint32_t player, uint8_t state);                /* $002EE8 */
void sor1_state_side(uint32_t player, uint8_t state);                /* $002C74 */
void sor1_state_go_side(uint32_t player, uint8_t state);             /* $002DE6 */
void sor1_state_toward(uint32_t player, uint8_t state);              /* $002ED0 */
bool sor1_player_hit(uint32_t player);                               /* $00351E */
void sor1_state_2a22(uint32_t player);                               /* $002A22 */
void sor1_state_2a6e(uint32_t player);                               /* $002A6E */
void sor1_state_jump_armed(uint32_t player);                         /* $002158 */
void sor1_state_jump(uint32_t player);                               /* $001FC0 */
void sor1_state_leap(uint32_t player);                               /* $002100 */
void sor1_state_landed(uint32_t player);                             /* $001FE8 */
void sor1_state_landed_armed(uint32_t player);                       /* $002180 */
void sor1_state_jumping(uint32_t player);                            /* $001FDC */
void sor1_state_jumping_armed(uint32_t player);                      /* $002174 */
bool sor1_jump_begin(uint32_t player);                               /* $002FCC */
bool sor1_jump_begin_armed(uint32_t player);                         /* $003010 */
bool sor1_hold_vault(uint32_t player);                               /* $002FE4 */
bool sor1_back_blow(uint32_t player);                                /* $00322A */
bool sor1_hold_begin(uint32_t player);                               /* $003266 */
bool sor1_hold_blow(uint32_t player);                                /* $002BA8 */
bool sor1_hold_throw(uint32_t player);                               /* $002332 */
bool sor1_hold_lost(uint32_t player);                                /* $0022A4 */
bool sor1_hold_broken(uint32_t player);                              /* $002CA8 */
void sor1_state_2444(uint32_t player);                               /* $002444 */
void sor1_state_struck(uint32_t player);                             /* $002AF0 */
void sor1_knocked_up(uint32_t player);                               /* $0034CA */
void sor1_state_2b14(uint32_t player);                               /* $002B14 */
void sor1_state_2a14(uint32_t player);                               /* $002A14 */
void sor1_state_2b20(uint32_t player);                               /* $002B20 */
void sor1_state_26b0(uint32_t player);                               /* $0026B0 */
bool sor1_player_hold_off(uint32_t player);                          /* $0040A6 */
bool sor1_pick_up(uint32_t player);                                  /* $003136 */
bool sor1_strike(uint32_t player);                                   /* $003028 */
bool sor1_strike_armed(uint32_t player);                             /* $003084 */
void sor1_stand(uint32_t player);                                    /* $002CC8 */

/* batch 31 */
void sor1_player_struck(uint32_t player);                            /* $00333E */
void sor1_state_hold_behind(uint32_t player);                        /* $0022E0 */
void sor1_state_hold_front(uint32_t player);                         /* $002260 */
void sor1_state_thrown(uint32_t player);                             /* $00284A */
void sor1_state_thrown_2(uint32_t player);                           /* $0028A2 */
void sor1_state_held(uint32_t player);                               /* $002AA4 */
void sor1_state_vault(uint32_t player);                              /* $0026E2 */
void sor1_state_held_front(uint32_t player);                         /* $0024C4 */
void sor1_state_held_behind(uint32_t player);                        /* $0025B8 */
void sor1_state_slammed(uint32_t player);                            /* $00291E */
void sor1_player_beaten(uint32_t player);                            /* $0033E4 */

/* batch 33 */
void sor1_options_level(uint16_t add);                               /* $0012E4 */
void sor1_options_buttons(uint16_t add);                             /* $001370 */

/* batch 32 */
void sor1_state_stand(uint32_t player);                              /* $001F7C */
void sor1_state_wait(uint32_t player);                               /* $001F8E */
void sor1_state_walk(uint32_t player);                               /* $001FB0 */
void sor1_state_blow(uint32_t player);                               /* $00201E */
void sor1_state_last_blow(uint32_t player);                          /* $002096 */
void sor1_state_back_blow(uint32_t player);                          /* $0020EC */
void sor1_state_picking(uint32_t player);                            /* $00212C */
void sor1_state_stand_armed(uint32_t player);                        /* $002140 */
void sor1_state_walk_armed(uint32_t player);                         /* $002148 */
void sor1_state_swing(uint32_t player);                              /* $0021E6 */
void sor1_state_swing_3(uint32_t player);                            /* $00225C */
void sor1_state_to_frame_2(uint32_t player);                         /* $0023B4 */
void sor1_state_to_frame_2_2426(uint32_t player);                    /* $002426 */
void sor1_state_to_frame_3(uint32_t player);                         /* $0023B8 */
void sor1_state_frames_back(uint32_t player);                        /* $0023F8 */
void sor1_state_hold_last(uint32_t player);                          /* $002452 */

/* batch 34 */
void sor1_player_ground(uint32_t player);                            /* $003B00 */
void sor1_special_call(uint32_t player);                             /* $003FCC */
void sor1_player_enter(uint32_t player);                             /* $001E0E */
void sor1_player_again(uint32_t player);                             /* $002B48 */
void sor1_state_beaten(uint32_t player);                             /* $002B3C */
void sor1_state_life(uint32_t player);                               /* $002AE0 */
bool sor1_player_fallen(uint32_t player);                            /* $00358C */

/* batch 42 */
void sor1_type_step(uint32_t object, uint32_t text, uint16_t place, uint16_t add, uint16_t row, bool erase); /* $00BA82 */
uint32_t sor1_story_map_light(uint32_t object);                      /* $00C318 */
void sor1_story_8b(uint32_t object);                                 /* $00BD10 */
void sor1_story_8c(uint32_t object);                                 /* $00BB94 */
void sor1_story_8d(uint32_t object);                                 /* $00BB18 */
void sor1_story_87(uint32_t object);                                 /* $00BBEE */
void sor1_story_89(uint32_t object);                                 /* $00BC5C */
void sor1_story_8a(uint32_t object);                                 /* $00BCA2 */
void sor1_story_85(uint32_t object);                                 /* $00BEBA */
void sor1_story_86(uint32_t object);                                 /* $00BF00 */
void sor1_story_text(uint32_t object);                               /* $00BF76 */
void sor1_story_82(uint32_t object);                                 /* $00C114 */
void sor1_story_83(uint32_t object);                                 /* $00C17C */

/* batch 43 */
void sor1_players_text(uint32_t object);                             /* $00CA7C */
void sor1_words_lines(uint32_t object);                              /* $00CBE6 */
void sor1_words_rise(uint32_t object);                               /* $00CCE8 */
void sor1_words_left(uint32_t object);                               /* $00CD22 */
void sor1_players_show(uint32_t object);                             /* $00CD66 */
void sor1_players_apart(uint32_t object);                            /* $00CFB8 */

/* batch 44 */
void sor1_boss_chair(uint32_t object);                               /* $00B37E */
void sor1_bounce_away(uint32_t object);                              /* $00B396 */
void sor1_shot(uint32_t object);                                     /* $00B38A */
void sor1_shot_piece(uint32_t object);                               /* $00B390 */
void sor1_boss_pair(uint32_t object);                                /* $00B39C */

/* batch 48 */
void sor1_stack(uint32_t object);                                    /* $00B3BA */
void sor1_car_blow(uint32_t object);                                 /* $00B3C0 */

/* batch 61 */
void sor1_state_next_shown(uint32_t object, uint32_t animations);    /* $006ABC */
void sor1_panel_cells_off_1(void);                                   /* $005620 */
void sor1_panel_cells_off_2(void);                                   /* $00563E */
void sor1_weapon_start_5c46(uint32_t object);                        /* $005C46 */
void sor1_weapon_start_6132(uint32_t object);                        /* $006132 */
void sor1_weapon_start_620a(uint32_t object);                        /* $00620A */
void sor1_weapon_start_623a(uint32_t object);                        /* $00623A */
void sor1_weapon_start_6270(uint32_t object);                        /* $006270 */
void sor1_piece_start(uint32_t object);                              /* $0061CA */
void sor1_piece_fall(uint32_t object);                               /* $0061E0 */
void sor1_object_clear_5be2(uint32_t object);                        /* $005BE2 */
void sor1_weapon_end(uint32_t object);                               /* $005D7C */
void sor1_count_end(uint32_t object);                                /* $005DE0 */
void sor1_count_end_6368(uint32_t object);                           /* $006368 */
void sor1_frame_4_end(uint32_t object);                              /* $0063E4 */
void sor1_weapon_held(uint32_t object);                              /* $005DDE */
void sor1_weapon_lies(uint32_t object);                              /* $005C66 */
void sor1_weapon_flies(uint32_t object);                             /* $005D34 */
void sor1_weapon_throw(uint32_t object);                             /* $005D84 */
void sor1_weapon_held_breaks(uint32_t object);                       /* $00614E */
void sor1_weapon_lob(uint32_t object);                               /* $0062DA */
void sor1_weapon_lobbed(uint32_t object);                            /* $0062BA */
void sor1_bursts_make(uint32_t object);                              /* $006372 */
void sor1_pickup_start_strength(uint32_t object);                    /* $00699E */
void sor1_pickup_start_quarter(uint32_t object);                     /* $00693C */
void sor1_pickup_start_life(uint32_t object);                        /* $00695E */
void sor1_pickup_start_special(uint32_t object);                     /* $00697E */
void sor1_pickup_start_score(uint32_t object);                       /* $0068F8 */
void sor1_pickup_start_score_2(uint32_t object);                     /* $00691A */
void sor1_pickup_taken(uint32_t object);                             /* $0069CC */
uint8_t sor1_touch_side(uint32_t object, uint16_t *side);            /* $006AD0 */
void sor1_container_end(uint32_t object);                            /* $006C6E */
void sor1_passed_end(uint32_t object);                               /* $006A70 */
void sor1_untaken_end(uint32_t object);                              /* $006A66 */

/* batch 62 */
void sor1_crate_start(uint32_t object);                              /* $006B0A */
void sor1_crate(uint32_t object);                                    /* $006B34 */
void sor1_piece_falls(uint32_t object);                              /* $006C3C */
void sor1_count_47_end(uint32_t object);                             /* $006C66 */
void sor1_count_47_end_7a62(uint32_t object);                        /* $007A62 */
void sor1_box_start_6c96(uint32_t object);                           /* $006C96 */
void sor1_box_6cac(uint32_t object);                                 /* $006CAC */
void sor1_box_flies(uint32_t object);                                /* $006D0E */
void sor1_box_start_70d6(uint32_t object);                           /* $0070D6 */
void sor1_box_bounces(uint32_t object);                              /* $007104 */
void sor1_box_bounces_75ee(uint32_t object);                         /* $0075EE */
void sor1_box_7142(uint32_t object);                                 /* $007142 */
void sor1_object_start_7238(uint32_t object);                        /* $007238 */
void sor1_box_start_7382(uint32_t object);                           /* $007382 */
void sor1_box_start_745a(uint32_t object);                           /* $00745A */
void sor1_box_7392(uint32_t object);                                 /* $007392 */
void sor1_box_moves(uint32_t object);                                /* $0075E6 */
void sor1_box_start_747c(uint32_t object);                           /* $00747C */
void sor1_box_74a6(uint32_t object);                                 /* $0074A6 */
void sor1_box_start_7cce(uint32_t object);                           /* $007CCE */
void sor1_box_7cea(uint32_t object);                                 /* $007CEA */
void sor1_box_start_792e(uint32_t object);                           /* $00792E */
void sor1_box_795a(uint32_t object);                                 /* $00795A */
void sor1_touch_mark(uint32_t object);                               /* $007BCE */
void sor1_barrel_start(uint32_t object);                             /* $007546 */
void sor1_object_start_761c(uint32_t object);                        /* $00761C */
uint32_t sor1_fill128_8046(uint32_t dst, uint32_t value);            /* $008046 */
void sor1_planes_data_clear(void);                                   /* $00804C */
void sor1_palettes_clear(void);                                      /* $00805A */
void sor1_vdp_clear(void);                                           /* $007FB8 */

/* batch 51 */
void sor1_part_next(uint32_t plane);                                 /* $019570 */
void sor1_part_next_lift(void);                                      /* $018F32 */
void sor1_patterns_next(uint32_t plane);                             /* $018E3C */
void sor1_front_step(uint32_t plane);                                /* $018C22 */
void sor1_back_step(uint32_t plane);                                 /* $019332 */
void sor1_planes_step(void);                                         /* $018AF8 */
void sor1_vblank(void);                                              /* $019D16 */
void sor1_answer(uint32_t player);                                   /* $0120EC */

/* batch 52 */
void sor1_boss_animation_0(uint32_t boss);                           /* $015888 */
void sor1_boss_stand_behind(uint32_t boss, uint32_t target, uint32_t table); /* $017E22 */
void sor1_boss_part_98(uint32_t boss);                               /* $016C2E */
void sor1_boss_copy_step(uint32_t copy);                             /* $016C24 */
void sor1_boss_part_97(uint32_t boss);                               /* $01781E */
uint32_t sor1_boss_part_96(uint32_t boss);                           /* $017206 */
void sor1_both_start(uint32_t object);                               /* $01573C */
void sor1_both_dash(uint32_t object);                                /* $01577C */
void sor1_dash(uint32_t object);                                     /* $014072 */
void sor1_aim_dash(uint32_t object);                                 /* $01406E */

/* batch 35 */
void sor1_title_choice(void);                                        /* $001546 */
void sor1_select_start(void);                                        /* $001634 */
void sor1_select_mark(uint32_t mark);                                /* $0018D4 */
void sor1_select_character(uint32_t object);                         /* $001A12 */

/* batch 63 */
void sor1_weapon_5c1e(uint32_t object);                              /* $005C1E */
void sor1_weapon_6114(uint32_t object);                              /* $006114 */
void sor1_weapon_piece(uint32_t object);                             /* $0061BE */
void sor1_weapon_61f6(uint32_t object);                              /* $0061F6 */
void sor1_weapon_6226(uint32_t object);                              /* $006226 */
void sor1_weapon_6256(uint32_t object);                              /* $006256 */
void sor1_pickup_strength(uint32_t object);                          /* $006988 */
void sor1_pickup_quarter(uint32_t object);                           /* $006926 */
void sor1_pickup_life(uint32_t object);                              /* $006948 */
void sor1_pickup_special(uint32_t object);                           /* $006968 */
void sor1_pickup_score(uint32_t object);                             /* $0068E2 */
void sor1_pickup_score_2(uint32_t object);                           /* $006904 */
void sor1_box_6af4(uint32_t object);                                 /* $006AF4 */
void sor1_box_6c84(uint32_t object);                                 /* $006C84 */
void sor1_box_70c4(uint32_t object);                                 /* $0070C4 */
void sor1_box_7370(uint32_t object);                                 /* $007370 */
void sor1_box_7448(uint32_t object);                                 /* $007448 */
void sor1_box_746a(uint32_t object);                                 /* $00746A */
void sor1_box_7cbc(uint32_t object);                                 /* $007CBC */
void sor1_box_791a(uint32_t object);                                 /* $00791A */
void sor1_barrel(uint32_t object);                                   /* $007534 */
void sor1_object_760c(uint32_t object);                              /* $00760C */
void sor1_object_7214(uint32_t object);                              /* $007214 */
void sor1_short_lived(uint32_t object);                              /* $006862 */
void sor1_shadow(uint32_t object);                                   /* $006894 */
void sor1_go_sign(uint32_t object);                                  /* $0067A4 */
void sor1_drop(uint32_t object);                                     /* $006D40 */
void sor1_object_6ddc(uint32_t object);                              /* $006DDC */
void sor1_blown(uint32_t object);                                    /* $006E2A */
void sor1_blower(uint32_t object);                                   /* $006E9E */
void sor1_faller(uint32_t object);                                   /* $006F7C */
void sor1_object_71dc(uint32_t object);                              /* $0071DC */
void sor1_press_part(uint32_t object);                               /* $007C70 */
void sor1_object_7d4a(uint32_t object);                              /* $007D4A */
void sor1_object_7d7a(uint32_t object);                              /* $007D7A */
void sor1_object_7df0(uint32_t object);                              /* $007DF0 */
void sor1_object_7e20(uint32_t object);                              /* $007E20 */
void sor1_object_7644(uint32_t object);                              /* $007644 */
void sor1_object_673c(uint32_t object);                              /* $00673C */

/* batch 64 */
void sor1_police_car(uint32_t object);                               /* $00597C */
void sor1_rockets(uint32_t object);                                  /* $0063F6 */
void sor1_napalm(uint32_t object);                                   /* $00654E */
void sor1_window(uint32_t object);                                   /* $007662 */
void sor1_wall(uint32_t object);                                     /* $0077B6 */
void sor1_press(uint32_t object);                                    /* $007A6C */
void sor1_credits_load(void);                                        /* $0087C6 */
void sor1_credits_man(uint32_t object);                              /* $008E2C */

/* batch 65 */
void sor1_name_entry(uint32_t player);                               /* $0056E6 */

/* batch 66 */
bool sor1_enemy_start(uint32_t enemy);                               /* $00937A */

/* batch 54 */
uint8_t sor1_touched(uint32_t object);                               /* $0154E0 */
void sor1_touched_13ed8(uint32_t object);                            /* $013ED8 */
void sor1_boss_part_97_step(uint32_t part);                          /* $017858 */
void sor1_boss_part_96_step(uint32_t part);                          /* $017262 */
void sor1_scene_step(void);                                          /* $011B4C */
void sor1_stage_tiles(void);                                         /* $0110AC */

/* batch 55 */
void sor1_panel_join(void);                                          /* $0115CC */
void sor1_bonus_start(void);                                         /* $0181EA */
void sor1_planes_load(void);                                         /* $019848 */
void sor1_scores_screen(void);                                       /* $01260E */

/* batch 45 */
void sor1_state_next_0_fe2(uint32_t object, uint32_t animations, uint16_t tile); /* $000FE2 */
void sor1_menu_start(void);                                          /* $000FE8 */

/* batch 47 */
void sor1_ending_load(void);                                         /* $00B3C6 */
void sor1_opening_load(void);                                        /* $00B42E */

/* batch 70 */
bool sor1_enemy_reaches(uint32_t enemy);                             /* $00E102 */
bool sor1_enemy_near(uint32_t enemy);                                /* $00E0EC */
void sor1_enemy_go(uint32_t enemy);                                  /* $00E20A */
bool sor1_enemy_seizes(uint32_t enemy);                              /* $00E7B0 */
void sor1_enemy_around(uint32_t enemy);                              /* $00DBCC */

/* batch 67 */
void sor1_menu_step(void);                                           /* $00108E */

/* batch 68 */
void sor1_menu_mode(void);                                           /* $00919A */
void sor1_menu_mode_start(void);                                     /* $009170 */

/* batch 36 */
void sor1_player_frame(uint32_t player);                             /* $001C44 */

/* batch 71 */
void sor1_story_b_left(uint32_t object);                             /* $00D08E */
void sor1_story_a_right(uint32_t object);                            /* $00D0AC */
void sor1_story_line_1_up(uint32_t object);                          /* $00D112 */
void sor1_story_scene(uint32_t object);                              /* $00D150 */
void sor1_story_scene_end(uint32_t object);                          /* $00D210 */
void sor1_story_two_colours(uint32_t object);                        /* $00D2A4 */
void sor1_story_sprite_1(uint32_t object);                           /* $00D32C */
void sor1_story_sprite_2(uint32_t object);                           /* $00D362 */
void sor1_story_sprite_3(uint32_t object);                           /* $00D39C */
void sor1_story_flash_2(uint32_t object);                            /* $00D3D6 */
void sor1_story_flash_3(uint32_t object);                            /* $00D444 */
void sor1_story_flash_1(uint32_t object);                            /* $00D4B2 */
void sor1_story_flash_0(uint32_t object);                            /* $00D548 */

/* batch 80 */
void sor1_player_out(uint32_t player);                               /* $005218 */

/* batch 69 */
uint32_t sor1_objects_frame(void);                                   /* $00AD8E */
void sor1_objects_frame_all(void);                                   /* $00AE8E */
void sor1_select_mode(void);                                         /* $0092A8 */
void sor1_ending_mode(void);                                         /* $009214 */
void sor1_credits_mode_start(void);                                  /* $009250 */
void sor1_credits_mode(void);                                        /* $009278 */
void sor1_opening_mode(void);                                        /* $00904E */
void sor1_opening_mode_end(void);                                    /* $0090C8 */
void sor1_ending_mode_start(void);                                   /* $0091D4 */
void sor1_opening_mode_start(void);                                  /* $008FD0 */
void sor1_title_mode(void);                                          /* $009102 */

/* batch 49 */
void sor1_rise_step(uint32_t object);                                /* $01292E */
void sor1_bounce_step(uint32_t object);                              /* $0137CA */
void sor1_held_behind(uint32_t object, uint16_t tile, uint16_t offset, uint8_t thrown, uint8_t away); /* $013218 */
void sor1_thrown_over(uint32_t object, uint16_t tile, uint16_t offset); /* $0132B2 */
void sor1_boss_fight(uint32_t object);                               /* $00B378 */

/* batch 46 */
void sor1_boss_pair_one(uint32_t object);                            /* $00B36C */
void sor1_scores_open(void);                                         /* $009128 */

/* batch 82 */
void sor1_z80_load(void);                                            /* $01061C */
void sor1_first_screen_start(void);                                  /* $008EAC */
void sor1_select_mode_start(void);                                   /* $00927C */

/* batch 72 */
void sor1_enemy_down(uint32_t enemy);                                /* $00991A */
void sor1_enemy_struck(uint32_t enemy);                              /* $009B36 */
void sor1_enemy_out(uint32_t enemy);                                 /* $009D16 */
void sor1_enemy_held(uint32_t enemy);                                /* $00A04A */
void sor1_enemy_waits(uint32_t enemy);                               /* $00A43E */
void sor1_enemy_state_by_kind(uint32_t enemy, uint32_t states);      /* $00933C */
void sor1_enemy_out_armed(uint32_t enemy);                           /* $00D62A */
void sor1_enemy_down_armed(uint32_t enemy);                          /* $00D948 */
void sor1_enemy_type_20(uint32_t enemy);                             /* $00D606 */

/* batch 73 */
void sor1_enemy_type_23(uint32_t enemy);                             /* $00E326 */
void sor1_enemy_strikes(uint32_t enemy);                             /* $00E190 */
void sor1_enemy_runs(uint32_t enemy);                                /* $00E124 */
void sor1_enemy_type_21(uint32_t enemy);                             /* $00D99A */
void sor1_enemy_hidden(uint32_t enemy);                              /* $00DDE6 */
void sor1_enemy_type_22(uint32_t enemy);                             /* $00DD78 */
void sor1_enemy_type_26(uint32_t enemy);                             /* $00F038 */

/* batch 74 */
void sor1_enemy_type_24(uint32_t enemy);                             /* $00E4D2 */
void sor1_enemy_strikes_once(uint32_t enemy);                        /* $00EB6E */
void sor1_enemy_jumps_low(uint32_t enemy);                           /* $00EBAC */
void sor1_enemy_jumps(uint32_t enemy);                               /* $00EDD8 */
void sor1_enemy_jumps_high(uint32_t enemy);                          /* $00EE8A */
void sor1_enemy_runs_in(uint32_t enemy);                             /* $00EF0A */
void sor1_enemy_type_25(uint32_t enemy);                             /* $00E8F0 */

/* batch 75 */
bool sor1_enemy_hit_things(uint32_t enemy);                          /* $00F7C0 */
void sor1_enemy_type_27(uint32_t enemy);                             /* $00F27E */
void sor1_enemy_type_2a(uint32_t enemy);                             /* $00F7D0 */
void sor1_enemy_thing(uint32_t thing);                               /* $00FC14 */

/* batch 90 */
void sor1_first_screen_mode(void);                                   /* $008F44 */

/* batch 53 */
void sor1_boss_55_step(uint32_t boss);                               /* $00B3A2 */
void sor1_boss_56_step(uint32_t boss);                               /* $00B3A8 */
void sor1_boss_57_step(uint32_t boss);                               /* $00B3AE */
void sor1_boss_58_step(uint32_t boss, uint16_t above);               /* $00B3B4 */

/* batch 56 */
bool sor1_player_out_done(uint32_t player);                          /* $0189D6 */

/* batch 81 */
void sor1_stage_script(uint32_t drawn);                              /* $000436 */
void sor1_script_place(void);                                        /* $000CC0 */
void sor1_stage_script_start(void);                                  /* $000E5C */
void sor1_play_open(void);                                           /* $0106EA */
void sor1_play_start(void);                                          /* $010840 */
void sor1_play_frame(void);                                          /* $01087A */
void sor1_reset(void);                                               /* $000208 */

/* batch 83 */
void sor1_bonus_mode(void);                                          /* $0091CE */
void sor1_bonus_mode_start(void);                                    /* $0091A0 */

#endif
