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
/* Code at `pc` that no lifted routine holds yet: reaching it is an error. */
void sor1_outside_slice(uint32_t pc);
/* The poll of $FFFA00 at $01050C and $01051E, until the VBlank handler
 * clears it. */
void sor1_wait_vblank(void);
/* $072914, the 68000 sound driver's per-frame entry (from $01A0A2 and $01A0A8). */
void sor1_sound_driver(uint32_t entry);
/* A device access the original makes, in its order and size (1, 2 or 4). */
void sor1_dev_write(uint32_t addr, uint32_t value, uint8_t size);
uint32_t sor1_dev_read(uint32_t addr, uint8_t size);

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
bool sor1_piece_off_x(uint16_t x);                                   /* $00B0E8 */
bool sor1_piece_off_y(uint16_t y);                                   /* $00B0FE */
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

#endif
