/* Batch 22: a player's state in the air and how a state begins. */
#include "sor1_game.h"

/* @routine $002000
 * A state of a player in the air: unless a blow holds it still, it falls, and character 2
 * goes on to the next frame but for frame 3. */
void sor1_state_air(uint32_t player) {
    if (sor1_blow_holds(player)) return;
    sor1_gravity_slow_fall(player);
    if (sor1_r8(player + 0x50u) == 2u && sor1_r8(player + 0x0Au) != 3u) sor1_frame_step(player);
}

/* @routine $002C7E
 * A player's new state (+$30), unless it is in it, with its animation, from the table at
 * $002F2C, frame time, speed and flags. */
void sor1_state_set(uint32_t player, uint8_t state) {
    if (sor1_r8(player + 0x30u) == state) return;
    sor1_w8(player + 0x30u, state);
    sor1_state_animation(player, sor1_r32(player + 4u), sor1_data(0x002F2Cu + state, 1u)[0]);
    sor1_frame_time(player);
    sor1_state_speed(player);
    sor1_state_flags(player);
}
