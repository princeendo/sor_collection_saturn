/* Batch 51: how a stage's two planes scroll in each of its states, the end of a scroll, the
 * VBlank handler, and the answers to the last boss's question. */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004, Z80_BUSREQ = 0xA11100, PLANE_A = 0xFFE000, PLANE_B = 0xFFE100 };

/* @routine $019570
 * With bit 0 of $FFFA0D set, go on to the next part of the stage ($FFFF04): its end, from
 * the table at $0195D8, is where the plane stops to the right (+$1A; +$1E in stage 8, which
 * goes left), and the time starts again. After the last, begin the fade that ends the
 * stage. The other end is where the plane is now. */
void sor1_part_next(uint32_t plane) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    const uint8_t flags = sor1_r8(0xFFFA0Du);
    const uint32_t ahead = plane + (stage == 7u ? 0x1Eu : 0x1Au), behind = plane + (stage == 7u ? 0x1Au : 0x1Eu);
    sor1_w8(0xFFFA0Du, flags & 0xFEu);
    if ((flags & 1u) != 0u) {
        const uint16_t part = (uint16_t)(sor1_r16(0xFFFF04u) + 1u);
        const uint16_t end = sor1_be16(sor1_data((stage == 7u ? 0x0195E6u : 0x0195D8u) + part * 2u, 2u));
        sor1_w16(ahead, end);
        if ((end & 0x8000u) != 0u) {
            sor1_w8(0xFFFA71u, 1u);
            sor1_w16(0xFFFB0Cu, 0x40u);
        } else {
            sor1_w16(0xFFFF04u, part);
            if (stage == 2u) sor1_sea_start();
            sor1_make_48();
            sor1_time_start();
        }
    }
    sor1_w32(behind, sor1_r32(plane + 2u));
}

/* @routine $018F32
 * The same for the lift of stage 7: the next part moves it on ($FFFA14, $FFFA12). */
void sor1_part_next_lift(void) {
    const uint8_t flags = sor1_r8(0xFFFA0Du);
    sor1_w8(0xFFFA0Du, flags & 0xFEu);
    if ((flags & 1u) == 0u) return;
    sor1_w16(0xFFFF04u, (uint16_t)(sor1_r16(0xFFFF04u) + 1u));
    sor1_w8(0xFFFA14u, 1u);
    sor1_w16(0xFFFA12u, 0x0202u);
    sor1_w16(0xFFFB36u, 0u);
    sor1_w8(0xFFFA16u, 0u);
    sor1_w32(0xFFFC20u, 0u);
    sor1_time_start();
}

/* @routine $018E3C
 * Once no patterns are being unpacked and a plane is $220 pixels before its end (+$8C):
 * clear $FFFA1D, bring back the colours kept at $FFDD80, and queue the next patterns, a
 * list by $FFFA63 or else $FFFA61. With bit 6 of $FFFA05 set it is $FFFA63's, or in stage 5
 * none and $FFFA5A is set. */
void sor1_patterns_next(uint32_t plane) {
    if (sor1_r32(0xFFDCD0u) != 0u) return;
    sor1_w8(0xFFFA01u, 1u);
    if ((uint16_t)(sor1_r16(plane + 0x8Cu) - 0x220u) > sor1_r16(plane + 2u)) return;
    sor1_w8(0xFFFA1Du, 0u);
    sor1_copy128(0xFFDD80u, 0xFFF400u);
    uint16_t list = sor1_r8(0xFFFA63u);
    if ((sor1_r8(0xFFFA05u) & 0x40u) != 0u) {
        if (sor1_r16(0xFFFF02u) == 4u) {
            sor1_w8(0xFFFA5Au, 1u);
            return;
        }
    } else if (list == 0u) {
        const uint8_t next = sor1_r8(0xFFFA61u);
        if (next == 0u) return;
        list = (uint16_t)((next - 1u) * 3u + 12u);
    }
    sor1_patterns_add(list);
}

/* Note where a plane is and where it was: X at +$50 and +$52, Y at +$54 and +$56. */
static void note_x(uint32_t plane) {
    sor1_w16(plane + 0x50u, sor1_r16(plane + 2u));
    sor1_w16(plane + 0x52u, sor1_r16(plane + 6u));
}
static void note_y(uint32_t plane) {
    sor1_w16(plane + 0x54u, sor1_r16(plane + 0x0Eu));
    sor1_w16(plane + 0x56u, sor1_r16(plane + 0x12u));
}

