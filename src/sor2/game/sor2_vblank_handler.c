/*
 * The VBlank interrupt handler (M2.2b): pads, the players' and the third
 * object's tile DMAs, the mode's VBlank work, the palette, the sprite
 * table and the stage graphics DMAs, then the sound driver's frame. Every
 * port access goes through sor2_dev_read, sor2_dev_write and sor2_vdp_*
 * in the original's order and sizes. The register save and restore
 * (MOVEM, RTE) and the interrupt masking around each DMA (MOVE SR,-(A7);
 * ORI #$0700,SR ... MOVE (A7)+,SR) are left out.
 */
#include "sor2_game.h"

enum {
    Z80_BUSREQ = 0xA11100u,     /* word $100: request the bus, 0: release; bit 0 read: not granted yet */
    IO_VERSION = 0xA10001u,     /* bit 6: a PAL console */
    MODE2_COPY = 0xFFFFFDF6u,   /* word: VDP mode register 2 ($81xx) as last set */
    DMA_ENABLE = 0x0010u,       /* mode register 2 bit 4: DMA on */
    IN_VBLANK = 0xFFFFFC4Bu,    /* byte: set here; nonzero, the frame's work is still pending */
    VBLANK_FLAGS = 0xFFFFFC10u, /* byte: bit 0 sprite table DMA, bit 1 run the mode's VBlank work */
    FRAME_COUNT = 0xFFFFFC11u,  /* byte: frames the handler has done its work in */
    GAME_MODE = 0xFFFFFC02u,    /* word: negative, its low bits (& $7C) index MODE_TABLE */
    MODE_TABLE = 0x0011B8u,     /* longs: the modes' VBlank work */
    SPRITES = 0xFFFFEC80u,      /* the sprite table; its first long cleared after the DMA */
    GFX_PENDING = 0xFFFFFC54u,  /* byte; bit 0: a stage graphics DMA ($00F6D0) */
    GFX_COMMAND = 0xFFFFFC56u,  /* long: its VRAM write command */
    GFX_LENGTH = 0xFFFFFC5Au,   /* long: its length registers ($94xx93xx) */
    GFX_BUFFER = 0xFFFFA900u,   /* the unpacked graphics */
    PAL_COUNT = 0xFFFFFCFFu,    /* byte: PAL frames; from 5 on, the driver runs twice */
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    OBJECT3 = 0xFFFFF100u,
    FLAGS = 0x1Eu,              /* object byte: bit 5 tiles to send, bit 6 colours to send */
    TILE_REGS = 0x3Cu,          /* object long: the DMA source registers ($95xx96xx, $97xx) */
    TILE_LENGTH = 0xB4u,        /* object long: the DMA length registers ($94xx93xx) */
    COLOURS = 0xA0u,            /* object long: 64 colour words */
    DRIVER_FRAME = 0x040000u,   /* the sound driver's two frame entries */
    DRIVER_FRAME2 = 0x040004u,
};

/* MOVE.W #$100,$A11100 and the BTST #0 loop on its byte until granted. */
static void z80_bus_take(void) {
    sor2_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUSREQ, 1u) & 0x01u) != 0u) {
    }
}

static void z80_bus_release(void) { sor2_dev_write(Z80_BUSREQ, 0x0000u, 2u); }

/* One DMA with the Z80 off the bus: DMA on in mode register 2, the length
 * registers `len` and source registers `src` (longs), the top source
 * register `src_hi`, the destination command as two words (`cmd_hi`,
 * `cmd_lo`), mode register 2 back, the command `cmd` again as a long and
 * the source's first word `first` written by hand. The ROM repeats this
 * code inline in each place; the palette and scroll DMAs ($00191C,
 * $00093E, $023564), the stage's, the demo's and the duel's set-ups and
 * the select screen call this one copy. */
