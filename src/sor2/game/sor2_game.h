#ifndef SOR2_GAME_H
#define SOR2_GAME_H

/*
 * Streets of Rage 2 game logic as native C (master plan §5.1, M2.2b).
 *
 * The game keeps its own data structures in g_wram, the Mega Drive's 64 KiB
 * work RAM at 1:1 offsets (a 68000 address $FFxxxx is g_wram[xxxx]), so
 * object layouts, tables and counters are the original's and the host
 * parity tests compare work RAM byte for byte. Cartridge data comes from
 * CORE_US.PAK through sor2_data(); nothing here holds the cartridge.
 *
 * No 68000 state: no registers, no condition codes, no cycle counts. A
 * routine takes what its callers pass and returns only what they read.
 * Each lifted routine is tagged "@routine $XXXXXX" with its 68000 entry
 * (tools/decomp/verify_coverage.py, tools/decomp/sor2_m22b.py).
 */

#include <stdbool.h>
#include <stdint.h>

#include "sat_pak.h"
#include "sor_game_mem.h"

/*
 * SOR2_COLD_CODE, after a file's includes: the Saturn build compiles the
 * file's functions for size (-Os). It marks the files that hold none of
 * the 75 entries doing 99% of Stage 1's work (sor2_m22b.py's hot_set);
 * the gate's cold_code clause checks that list. High WRAM is the slice's
 * limit (D-115): the heap keeps 32 KiB (saturn/disc/footprint.x). Hosts
 * compile as before.
 */
#if defined(__sh__) && defined(__GNUC__) && !defined(__clang__)
#define SOR2_COLD_CODE _Pragma("GCC optimize(\"Os\")")
#else
#define SOR2_COLD_CODE
#endif

/* --- work RAM (big-endian, as the 68000 stores it) --- */

/*
 * Word accesses are at even addresses, as the 68000's must be (an odd one
 * is an address error there). The SH-2 is big-endian too, so on the Saturn
 * a word is one 16-bit access and a long two (a long may sit on any even
 * address); hosts of the other byte order assemble bytes. SOR2_CHECK_ALIGN
 * (the host parity tests) stops on an odd word address, which would fault
 * on the SH-2.
 */
#if defined(SOR2_CHECK_ALIGN)
#include <stdio.h>
#include <stdlib.h>
static inline void sor2_check_even(uint32_t addr) {
    if ((addr & 1u) != 0u) {
        fprintf(stderr, "sor2: word access at odd address $%06X\n", (unsigned)(addr & 0xFFFFFFu));
        abort();
    }
}
#else
static inline void sor2_check_even(uint32_t addr) { (void)addr; }
#endif

static inline uint8_t sor2_r8(uint32_t addr) { return g_wram[addr & 0xFFFFu]; }

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
typedef uint16_t __attribute__((may_alias)) sor2_word_t;

static inline uint16_t sor2_r16(uint32_t addr) {
    sor2_check_even(addr);
    return *(const sor2_word_t *)(const void *)&g_wram[addr & 0xFFFFu];
}

static inline void sor2_w16(uint32_t addr, uint16_t v) {
    sor2_check_even(addr);
    *(sor2_word_t *)(void *)&g_wram[addr & 0xFFFFu] = v;
}
#else
static inline uint16_t sor2_r16(uint32_t addr) {
    sor2_check_even(addr);
    const uint8_t *p = &g_wram[addr & 0xFFFFu];
    return (uint16_t)((uint16_t)p[0] << 8 | p[1]);
}

static inline void sor2_w16(uint32_t addr, uint16_t v) {
    sor2_check_even(addr);
    uint8_t *p = &g_wram[addr & 0xFFFFu];
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}
#endif

static inline uint32_t sor2_r32(uint32_t addr) {
    return (uint32_t)sor2_r16(addr) << 16 | sor2_r16(addr + 2u);
}

static inline void sor2_w8(uint32_t addr, uint8_t v) { g_wram[addr & 0xFFFFu] = v; }

static inline void sor2_w32(uint32_t addr, uint32_t v) {
    sor2_w16(addr, (uint16_t)(v >> 16));
    sor2_w16(addr + 2u, (uint16_t)v);
}

static inline uint16_t sor2_be16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] << 8 | p[1]); }

static inline uint32_t sor2_be32(const uint8_t *p) {
    return (uint32_t)sor2_be16(p) << 16 | sor2_be16(p + 2);
}

/* --- data at a 68000 address: cartridge (CORE_US.PAK and the stage's packs) or work RAM --- */

/* `len` bytes the game reads at `addr`: work RAM for $FF0000 and up, else the
 * cartridge bytes CORE_US.PAK holds. An address no pack holds is a fault the
 * port must not hide (rule 2): sor2_data() halts on the diagnostic screen on
 * the Saturn, and the host tests record it. Never NULL. */
const uint8_t *sor2_data(uint32_t addr, uint32_t len);

/* The cartridge behind the packs (M2.3-region): true for the JP/EU one,
 * whose three changed routines ($00049A, $00574C, $00897E) run their extra
 * code (INV-002 §2). `g_sor2_lock_bypass`: Europe at 60 Hz passes the
 * JP/EU region lock (D-132). The platform sets both before the reset. */
extern bool g_sor2_jpeu, g_sor2_lock_bypass;
/* The options offer VERY EASY and MANIA without the cartridge's button code
 * (Colin, 2026-12-26). The Saturn sets it; host runs keep the cartridge's list. */
extern bool g_sor2_all_levels;
/* sor2_data without the fault: NULL when nothing holds all `len` bytes. */
const uint8_t *sor2_data_or_null(uint32_t addr, uint32_t len);
/* sor2_data without the fault: NULL when nothing holds all `len` bytes. */
const uint8_t *sor2_data_or_null(uint32_t addr, uint32_t len);

/* Open CORE_US.PAK (`size` bytes at `blob`, which must stay in place) for
 * sor2_data: sat_spak_open, then sor2_data's page directory. */
sat_spak_result_t sor2_open_core(const void *blob, uint32_t size);

/* Open one more pack the stage loaded (up to 16; it must stay in place):
 * sor2_data searches it after CORE_US.PAK. sor2_close_packs forgets them
 * all, before the next stage's packs are loaded over them. */
sat_spak_result_t sor2_open_pack(const void *blob, uint32_t size);
void sor2_close_packs(void);
/* Replace the open packs with these (already opened, sat_spak_open). */
void sor2_set_packs(const sat_spak_t *const *packs, uint32_t n);
/* Called on a lookup that found nothing; true when the packs changed
 * (then the lookup is tried again). Default: false. */
bool sor2_pack_miss(void);

/* The LZ stream that starts at cartridge address `addr`, as the stage's
 * packs hold it, unpacked at build time (tools/pack/sor2_lz.py): its bytes,
 * their count in `size` and the stream's packed length in `packed`. NULL
 * when no loaded pack holds a stream starting there. */
const uint8_t *sor2_unpacked(uint32_t addr, uint32_t *size, uint32_t *packed);
/* sor2_unpacked over the loaded packs only: no slot, no load on a miss. */
const uint8_t *sor2_unpacked_resident(uint32_t addr, uint32_t *size, uint32_t *packed);

/* --- platform boundary: provided by the build, not lifted --- */

/*
 * A device read the original makes, in its order and size: the pads
 * ($A10003/$A10005, after the TH line written through sor2_dev_write), the
 * version register $A10001, the Z80 bus grant $A11100, the VDP status
 * port. The Saturn build answers from its I/O shim (pads from the SMPC, a
 * US console, the bus always granted, the VDP never busy). Host parity
 * gives the reference's synthetic answers to both runs (@device-reads)
 * and compares the reads with the writes, in order.
 */
uint32_t sor2_dev_read(uint32_t addr, uint8_t size);

/*
 * Code at `pc` that the original reaches through a dispatch table but the
 * M2.2b slice (Stage 1, research/m2.2b-sor2-slice.md) never runs, so it is
 * not lifted yet: a state or kind no Stage 1 route takes. The Saturn build
 * stops there with the address on screen; host parity counts it as a
 * failed replay. Lifting the handler removes the call.
 */
void sor2_outside_slice(uint32_t pc);

/*
 * The wait for the next frame inside $001A18 (from $001A4E): the original
 * has set $FFFC10 = 3 and $FFFC4B = 0 and polls, interrupts on, until the
 * VBlank handler clears $FFFC10. $001A5E's wait ($FFFC10 = 2, polled at
 * $001A6C) is the same boundary. The Saturn build returns once its VBlank
 * work for the frame is done. Host parity cannot replay a VBlank: a replay
 * that reaches this ends there, on both sides, and is compared up to it
 * (tests/parity/sor2_boundary.c).
 */
void sor2_wait_vblank(void);

/*
 * $040008, the 68000 sound driver's request entry (D0.W, every other
 * register kept). Host parity runs the cartridge's driver for it
 * (tests/parity/sor2_boundary.c), so work RAM matches the reference; the
 * Saturn build answers it with sat_audio.
 */
void sor2_sound_request(uint16_t request);

/*
 * $040000 and $040004, the sound driver's two per-frame entries, which the
 * VBlank handler calls in that order (each saves every register). Host
 * parity runs the cartridge's driver; the Saturn build answers with
 * sat_audio (nothing in Streamed mode).
 */
void sor2_sound_driver(uint32_t entry);

/*
 * A write to a device port, as the original makes it: the VDP's data port
 * $C00000 and control port $C00004 (HUD text, score and bars), with the
 * original's size (1, 2 or 4) and in its order. Host parity logs them and
 * compares the log with the reference's bus writes; the Saturn build turns
 * them into VDP2 updates (the renderer subset); the Z80 bus and I/O port
 * writes go to its I/O shim. Z80 RAM stays outside lifted code.
 */
void sor2_dev_write(uint32_t addr, uint32_t value, uint8_t size);
static inline void sor2_vdp_data(uint16_t v) { sor2_dev_write(0xC00000u, v, 2u); }

/* `n` words to the VDP data port, big-endian at `be`: n sor2_vdp_data
 * calls, in order. A build may give a faster one (the Saturn's decoder
 * takes a stretch at a time); the weak default here makes the calls. */
void sor2_vdp_data_words(const uint8_t *be, uint32_t n);
static inline void sor2_vdp_ctrl(uint16_t v) { sor2_dev_write(0xC00004u, v, 2u); }
static inline void sor2_vdp_ctrl32(uint32_t v) { sor2_dev_write(0xC00004u, v, 4u); }

/* --- lifted routines --- */

/* $020D0E: append one object's sprites to the sprite buffer at $FFEC80. */
void sor2_build_sprites(uint32_t obj);
/* $021F6A: sort the fourteen large objects' draw order at $FFFCE0. */
void sor2_sort_draw_order(void);
/* $020DF4: one animation tick for one object. */
void sor2_animate(uint32_t obj);
/* $021E98: an object's effect sprite and its countdown. */
void sor2_effect_sprite(uint32_t obj);
/* $021DD8: one fixed marker sprite for an object. */
void sor2_marker_sprite(uint32_t obj);
/* $010F0C: move an object by its speed; returns the Y position written. */
uint32_t sor2_move_by_speed(uint32_t obj);
/* $00EDDC: move an object by its velocity inside the stage's walkable area. */
typedef struct {
    uint8_t clamped; /* $FF when X was clamped (the original's D5.B) */
    uint8_t on_edge; /* $FF when an edge set X (D3.B) */
    uint16_t d6;     /* D6.W: the row's flags, or its +$04/+$0A when moving up */
    uint16_t d7;     /* D7.W: $FFFC44 * 8 */
} sor2_area_t;
/* D3.B, D6.W, D7.W, A6 and D2 as a routine leaves them, for a later
 * routine that reads them (the stage frame's area flow keeps D6, D7 and A6
 * at $FFFC32-$FFFC39; the background scroll $003616 writes D2.W). A
 * routine passes on the fields of `in` it does not change. D2 is set by
 * the camera ($00385C: its low word), the plane draws ($003BE0, $003CCA:
 * all of it), the enemy bars ($001DAE) and the background handlers (low
 * words); the player and item passes do not model it. */