/* $018CD4: once, $200 pixels before a plane's end, make the object of type 5 beside it. */
static void make_5(uint32_t plane) {
    uint16_t x = (uint16_t)(sor1_r16(plane + 0x8Cu) - 0x200u);
    if (sor1_r8(0xFFFA1Du) != 0u || x < sor1_r16(plane + 2u)) return;
    const uint16_t stage = sor1_r16(0xFFFF02u);
    uint32_t object;
    (void)sor1_free_d100(&object);
    (void)sor1_fill128(object, 0u);
    sor1_w8(object, 5u);
    sor1_w16(object + 0x14u, stage == 3u ? 0x20u : 0x40u);
    sor1_w16(object + 0x18u, stage == 6u ? (uint16_t)(0x5A8u - sor1_r16(0xFFE190u)) : 0xA8u);
    sor1_w8(0xFFFA1Du, 1u);
    x = (uint16_t)(x - 0x140u);
    sor1_w16(object + 0x10u, stage == 6u ? 0xFFC0u : x);
}

/* The rockets (type $D, with $FFFA1C set) or the napalm (type $E) that a finished scroll makes at a plane's X. */
static void make_blast(uint32_t plane) {
    uint32_t object;
    (void)sor1_free_d100(&object);
    sor1_w8(object, sor1_r8(0xFFFA1Cu) != 0u ? 0x0Du : 0x0Eu);
    sor1_w16(object + 0x10u, sor1_r16(plane + 2u));
}

/* $018DD2: the next patterns while $FFFA1D is set; at the plane's end take the limits kept
 * at +$96 and the state kept at +$94, and make an object. */
static void scroll_end(uint32_t plane) {
    if (sor1_r8(0xFFFA1Du) != 0u) sor1_patterns_next(plane);
    if (sor1_r16(plane + 0x8Cu) > sor1_r16(plane + 2u)) return;
    for (uint32_t i = 0; i < 16u; i += 4u) sor1_w32(plane + 0x1Au + i, sor1_r32(plane + 0x96u + i));
    sor1_w16(plane, sor1_r16(plane + 0x94u));
    make_blast(plane);
}

/* @routine $018C22
 * Scroll the front plane by its state (+0, 0 to 10). */
void sor1_front_step(uint32_t plane) {
    const uint16_t state = sor1_r16(plane);
    switch (state) {
    case 0:
    case 1:
    case 2:
        sor1_part_next(plane);
        sor1_camera_release(plane);
        sor1_camera_shake(plane);
        sor1_camera_follow(plane);
        if (state == 0u && sor1_r8(0xFFFA56u) != 0u) sor1_w32(plane + 0x0Au, 0xFFFC0000u);
        sor1_camera_move_x(plane);
        if (state == 0u) sor1_bands_scroll_own(plane);
        else note_x(plane);
        return;
    case 3: /* stage 7's lift */
        sor1_floor_shake(plane);
        sor1_part_next_lift();
        sor1_camera_follow(plane);
        sor1_camera_follow_y(plane);
        sor1_camera_move_x(plane);
        sor1_camera_move_y(plane);
        note_x(plane);
        note_y(plane);
        return;
    case 4: /* back 16 pixels a frame */
        sor1_w32(plane + 0x0Au, 0xFFF00000u);
        sor1_camera_move_x(plane);
        sor1_bands_scroll_own(plane);
        make_5(plane);
        return;
    case 5:
    case 6:
        sor1_w32(plane + 0x0Au, 0xFFF00000u);
        sor1_camera_move_x(plane);
        note_x(plane);
        make_5(plane);
        return;
    case 7: /* with the back plane */
        sor1_w32(plane + 0x0Au, sor1_r32(PLANE_B + 2u) - sor1_r32(PLANE_B + 6u));
        sor1_w32(plane + 0x16u, sor1_r32(PLANE_B + 0x0Eu) - sor1_r32(PLANE_B + 0x12u));
        sor1_camera_move_x(plane);
        sor1_camera_stop_y(plane);
        note_x(plane);
        note_y(plane);
        if (sor1_r8(plane + 0xA6u) == 0u) return;
        sor1_w32(plane + 0x22u, sor1_r32(plane + 0x0Eu));
        if (sor1_r16(plane + 0x0Eu) >= 8u) return;
        sor1_w8(plane + 0xA6u, 0u);
        sor1_w32(plane + 0x22u, 0u);
        sor1_w32(plane + 0x0Eu, 0u);
        sor1_w16(PLANE_A, 3u);
        return;
    case 8: /* on 16 pixels a frame */
        sor1_w32(plane + 0x0Au, 0x00100000u);
        sor1_camera_move_x(plane);
        sor1_bands_scroll_own(plane);
        scroll_end(plane);
        return;
    case 9:
    case 10:
        sor1_w32(plane + 0x0Au, 0x00100000u);
        sor1_camera_move_x(plane);
        note_x(plane);
        scroll_end(plane);
        return;
    default:
        return; /* no state: past the table */
    }
}

