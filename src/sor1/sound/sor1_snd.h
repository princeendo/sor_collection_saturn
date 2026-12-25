/*
 * SoR1's 68000 sound driver as native C (M3.3-audio): its one entry, on the
 * driver's work RAM ($FFF000-$FFF26F in g_wram) and its cartridge data
 * (sor1_data). No 68000 state: no registers, condition codes, cycles, stack
 * or bus time.
 *
 * The game asks for a sound in the queue at $FFF00A (sor1_sound_queue) and
 * calls the entry once a VBlank, twice in every sixth on a 50 Hz console.
 *
 * The device traffic goes through sor1_snd_io_t. The polls of the YM2612's and the
 * Z80 driver's busy flags and the Z80 bus requests are not made: the sink takes
 * each write when it is made.
 */
#ifndef SOR1_SND_H
#define SOR1_SND_H

#include <stdint.h>

typedef struct {
    void (*ym)(void *ctx, uint8_t part, uint8_t reg, uint8_t value); /* $A04000 + 2 * part, then + 1 */
    void (*psg)(void *ctx, uint8_t value);                           /* $C00011 */
    void (*z80_w8)(void *ctx, uint16_t addr, uint8_t value);         /* $A01FFF: a sample's number */
    uint8_t (*z80_r8)(void *ctx, uint16_t addr);                     /* $A01FF6: not 0 while an effect's sample plays */
    void *ctx;
} sor1_snd_io_t;

/* Where the driver's device traffic goes; must be set before the first frame. */
void sor1_snd_set_io(const sor1_snd_io_t *io);

void sor1_snd_frame(void); /* $072914 */

#endif