typedef struct {
    uint8_t d3;
    uint16_t d6;
    uint16_t d7;
    uint32_t a6;
    uint32_t d2;
    uint8_t loose; /* SOR2_LOOSE_*: what an enemy handler left, not modelled */
} sor2_left_t;
enum {
    SOR2_LOOSE_D6_D7 = 0x01u, /* an enemy handler ran after the last area move */
    SOR2_LOOSE_A6 = 0x02u,    /* a palette handler ($01446A, $014A42, $014E16) ran */
    SOR2_LOOSE_D2 = 0x04u,    /* D2.W is what the item pass ($010AF0) left, not modelled */
};
sor2_area_t sor2_move_in_area(uint32_t obj);
sor2_area_t sor2_enemy_walk_step(uint32_t self, uint16_t anim);
/* $0053EA: do two objects overlap in depth (the original's C flag)? */
bool sor2_depth_overlap(uint32_t a, uint32_t b);
uint32_t sor2_find_touching(uint32_t self);
/* $004B18, with the D3.B its last $0053EA leaves (`*d3` kept when none runs). */
uint32_t sor2_find_touching_d3(uint32_t self, uint8_t *d3);
uint32_t sor2_find_grab(uint32_t self);
uint32_t sor2_place_linked(uint32_t obj, uint32_t d2);
uint32_t sor2_object_pass(uint32_t d2);
uint16_t sor2_count_enemies(void);
typedef struct {
    bool found;      /* a player in play (the original's C clear) */
    uint32_t target; /* the player object (A0) */
    uint16_t dist;   /* |dX| + |dY| (D0.W) */
    uint16_t dx;     /* |dX| (D2.W) */
    uint16_t dy;     /* |dY| (D3.W) */
    uint8_t dirs;    /* D1: bit 0 not to the left, 1 not above, 2 facing differs */
} sor2_target_t;
sor2_target_t sor2_pick_target(uint32_t self);
sor2_target_t sor2_pick_target_strict(uint32_t self);
void sor2_type6c_timer(void);
/* $010DB8: bring an object down to its shadow; off screen, it leaves play. */
void sor2_drop_to_shadow(uint32_t self);
/* $0048E6: an object's attack box for its animation frame. */
typedef struct {
    uint16_t reach_x;   /* X reach, also at +$62 (the original's D1.W) */
    uint16_t reach_y;   /* depth reach, also at +$64 (D2.W) */
    uint16_t hit_sound; /* the hit's sound request (D7.W), when a reach is nonzero */
} sor2_attack_t;
sor2_attack_t sor2_attack_box(uint32_t self, uint8_t d3);
/* $005736: free slot n at $FFFA00; returns the slot. */
uint32_t sor2_free_slot(uint8_t n);
/* $00570A: free the chain of slots an object links to through +$1F. */
void sor2_free_slot_chain(uint32_t self);
/* $00C61E: an object waiting to enter play. */
void sor2_wait_to_enter(uint32_t self);
/* $00F81A: is a depth distance within twice the two half depths (C)? */
bool sor2_depth_within(uint16_t d, uint16_t half_a, uint16_t half_b);
/* $011BA2: knock off the object linked at +$34. */
void sor2_knock_off_linked(uint32_t self);
/* $001B3C: redraw a player's score when its +$99 is set. */
void sor2_draw_score(uint32_t self);
/* $001AFC: write a zero-terminated string to a VDP port. */
void sor2_draw_text(uint32_t str, uint32_t port);
/* $001B0C: a tall digit (two tiles) at a VDP write command. */
void sor2_draw_tall_digit(uint16_t digit, uint32_t cmd);
/* $001CE8: a player's HUD panel: name, face and health bar. */
void sor2_draw_panel(uint32_t self, uint32_t tiles);
/* $001CC4: a player's lives digit, then its panel. */
void sor2_draw_lives(uint32_t self);
/* $001CA6: the stage timer. */
void sor2_draw_timer(void);
/* $001BB8: add points to a player's score; extra lives. */
void sor2_add_score(uint32_t self, uint32_t points);
/* $00E610, $00E624: is player 1, player 2 in play (the original's C clear)? */
bool sor2_player1_in_play(void);
bool sor2_player2_in_play(void);
/* A slot search's result: found (C clear) and the slot (A0). */
typedef struct {
    bool found;
    uint32_t obj;
} sor2_slot_t;
/* $00E356: take a free effect slot at $FFFA60. */
sor2_slot_t sor2_take_effect_slot(void);
/* $00E410: take a free enemy object, $FFF600 or $FFF500 down to $FFF100. */
sor2_slot_t sor2_take_enemy_slot(void);
/* $00E44C: take the enemy object $FFF100 when free. */
sor2_slot_t sor2_take_last_enemy_slot(void);
/* $010A4E: reset the stage's item, player and effect objects. */
void sor2_reset_objects(void);
/* $001808: load colours into the palette buffer at $FFEC00. */
void sor2_load_palette(uint32_t src);

/* $0030C0: decompress an LZ stream to work RAM; returns both ends. */
typedef struct {
    uint32_t src; /* past the stream's final flag byte (the original's A0) */
    uint32_t dst; /* past the output (A1) */
} sor2_lz_t;
sor2_lz_t sor2_decompress(uint32_t src, uint32_t dst);
/* $00E5CA: a new enemy's position (16.16 X and Y) from its script's. */
typedef struct {
    uint32_t x, y;
} sor2_pos_t;
sor2_pos_t sor2_spawn_position(uint32_t x, uint32_t y);

/* $004CBE: an attack's hit test (d3: the caller's D3.B, $0048E6's height). */
void sor2_hit_test(uint32_t self, uint8_t d3);
uint16_t sor2_hit_test_d6(uint32_t self, uint8_t d3);
/* $00513A: a thrown object's hit test. */
void sor2_thrown_hit(uint32_t self);

/* $00AE96: Axel's special, player state $24 of kind 2 (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_special_axel(uint32_t self, uint8_t d3);
/* $00AFF8: Blaze's special, player state $24 of kind 4. */
void sor2_special_blaze(uint32_t self, uint8_t d3);
/* $00C900: a kind-4 object's leap. */
void sor2_leap_kind4(uint32_t self);
/* $00C9B4: a kind-2 object's leap. */
void sor2_leap_kind2(uint32_t self);
/* $00D132: being thrown, offsets by self's animation or the thrower's kind. */
void sor2_follow_throw_by_anim(uint32_t self);
/* $00D356: being thrown, offsets by the thrower's kind. */
void sor2_follow_throw(uint32_t self);

/* $00541A: an object's hit reaction; true when it is taken (the original
 * returns past its caller, which must return at once). No spec of its own. */
bool sor2_hit_reaction(uint32_t self);
/* $00552C: an object's held or holding reaction; true as $00541A. */
bool sor2_hold_reaction(uint32_t self);
/* $00497C: the player picks up an item or weapon it touches (C). */
bool sor2_pick_up(uint32_t self);
/* $00BD06: the player standing or walking, with its buttons (D7.W). */
void sor2_player_walk(uint32_t self, uint16_t buttons);

/* $001A18: wait for frames + 1 frames (object pass, sprite queue end, VBlank). */
void sor2_wait_frames(uint16_t frames);
/* As $001A18, returning the A6 and D6.W it leaves (`in` for the rest). */
sor2_left_t sor2_wait_frames_left(uint16_t frames, sor2_left_t in);
/* $007E9C: a player enters play (drops in; its panel), or its panel blanked. */
void sor2_player_enter(uint32_t self);
/* $00B776: a player joins (the other player `other` in A1). */
void sor2_player_join(uint32_t self, uint32_t other);
/* $00B558: a player out of the game, waiting for start (buttons D7.W). */
void sor2_player_wait_start(uint32_t self, uint32_t other, uint16_t buttons);
/* $00BC80: a player as the stage timer runs out. */
void sor2_player_timer_out(uint32_t self);
/* $00C2B6: a player knocked down (buttons D7.W). */
void sor2_player_knocked_down(uint32_t self, uint16_t buttons);
/* $0018D0: count + 1 colours from src into $FFEC00 + offset, darkened by level & 7. */
void sor2_fade_palette(uint32_t src, uint16_t offset, uint16_t level, uint16_t count);

/* $000800: one player's buffered A press, double tap to run and held B (timers: A0). */
void sor2_pad_player(uint32_t timers, uint8_t pressed, uint32_t pad, uint32_t player);
/* $00089E: feed the pads from the demo's recorded streams while a demo plays. */
void sor2_demo_input(void);
/* $0007C8: the pads for the frame: demo, the players' copies, buffered presses. */
void sor2_pad_frame(void);
/* $0011E4: a VBlank mode handler with nothing to do. */
void sor2_vblank_idle(void);
/* $010F6C: take a free item object at $FFF700. */
sor2_slot_t sor2_take_item_slot(void);

/* $001688, $0016A2, $0016B8: clear the first sprite, the first H scroll
 * long and VSRAM (VDP port writes). */
void sor2_clear_sprites(void);
void sor2_clear_hscroll(void);
void sor2_clear_vscroll(void);

/* $00E21A: the section's object script from record `rec`; returns where it stopped. */
uint32_t sor2_place_script(uint32_t rec);

/* $00DF6E: one of the section's enemy scripts from record `rec`; returns where it stopped.
 * `d3` is the D3.B in and out. */
uint32_t sor2_enemy_script(uint32_t rec, uint8_t *d3);

/* $0015F4: the VDP's registers at a screen change (PAL: 30 rows). */
void sor2_vdp_init_regs(void);
/* $00ADB0: a special (A; state $24, or $28 with Left or Right held)
 * from the ground with the buttons (D7.W) when able; true
 * when taken (the original returns past its caller). No spec of its own. */
bool sor2_special_if_able(uint32_t self, uint16_t buttons);
/* $00AEF4: an attack that moves with the held direction (+$4B). */
void sor2_moving_attack_state(uint32_t self, uint8_t d3);
/* $00B0AA: a leaping attack. */
void sor2_leap_attack_state(uint32_t self, uint8_t d3);
/* $00C0F2: the jump, with its buttons (D7.W). */
void sor2_jump_state(uint32_t self, uint8_t d3, uint16_t buttons, uint16_t *d6);
/* $00C25E: the reel after a hit (state 4), with its buttons (D7.W). */
void sor2_hit_reel_state(uint32_t self, uint16_t buttons);
/* $00C468: a combo hit. */
void sor2_combo_attack_state(uint32_t self, uint8_t d3);
/* $00C836: stand again after a leap or a hold (inside $00C900 and others). */
void sor2_leap_done(uint32_t self);
/* $00C77C, $00C86C: held facing the holder, from behind, with the buttons (D7.W). */
void sor2_held_facing_state(uint32_t self, uint16_t *d6, uint16_t *d7);
void sor2_held_behind_state(uint32_t self, uint16_t *d6, uint16_t *d7);
/* $00C58E: kneeing a held enemy (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_knee_state(uint32_t self, uint8_t d3);
/* $00C5E6: a hold's last blow (d3 as $00C58E). */
void sor2_hold_blow_state(uint32_t self, uint8_t d3);
/* $00CA26, $00CC48: holding an enemy face to face, from behind, with the buttons (D7.W). */
void sor2_hold_front_state(uint32_t self, uint16_t buttons);
void sor2_hold_behind_state(uint32_t self, uint16_t buttons, uint16_t *d6);

/* $0019DC: read one pad port into its held and pressed bytes. */
void sor2_read_pad(uint32_t port, uint32_t pad);
/* $0019CC: read both pads into $FFFC08 and $FFFC0A. */
void sor2_read_pads(void);
/* $0019AE: read both pads with the Z80 off the bus. */
void sor2_read_pads_z80_off(void);
/* $00191C: upload the palette to CRAM by DMA when $FFFC4B is set. */
void sor2_upload_palette(void);
/* $00093E: the in-game VBlank mode handler (pads, scroll, palette cycle). */
void sor2_vblank_game(void);
/* $0016F6: a VDP DMA fill of len + 1 bytes of VRAM with zero from the write command cmd. */
void sor2_vram_fill(uint32_t cmd, uint16_t len);
/* $0016D4, $0016E0, $0016EC: clear the window ($D000), plane A ($C000), plane B ($E000). */
void sor2_clear_window(void);
void sor2_clear_plane_a(void);
void sor2_clear_plane_b(void);
/* $001666: clear the screen's VRAM tables and the palette buffer. */
void sor2_clear_vram(void);
/* $00164C: clear CRAM's first colour, the scroll, then as $001666. */
void sor2_clear_screen(void);
/* $001C40: the HUD tile base and the font's DMA to VRAM $F000. */
void sor2_load_font(void);

/* $0017D0: a map of tile words at cmd; returns the end of the words. */
uint32_t sor2_draw_tile_map(uint32_t src, uint32_t cmd, uint16_t cols, uint16_t rows);
/* $001AF2: a string record: its VDP write command, then the text. */
void sor2_draw_text_at(uint32_t rec);
/* $001824, $001884: fade count + 1 colours at src in (level 7 to 0) or out (0 to 7), delay + 1 frames a step. */
void sor2_fade_in(uint32_t src, uint16_t offset, uint16_t count, uint16_t delay);
void sor2_fade_out(uint32_t src, uint16_t offset, uint16_t count, uint16_t delay);
/* $003252: a layer's X scroll from $FFFC11's base and half the stage's. */
void sor2_layer_scroll_half(void);
/* $008F36, $008F2C: three BCD bytes as six digit tiles to a port; at a VDP command. */
void sor2_draw_bcd6(uint32_t bcd, uint32_t port);
void sor2_draw_bcd6_at(uint32_t bcd, uint32_t cmd);
/* $008ED6: a bonus count's step down by 100 (C: still counting or skipped). */
bool sor2_tally_step(uint32_t end);