/* @routine $019332
 * Scroll the back plane by its state (+0, 0 to 7). */
void sor1_back_step(uint32_t plane) {
    switch (sor1_r16(plane)) {
    case 0:
        sor1_bands_scroll(plane, 0xFF5400u, sor1_r16(PLANE_A + 2u));
        if (sor1_r16(0xFFFF02u) != 4u) sor1_w32(plane + 0x0Eu, sor1_r32(PLANE_A + 0x0Eu));
        return;
    case 1: { /* a quarter of the front plane's X; all of it in stage 1 */
        const int16_t x = (int16_t)sor1_r16(PLANE_A + 2u);
        sor1_w32(plane + 6u, sor1_r32(plane + 2u));
        sor1_w16(plane + 2u, (uint16_t)(sor1_r16(0xFFFF02u) == 0u ? x : x >> 2));
        note_x(plane);
        return;
    }
    case 2:
        sor1_ripple_step();
        return;
    case 3: /* the lift goes up to its next floor (+$26), a pixel a frame */
        if (sor1_r8(0xFFFA15u) != 0u) {
            if (sor1_r16(plane + 0x0Eu) == sor1_r16(plane + 0x26u)) {
                sor1_w8(0xFFFA15u, 0u);
                sor1_w16(0xFFFB36u, 0u);
                sor1_w8(0xFFFA14u, 1u);
            } else {
                sor1_w32(plane + 0x16u, 0xFFFF0000u);
            }
        }
        sor1_w32(plane + 0x22u, sor1_r32(plane + 0x0Eu));
        sor1_camera_release(plane);
        sor1_camera_move_x(plane);
        sor1_camera_stop_y(plane);
        note_x(plane);
        note_y(plane);
        return;
    case 4:
        sor1_w32(plane + 0x16u, 0x00100000u);
        sor1_camera_move_x(plane);
        sor1_camera_stop_y(plane);
        note_y(plane);
        if (sor1_r16(plane + 0x0Eu) >= 0x500u) sor1_w16(plane, 5u);
        return;
    case 5:
        sor1_w32(plane + 0x0Au, 0xFFF00000u);
        sor1_camera_move_x(plane);
        sor1_camera_stop_y(plane);
        note_x(plane);
        make_5(plane);
        return;
    case 6:
        sor1_w32(plane + 0x0Au, 0x00100000u);
        sor1_camera_move_x(plane);
        sor1_camera_stop_y(plane);
        note_x(plane);
        if (sor1_r8(0xFFFA1Du) != 0u) sor1_patterns_next(plane);
        if (sor1_r16(plane + 2u) < 0x300u) return;
        sor1_w16(plane + 2u, 0x300u);
        sor1_w16(plane + 0x1Au, 0x300u);
        sor1_w16(plane + 0x1Eu, 0x300u);
        sor1_w16(PLANE_A + 0x1Au, 0x300u);
        sor1_w16(PLANE_A + 0x1Eu, 0x300u);
        sor1_w16(PLANE_A + 2u, 0x300u);
        sor1_w16(plane, 7u);
        sor1_w8(PLANE_A + 0xA6u, 1u);
        return;
    case 7:
        sor1_w32(plane + 0x16u, 0xFFF00000u);
        sor1_camera_move_x(plane);
        sor1_camera_stop_y(plane);
        note_y(plane);
        if (sor1_r16(plane + 0xA2u) < sor1_r16(plane + 0x0Eu)) return;
        sor1_w32(plane + 0x22u, sor1_r32(plane + 0x9Eu));
        sor1_w16(plane, sor1_r16(plane + 0x94u));
        sor1_w32(PLANE_A + 0x22u, sor1_r32(PLANE_A + 0x9Eu));
        sor1_w32(PLANE_A + 0x26u, sor1_r32(PLANE_A + 0xA2u));
        sor1_w32(PLANE_A + 0x0Eu, sor1_r32(PLANE_A + 0x90u));
        make_blast(plane);
        return;
    default:
        return; /* no state: past the table */
    }
}

