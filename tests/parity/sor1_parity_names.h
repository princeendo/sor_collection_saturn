#ifndef SOR1_PARITY_NAMES_H
#define SOR1_PARITY_NAMES_H
/*
 * SoR1's side of the shared parity driver (sor2_parity.c, sor2_boundary.c),
 * put before each of its files with -include: the game's own names and
 * addresses. A spec in tests/parity/sor1/ includes sor2_parity_entry.h and
 * ends in SOR1_PARITY_ENTRY.
 */
#define PARITY_SOR1
#define PARITY_GAME_H "sor1_game.h"
#define PARITY_WAIT_FLAG 0xFFFA00u
#define PARITY_SOUND_FRAME(entry) ((entry) == 0x072914u)
#define PARITY_PACKS "PLAYERS.PAK", "ART.PAK"
#define SOR2_VBLANK_WAIT_PC 0x01050Cu
#define SOR2_VBLANK_WAIT2_PC 0x01051Eu
#define SOR1_PARITY_ENTRY SOR2_PARITY_ENTRY

#define sor2_r8 sor1_r8
#define sor2_w8 sor1_w8
#define sor2_fault sor1_fault
#define sor2_open_core sor1_open_core
#define sor2_open_pack sor1_open_pack
#define sor2_outside_slice sor1_outside_slice
#define sor2_wait_vblank sor1_wait_vblank
#define sor2_sound_driver sor1_sound_driver
#define sor2_dev_write sor1_dev_write
#define sor2_dev_read sor1_dev_read
#endif
