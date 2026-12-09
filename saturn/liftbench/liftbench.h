/*
 * LIFTBENCH (M2.2b): the calls of one route frame, run on the lifted SoR2
 * routines in src/sor2/game/ as the Saturn build compiles them. Shared by
 * the Saturn program (main.c) and the host packer that writes its input
 * (tools/host_ref/mdrt/liftbench_pack.c), so both call the same way.
 *
 * LIFT.BIN, written by the packer from replay captures of one frame
 * (natbench_capture --frame, any entries via NATBENCH_ENTRIES). Every
 * field is a 32-bit big-endian word; every section starts on a 16-byte
 * boundary of the file:
 *   header  LB_HEADER_WORDS words (LB_H_*)
 *   base    64 KiB of 68000 work RAM: the first call's entry state
 *   calls   call_count records of LB_CALL_WORDS words (LB_C_*)
 *   diffs   per call, runs that turn base into its entry work RAM: a word
 *           (offset << 16 | length), then `length` bytes padded to a
 *           multiple of 4; length 1..65535
 * Each call's expected checksum is FNV-1a over the 16,384 big-endian
 * words of work RAM after the lifted routine (lb_checksum). The packer
 * writes the file only when, for every call, the lifted result equals the
 * 68000 interpreter's (all of work RAM but the reference's dead stack, and
 * returned values, as tests/parity/sor2_parity.c compares them). The file
 * is derived from the cartridge: keep it out of version control.
 */
#ifndef LIFTBENCH_H
#define LIFTBENCH_H

#include <stdbool.h>
#include <stdint.h>

#include "sor2_game.h"

#define LB_MAGIC 0x4C423033u /* "LB03" */
#define LB_MAX_CALLS 512u
#define LB_MAX_FILE 0x100000u /* Low work RAM on the Saturn */

enum {
    LB_H_MAGIC = 0,
    LB_H_CALL_COUNT,
    LB_H_FRAME,       /* the route frame the calls come from */
    LB_H_BASE_OFF,    /* file offsets of the sections */
    LB_H_CALLS_OFF,
    LB_H_DIFFS_OFF,
    LB_H_FILE_SIZE,
    LB_HEADER_WORDS = 16,
};

enum {
    LB_C_PC = 0,       /* the 68000 entry */
    LB_C_A,            /* A0-A7 at entry */
    LB_C_DIFF_OFF = LB_C_A + 8, /* from the start of the diffs section */
    LB_C_DIFF_BYTES,
    LB_C_REF_CYCLES,   /* 68000 instruction cycles, entry to return (refresh delays excluded) */
    LB_C_CHECKSUM,     /* work RAM after the lifted routine */
    LB_C_RESULT,       /* the values it returns (lb_result_t) */
    LB_C_D,            /* D0-D7 at entry */
    LB_CALL_WORDS = LB_C_D + 8 + 2, /* 24: a multiple of 4 words */
};

/* The values a lifted routine returns, packed as its callers would read
 * them from the original's registers (0 when it returns none). */
typedef uint32_t lb_result_t;

/* A chosen target folded into one word (lb_result_t), the same way for
 * the lifted routine and the reference's registers. */
static inline lb_result_t lb_target(bool found, uint32_t target, uint16_t dist, uint16_t dx, uint16_t dy,
                                    uint32_t dirs) {
    if (!found) return 0xFFFFFFFFu;
    return ((target & 0xFFFFu) << 16 | dist) ^ ((uint32_t)dx << 8) ^ ((uint32_t)dy << 20) ^ (dirs << 28) ^ dirs;
}

/* The same, read from the reference's registers at the return. */
static inline lb_result_t lb_reference_result(uint32_t pc, const uint32_t d[8], const uint32_t a[8],
                                              uint16_t sr) {
    switch (pc & 0x00FFFFFFu) {
    case 0x0053EAu:
    case 0x00E610u:
    case 0x00E624u: return sr & 1u; /* C */
    case 0x00E21Au:
    case 0x00DF6Eu: return a[4]; /* the script pointer it leaves */
    case 0x004B18u: return (sr & 1u) != 0u ? a[3] : 0u; /* the touched object when C */
    case 0x0052B4u: return a[3] != 0xFFFFF700u ? a[3] : 0u; /* the grabbed object */
    case 0x00E508u: return d[0] & 0xFFFFu; /* the count */
    case 0x00F234u:
    case 0x00F342u:
        return lb_target((sr & 1u) == 0u, a[0], (uint16_t)d[0], (uint16_t)d[2], (uint16_t)d[3], d[1]);
    case 0x00EDDCu:
    case 0x00EFA0u: return (d[5] & 0xFFu) << 8 | (d[3] & 0xFFu);
    case 0x0077D4u: return d[3] & 0xFFu; /* the D3.B it leaves */
    default: return 0u;
    }
}

/* Run the lifted routine for the 68000 entry `pc` with the entry address
 * registers `a` and data registers `d`, as its 68000 callers pass them
 * (tests/parity/sor2_parity.c's adapters), and set *result. False, having
 * run nothing, for an entry not lifted. */