/* @routine $018AF8
 * Scroll both planes, queue the cells that come into view, and clear the planes' moves (+$A, +$16). */
void sor1_planes_step(void) {
    sor1_front_step(PLANE_A);
    sor1_plane_edges(PLANE_A, 0xFF0000u, 0xFFEA00u, 0xFFEC40u);
    sor1_back_step(PLANE_B);
    sor1_plane_edges(PLANE_B, 0xFF2000u, 0xFFEB20u, 0xFFECE0u);
    sor1_w32(PLANE_A + 0x0Au, 0u);
    sor1_w32(PLANE_A + 0x16u, 0u);
    sor1_w32(PLANE_B + 0x0Au, 0u);
    sor1_w32(PLANE_B + 0x16u, 0u);
}

/* The VDP's registers for a DMA from work RAM, with the Z80 off the bus: the length's two,
 * the source's low two, and the command, by way of $FFFC00. */
static void dma(uint32_t length, uint16_t low, uint16_t middle, uint32_t command) {
    sor1_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    sor1_dev_write(VDP_CTRL, length, 4u);
    sor1_dev_write(VDP_CTRL, low, 2u);
    sor1_dev_write(VDP_CTRL, middle, 2u);
    sor1_dev_write(VDP_CTRL, 0x977Fu, 2u);
    sor1_w32(0xFFFC00u, command);
    sor1_dev_write(VDP_CTRL, command >> 16, 2u);
    sor1_dev_write(VDP_CTRL, command & 0xFFFFu, 2u);
    sor1_dev_write(Z80_BUSREQ, 0u, 2u);
}

/* The sprites from $FFDA00, to where `command` says in VRAM. */
static void sprites_send(uint32_t command) { dma(0x93409401u, 0x9500u, 0x96EDu, command); }

/* @routine $019D16
 * The VBlank handler. The frame's sends are for $FFFA00 = 1, by the scene ($FFFF06); 2 only
 * reads the pads and goes on with the unpacking. The sound driver runs once a frame, and
 * once more every sixth with bit 6 of $FFFF44 (50 Hz) set. */