/* $007EF6: a player enters the next area (walks in, or drops in as $007E9C). */
void sor2_player_next_area(uint32_t self);
/* $008812: fade the screen to black (the caller's D6, D7, A6 kept at $FFFC32-$FFFC39). */
uint32_t sor2_screen_fade_out(uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2);
/* $0099F0: a stage script command: $FFFA40 = $E0 and the area's palette ($0018D0). */
void sor2_script_area_palette(uint32_t src, uint16_t offset, uint16_t level, uint16_t count);
/* $00839C: an area end with nothing to do. */
void sor2_area_end_none(void);
/* $008496: a player's mark at the area's end; true when in the game (D7.B = $FF). */
bool sor2_mark_player(uint32_t self, uint32_t mark);
/* $008D9A: the title letters fly into a row. */
uint32_t sor2_title_letters_in(void);
/* $00907C: the stage title: letters in, a pause, letters out. */
void sor2_stage_title(void);
/* $00B5E0: a joining player chooses a character (other: A1, buttons: D7.W). */
uint32_t sor2_player_select(uint32_t self, uint32_t other, uint16_t buttons, uint32_t a6);
/* $00F6D0: unpack an LZ stream (A0) for a DMA to VRAM by the command D0 in VBlank. */
void sor2_load_graphics(uint32_t src, uint32_t cmd);
/* $00DE6A: the section's header (a new section), object and enemy scripts, and its end. */
uint8_t sor2_section_scripts(uint8_t d3);
/* $00DD12: reset the six enemy objects at $FFF100 and the section state. */
void sor2_reset_enemies(void);
/* $00F6B8: the next random word ($FFFCDA). */
uint16_t sor2_random(void);
/* $00F686, $00F6A0: a random number below n & $FF, below n (0 for 0). */
uint16_t sor2_random_below8(uint16_t n);
uint16_t sor2_random_below(uint16_t n);
/* $00F06A: every eighth frame, face as bit 0 of dirs (D1.W from $00F234). */
void sor2_face_target_every8(uint32_t self, uint16_t dirs);
/* $00F130, $00F1E8: an enemy's move kind 1, kind 5 (+$CE and its timings). */
void sor2_enemy_move1(uint32_t self);
void sor2_enemy_move5(uint32_t self);
/* $00F0E0: draw an enemy's next move kind; true (C) when none is drawn. */
bool sor2_enemy_choose_move(uint32_t self);
/* $00F496: one of eight ways toward the target (D0). */
uint16_t sor2_enemy_way8(uint32_t self);
/* $00F520: a way toward the target from the table at $00F5A2 (pick: D0.B). */
uint16_t sor2_enemy_way16(uint32_t self, uint8_t pick);
/* $00F5B2: how an enemy stands off its target (base: D0.W). */
typedef struct {
    bool found;   /* a target (the original's C clear) */
    uint16_t way; /* D0.W: -1 at the distance, else 2 or 6 */
} sor2_stand_off_t;
sor2_stand_off_t sor2_enemy_stand_off(uint32_t self, uint16_t base);
/* $003BE0, $003CCA: the plane column, row (D4.W `below` the camera) coming
 * into view, from the stage's map list `maps` (A0) at VDP command `cmd` (D5);
 * they return the registers they leave (column: D6, A6; row: D3, D6, D7, A6). */
sor2_left_t sor2_draw_column(uint32_t maps, uint32_t cmd, sor2_left_t in);
sor2_left_t sor2_draw_row(uint32_t maps, uint16_t below, uint32_t cmd, sor2_left_t in);
/* $00385C: scroll the camera up and left after the players; draw what comes
 * into view (returns the registers the draws leave). */
sor2_left_t sor2_scroll_camera(sor2_left_t in);

/* $001D3E: the health bar part of $001CE8 (no entry of its own; $0077D4 jumps to it). */
void sor2_draw_bar(uint32_t self, uint32_t tiles);
/* $0077D4: a player's shown life a step toward its life; returns the D3.B it leaves. */
uint8_t sor2_life_step(uint32_t self, uint8_t d3);
/* $001DCC, $001DAE: a player's view of the enemy it fights (VDP command D1,
 * face tile D2.W); both players' (returns D3, D7, A6 as the bars leave them). */
void sor2_enemy_bar(uint32_t player, uint32_t cmd, uint16_t tile);
sor2_left_t sor2_enemy_bars(sor2_left_t in);
/* $010FC8: place `obj` (A0) at the shadow of `self` (A2), offset by D0, D1, facing as self. */
void sor2_place_at_shadow(uint32_t obj, uint32_t self, uint32_t dx, uint32_t dy);
/* $011004: `obj`'s animation `anim`, facing as `self`; returns it with bit 0 clear (D0.W). */
uint16_t sor2_anim_with_facing(uint32_t obj, uint32_t self, uint16_t anim);
/* $010C28: an item on the ground: off screen it leaves play; hit, it is knocked off. */
void sor2_item_on_ground(uint32_t self);
/* $004FB2: an enemy's attack against the players (d3: the caller's D3.B, for $0048E6). */
void sor2_enemy_hit_test(uint32_t self, uint8_t d3);
/* $0076EE: the floor that pushes objects on stage $0C, sections 0-2. */
void sor2_floor_push(void);
/* $023564: the story screens' (intro, ending) VBlank work. */
void sor2_story_vblank(void);
/* $02383A: num / den as 16.16 (num when den is 0). */
uint32_t sor2_div_fixed(uint16_t num, uint16_t den);
/* $023902: the story's colours faded at 7 - level into the palette buffer. */
void sor2_story_fade(uint32_t pal, uint16_t level);
/* $023864, $0238B0: one frame of the story's fade in, fade out. */
void sor2_story_fade_in_step(void);
void sor2_story_fade_out_step(void);
/* $023504: the story's next scene when its object has passed. */
void sor2_story_next_scene(void);
/* $023776: one step of the story's colour cycle; returns the entry's next word. */
uint32_t sor2_story_cycle_colour(void);
/* $022AFE: the story's animated tile, one frame. */
void sor2_story_animate_tile(void);

/* $022F10: a tile map to the VDP, rows + 1 of cols + 1 words plus tile_add. */
void sor2_story_draw_map(uint32_t src, uint32_t cmd, uint16_t cols, uint16_t rows, uint16_t tile_add);
/* $0234CE: move one of the intro's objects by its speeds. */
void sor2_story_move_object(uint32_t self);
/* $023A48, $023A2E: the story's 15 colours to dst; into palette lines 2 and 3. */
void sor2_story_copy_colours(uint32_t dst);
void sor2_story_colours(void);
/* $023A62: reset the story text's scroll (speeds by console region). */
void sor2_story_text_reset(void);
/* $02449A: clear the story text's map and slots. */
void sor2_story_text_clear(void);
/* $0242BE: a Japanese character (2x2 tiles; a kanji through a glyph slot) at plane A `vram`. */
void sor2_kanji_put(uint16_t c, uint16_t vram);
/* $024282: a Japanese string (words, 0 ending it) from plane A `vram`, 4 bytes a character. */
void sor2_kanji_put_string(uint32_t str, uint16_t vram);
/* $0244C0: free the glyph slots of the row $FF9035. */
void sor2_kanji_free_row(void);
/* $02453E: the story's palette record. */
void sor2_story_palette(void);
/* $024016: a text row below the first line, wrapped at 32. */
uint16_t sor2_story_text_row(uint16_t row);
/* $024456: one character tile at a VRAM address. */
void sor2_story_put_char(uint16_t c, uint16_t vram);
/* $02422A: a text line's indent (by console region). */
uint16_t sor2_story_text_indent(uint32_t str);
/* $00D6C8: a player moves by its speed, kept inside the screen and walls
 * (returns D6.W from the Y move's wall test, D7.W = $FFFC44 * 8). */
sor2_left_t sor2_player_move_bounded(uint32_t self, sor2_left_t in);
/* $00B4CC: a player's frame: pause, timer, state handler, score, move
 * (other: A1, buttons: D7.W, in.d3: the caller's D3.B; returns $00D6C8's). */
sor2_left_t sor2_player_tick(uint32_t self, uint32_t other, uint16_t buttons, sor2_left_t in);
/* $00B44E: a player's frame while it moves freely (as $00B4CC, unbounded). */
void sor2_player_tick_free(uint32_t self, uint32_t other, uint16_t buttons, uint8_t d3);
/* $00B44E, returning the D6.W its state handler leaves (`d6` when it sets
 * none) and, in `d7`, the D7.W (the buttons, unless the handler masks them). */
uint16_t sor2_player_tick_free_d6(uint32_t self, uint32_t other, uint16_t buttons, uint8_t d3, uint16_t d6,
                                  uint16_t *d7);
/* $001A5E: wait for frames + 1 frames ($FFFC10 = 2, no object pass). */
void sor2_wait_frames_bare(uint16_t frames);
/* $00EADE, $00EAEA: an enemy's cry by kind (the first or second byte). */
void sor2_enemy_cry(uint32_t self);
void sor2_enemy_cry2(uint32_t self);
/* $00EF62: a defeat scores for the hitter +$8A when it is a player. */
void sor2_enemy_defeat_score(uint32_t self);
/* $00E752: a boss falls and brings the other enemies down with it. */
void sor2_enemies_fall(uint32_t self);
/* Enemy state handlers ($00DD9E's tables; the enemy in A2). */
void sor2_enemy_defeated(uint32_t self);             /* $00E7E0, state 6 */
void sor2_enemy_blink_out(uint32_t self);            /* $00E692, state 8 */
void sor2_enemy_wait_wake(uint32_t self);            /* $00E63E */
/* $00E63E, returning the D3.B it leaves (`d3`, or what $00F234 leaves). */
uint8_t sor2_enemy_wait_wake_d3(uint32_t self, uint8_t d3);
/* The D3.B $00F234 leaves: |dY|'s low byte, $FF with no player in play. */
uint8_t sor2_target_d3(sor2_target_t t);
void sor2_enemy_hit_reel(uint32_t self);             /* $00E908, state 4 */
void sor2_enemy_knocked_down(uint32_t self);         /* $00E964, state $0A */
void sor2_enemy_hold_free(uint32_t self);            /* $00EC22 */
void sor2_enemy_held_facing(uint32_t self);          /* $00EBB0, state $0C */
void sor2_enemy_held_behind(uint32_t self);          /* $00EC54, state $0E */
void sor2_enemy_follow_throw_by_anim(uint32_t self); /* $00EC9E, state $10 */
void sor2_enemy_follow_throw(uint32_t self);         /* $00ED46, state $12 */
void sor2_enemy_attack(uint32_t self, uint8_t d3);   /* $00F03A (d3: the dispatcher's D3.B) */
/* $00E390: the number of free effect slots of the thirteen at $FFFA60 (D0.W). */
uint16_t sor2_count_free_effects(void);
/* $00E45E: an object rebuilt from its record +$33 at $1F0CEE ($010D0C's tail). */
void sor2_object_from_record(uint32_t self);
/* $00F212: move kind 6 (+$CE = 6; clears C). */
void sor2_enemy_move6(uint32_t self);
/* $00F800: obj (A3) within self's (A2) depth reach (the original's C). */
bool sor2_depth_test(uint32_t self, uint32_t obj);
/* $00F736: the first object at $FFF700 self can ride (found: C; obj: A3). */
sor2_slot_t sor2_find_ride(uint32_t self);
/* $00E526: every enemy in play knocked down at once ($00DD8A, $FFFC4D). */
void sor2_enemies_knock_all(void);

/* $0016C2: the VDP write command cmd (D5), then word (D6.W) count + 1 times (D7.W). */
void sor2_vdp_fill_words(uint32_t cmd, uint16_t word, uint16_t count);
/* $0080B0: a player's panel blanked (four rows from +$74 - $00060000). */
void sor2_panel_blank(uint32_t self);
/* $0083E8: a player at an area's end: health kept (C clear), a life used
 * and entered again, or the game over (both C set). */
typedef enum {
    SOR2_LIFE_KEPT = 0,
    SOR2_LIFE_USED = 1,      /* $007E9C ran: D6.W = $0780, D7.W = $FFFF */
    SOR2_LIFE_GAME_OVER = 2, /* $00B988 ran */
} sor2_life_t;
sor2_life_t sor2_end_life(uint32_t self);
/* $0084C0: both players' health topped up at an area's end; true when one entered again. */
bool sor2_end_health(void);
/* $008510, $008506: an area's end: health, fade out, objects cleared (the
 * dispatcher's D6.W, D7.W, A6 for $008812); $008506 after sound request 1. */
uint32_t sor2_end_fade(uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2);
uint32_t sor2_end_fade_sound(uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2);
/* $006A0C: one player's turn on the select screen (other: A3, pressed: D7.B). */
void sor2_select_turn(uint32_t self, uint32_t other, uint8_t pressed);
/* $0070EA: a character's five stat bars (kind: D0.W, glyphs: A2, cmd: D5). */
void sor2_draw_stat_bars(uint16_t kind, uint32_t glyphs, uint32_t cmd);
/* $007334: mark a select record's character at $FFFC50 when chosen. */
void sor2_select_mark(uint32_t rec);

/* $0017AE: a map of tile bytes (high byte: attr's) at cmd; returns the end of the bytes. */
uint32_t sor2_draw_byte_map(uint32_t src, uint32_t cmd, uint16_t cols, uint16_t rows, uint16_t attr);
/* $001998: the three I/O control ports set to $40 (TH an output). */
void sor2_init_io_ports(void);
/* $00581A: one frame of the boot logo's colour cycle. */
void sor2_logo_cycle(void);
/* $00574C: the boot logo's mode handler (set-up, cycle, region check). */
void sor2_logo_screen(void);
/* $005B1C: one frame of the title's colour cycle. */
void sor2_title_cycle(void);
/* $005A42: the title screen's mode handler (set-up, press start, demo timer). */
void sor2_title_screen(void);