static inline bool lift_call(uint32_t pc, const uint32_t a[8], const uint32_t d[8], lb_result_t *result) {
    const uint32_t d3 = d[3];
    const sor2_left_t left = {.d3 = (uint8_t)d3, .d6 = (uint16_t)d[6], .d7 = (uint16_t)d[7], .a6 = a[6], .d2 = d[2], .loose = 0u};
    *result = 0u;
    switch (pc & 0x00FFFFFFu) {
    case 0x00EFA0u: {
        const sor2_area_t r = sor2_enemy_walk_step(a[2], (uint16_t)d3);
        *result = (uint32_t)r.clamped << 8 | r.on_edge;
        return true;
    }
    case 0x00EDDCu: {
        const sor2_area_t r = sor2_move_in_area(a[2]);
        *result = (uint32_t)r.clamped << 8 | r.on_edge;
        return true;
    }
    case 0x0053EAu: *result = sor2_depth_overlap(a[2], a[3]) ? 1u : 0u; return true;
    case 0x004B18u: *result = sor2_find_touching(a[2]); return true;
    case 0x0052B4u: *result = sor2_find_grab(a[2]); return true;
    case 0x01101Au: (void)sor2_place_linked(a[5], d[2]); return true;
    case 0x00E508u: *result = sor2_count_enemies(); return true;
    case 0x00F234u:
    case 0x00F342u: {
        const sor2_target_t t = (pc & 0x00FFFFFFu) == 0x00F234u ? sor2_pick_target(a[2]) : sor2_pick_target_strict(a[2]);
        *result = lb_target(t.found, t.target, t.dist, t.dx, t.dy, t.dirs);
        return true;
    }
    case 0x007B20u: sor2_type6c_timer(); return true;
    case 0x020BDCu: (void)sor2_object_pass(d[2]); return true;
    case 0x020D0Eu: sor2_build_sprites(a[5]); return true;
    case 0x021F6Au: sor2_sort_draw_order(); return true;
    case 0x020DF4u: sor2_animate(a[5]); return true;
    case 0x021E98u: sor2_effect_sprite(a[5]); return true;
    case 0x021DD8u: sor2_marker_sprite(a[5]); return true;
    case 0x010F0Cu: (void)sor2_move_by_speed(a[2]); return true;
    case 0x010DB8u: sor2_drop_to_shadow(a[2]); return true;
    case 0x001B3Cu: sor2_draw_score(a[2]); return true;
    case 0x001CC4u: sor2_draw_lives(a[2]); return true;
    case 0x001CE8u: sor2_draw_panel(a[2], d3); return true;
    case 0x004CBEu: sor2_hit_test(a[2], (uint8_t)d3); return true;
    case 0x0007C8u: sor2_pad_frame(); return true;
    case 0x00E21Au: *result = sor2_place_script(a[4]); return true;
    case 0x00DF6Eu: { uint8_t b = (uint8_t)d3; *result = sor2_enemy_script(a[4], &b); return true; }
    case 0x00E610u: *result = sor2_player1_in_play() ? 0u : 1u; return true;
    case 0x00E624u: *result = sor2_player2_in_play() ? 0u : 1u; return true;
    case 0x00093Eu: sor2_vblank_game(); return true;
    case 0x00191Cu: sor2_upload_palette(); return true;
    case 0x0019CCu: sor2_read_pads(); return true;
    case 0x0019AEu: sor2_read_pads_z80_off(); return true;
    case 0x00DE6Au: (void)sor2_section_scripts((uint8_t)d3); return true;
    case 0x00385Cu: (void)sor2_scroll_camera(left); return true;
    case 0x001DAEu: (void)sor2_enemy_bars(left); return true;
    case 0x0077D4u: *result = sor2_life_step(a[2], (uint8_t)d3); return true;
    case 0x010C28u: sor2_item_on_ground(a[2]); return true;
    case 0x00B4CCu: /* D7.W: the buttons */
        (void)sor2_player_tick(a[2], a[1], (uint16_t)d[7], left);
        return true;
    case 0x00E7E0u: sor2_enemy_defeated(a[2]); return true;
    case 0x00E964u: sor2_enemy_knocked_down(a[2]); return true;
    case 0x00E63Eu: sor2_enemy_wait_wake(a[2]); return true;
    case 0x00E692u: sor2_enemy_blink_out(a[2]); return true;
    case 0x010AF0u: sor2_item_pass((uint8_t)d3); return true;
    case 0x013DAAu: sor2_enemy_approach(a[2], (uint8_t)d3); return true;
    case 0x0165B2u: sor2_kind18_walk_state(a[2]); return true;
    case 0x00049Au: sor2_vblank_interrupt(); return true;
    case 0x00DD76u: sor2_enemy_pass_start((uint8_t)d3); return true;
    case 0x00DD8Au: (void)sor2_enemy_pass(left); return true;
    case 0x003162u: (void)sor2_scroll_background(left); return true;
    case 0x008188u: sor2_area_flow((uint8_t)d3, (uint16_t)d[6], (uint16_t)d[7], a[6], d[2]); return true;
    default: return false;
    }
}

static inline uint32_t lb_be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* natbench_format.h's checksum over 64 KiB of work RAM, byte by byte so
 * that it needs no alignment and gives the same value on either host. */
static inline uint32_t lb_checksum(const uint8_t *wram) {
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < 0x10000u; i += 4u) {
        h = (h ^ lb_be32(wram + i)) * 16777619u;
    }
    return h;
}

#endif