void sor1_vblank(void) {
    const uint8_t frame = sor1_r8(0xFFFA00u);
    if (frame != 0u) {
        sor1_w8(0xFFFA00u, 0u);
        (void)sor1_dev_read(VDP_CTRL, 2u);
        if (frame != 2u) {
            sor1_dev_write(VDP_CTRL, 0x40000010u, 4u);
            sor1_dev_write(VDP_DATA, sor1_r16(PLANE_A + 0x0Eu), 2u);
            sor1_dev_write(VDP_DATA, sor1_r16(PLANE_B + 0x0Eu), 2u);
            const uint8_t colours = sor1_r8(0xFFFA01u);
            sor1_w8(0xFFFA01u, colours & 0xFEu);
            if ((colours & 1u) != 0u) {
                sor1_dev_write(Z80_BUSREQ, 0x0100u, 2u);
                sor1_dev_write(VDP_CTRL, 0x93409400u, 4u);
                sor1_dev_write(VDP_CTRL, 0x9500u, 2u);
                sor1_dev_write(VDP_CTRL, 0x96FAu, 2u);
                sor1_dev_write(VDP_CTRL, 0x977Fu, 2u);
                sor1_dev_write(VDP_CTRL, 0xC0000080u, 4u);
                sor1_dev_write(Z80_BUSREQ, 0u, 2u);
            }
            const uint16_t scene = sor1_r16(0xFFFF06u);
            if (scene == 2u) {
                const uint8_t part = sor1_r8(0xFFFA0Eu);
                if (part == 1u) dma(0x9300940Bu, 0x9500u, 0x9680u, 0x73400081u);
                if (part == 2u) dma(0x9300940Bu, 0x9500u, 0x968Bu, 0x73400081u);
                if (part == 3u) dma(0x93109403u, 0x9510u, 0x9683u, 0x40000080u);
                if (part == 4u) dma(0x93409402u, 0x9500u, 0x9696u, 0x46200080u);
                dma(0x93009402u, 0x9500u, 0x96AFu, 0x7C000082u);
                sprites_send(0x78000082u);
            } else {
                sor1_planes_vblank();
                if (scene == 0u) {
                    sor1_players_cells();
                    sor1_dma_waiting();
                } else if (scene == 1u) {
                    sor1_select_send();
                } else if (scene == 3u) {
                    const uint32_t cell = sor1_r32(0xFFF914u);
                    if (cell != 0u) {
                        sor1_w32(0xFFF914u, 0u);
                        sor1_dev_write(VDP_CTRL, cell, 4u);
                        sor1_dev_write(VDP_DATA, sor1_r16(0xFFF918u), 2u);
                    }
                    const uint16_t cells = sor1_r16(0xFFF926u);
                    if (cells != 0u) {
                        sor1_w16(0xFFF926u, 0u);
                        sor1_dev_write(VDP_CTRL, cells, 2u);
                        sor1_dev_write(VDP_CTRL, 3u, 2u);
                        sor1_cells_send72(0xFFF928u);
                    }
                } else {
                    sor1_panel_send();
                    sor1_scores_send();
                    sor1_bonus_lines();
                    sor1_bonus_send();
                }
                sprites_send(0x70000083u);
                if (scene == 0u) {
                    sor1_panel_send();
                    sor1_stage_send();
                }
            }
            const uint16_t wait = sor1_r16(0xFFFB06u);
            if (wait != 0u) sor1_w16(0xFFFB06u, (uint16_t)(wait - 1u));
            sor1_w16(0xFFFB08u, (uint16_t)(sor1_r16(0xFFFB08u) + 1u));
        }
        sor1_pads_read();
        sor1_nemesis_send();
    }
    if ((sor1_r8(0xFFFF44u) & 0x40u) != 0u && sor1_count_round(0xFFFA19u, 0u, 5u) == 0u) sor1_sound_driver(0x072914u);
    sor1_sound_driver(0x072914u);
}

/* @routine $0120EC
 * A player's answer to the last boss's question: while bit 4 of +$59 is set and the talk is
 * at a step that takes one (bit 7 in the table at $0120AA), up and down choose (bit 3) and
 * a button takes it (bit 5) and goes on; with one player the lower choice goes on eight
 * steps. Then queue the player's marker. */
void sor1_answer(uint32_t player) {
    const uint8_t flags = sor1_r8(player + 0x59u);
    if ((flags & 0x10u) == 0u) return;
    const uint8_t pad = sor1_r8(player + 0x54u);
    sor1_w16(player + 0x54u, 0u);
    const uint16_t step = sor1_r16(0xFFDE04u);
    if ((sor1_data(0x0120AAu + step, 1u)[0] & 0x80u) == 0u || (flags & 0x20u) != 0u) return;
    uint8_t now = flags;
    if ((pad & 1u) != 0u) now &= 0xF7u;
    else if ((pad & 2u) != 0u) now |= 8u;
    if (now != flags) sor1_sound_queue(0xB9u);
    const bool low = (now & 8u) != 0u;
    if ((pad & 0x70u) != 0u) {
        sor1_sound_queue(0xBAu);
        now |= 0x20u;
        sor1_w16(0xFFDE04u, (uint16_t)(step + (sor1_r8(0xFFFF18u) != 3u && low ? 8u : 1u)));
    }
    sor1_w8(player + 0x59u, now);
    const bool first = (player & 0xFFFFu) == 0xB800u;
    const uint32_t cells = first ? 0xFFDE60u : 0xFFDEA0u;
    sor1_w32(cells, first ? 0x52820003u : 0x52C40003u);
    sor1_w32(cells + 4u, 2u);
    sor1_text_lines(low ? 0x012276u : 0x01226Eu, cells + 8u, 1u);
}