/* $0231BE, $02320E: the intro's full-screen picture, its small picture (tiles, 9 frames, map). */
void sor2_intro_picture_full(void);
void sor2_intro_picture_small(void);
/* $02325E: the intro's first load: tiles, palette line 0 and its four objects. */
void sor2_intro_load(void);

/* $024028: the story text's next character on a text row (D0.W). */
void sor2_story_put_next_char(uint16_t row);
/* $023F70: one frame of typing the story text on a row (D0.W). */
void sor2_story_type_text(uint16_t row);
/* $02391E: one frame of the intro's story text (its step at $FF9012). */
void sor2_story_text_frame(void);
/* $022F34: one frame of the attract intro (game mode $24). */
void sor2_intro_frame(void);
/* $00F11A, $00F182 (tails of $00F0E0): an enemy's move kind 0, 3. */
void sor2_enemy_move0(uint32_t self);
void sor2_enemy_move3(uint32_t self);
/* Barbon (kind $0E), his state table at $014DB2: $015058 fighting (2),
 * $01543C walking right ($24), $01562A the dash ($1E; d3: the dispatcher's
 * D3.B, for $004FB2), $01572E reeling (4), $0157CA pushed back guarding
 * ($28), $015826 guarding ($2A). */
void sor2_barbon_fight(uint32_t self);
void sor2_barbon_walk_right(uint32_t self);
void sor2_barbon_dash(uint32_t self, uint8_t d3);
void sor2_barbon_reel(uint32_t self);
void sor2_barbon_guard_slide(uint32_t self);
void sor2_barbon_guard(uint32_t self);

/* Electra (kind $10), the state table at $0158F8: $015950 entering play
 * ($14), $015E32 waiting ($16), $015E72 the whip ($18), $01603E the jump
 * ($1E; d3: the dispatcher's D3.B, for $004FB2); her sparks (item objects
 * of kind $10) $015FA6 ($20) and $015FEE ($22), thrown by $015F1A (the
 * slot, A0) and placed by $015F60. */
uint8_t sor2_electra_enter_d3(uint32_t self, uint8_t d3);
void sor2_electra_wait(uint32_t self);
void sor2_electra_whip(uint32_t self);
void sor2_electra_jump(uint32_t self, uint8_t d3);
void sor2_spark_fly(uint32_t self);
void sor2_spark_bounce(uint32_t self);
sor2_slot_t sor2_spark_throw(uint32_t self, uint32_t dx, uint32_t height, uint16_t anim, uint16_t state,
                             uint32_t keep, uint32_t rise);
void sor2_spark_place(uint32_t obj, uint32_t self, uint32_t dx, uint32_t height, uint16_t anim);

/* Signal (kind $12), the state table at $016350: $0169B0 in the air
 * ($22), $0169F2 holding ($1A, $1C), $016A4C the throw ($20), $016A9C the
 * sliding kick ($1E; d3: the dispatcher's D3.B, for $004FB2). */
void sor2_signal_air(uint32_t self);
void sor2_signal_hold(uint32_t self);
void sor2_signal_throw(uint32_t self);
void sor2_signal_slide(uint32_t self, uint8_t d3);

/* $01559C: one piece of what Barbon breaks in state $26 (prev: A1, anchor:
 * A5, speeds: A4, dx, dy: D0, D1, frame: D2.W, state: D3.W, vx, vy: D4,
 * D5); returns the piece (A1). */
uint32_t sor2_barbon_piece(uint32_t prev, uint32_t anchor, uint32_t speeds, uint32_t dx, uint32_t dy, uint16_t frame,
                           uint16_t state, uint32_t vx, uint32_t vy);

/* $01543A Barbon's state $22 (nothing), $015458 his state $2C (waiting at
 * the bar); $016958 Signal's state $16 (waiting to drop in). */
void sor2_barbon_idle(uint32_t self);
void sor2_barbon_wait(uint32_t self);
void sor2_signal_wait(uint32_t self);
/* $0154A8: Barbon's state $26 (breaking out: the bar and seven pieces). */
void sor2_barbon_break_out(uint32_t self);

/* $010C06: the item states with nothing to do (a bare RTS). */
void sor2_item_idle(uint32_t self);
/* $010C08: an object of kinds $8C-$94 leaves play once scrolled off the left. */
void sor2_item_scroll_off(uint32_t self);
/* $010D0C: an item knocked off the ground bounces, then goes or leaves its drop. */
void sor2_item_knocked_off(uint32_t self);
/* $010DFE: an item lying before it goes (flickers; +$72 counts down). */
void sor2_item_fade_away(uint32_t self);
/* $010E2E: an item falling to the ground, then lying (state 8) or going. */
void sor2_item_fall(uint32_t self);
/* $011C24: one piece of a broken object moves; returns the piece (A0) and the next speeds (A4). */
typedef struct {
    uint32_t obj;    /* the piece's slot (A0) */
    uint32_t speeds; /* the next piece's speeds (A4) */
} sor2_piece_t;
sor2_piece_t sor2_item_move_piece(uint32_t obj, uint32_t speeds);
/* $011BEC: a broken object's seven pieces fly until +$3A runs out. */
void sor2_item_pieces(uint32_t self);
/* $011D86: a kind-$4E object falls out of play. */
void sor2_item_drop_out(uint32_t self);
/* $010AF0: the six item objects at $FFF700: each state's handler, then its move. */
void sor2_item_pass(uint8_t d3); /* D3.B at entry: its handlers get it unchanged */

/* $013DAA: an enemy walking toward or around its target (its move kind +$CE). */
void sor2_enemy_approach(uint32_t self, uint8_t d3);

/* $01A94C: is an object's screen X left of 0 or right of 320 (the original's C)? */
bool sor2_off_screen_x(uint32_t self);

/* $014136: launch the leftmost item of kind $4E in play. */
void sor2_launch_item_4e(void);
/* $01429E: the item `obj` (A0) that `self` (A2) has taken, held at its shadow. */
void sor2_hold_item(uint32_t obj, uint32_t self);
/* $014104: an enemy of kind 8 takes an item ($3E) to throw. */
void sor2_kind8_take_item(uint32_t self);
/* $01409A, $014194: enemy kinds 8 and $0A, states $1C (throw) and $20 (leap). */
uint8_t sor2_kind8_throw_state_d3(uint32_t self);
void sor2_kind8_leap_state(uint32_t self);

/* $01446A, $014A42, $014B28: enemy kind $0C, states $14 (start), $20 (fading in), $1A (lift an item). */
void sor2_kind12_start_state(uint32_t self);
void sor2_kind12_enter_state(uint32_t self);
void sor2_kind12_lift_state(uint32_t self);

/* $0165B2: enemy kind $12 (18), state 2: walk about, decide, leap or grab. */
void sor2_kind18_walk_state(uint32_t self);

/* $0141E2: enemy kinds 8 and $0A, state $22: wield an item (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind8_wield_state(uint32_t self, uint8_t d3);

/* $00F618: speeds toward a point in front of `target` (A0), facing bit 0 of
 * `dirs` (D1); returns them (D0, D1) as x and y. */
sor2_pos_t sor2_aim_at(uint32_t self, uint32_t target, uint16_t dirs);

/* State $14 (the first frame) of enemy kinds 8 and $0A ($013AB2; d3: the
 * dispatcher's D3.B, for $0141E2), $0E Barbon ($014E16) and $12 Signal ($01639C). */
uint8_t sor2_kind8_start_state_d3(uint32_t self, uint8_t d3);
uint8_t sor2_barbon_start_d3(uint32_t self, uint8_t d3);
uint8_t sor2_signal_start_d3(uint32_t self, uint8_t d3);
/* Enemies waiting to come in: kinds 8 and $0A, states $24 ($0142E8), $28
 * ($01438E), $2A ($0143B4) and $2C ($0143DC); Signal's state $26
 * ($016B20); Barbon's state $30 ($015882). */
uint8_t sor2_kind8_wait_state_d3(uint32_t self, uint8_t d3);
uint8_t sor2_kind8_drop_wait_state_d3(uint32_t self, uint8_t d3);
void sor2_kind8_drop_state(uint32_t self);
uint8_t sor2_kind8_lurk_state_d3(uint32_t self, uint8_t d3);
uint8_t sor2_signal_lurk_d3(uint32_t self, uint8_t d3);
void sor2_barbon_drop(uint32_t self);

/* $00897E: the stage clear: players re-enter, fade, bonuses tallied, camera eased. */
uint32_t sor2_stage_clear(void);

/* $007126: redraw the select screen (names, pictures, stat bars, cursors, portraits). */
void sor2_select_draw(void);
/* $0069BE: the character select screen's mode handler (set-up, turns, fade to the stage). */
void sor2_select_screen(void);
/* $00049A: the VBlank interrupt handler (pads, tile, sprite and graphics DMAs, sound driver frame). */
void sor2_vblank_interrupt(void);

/*
 * The lost tick (D-107; the AGENTS.md exception of 2026-12-05, Colin's
 * decision). On the Genesis a long stage graphics DMA in the VBlank handler
 * ($0006D4, $FFFC54 bit 0) with the display on runs past the end of the
 * frame: the handler returns to the frame wait with $FFFC10 already clear,
 * the logic does not run that tick, and the next handler skips the mode's
 * VBlank work. The native game reproduces it from data only: the DMA's
 * word count and the display bit of mode register 2. No cycles are counted
 * and the DMA is not timed.
 *
 * SOR2_LOST_TICK_WORDS: the shortest display-on stage DMA, in words, that
 * loses the tick. 5,184 is the shortest seen to lose one on the lag-free
 * reference, across 30 routes (INV-004: Stage 7 area $12 and Stage 8's
 * start; Colin's decision, 2026-12-08, was 5,200 from Stage 1 alone); the
 * longest that did not was 3,840. How much fits depends on
 * when in VBlank the DMA starts, which the native game does not have
 * (research/m2.2b-sor2-slice.md, "The lost-tick rule"). Builds override it
 * only for the host failure cases (tests/parity/sor2_native_run.sh).
 */
#ifndef SOR2_LOST_TICK_WORDS
#define SOR2_LOST_TICK_WORDS 5184u
#endif
/* True when a stage graphics DMA of `words` words (0: 65,536) with the display
 * on (`display_on`) loses the logic's tick. */
bool sor2_stage_dma_loses_tick(uint32_t words, bool display_on);
/* True when the last sor2_vblank_interrupt() lost the tick: the scheduler
 * does not run the logic until the next VBlank handler has run. */
bool sor2_vblank_tick_lost(void);
/* $014664: enemy kind $0C, state 2: walk about, decide, jump, leap, throw or lift. */
void sor2_kind12_walk_state(uint32_t self);

/* $015B04: Electra (enemy kind $10), state 2: walk about, decide, whip or jump. */
void sor2_electra_walk(uint32_t self);

/* $00DD76, $00DD8A: the enemy pass (six objects at $FFF100) at a section's
 * start, and each frame; d3: the caller's D3.B ($00DD8A returns D3, D6, D7 as
 * the last $00EDDC leaves them). */
void sor2_enemy_pass_start(uint8_t d3);
sor2_left_t sor2_enemy_pass(sor2_left_t in);

/* $003162: the background's scroll for the section, and what comes into view
 * (returns the registers the draws leave). */
sor2_left_t sor2_scroll_background(sor2_left_t in);

/* $0087A8, $008790: the frame while the players walk in freely; after the start's resets (d3: the caller's D3.B). */
void sor2_walk_in_frame(uint8_t d3);
void sor2_walk_in_start(uint8_t d3);
/* $00845C, $008452: an area's end that walks the players off, fades and clears
 * (d3: the caller's D3.B); $008452 after sound request 1. */
uint32_t sor2_area_walk_off(uint8_t d3, uint32_t d2);
uint32_t sor2_area_walk_off_sound(uint8_t d3, uint32_t d2);
/* $0088C4: fade the screen in, with camera and background (the caller's D6, D7, A6 kept at $FFFC32-$FFFC39). */
void sor2_area_fade_in(uint16_t d6, uint16_t d7, uint32_t a6);
/* $00910C: the next area's set-up: tiles, planes, its handler (d3: the caller's D3.B). */
void sor2_area_setup(uint8_t d3, uint32_t d2);
/* $008188: the stage script's timer, and at an area's end its handler and the next area
 * (the caller's D3.B, D6.W, D7.W, A6). */
void sor2_area_flow(uint8_t d3, uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2);

/* $00762C: the stage frame, mode $14 (d3: the D3.B the first player's handlers get). */
void sor2_stage_frame(uint8_t d3);
/* $00670A: the game mode menu (1 player, 2 players, duel, options), mode $0C. */
void sor2_mode_menu(void);
/* $00046A: the main loop: each mode's handler from the table at $00118C; never returns. */
void sor2_main_loop(void);
/* $000208: the reset code: hardware set-up, work RAM, the sound driver, then the main loop. */
void sor2_reset(void);

/* $00B988: a player with no lives left: the initials entry, the continue
 * prompt or out of the game. */
