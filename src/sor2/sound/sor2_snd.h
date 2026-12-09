/*
 * SoR2's 68000 sound driver as native C (M2.3-audio step 2): the four
 * entries the game calls, on the driver's work RAM ($FFA000-$FFA7FF in
 * g_wram, through sor2_r8/sor2_w8 and friends, sor2_game.h) and its
 * cartridge data (sor2_data). No 68000 state: no registers, condition
 * codes, cycles, stack or bus time. Where the original carries a register
 * from one channel routine to the next (D0, D7 of the FM channels) the C
 * passes it explicitly.
 *
 * Its device traffic goes through sor2_snd_io_t: YM2612 writes, PSG writes,
 * and Z80 RAM reads and writes (the DAC requests, the Z80's busy and
 * sample flags). The YM2612 busy polls and the Z80 bus request and release
 * are not made: the sink takes each write when it is made. A Z80 RAM read
 * is answered by the sink (the host parity harness replays the reference's
 * answers; the Saturn answers from sat_audio's state).
 *
 * Each routine is tagged "@routine $XXXXXX" with its 68000 entry
 * (tools/decomp/verify_coverage.py scans src/sor2/sound/ too).
 */
#ifndef SOR2_SND_H
#define SOR2_SND_H

#include <stdint.h>

typedef struct {
    void (*ym)(void *ctx, uint8_t port, uint8_t value);       /* port 0-3: $A04000 + port */
    void (*psg)(void *ctx, uint8_t value);                    /* $C00011 */
    void (*z80_w8)(void *ctx, uint16_t addr, uint8_t value);  /* Z80 RAM: $A00000 + addr */
    uint8_t (*z80_r8)(void *ctx, uint16_t addr);
    void *ctx;
} sor2_snd_io_t;

/* Where the driver's device traffic goes; must be set before any entry. */
void sor2_snd_set_io(const sor2_snd_io_t *io);

void sor2_snd_frame(void);               /* $040000: the music channels, the sample channel, the Z80 flag */
void sor2_snd_effects(void);             /* $040004: the effect channels */
void sor2_snd_request(uint16_t request); /* $040008: a request (D0.W; D1 is 0 at every call site) */
void sor2_snd_reset(void);               /* $04000C: the driver's start at reset */

#endif