void sor2_dma_with_bus(uint32_t len, uint32_t src, uint16_t src_hi, uint16_t cmd_hi, uint16_t cmd_lo,
                       uint32_t cmd, uint16_t first) {
    z80_bus_take();
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | DMA_ENABLE));
    sor2_vdp_ctrl32(len);
    sor2_vdp_ctrl32(src);
    sor2_vdp_ctrl(src_hi);
    sor2_vdp_ctrl(cmd_hi);
    sor2_vdp_ctrl(cmd_lo);
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl32(cmd);
    sor2_vdp_data(first);
    z80_bus_release();
}

/* $0004B2-$00052C (and $000554, $0005D4): when bit 5 of the object's
 * +$1E is set, its tiles by DMA (length +$B4, source registers at +$3C)
 * to `cmd`; the first word by hand from the source address those
 * registers give ((97 << 16 | 96 << 8 | 95) * 2); then bit 5 cleared. */
static void object_tiles(uint32_t obj, uint16_t cmd_lo, uint32_t cmd) {
    if ((sor2_r8(obj + FLAGS) & 0x20u) == 0u) return;
    const uint32_t regs = sor2_r32(obj + TILE_REGS);
    const uint8_t *r = sor2_data(regs, 6u);
    const uint32_t src = ((uint32_t)r[5] << 16 | (uint32_t)r[3] << 8 | r[1]) * 2u;
    sor2_dma_with_bus(sor2_r32(obj + TILE_LENGTH), sor2_be32(r), sor2_be16(r + 4), (uint16_t)(cmd >> 16), cmd_lo,
                      cmd, sor2_be16(sor2_data(src, 2u)));
    sor2_w8(obj + FLAGS, (uint8_t)(sor2_r8(obj + FLAGS) & ~0x20u));
}

/* $00072C-$00075C (and $00075E): when bit 6 of the object's +$1E is set,
 * its 64 colour words (+$A0) to CRAM at `cmd`; then bit 6 cleared. */
static void object_colours(uint32_t obj, uint32_t cmd) {
    if ((sor2_r8(obj + FLAGS) & 0x40u) == 0u) return;
    const uint32_t src = sor2_r32(obj + COLOURS);
    sor2_vdp_ctrl32(cmd);
    for (uint32_t i = 0; i < 64u; i++) sor2_vdp_data(sor2_be16(sor2_data(src + 2u * i, 2u)));
    sor2_w8(obj + FLAGS, (uint8_t)(sor2_r8(obj + FLAGS) & ~0x40u));
}

/*
 * The lost-tick rule (D-107; AGENTS.md's one exception to "no DMA stalls",
 * Colin's decision of 2026-12-05). A data rule on the stage DMA's word count
 * and the display bit only: no cycle count, no DMA timing.
 */
static bool s_tick_lost;

bool sor2_stage_dma_loses_tick(uint32_t words, bool display_on) {
    return display_on && (words == 0u ? 0x10000u : words) >= SOR2_LOST_TICK_WORDS;
}

bool sor2_vblank_tick_lost(void) { return s_tick_lost; }

/* $00053C-$00054A: the mode's VBlank work, JSR (A1) through MODE_TABLE. */
static void mode_work(void) {
    const uint32_t target = sor2_be32(sor2_data(MODE_TABLE + (sor2_r16(GAME_MODE) & 0x7Cu), 4u));
    switch (target) {
    case 0x0011E4u: sor2_vblank_idle(); break;
    case 0x00093Eu: sor2_vblank_game(); break;
    case 0x023564u: sor2_story_vblank(); break;
    default: sor2_outside_slice(target); break;
    }
}