void sor2_game_over(uint32_t self);
/* $00BAD4: a player's score into the high-score table at $FFFD30. */
void sor2_score_insert(uint32_t self);
/* $00B522: a player out of the game (blinking GAME OVER). */
void sor2_player_out(uint32_t self);
/* $00B742: a player's continue prompt. */
void sor2_player_continue(uint32_t self, uint32_t other, uint16_t buttons);
/* $00B83E: a player's initials entry. */
void sor2_player_initials(uint32_t self, uint16_t buttons);
/* $00BBA0: a player knocked out (falls, bounces, lies down). */
void sor2_player_knocked_out(uint32_t self);
/* $00BB62: a player lying knocked out: a life used, or the game over. */
void sor2_player_down_out(uint32_t self);

/* $00CF68: a player turning round with the object it holds. */
void sor2_hold_turn_state(uint32_t self, uint16_t buttons);

/* $014C98: enemy kind $0C, state $1C: a dash attack (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind12_dash_state(uint32_t self, uint8_t d3);
/* $014CF0: enemy kind $0C, state $1E: throwing the item it holds. */
void sor2_kind12_throw_state(uint32_t self);

/* $004B92: a thrown object against the players (and enemies): the first hit. */
void sor2_thrown_hit_test(uint32_t self);
/* $010E7E: an object thrown flat: hits, lands, or falls back off a wall. */
void sor2_item_thrown_flat(uint32_t self);

/* $0160E4: Electra's shock: the whip's spark chain reaches out and back (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_electra_shock(uint32_t self, uint8_t d3);

/* $015682: Barbon holding an object: the count down, then the throw. */
void sor2_barbon_hold(uint32_t self);
/* $0156DC: Barbon's throw: at its end the hold is over. */
void sor2_barbon_throw(uint32_t self);

/* sor2_main_best_players.c */
void sor2_best_players_screen(void);


/* $01D206: enemy kind $14: a leap, then standing. */
void sor2_kind20_leap_state(uint32_t self);
/* $01A798: enemy kind $20: grabbing a player, then throwing it. */
void sor2_kind32_grab_state(uint32_t self);
/* $01BDA6: enemy kind $16 (and $34, $36): recovering, then standing. */
void sor2_kind22_recover_state(uint32_t self);
/* $018B44: enemy kind $1A: a jump attack (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind26_jump_attack_state(uint32_t self, uint8_t d3);
/* $0198BE: enemy kind $1E: sliding back, then standing. */
void sor2_kind30_slide_state(uint32_t self);
/* $01D2EE: enemy kind $14: a fall, then letting go. */
void sor2_kind20_fall_state(uint32_t self);
/* $01288A: enemy kind $24: waiting for a player in reach. */
void sor2_kind36_wait_state(uint32_t self);
/* $0158AA: Barbon's leap. */
void sor2_barbon_leap(uint32_t self);
/* $01847A: enemy kind $22: a drop to the ground. */
void sor2_kind34_drop_state(uint32_t self);
/* $02063A: enemy kind $32: a jump attack (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind50_jump_attack_state(uint32_t self, uint8_t d3);
/* $02076A: enemy kind $32: after a throw. */
void sor2_kind50_after_throw_state(uint32_t self);
/* $00B1E2: a player's sliding attack (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_slide_attack_state(uint32_t self, uint8_t d3);
/* $01A65E: enemy kind $20: carrying a player up and throwing it. */
void sor2_kind32_carry_state(uint32_t self);
/* $022FE4: start the story's timed fade in. */
void sor2_story_fade_in_start(uint16_t period, uint16_t offset, uint16_t count, uint32_t src);
/* $01D52A: enemy kind $14, state $46: at the animation's end, lets go and stands. */
void sor2_kind14_release(uint32_t self);

/* $01A376: enemy kind $20, state $20: a hop (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind20_hop(uint32_t self, uint8_t d3);
/* $01983E: enemy kind $20 lets go and stands. */
void sor2_kind20_let_go(uint32_t self);
/* $01BD34: enemy kinds $16/$34/$36, state $2C: a leap, landing or reaching for a player. */
void sor2_kind16_leap(uint32_t self);
/* $01BC86: kinds $16/$34/$36, state $26: the X offset into the shadow, state $28. */
void sor2_kind16_land_offset(uint32_t self);
/* $01823E: enemy kind $22, state $30: a jump attack (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind22_jump_attack(uint32_t self, uint8_t d3);
/* $018000: enemy kind $22 in the air: rises and lands (state $22). */
void sor2_kind22_air(uint32_t self);
/* $017BF2: enemy kind $22, states $1A/$1C: holding a player, then the throw or letting go. */
void sor2_kind22_hold(uint32_t self);

/* $01236A: enemy kind $24, states $1A/$1C: holding a player, then the throw or letting go. */
void sor2_kind24_hold(uint32_t self);
/* $014AD6: enemy kind $0C, state $22: after picking up, stand (item $3C) or the throw. */
void sor2_kind12_after_pick_up(uint32_t self);
/* $01DDBC: enemy kind $2C, state $0A: thrown, bouncing and getting up. */
void sor2_kind2c_thrown(uint32_t self);
/* $01FCBC: enemy kind $32, state $1A: holding a player, then the throw or letting go. */
void sor2_kind32_hold(uint32_t self);
/* $01E864: kind $30's set-up with its other object `part` (A3) and the effect slots' chain. */
void sor2_kind30_setup(uint32_t self, uint32_t part);
/* @inside $01ECF8: kind $30 with no player in play; true: the caller returns at once. */
bool sor2_kind30_no_players(uint32_t self);
/* $008976: the last stage's clear: no extra lives, buttons on, then $00897E. */
uint32_t sor2_stage_clear_last(void);
/* M2.2c worker C3 */
/* $01A26E: kind $20 in the air after a hit, then standing. */
void sor2_kind20_airborne_state(uint32_t self);
/* $014336: kinds 8 and $0A step down $10 on one frame of their animation. */
void sor2_kind8_step_down_state(uint32_t self);
/* $01C07A: kinds $16, $34, $36 stand again at their animation's end. */
void sor2_kind16_anim_end_state(uint32_t self);
/* $0128E6: kind $24 leaps and lands, shaking the screen. */
void sor2_kind24_land_state(uint32_t self);
/* $01F69A: kind $32's set-up by its level, raised $110 pixels. */
void sor2_kind32_start_state(uint32_t self);
/* $01FDFC: kind $32 waits up above the stage until it drops. */
void sor2_kind32_wait_up_state(uint32_t self);
/* $0201DA: kind $32 while a player holds it. */
void sor2_kind32_held_state(uint32_t self);
/* $01F340: kind $30 thrown. */
void sor2_kind30_thrown_state(uint32_t self);
/* $01F544: kind $30's spark from a free effect object. */
void sor2_kind30_spark(uint32_t self);
/* $01E8BC: kind $30 walking about by its move kind. */
void sor2_kind30_walk_state(uint32_t self);
/* $00355E: the swaying background's next offset (D0.W). */
uint16_t sor2_stage_sway(void);
/* $01F800: kind $32 state 2, walking about. */
void sor2_kind32_walk_state(uint32_t self);

/* $01930A: kind $1E state 2, walking about. */
void sor2_kind1e_walk_state(uint32_t self);

/* $018B7C: kind $1A state $1A, an attack (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind1a_swing_state(uint32_t self, uint8_t d3);

/* $0138C0: kind $26 state $2A, waiting for the target. */
void sor2_kind26_wait_state(uint32_t self);
/* $0139D2: kind $26 state $34, a leap that shakes the screen. */
void sor2_kind26_leap_state(uint32_t self);
/* $00F088: an enemy with no player to go for walks about (move kind 0 or 1). */
void sor2_enemy_wander(uint32_t self);
/* $00F1B4 (inside $00F0E0): move kind 4. */
void sor2_enemy_move4(uint32_t self);
/* $018752: enemy kind $1A, state 2: walking about. */
void sor2_kind1a_walk_state(uint32_t self);
/* $01BAD4, $01BFD6, $01C0E6: enemy kinds $16, $34, $36, states $20 (a throw;
 * d3: the dispatcher's D3.B, for $004FB2), $3A (crouch) and $4A (recover). */
void sor2_kind22_throw(uint32_t self, uint8_t d3);
void sor2_kind22_crouch(uint32_t self);
void sor2_kind22_recover(uint32_t self);
/* $020174: enemy kind $32, state $26: sliding back. */
void sor2_kind50_slide(uint32_t self);
/* $00B18A: Max's special, player state $24 of kind 0 (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_special_max(uint32_t self, uint8_t d3);
/* sor2_enemy_lurk_wake.c: kinds $20, $18 and $1E waiting out of sight. */
void sor2_kind32_wait(uint32_t self);
uint8_t sor2_kind24_lurk_d3(uint32_t self);
uint8_t sor2_kind30_lurk_d3(uint32_t self, uint8_t d3);
/* sor2_kind34_knock_leap.c: kind $22 (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind34_knocked_down(uint32_t self);
void sor2_kind34_crouch(uint32_t self);
void sor2_kind34_leap_attack(uint32_t self, uint8_t d3);
void sor2_kind34_attack_end(uint32_t self);
/* sor2_kind50_leap_aim.c: kind $32's leap and dash. */
void sor2_kind50_leap(uint32_t self);
void sor2_kind50_dash_start(uint32_t self);
/* $013400: kind $26's attack (d3: the dispatcher's D3.B, for $00F03A). */
void sor2_kind38_attack(uint32_t self, uint8_t d3);
/* sor2_kind22_hold_throw.c: kind $16 holding a player; a kind $16 object thrown. */
void sor2_kind22_thrown(uint32_t self);
/* $017190: an enemy's shot from the effect chain at slot (A0: its +$AA). */
void sor2_enemy_shot(uint32_t self, uint32_t slot);

/* $007A7A: a player knocked down when time runs out. */
void sor2_time_out_knock(uint32_t self);
/* $00BAA4: does the score of `self` beat one of the ten table entries (C)? */
bool sor2_score_ranks(uint32_t self);
/* $0082A2: at the game's end, a player's initials entry starts, or its panel is blanked. */
void sor2_end_initials_start(uint32_t self);
/* sor2_ending_pictures.c: the ending's pictures 0-4 and credits pages 0-5. */
void sor2_ending_picture0(void);
void sor2_ending_picture1(void);
void sor2_ending_picture2(void);
void sor2_ending_picture3(void);
void sor2_ending_picture4(void);
void sor2_ending_texts0(void);
void sor2_ending_texts1(void);
void sor2_ending_texts2(void);
void sor2_ending_texts3(void);
void sor2_ending_texts4(void);
void sor2_ending_texts5(void);
/* $022EC0: draw the chosen ending picture (one frame wait). */
void sor2_ending_draw_picture(void);
/* $022A56, $022AB8: the ending's screen (plane B filled) and text on; the text on. */
void sor2_ending_screen_on(void);
void sor2_ending_text_on(void);
/* $024590: the end's font to VRAM. */
void sor2_ending_load_font(void);
/* $02461A: the end font's first tile for a character code (D0.W). */
uint16_t sor2_ending_font_tile(uint16_t c);
/* M2.2c worker C1 */
/* $018BCE: kind $1A's state $1C: wait on screen until a player is near, then lunge. */
uint8_t sor2_kind1a_lunge_check(uint32_t self);
/* $01A314: kind $20 stepping its height to its goal +$AA. */
void sor2_kind20_step_to_goal(uint32_t self);
/* $0183A4, $018116, $01812E: kind $22's wait, recovery and slide (d3: the pass's D3.B, for $004FB2). */
void sor2_kind22_wait_anim(uint32_t self);
void sor2_kind22_slide(uint32_t self, uint8_t d3);
/* $017E30: kind $22 getting up: turn round, back to state 2. */
void sor2_kind22_get_up(uint32_t self);
/* $012796: one frame of a kind $24 jump. $0127B4 (@inside): its wait; true: the caller returns. */
void sor2_kind24_jump_step(uint32_t self);
bool sor2_kind24_wait(uint32_t self);
/* $0127C2, $01377A: num / den as a 16.16 fraction (den 0: num). */
uint32_t sor2_kind24_ratio(uint16_t num, uint16_t den);
uint32_t sor2_kind26_ratio(uint16_t num, uint16_t den);
/* $013A34: sounds $0450 and $074F when $FFFC42 = 6. */
void sor2_kind26_stage6_sounds(void);
/* $0174BA: kind $18's hop (lands with sound $0426; then the choice at $01740E). */
void sor2_kind18_hop(uint32_t self);
/* $0197F6: kind $1E holding an object until the count runs out or the hold breaks. */
void sor2_kind1e_holding(uint32_t self);
/* $01BCB6: kinds $16, $34, $36 blinking out of play. */
void sor2_kind16_blink_out(uint32_t self);
/* $01A722: kind $20 falling to the floor, then turning round to state $32. */
void sor2_kind20_fall(uint32_t self);
/* $01FE38, $01FCFC: kind $32's leap (sounds $0421, $0422) and hold (the throw: sound $021D). */
void sor2_kind32_leap(uint32_t self);
void sor2_kind32_holding(uint32_t self);
/* $01F160: set up the object `obj` (A0) kind $30 `self` (A2) throws (dx D0, dy D1, anim D5.W). */
void sor2_kind30_throw_setup(uint32_t obj, uint32_t self, uint32_t dx, uint32_t dy, uint16_t anim);
/* $01F1D4: every eighth frame, kind $30 scatters a spark (speed_x D4, dy D5.W). */
void sor2_kind30_spark_from(uint32_t self, uint32_t speed_x, uint16_t dy);
/* $00CDB2: a player jumping with the object it holds: steer, throw in the air, land (d3: for $004CBE). */
void sor2_hold_jump_state(uint32_t self, uint16_t buttons, uint8_t d3);
/* $00FC9E: draw the options screen's lines and values, the cursor's line plain. */
void sor2_options_draw(void);
/* $01CB72: enemy kind $14, state $16: +$1E bit 4 and +$49 bit 7 cleared. */
void sor2_kind20_release(uint32_t self);