/*
 * @routine $00049A
 *
 * The VBlank interrupt handler. Unless $FFFC4B is still set (the last
 * frame's work not taken up yet), it sets it and: reads the pads with the
 * Z80 off the bus ($0019AE); sends player 1's tiles (VRAM $3000); clears
 * bit 1 of $FFFC10 and, when it was set and the mode $FFFC02 is negative,
 * runs the mode's VBlank work from the table at $0011B8; uploads the
 * palette ($00191C); sends player 2's tiles (VRAM $3A00) and the object
 * at $FFF100's (VRAM $2A00 in the second bank); the sprite table at
 * $FFEC80 to VRAM $D400 when bit 0 of $FFFC10 is set (then clears the bit
 * and the table's first long); the stage graphics at $FFA900 when bit 0
 * of $FFFC54 is set (then clears it); the players' colours (CRAM $7F00 and
 * $7F80) when bit 6 of their +$1E is set; and counts $FFFC11. Always: the
 * sound driver's frame ($040000, $040004), and on a PAL console (bit 6 of
 * $A10001) $FFFCFF counted, the driver's frame again once it reaches 5.
 * An interrupt: no caller reads anything. Beyond the original, it notes
 * whether its stage graphics DMA loses the logic's tick
 * (sor2_vblank_tick_lost, the D-107 rule), which the schedulers read.
 */
void sor2_vblank_interrupt(void) {
    s_tick_lost = false;
    if (sor2_r8(IN_VBLANK) == 0u) {
        sor2_w8(IN_VBLANK, 0xFFu);
        sor2_read_pads_z80_off();
        object_tiles(PLAYER1, 0x0080u, 0x70000000u);
        const uint8_t flags = sor2_r8(VBLANK_FLAGS);
        sor2_w8(VBLANK_FLAGS, (uint8_t)(flags & ~0x02u));
        if ((flags & 0x02u) != 0u && (sor2_r16(GAME_MODE) & 0x8000u) != 0u) mode_work();
        sor2_upload_palette();
        object_tiles(PLAYER2, 0x0080u, 0x7A000000u);
        object_tiles(OBJECT3, 0x0082u, 0x6A000002u);
        if ((sor2_r8(VBLANK_FLAGS) & 0x01u) != 0u) {
            sor2_dma_with_bus(0x94019340u, 0x96F69540u, 0x977Fu, 0x5400u, 0x0083u, 0x54000003u, sor2_r16(SPRITES));
            sor2_w8(VBLANK_FLAGS, (uint8_t)(sor2_r8(VBLANK_FLAGS) & ~0x01u));
            sor2_w32(SPRITES, 0u);
        }
        if ((sor2_r8(GFX_PENDING) & 0x01u) != 0u) {
            const uint32_t cmd = sor2_r32(GFX_COMMAND) | 0x0080u;
            const uint32_t len = sor2_r32(GFX_LENGTH); /* $94hh93ll */
            sor2_dma_with_bus(len, 0x96D49580u, 0x977Fu, (uint16_t)(cmd >> 16), (uint16_t)cmd, cmd,
                              sor2_r16(GFX_BUFFER));
            /* The lost tick (D-107): the DMA runs with mode register 2 as
             * MODE2_COPY sets it (DMA on), so its display bit is the one. */
            s_tick_lost = sor2_stage_dma_loses_tick((len >> 8 & 0xFF00u) | (len & 0x00FFu),
                                                    (sor2_r16(MODE2_COPY) & 0x0040u) != 0u);
            sor2_w8(GFX_PENDING, (uint8_t)(sor2_r8(GFX_PENDING) & ~0x01u));
        }
        object_colours(PLAYER1, 0x7F000003u);
        object_colours(PLAYER2, 0x7F800003u);
        sor2_w8(FRAME_COUNT, (uint8_t)(sor2_r8(FRAME_COUNT) + 1u));
    }
    sor2_sound_driver(DRIVER_FRAME);
    sor2_sound_driver(DRIVER_FRAME2);
    if ((sor2_dev_read(IO_VERSION, 1u) & 0x40u) == 0u) return;
    sor2_w8(PAL_COUNT, (uint8_t)(sor2_r8(PAL_COUNT) + 1u));
    if (sor2_r8(PAL_COUNT) < 5u) return;
    if (g_sor2_jpeu) sor2_w8(PAL_COUNT, 0u); /* JP/EU $0007B6: the USA count never restarts */
    sor2_sound_driver(DRIVER_FRAME);
    sor2_sound_driver(DRIVER_FRAME2);
}