/* $0086EA: a player's walk out at a stage's end (pad word: A0). */
void sor2_stage_walk_out(uint32_t pad, uint32_t self);

/* $01A4A8: enemy kind $20, state $20: a rising dash (d3 as $0129B0). */
void sor2_kind32_rise(uint32_t self, uint8_t d3);

/* $0242A0: a story string (A0) from a VRAM address (D0.W), export consoles. */
void sor2_story_put_string(uint32_t str, uint16_t vram);

/* $0183D8: enemy kind $22, state $38: a palette fade, then standing again. */
void sor2_kind34_fade(uint32_t self);
/* $017F10: enemy kind $22, state $1E: a slide that slows to a stop. */
void sor2_kind34_slide(uint32_t self);
/* $017F6A: enemy kind $22: a leap's speeds toward a random point on screen. */
void sor2_kind34_leap_aim(uint32_t self);
/* $01D4C2: enemy kind $14, state $22: lurking until a player comes near. */
uint8_t sor2_kind20_lurk(uint32_t self, uint8_t d3);

sor2_slot_t sor2_take_any_enemy_slot(void);
void sor2_twin_copy(uint32_t dst, uint32_t src);
void sor2_twin_hit_freeze(uint32_t self);
uint32_t sor2_twin_remove(uint32_t self, uint32_t a0);
void sor2_twin_hit_test(uint32_t self, uint8_t d3);
void sor2_twin_hit_test_above2(uint32_t self, uint8_t d3);
typedef struct {
    uint32_t x;      /* D0: the step's X word << 16 + the shadow X */
    uint32_t y;      /* D1: the step's Y word << 16 + the shadow Y */
    uint32_t height; /* D7: +$5E */
    uint16_t step;   /* D3.W: +$D4 after the decrement */
} sor2_part_step_t;
void sor2_part_setup(uint32_t obj, uint32_t x, uint32_t y);
uint32_t sor2_part_nudge_a(uint8_t index, uint32_t facing);
uint32_t sor2_part_nudge_b(uint8_t index, uint32_t facing);
uint32_t sor2_part_nudge_c(uint8_t index, uint32_t facing);
uint32_t sor2_part_nudge_d(uint8_t index, uint32_t facing);
void sor2_part_unmark(uint32_t slot);
sor2_part_step_t sor2_part_step(uint32_t self);
void sor2_enemy_take_knife(uint32_t self);
void sor2_enemy_take_pipe(uint32_t self);
void sor2_enemy_pick_up_item(uint32_t self, uint32_t item);
void sor2_twin_wait_hit(uint32_t self);
void sor2_twin_wait_last(uint32_t self);
uint8_t sor2_twin_rise(uint32_t self, uint8_t d3);
void sor2_kind22_hold_item(uint32_t obj, uint32_t self);
void sor2_kind22_leap(uint32_t self);
void sor2_kind22_fall(uint32_t self, uint8_t d3);
void sor2_kind22_copy_body(uint32_t dst, uint32_t src);
void sor2_kind22_copy_body_bare(uint32_t dst, uint32_t src);
void sor2_kind22_copy_body_bare2(uint32_t dst, uint32_t src);
uint32_t sor2_kind58_add_link(uint32_t prev, uint32_t self);
void sor2_kind58_place_links(uint32_t self);
void sor2_kind58_aim_throw(uint32_t self);
void sor2_kind30_hop(uint32_t self);
void sor2_kind34_fall(uint32_t self);
bool sor2_kind44_off_screen(uint32_t self);
uint32_t sor2_kind44_add_shot(uint32_t prev, uint32_t self);
void sor2_kind36_stand(uint32_t self);
void sor2_debris_step_heavy(uint32_t rec, uint32_t slot);
void sor2_player_air_attack(uint32_t self, uint8_t d3);
/* $019FAE: enemy kind $20: one walk step on its way (+$D2) at its speed (+$D6). */
void sor2_kind32_walk_step(uint32_t self);
/* $01A060: enemy kind $20: its hover height (+$5E) and lift (+$C0). */
void sor2_kind32_hover(uint32_t self);

/* $020934: enemy kind $3A, state $18: waiting for the camera, with its sound. */
void sor2_kind58_wait(uint32_t self);
/* $01BDBE: enemy kind $16, state $30: a jump attack's fall (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind22_jump_fall(uint32_t self, uint8_t d3);
/* $01BF84: enemy kind $16, state $36: an image trailing the object at +$AA. */
void sor2_kind22_trail(uint32_t self);

/* $017E7C: enemy kind $22, state 4: waiting to rise, be hit or be released. */
void sor2_kind34_state04(uint32_t self);
/* $0181D4: enemy kind $22, state $2C: a sliding attack (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind34_slide_attack(uint32_t self, uint8_t d3);
/* $0170F4: enemy kind $18, state $1E: at the animation's end, the call to the object at +$AA. */
void sor2_kind24_call(uint32_t self);
/* $0172EA: enemy kind $18, state $18: a hop attack (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind24_hop(uint32_t self, uint8_t d3);
/* $013180: enemy kind $26, state 4: hit; turns on the hitter after enough hits. */
void sor2_kind38_hit(uint32_t self);
/* $013382: enemy kind $26 gets free of a hold. */
void sor2_kind38_free(uint32_t self);
/* $01E324, $01E314: place a chain slot (or the next one, returned) around an object. */
void sor2_chain_place_xy(uint32_t self, uint32_t part, uint32_t x_off, uint32_t dy, uint32_t dx);
uint32_t sor2_chain_next_xy(uint32_t self, uint32_t obj, uint32_t x_off, uint32_t dy, uint32_t dx);
/* $01E1CA, $01E1BA: place a chain slot (or the next one, returned) across from an object. */
void sor2_chain_place_x(uint32_t self, uint32_t part, uint16_t d);
uint32_t sor2_chain_next_x(uint32_t self, uint32_t obj, uint16_t d);
/* $01E33E: a hit probe of an object at its chain slot. */
void sor2_chain_hit_probe(uint32_t self, uint32_t part);
/* $01ED60: enemy kind $30, state $1E: moves itself into the first enemy object; D3.B. */
uint8_t sor2_kind48_move_up_d3(uint32_t self, uint8_t d3);
/* $01EE12: enemy kind $30 drops an object (Japan only). */
sor2_slot_t sor2_kind48_drop(uint32_t self, uint32_t dx, uint32_t height, uint16_t anim, uint16_t state,
                             uint32_t speed_x, uint32_t speed_y);
/* $01EE56: place the object it drops. */
void sor2_kind48_drop_place(uint32_t obj, uint32_t self, uint32_t dx, uint32_t height, uint16_t anim);
/* $01EE8C: kind $30, state $20: the dropped object. */
void sor2_kind48_dropped_state(uint32_t self);
/* $00C656: a player throwing the weapon it carries. */
void sor2_player_weapon_throw(uint32_t self);
/* $01A624: enemy kind $20, state $2A: rising with the object it holds. */
void sor2_kind32_lift_held(uint32_t self);
/* $023ABE: one step of the title and attract scroll at $FF9000. */
void sor2_attract_scroll_step(void);
/* $01A0C6, $01A420, $01A45C, $01A5CE: enemy kind $20, states $0A (knocked
 * down), $24 (dropping), $26 (landed), $1A and $1C (holding). */
void sor2_kind20_knocked_down(uint32_t self);
void sor2_kind20_drop_to_floor(uint32_t self);
void sor2_kind20_landed_leap(uint32_t self);
void sor2_kind20_hold_count(uint32_t self);
/* $0162E0: Electra (kind $10), state $2A: waiting off to the side, then back in. */
uint8_t sor2_electra_return_d3(uint32_t self);
/* $0173DC: enemy kind $18, state $1A: a leaping attack (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind18_leap_attack(uint32_t self, uint8_t d3);
/* $017274: one step of an enemy's slot chain at $FFFA00; returns the slot (A0). */
uint32_t sor2_kind24_chain_step(uint32_t self, uint32_t obj);
/* $013306: enemy kind $26, state $26: holding a player (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind38_hold(uint32_t self, uint8_t d3);
/* $0105DE: the duel's won-round marks. */
void sor2_duel_marks(void);
/* $0101FA: the duel's wall check (stage $0C only). */
void sor2_duel_walls(void);
/* $0104B4: a duel health bar (A2 the player). */
void sor2_duel_bar(uint32_t self);
/* $0102CA: the duel winner's letters. */
uint32_t sor2_duel_win_letters(void);
/* $01FF3C: enemy kind $32, state $0A: knocked down (falls, bounces, gets up). */
void sor2_kind50_fall(uint32_t self);
/* $01968E: enemy kind $1E, state $22: a leap that grabs a player (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind30_grab(uint32_t self, uint8_t d3);
/* $0129B0: enemy kind $26, state $22: an attack swing (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind38_swing_state(uint32_t self, uint8_t d3);
/* $0137A4: enemy kind $26, state $0C: held, until thrown or it breaks free. */
void sor2_kind38_held(uint32_t self);
/* $00AF6E: Axel's forward special, player state $28 of kind 2 (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_forward_special_axel(uint32_t self, uint8_t d3);
/* $0204D0: enemy kind $32, state $34: a dash. */
void sor2_kind50_dash(uint32_t self);
/* $01EC54: enemy kind $30, state $1A: at the animation's end, state $1C and a sound. */
void sor2_kind48_land(uint32_t self);
/* $01DF60: enemy kind $2C, state $1E: an attack that throws an object. */
void sor2_kind44_throw(uint32_t self);
/* $01BA82: enemy kind $16, state $1E: turns round when the animation ends. */
void sor2_kind22_turn(uint32_t self);
/* $00A268: the display switched on (VDP mode register 1). */
void sor2_vdp_display_on(void);


/* $017BF2 and $018116 (names taken by $01BA28 and $01C0E6 first). */
void sor2_kind22_hold_17bf2(uint32_t self);
void sor2_kind22_recover_18116(uint32_t self);
/* $00C750: a player's hold whose blow hits (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_player_hold_hit_state(uint32_t self, uint8_t d3);
/* $00C97C: a player's landing that scores. */
void sor2_player_land_score_state(uint32_t self);
/* $01830E: kind $22 waits for a target, then wakes. */
void sor2_kind22_wake_state(uint32_t self);
/* $0138F6: kind $26 ends its hold: a throw or standing again. */
void sor2_kind26_hold_end_state(uint32_t self);
/* $00839E: an area's end (stage 8): each player whose life is kept gains $20 health, at most $68. */
void sor2_area_end_heal(void);
/* $018A54: enemy kind $1A: its hop, and a pounce at a player near it. */
void sor2_kind1a_hop_state(uint32_t self);
/* $01F2BA: a debris record moved with gravity $2000 and shown in its slot. */
void sor2_debris_step_light(uint32_t rec, uint32_t slot);
/* $01DC8C: enemy kind $2C starts a bounce along its way +$D2 (small or big, at random). */
void sor2_kind44_bounce(uint32_t self);
/* $020442: enemy kind $32: its run, slowing to a stop or an attack at a player in reach. */
void sor2_kind50_run_state(uint32_t self);
/* $01C092: kinds $16, $34, $36 state $3A, waiting to wake. */
uint8_t sor2_kind16_lurk_state(uint32_t self, uint8_t d3);
/* $0183C6: kind $22 state $38, a count down to state $3A. */
void sor2_kind22_count_to_3a(uint32_t self);
/* $017BAC: kind $22 state $16, waiting to wake. */
void sor2_kind22_wait_to_wake(uint32_t self);
/* $013826: kind $26 state $0E, held from behind. */
void sor2_kind26_held_behind(uint32_t self);
/* $01A4FA: kind $20 state $28, dropping onto a player to grab it. */
void sor2_kind20_drop_grab(uint32_t self);
/* $01BEF8: launch the item `obj` (A0) that `self` (A2) throws. */
void sor2_kind16_launch_item(uint32_t obj, uint32_t self);
/* $01F49C: kind $30 state 8, defeated. */
void sor2_kind30_defeated(uint32_t self);
/* $0202D8: kind $32 state $2A, holding then lifting (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind32_hold_then_lift(uint32_t self, uint8_t d3);
/* $0207E6: kind $32 state $28, +$50 = 2 and the attack state $00F03A. */
void sor2_kind32_attack_state(uint32_t self, uint8_t d3);
/* $020672: kind $32 state $38, a sliding leap (d3: as $0202D8). */
void sor2_kind32_slide_leap_state(uint32_t self, uint8_t d3);
/* $00B2B4: Skate's special, player state $24 of kind 6, the same code as $00B18A (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_special_skate(uint32_t self, uint8_t d3);

/* Kind $14 (table $01C110): $01D050 splits the pair into its twin; its
 * states $2A ($01CBDA), $2C ($01CC2C), $36 ($01CCEE), $38
 * ($01CD88), $3A ($01CE98), 4 ($01CFEC), 6 ($01CFF8), $0A ($01D004).
 * $01CC2C and $01CE98 return the A2 they leave for the dispatcher. */
void sor2_kind14_split_twin(uint32_t self);
void sor2_kind14_slow_down(uint32_t self);
uint32_t sor2_kind14_wait_turn(uint32_t self, uint8_t d3);
void sor2_kind14_cross(uint32_t self, uint8_t d3);
void sor2_kind14_throw_off(uint32_t self, uint8_t d3);
uint32_t sor2_kind14_leave(uint32_t self, uint8_t d3);
void sor2_kind14_hit(uint32_t self);
void sor2_kind14_defeated(uint32_t self);
void sor2_kind14_knocked_down(uint32_t self);
/* $0125AA, $01265A: kind $24 states $20 (a dash) and $22 (a leap attack); d3: the dispatcher's D3.B, for $004FB2. */
void sor2_kind24_dash(uint32_t self, uint8_t d3);
void sor2_kind24_leap_attack(uint32_t self, uint8_t d3);
/* $0135BA: kind $26 state $2E, an attack played to its end (d3 as above). */
void sor2_kind26_attack_end(uint32_t self, uint8_t d3);
/* $01A77E: kind $20 state $32, hovering for +$D0 frames. */
void sor2_kind20_hover_wait(uint32_t self);
/* $01EBC0, $01F37C: kind $30 states $18 (wait to be the last pair) and 6 (its defeat). */
void sor2_kind30_wait_last_pair(uint32_t self);
void sor2_kind30_defeated_fall(uint32_t self);
/* $016DD6: kind $18 state 2 (table $016B6A), walking about; may lunge and throw a chain. */
void sor2_kind18_walk_chain(uint32_t self);

/* M2.2c wave 2 worker F3 */
/* sor2_ending_credits.c: $024634, $02466E: a line of the end font's big letters; one row of it to `port`. */
void sor2_ending_big_text(uint32_t rec);
void sor2_ending_big_text_row(uint32_t text, uint32_t port);
/* $0220B6: the ending picture's caption on. */
void sor2_ending_caption_on(void);
/* $0220EA: the next credits page drawn. */
void sor2_ending_next_page(void);
/* $022086: the ending's picture 5 (the last). */
void sor2_ending_picture5(void);
/* $021FD4: the ending's frame handler (mode $1C). */
void sor2_ending_frame(void);
/* sor2_kind14_shoot.c: $01D30E kind $14's shooting state; $01D34E its shot (an item object). */
void sor2_kind14_shoot_state(uint32_t self);
void sor2_kind14_spawn_shot(uint32_t self);
/* $01CEE0: kind $14 dropping to the ground (d3: the dispatcher's D3.B, for $01D57E). */
void sor2_kind14_drop_state(uint32_t self, uint8_t d3);
/* $017FC4: kind $22's attack from the air. */
void sor2_kind22_air_attack_state(uint32_t self);
/* $017132: kind $18 running with its flame. */
void sor2_kind18_fire_run_state(uint32_t self);
/* $0134CC: kind $26's charge (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind26_charge_state(uint32_t self, uint8_t d3);
/* $0127EC: kind $24's spring at a player (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind24_spring_state(uint32_t self, uint8_t d3);
/* $01EC96: kind $30 waiting to be the section's last enemy. */
void sor2_kind30_last_wait_state(uint32_t self);
/* $0240B8, $0240FC: a story text line written whole; a text row blanked. */
void sor2_story_put_line(uint16_t row, uint16_t line);
void sor2_story_clear_row(uint16_t row);
/* $01E196: four chain slots spread across from an object. */
void sor2_chain_spread_x(uint32_t self, uint32_t part, uint16_t d1);
/* $01C5CA: kind $14 walking and deciding its next move. */
void sor2_kind14_walk_state(uint32_t self);

/* $018C54: an object of kind $38 from an enemy object and four effect-slot parts. */
void sor2_spawn_parts(uint32_t self, uint32_t x, uint32_t y, uint16_t state, uint16_t d3);
/* $01D0E8: enemy kind $14's charge: lit, burning, then going off ($018C54). */
void sor2_kind14_fuse_state(uint32_t self, uint8_t d3);
/* $011CF8: an item bouncing until it goes off ($018C54). */
void sor2_item_bounce_fuse(uint32_t self);
/* $0209E0: one step of enemy kind $3A's flight (aim, move, chain). */
void sor2_kind58_fly_step(uint32_t self);
/* $020A7A, $020B16, $020B94: enemy kind $3A hit, pushed back, knocked away. */
void sor2_kind58_hit_state(uint32_t self);
void sor2_kind58_fly_back_state(uint32_t self);
void sor2_kind58_knocked_state(uint32_t self);
/* $01DD7E, $01E3F8, $01E476, $01E050: enemy kind $2C going off, held from
 * the front, held from behind, flung. */
void sor2_kind2c_go_off_state(uint32_t self);
void sor2_kind2c_held_front_state(uint32_t self);
void sor2_kind2c_held_behind_state(uint32_t self);
void sor2_kind2c_flung_state(uint32_t self);
/* $0190D6, $019866: enemy kind $1E entering play, holding a player. */
uint8_t sor2_kind30_start_state_d3(uint32_t self, uint8_t d3);
void sor2_kind30_holding_state(uint32_t self, uint8_t d3);
/* $0123EE: enemy kind $24 holding a player. */
void sor2_kind36_holding_state(uint32_t self, uint8_t d3);

/* $018C44, $018EDE, $018E74, $018DC2 and $018E74's suffixes $018E90, $018E96: kind $38, the Stage 2 boss's parts. */
void sor2_kind56_spawn_parts(uint32_t x, uint32_t y, uint32_t height, uint16_t state, uint16_t step);
uint32_t sor2_kind56_nudge_first(uint32_t self, uint32_t facing);
void sor2_kind56_move(uint32_t self);
void sor2_kind56_attack(uint32_t self, uint8_t d3);
void sor2_kind56_step_attack(uint32_t self, uint8_t d3);
void sor2_kind56_step_hit(uint32_t self, uint8_t d3);
/* $018040: enemy kind $22, state $22: a fall through the air. */
void sor2_kind34_air_state(uint32_t self);
/* $01F0FE, $01EF74, $01EFCA, $01F03C: kind $30's throws (states $26, $28, $2A). */
void sor2_kind48_throw(uint32_t self, uint32_t dx, uint32_t dy, uint16_t anim);
void sor2_kind48_throw_high(uint32_t self);
void sor2_kind48_throw_mid(uint32_t self);
void sor2_kind48_throw_low(uint32_t self);
/* $01CF2E: enemy kind $14, state $40: a twin striding (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_twin_stride(uint32_t self, uint8_t d3);
/* $01851E: enemy kind $1A, state $16: its level's parameters and how it starts. */
uint8_t sor2_kind1a_setup_state(uint32_t self, uint8_t d3);
/* $0124A2, $01342A: kinds $24 and $26, state $18: an attack that chains (d3: for $004FB2); $013954: kind $26, state $32: turning back. */
void sor2_kind36_attack_chain(uint32_t self, uint8_t d3);
void sor2_kind38_attack_chain(uint32_t self, uint8_t d3);
void sor2_kind38_turn_back(uint32_t self);
/* $01D9F0: kind $2C's four shots; $01E08A: kind $2C, state $1A: its chain spread out and back. */
void sor2_kind44_add_shots(uint32_t self);
void sor2_kind44_spread_state(uint32_t self);
/* $012C00: enemy kind $26, state 4: walking about, deciding, grabbing. */
void sor2_kind38_walk_state(uint32_t self);
/* $01323A: enemy kind $26, state $24: a grab; let go, it stands (the hold: $013244). */
void sor2_kind38_grab_state(uint32_t self);
/* $00F830: the options screen, mode $10's handler, once a frame. */
void sor2_options_screen(void);
/* $01010E: the duel, mode $20's handler, once a frame. */
void sor2_duel_frame(uint8_t d3);

/* $019CE8: enemy kind $20, state 2: flying about (its move kind +$CE). */
void sor2_kind20_walk_about_state(uint32_t self);
/* $019A2C: enemy kind $20, state 0: coming into play (+$CE says how). */
void sor2_kind20_start_state(uint32_t self);
/* $01CB80: enemy kind $14, state $18: the pair walks in. */
void sor2_kind14_walk_in(uint32_t self);
/* $01C2EA: enemy kind $14, state $14: its settings, then how it comes in. */
uint8_t sor2_kind14_setup_state(uint32_t self, uint8_t d3);
/* $01CA04 (inside $01C2EA): enemy kind $14, state $42: the pair's entrance. */
void sor2_kind14_pair_entrance(uint32_t self);
/* $01BE08: enemy kinds $16, $34, $36, state $34: a hop that throws up to three items. */
void sor2_kind16_hop_throw_state(uint32_t self);
/* M2.2c wave 3 worker W3-D */
/* $01783C: enemy kind $22, state 2: walking about; leaps, slides, dashes, kicks or holds. */
void sor2_kind34_walk_about_state(uint32_t self);
/* $01759C: enemy kind $22, state $14: its set-up by level and how it starts. */
void sor2_kind34_start_state(uint32_t self);
/* $016BBE: enemy kind $18, state $14: its set-up by level and how it starts. */
uint8_t sor2_kind24_start_state_d3(uint32_t self, uint8_t d3);
/* $01722A: the head of kind $18's chain (an item object, state $22). */
void sor2_kind24_chain_head_state(uint32_t self);

/* $02099C: enemy kind $3A, state 2: flying at the players (d3: for $004FB2); $020822: state $14, its chain built. */
void sor2_kind58_fly_attack_state(uint32_t self, uint8_t d3);
void sor2_kind58_build_chain_state(uint32_t self);
/* $01F0BE: enemy kind $30, state $2A: the debris moved; $01EEF6: state $22, joining the fight; $01F4FC: state $0A, knocked down. */
void sor2_kind30_debris_state(void);
void sor2_kind30_join_fight_state(uint32_t self);
void sor2_kind30_knocked_down_state(uint32_t self);

/* $01D812: enemy kind $2C, state 2: walking, bouncing and shooting by its move kind. */
void sor2_kind2c_walk_state(uint32_t self);
/* $01D5DE: enemy kind $2C, state $14: its level's parameters and how it starts. */
void sor2_kind2c_start_state(uint32_t self);
/* $01E230: enemy kind $2C, state $1C: its chain swung round it. */
void sor2_kind2c_chain_swing_state(uint32_t self);
/* $01E6CC: enemy kind $30, state $14: its set-up, then state $18's code. */
void sor2_kind30_appear_state(uint32_t self);

/* $0135F6: enemy kind $26 jumping at the nearer player. */
void sor2_kind38_jump_state(uint32_t self, uint8_t d3);
/* $0129DA: enemy kind $26, state $14: entering play. */
void sor2_kind38_start_state(uint32_t self);
/* $01201A: enemy kind $24, state 2: walking about, deciding, grabbing. */
void sor2_kind36_walk_state(uint32_t self);
/* $011E0C: enemy kind $24, state $14: entering play. */
void sor2_kind36_start_state(uint32_t self);

/* $01AD20: kinds $16, $34 and $36, state 2: fighting (three forms). */
void sor2_kind16_fight_state(uint32_t self);
/* $01AA0E: kinds $16, $34 and $36, state $14: set up from the level and the starting move. */
uint8_t sor2_kind16_setup_state(uint32_t self, uint8_t d3);


/* $0037FC: the background scroll's shared tail, drawing the column or row
 * that comes into view (sor2_flow_scroll.c). */
sor2_left_t sor2_scroll_draw_tail(sor2_left_t in);
/* The later stages' background scroll handlers (sor2_bg_scrolls.c), which
 * $003162 jumps to. */
void sor2_bg_scroll_fall_accel(void);                       /* $003510 */
void sor2_bg_scroll_half_x(void);                           /* $003332 */
sor2_left_t sor2_bg_scroll_camera_draw(sor2_left_t in);     /* $003344 */
sor2_left_t sor2_bg_scroll_wave_columns(sor2_left_t in);    /* $003354 */
sor2_left_t sor2_bg_scroll_line_wave_low(sor2_left_t in);  /* $003448: D3.B, D2.W */
void sor2_bg_scroll_eighth_x(void);                         /* $0034A4 */
sor2_left_t sor2_bg_scroll_layers_draw(sor2_left_t in);     /* $0034B6 */
void sor2_bg_scroll_frame_shift_x(void);                    /* $00352C */
void sor2_bg_scroll_sway_y(void);                           /* $00354E */
sor2_left_t sor2_bg_scroll_sway_lines(sor2_left_t in);     /* $003596: D3.B, D2.W */
sor2_left_t sor2_bg_scroll_double_x_draw(sor2_left_t in);   /* $0036C4 */
void sor2_bg_scroll_zero(void);                             /* $0036D8 */
sor2_left_t sor2_bg_scroll_row_layers(sor2_left_t in);     /* $0036E2: D3.B, D2.W */
sor2_left_t sor2_bg_scroll_lower_to_mark(sor2_left_t in);   /* $003776 */
void sor2_bg_scroll_hold(void);                             /* $0037B6 */
sor2_left_t sor2_bg_scroll_step_to_mark(sor2_left_t in);    /* $0037C0 */
sor2_left_t sor2_bg_scroll_camera_x_draw(sor2_left_t in);   /* $0037F2 */


/* $00A482: the area set-up's shared tail (sor2_flow_area.c), and its
 * later entries $00A48A and $00A492; $001A18 frames until the queued
 * graphics DMA is sent; an LZ stream unpacked and queued for DMA. */
void sor2_area_start_tail(uint8_t d3, uint32_t palette);
void sor2_area_start_tail_a48a(uint8_t d3, uint32_t palette);
void sor2_area_start_tail_a492(uint8_t d3, uint32_t palette);
void sor2_area_wait_dma(void);
void sor2_area_load_tiles(uint32_t src, uint32_t cmd, uint32_t regs);
/* $0098DC's area set-up handlers (sor2_area_setups.c): the caller's D3.B
 * and $00910C's A6 (the area's palette) where they reach the tail. */
void sor2_area_setup_009c28(uint8_t d3, uint32_t palette);
void sor2_area_setup_009b6e(void);
void sor2_area_setup_009c9c(uint8_t d3, uint32_t palette);
void sor2_area_setup_009aee(uint8_t d3, uint32_t palette);
void sor2_area_setup_009df4(uint8_t d3, uint32_t palette);
void sor2_area_setup_009ed4(uint8_t d3, uint32_t palette);
void sor2_area_setup_009f26(uint8_t d3, uint32_t palette);
void sor2_area_setup_009e68(uint8_t d3, uint32_t palette);
void sor2_area_setup_009fbe(void);
void sor2_area_setup_009fc6(uint8_t d3, uint32_t palette);
void sor2_area_setup_00a03a(uint8_t d3, uint32_t palette);
void sor2_area_setup_00a0ae(void);
void sor2_area_setup_00a0b8(uint8_t d3, uint32_t palette);
void sor2_area_setup_00a0b6(void);
void sor2_area_setup_00a0da(uint8_t d3, uint32_t palette);
void sor2_area_setup_00a0ec(uint8_t d3, uint32_t palette);
void sor2_area_setup_009d5a(uint8_t d3, uint32_t palette);
void sor2_area_setup_009bcc(void);
void sor2_area_setup_009bba(void);
void sor2_area_setup_009d88(uint8_t d3, uint32_t palette);
void sor2_area_setup_0099fc(void);
void sor2_area_setup_00a0f0(uint8_t d3, uint32_t palette);
void sor2_area_setup_00a17a(uint8_t d3, uint32_t palette);
void sor2_area_setup_009b76(uint32_t palette);
void sor2_area_setup_009ba6(void);
void sor2_area_setup_00a1aa(uint8_t d3, uint32_t palette);
void sor2_area_setup_00a220(uint8_t d3, uint32_t palette);
void sor2_area_setup_00a252(void);
void sor2_area_setup_00a266(void);
void sor2_area_setup_00a278(uint8_t d3, uint32_t palette);
void sor2_area_setup_009cbe(uint8_t d3, uint32_t palette, uint32_t a1);

/* $00841A: an area's end where the camera glides on, then the walk off. */
void sor2_area_end_glide(uint8_t d3);
/* $008550: an area's end where the players line up, then the fade. */
void sor2_area_end_line_up(uint8_t d3);
/* $008626: an area's end where the players walk out to the right, then the fade. */
void sor2_area_end_walk_out(uint8_t d3);
/* $003616: Stage 6's sliding line scroll; writes `in`'s D2.W. */
sor2_left_t sor2_bg_scroll_slide_lines_draw(sor2_left_t in);  /* $003616: reads D2.W */

/* $00A322: the duel's stage 4 area set-up (sound $0102, display on, the tail). */
void sor2_area_setup_00a322(uint8_t d3, uint32_t palette);

/* $01A86E: enemy kind $20, state $30: leaping back after a throw (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind20_leap_back_state(uint32_t self, uint8_t d3);
/* $01A8CC: enemy kind $20, state $34: coming up from below the floor. */
void sor2_kind20_rise_from_below_state(uint32_t self);
/* $01339C: enemy kind $26, state $28: striking the held player again (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind26_hold_repeat_state(uint32_t self, uint8_t d3);
/* $012560: enemy kind $24, state $0E: held from behind, breaking free after $12 frames. */
void sor2_kind24_held_behind_state(uint32_t self);
/* $012462: enemy kind $24, state $2C: breaking free with a strike (d3: the dispatcher's D3.B, for $004FB2). */
void sor2_kind24_break_free_state(uint32_t self, uint8_t d3);

/* $0008C2: one pad's frame of a demo (pad A1, playback state A2, stream table A3). */
void sor2_demo_pad_feed(uint32_t pad, uint32_t state, uint32_t streams);
/* $023014: start the story's timed fade out (D1.W period, D6.W offset, D7.W count, A6 colours). */
void sor2_story_fade_out_start(uint16_t period, uint16_t offset, uint16_t count, uint32_t src);
/* $005DB4: one frame of the attract demo (game mode $08); `d3` as sor2_stage_frame's. */
void sor2_demo_frame(uint8_t d3);
/* $006214: a demo player's face to the VDP and name to +$78 (A2). */
void sor2_demo_player_face(uint32_t self);

/* $01022A: one object's sloped walls in the duel's stage $0C (A5 the object). */
void sor2_duel_wall_push(uint32_t obj);
/* $0102A2: the duel's round won by player 2 (the letters, the round's end). */
void sor2_duel_p2_wins_round(sor2_left_t r);

void sor2_kind2c_lurk_state(uint32_t self);    /* $01E576 (@inside, kind $2C state $24) */
void sor2_kind2c_drop_in_state(uint32_t self); /* $01E59C (@inside, kind $2C state $26) */
/* $01E21C, $01E20C: place a chain slot (or the next one, returned) above an object in depth. */
void sor2_chain_place_y(uint32_t self, uint32_t part, uint16_t d);
uint32_t sor2_chain_next_y(uint32_t self, uint32_t obj, uint16_t d);
/* $01E100: enemy kind $2C, state $1A: its chain shot up at a player off the ground. */
void sor2_kind2c_chain_up_state(uint32_t self);
/* $01E540: enemy kind $2C, state $22: after breaking out of a hold (d3: the pass's D3.B, for $004FB2). */
void sor2_kind2c_broke_free_state(uint32_t self, uint8_t d3);
/* $01FDCE (@inside sor2_kind32_held.c): kind $32 free again (state 2). */
void sor2_kind32_free_again(uint32_t self);
/* $020258: enemy kind $32, state $0E: held from behind. */
void sor2_kind32_held_behind_state(uint32_t self);
/* $01FD6E: enemy kind $32, state $22: a hop back once it lets go. */
void sor2_kind32_hop_back_state(uint32_t self);
/* $02034E: enemy kind $32, state $2C: the held player lifted over its head. */
void sor2_kind32_lifted_state(uint32_t self);

/* $00B148: Blaze's forward special, player state $28 of kind 4 (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_forward_special_blaze(uint32_t self, uint8_t d3);
/* $00B256: Max's forward special, player state $28 of kind 0 (d3: the dispatcher's D3.B, for $004CBE). */
void sor2_forward_special_max(uint32_t self, uint8_t d3);
/* $00B3A6: Skate's forward special, player state $28 of kind 6, steered by `buttons` (D7.W) (d3: for $004CBE). */
void sor2_forward_special_skate(uint32_t self, uint8_t d3, uint16_t buttons);

/* $00A2A0: the duel's area set-up for stage option 2 (sor2_duel_area_setups_a.c). */
void sor2_area_setup_00a2a0(uint8_t d3, uint32_t palette);
/* $00A2CC: the duel's area set-up for stage option 4; `a1`: $00910C's A1, the end of the third stream's unpacked data. */
void sor2_area_setup_00a2cc(uint8_t d3, uint32_t palette, uint32_t a1);
/* $00A3FA: the duel's area $0C set-up ($FFE7B0 cleared, sound $011A, display on, the tail). */
void sor2_area_setup_00a3fa(uint8_t d3, uint32_t palette);
/* $00A43A: the duel's area $0E set-up (sound $010A, display on, scroll set, the tail from $00A492). */
void sor2_area_setup_00a43a(uint8_t d3, uint32_t palette);
/* $00A3A6: the duel's area $0A set-up ($FF9800 filled with `d2`, $00910C's D2; sound $010D, the tail). */
void sor2_area_setup_00a3a6(uint8_t d3, uint32_t palette, uint32_t d2);

/* $011C7A: item kind $46's states 2, 8, $0A (table $0109FA): the fuse counts down. */
void sor2_kind46_fuse_count_state(uint32_t self);
/* $011C62: item kind $46's state $10: a new fuse, then state 8. */
void sor2_kind46_fuse_light_state(uint32_t self);
/* $011CA6: item kind $46's state 4: knocked loose, falls and bounces until the fuse runs out. */
void sor2_kind46_fuse_fall_state(uint32_t self);
/* $01A3FE: kind $20 state $22: rises until its Z speed turns, then stands. */
void sor2_kind20_slow_rise_state(uint32_t self);
/* $01E5C4: kind $2C state $28: the drop in lands (shake, sound $0426), then stands. */
void sor2_kind2c_drop_in_land_state(uint32_t self);
/* $01FF0C: kind $32 state $24: on its feet after a throw, +$D0 frames, then stands. */
void sor2_kind32_thrown_landing_state(uint32_t self);

/* $008234: the game's end: the players' initials entry, their frames until both are out, then the ending's mode (d3: $008188's D3.B). */
void sor2_game_end(uint8_t d3);


/* Helpers of the stage frame (sor2_stage_frame.c) that the demo's and the duel's frames share. */
uint8_t sor2_bcd_sub(uint8_t dst, uint8_t src, unsigned *x); /* SBCD on one byte; *x the borrow (sor2_obj_tally.c) */
/* The stage script's object $FFFA40 (+$0A, +$0C, +$0E, +$10 = $FFFF, +$02, +$06, +$1E). */
void sor2_script_object(uint16_t limit, uint16_t edge, uint16_t mode, uint16_t x, uint16_t y, uint16_t flags_word);
void sor2_script_object_play(void); /* the script object as play leaves it */
void sor2_stage_display(bool on);   /* bit 6 of $FFFDF7, then $FFFDF6 to the VDP (the menus' and title's too) */
/* A VDP DMA to VRAM with the Z80 off the bus ($007C48-$007DBE and its copies). */
void sor2_stage_dma_with_bus(uint32_t len_regs, uint32_t src_regs, uint16_t cmd_lo, uint32_t cmd, uint32_t first);
/* One play frame's objects ($007666-$0076A8): the players, enemies, items, camera, background. */
sor2_left_t sor2_play_objects(sor2_left_t r);
/* $007986: time over (the stage's and the demo's frames). */
void sor2_stage_time_over(sor2_left_t r);


/* One owner for helpers the ROM repeats inline. */
/* $011D5C (tail of $011CF8; $011C7A and $011CA6 jump in): the item goes off at its shadow and leaves play. */
void sor2_item_fuse_go_off(uint32_t self);
uint8_t sor2_bcd_add(uint8_t dst, uint8_t src, unsigned *x); /* ABCD on one byte; *x the carry (sor2_hud.c, hot) */
/* A VDP DMA with the Z80 off the bus: mode 2 with DMA on, length and source registers, `src_hi`, the
 * command's two words, mode 2 back, `cmd` as a long and the first word `first` by hand (sor2_vblank_handler.c, hot). */
void sor2_dma_with_bus(uint32_t len, uint32_t src, uint16_t src_hi, uint16_t cmd_hi, uint16_t cmd_lo, uint32_t cmd,
                       uint16_t first);

/* $FFE7B0-$FFEBAF cleared: the line scroll table (the area set-ups' loop, sor2_area_setups.c). */
void sor2_area_clear_line_scroll(void);
/* $009BD4: stage $0A area 0's set-up ($FF9800 filled with `d2`, $00910C's D2; sound $010D, the stage title, the tail). */
void sor2_area_setup_009bd4(uint8_t d3, uint32_t palette, uint32_t d2);
/* $009DAC: stage 8 area 6's set-up ($FF9800 filled with `d2`, $00910C's D2; the tail). */
void sor2_area_setup_009dac(uint8_t d3, uint32_t palette, uint32_t d2);
/* $009F2A: stage 4 area $0C's set-up ($FF9800 filled with `d2`, $00910C's D2; tiles $1188D0, sound $0114, the tail). */
void sor2_area_setup_009f2a(uint8_t d3, uint32_t palette, uint32_t d2);
/* $00A34C: the duel's area set-up for stage option 8; `d2`: $00910C's D2, the long it fills $FF9800 with. */
void sor2_area_setup_00a34c(uint8_t d3, uint32_t palette, uint32_t d2);

/* $013244: enemy kind $26, state $24 while it holds: the countdown +$C3 and the steps +$CE (D-122). */
void sor2_kind38_grab_holding(uint32_t self);

#endif
