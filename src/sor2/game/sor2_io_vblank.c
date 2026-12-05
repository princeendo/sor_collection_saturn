/*
 * VBlank work that takes the Z80 off the bus for a VDP DMA (M2.2b): the
 * palette upload and the in-game VBlank mode handler. Every port access
 * goes through sor2_dev_read, sor2_dev_write and sor2_vdp_* in the
 * original's order and sizes. The interrupt masking around each DMA
 * (MOVE SR,-(A7); ORI #$0700,SR ... MOVE (A7)+,SR) is left out.
 */
#include "sor2_game.h"

enum {
    Z80_BUSREQ = 0xA11100u,   /* word $100: request the bus, 0: release; bit 0 read: not granted yet */
    IO_VERSION = 0xA10001u,   /* bit 6: a PAL console */
    MODE2_COPY = 0xFFFFFDF6u, /* word: VDP mode register 2 ($81xx) as last set */
    DMA_ENABLE = 0x0010u,     /* mode register 2 bit 4: DMA on */
    PALETTE = 0xFFFFEC00u,    /* 64 colours */
    PALETTE_DIRTY = 0xFFFFFC4Bu, /* byte: nonzero, upload the palette; the VBlank handler
                                  * sets it at $0004A6 and skips its work while it is set */
    /* $00093E */
    VSCROLL_DMA = 0xFFFFFC40u,   /* byte: nonzero, VSRAM from $FFEBB0 by DMA */
    HSCROLL_DMA = 0xFFFFFC41u,   /* byte: nonzero, H scroll from $FFE7B0 by DMA; negative: full */
    VSCROLL_BUF = 0xFFFFEBB0u,
    HSCROLL_BUF = 0xFFFFE7B0u,
    SWAP_PLANES = 0xFFFFFC55u,   /* byte: nonzero, plane A and B scroll words swapped */
    SCROLL_FC1A = 0xFFFFFC1Au,   /* words: scroll values */
    SCROLL_FC1E = 0xFFFFFC1Eu,
    SCROLL_FC22 = 0xFFFFFC22u,
    SCROLL_FC26 = 0xFFFFFC26u,
    SCROLL_FC4E = 0xFFFFFC4Eu,
    SCROLL_FC64 = 0xFFFFFC64u,
    STAGE = 0xFFFFFC42u,         /* word: the stage, a word offset */
    ROUND = 0xFFFFFC44u,         /* word: the stage's section, a word offset */
    CYCLE_ON = 0xFFFFFCFDu,      /* byte: nonzero, palette cycling runs */
    PADS_FROZEN = 0xFFFFFC3Fu,   /* byte: nonzero, paused: no cycling */
    CYCLE_DELAY = 0xFFFFFC16u,   /* byte: frames to the next cycle step */
    CYCLE_STEP = 0xFFFFFC06u,    /* word: the step in the cycle */
    CYCLE_TABLE = 0x000B32u,     /* per stage, per section: the cycle's records */
};

static int32_t sext16(uint16_t v) { return (int16_t)v; }

/* MOVE.W #$100,$A11100 and the BTST #0 loop on its byte until granted. */
static void z80_bus_take(void) {
    sor2_dev_write(Z80_BUSREQ, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUSREQ, 1u) & 0x01u) != 0u) {
    }
}

static void z80_bus_release(void) { sor2_dev_write(Z80_BUSREQ, 0x0000u, 2u); }

/* One DMA from work RAM with the Z80 off the bus: DMA on in mode register
 * 2, the length and source registers (`len`, `src`: two register writes
 * each, as longs), the source's top register $977F, the destination
 * command as two words (`cmd_hi`, `cmd_lo`), mode register 2 back, then
 * the command again without the DMA bit (`cmd`) and the first word at
 * `first` written by hand. */
static void dma_with_bus(uint32_t len, uint32_t src, uint16_t cmd_hi, uint16_t cmd_lo, uint32_t cmd,
                         uint32_t first) {
    z80_bus_take();
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | DMA_ENABLE));
    sor2_vdp_ctrl32(len);
    sor2_vdp_ctrl32(src);
    sor2_vdp_ctrl(0x977Fu);
    sor2_vdp_ctrl(cmd_hi);
    sor2_vdp_ctrl(cmd_lo);
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl32(cmd);
    sor2_vdp_data(sor2_r16(first));
    z80_bus_release();
}

/*
 * @routine $00191C
 *
 * When $FFFC4B is set, clear it and upload the palette at $FFEC00 to CRAM
 * by DMA ($40 words) with the Z80 off the bus. Before that it reads the
 * version register $A10001 (a byte); on a PAL console the original then
 * spins $6EE times (DBF on D7), a delay with no other effect, left out.
 * Its caller (the VBlank handler at $00054C) reads no register it leaves.
 */
void sor2_upload_palette(void) {
    if (sor2_r8(PALETTE_DIRTY) == 0u) return;
    sor2_w8(PALETTE_DIRTY, 0u);
    (void)sor2_dev_read(IO_VERSION, 1u);
    dma_with_bus(0x94009340u, 0x96F69500u, 0xC000u, 0x0080u, 0xC0000000u, PALETTE);
}

/* $000AAE-$000B30: one palette cycle step, every $FFFC16 + 1 frames. */
static void palette_cycle(void) {
    if (sor2_r8(CYCLE_ON) == 0u) return;
    if (sor2_r8(PADS_FROZEN) != 0u) return;
    const uint8_t delay = sor2_r8(CYCLE_DELAY);
    sor2_w8(CYCLE_DELAY, (uint8_t)(delay - 1u));
    if (delay > 1u) return; /* SUBQ.B #1; BHI */
    sor2_w8(PALETTE_DIRTY, 0xFFu);
    uint32_t a0 = (uint32_t)((int32_t)CYCLE_TABLE + sext16(sor2_r16(STAGE)));
    a0 = (uint32_t)((int32_t)a0 + sext16(sor2_be16(sor2_data(a0, 2u))));
    uint32_t a1 = a0;
    const uint16_t sec = (uint16_t)(sor2_r16(ROUND) * 2u);
    const uint16_t rec = sor2_be16(sor2_data((uint32_t)((int32_t)a0 + sext16(sec)), 2u));
    if (rec == 0u) return;
    a0 = (uint32_t)((int32_t)a0 + sext16(rec));
    a1 = (uint32_t)((int32_t)a1 + sext16(sor2_be16(sor2_data((uint32_t)((int32_t)a1 + sext16(sec) + 2), 2u))));
    const uint16_t step = sor2_r16(CYCLE_STEP);
    const uint8_t colours = *sor2_data((uint32_t)((int32_t)a0 + sext16(step) + 4), 1u);
    a1 += (uint32_t)colours * 2u;
    const uint8_t *r = sor2_data(a0, 4u);
    sor2_w8(CYCLE_DELAY, r[1]);
    const uint16_t next = (uint16_t)(step + 1u);
    sor2_w16(CYCLE_STEP, next);
    if ((uint8_t)next == r[0]) sor2_w16(CYCLE_STEP, 0u);
    const uint32_t dst = PALETTE + r[2];
    for (uint32_t i = 0; i <= r[3]; i++) sor2_w16(dst + 2u * i, sor2_be16(sor2_data(a1 + 2u * i, 2u)));
}

/*
 * @routine $00093E
 *
 * The in-game VBlank mode handler. The pads for the frame ($0007C8);
 * the vertical scroll: by DMA from $FFEBB0 ($28 words) when $FFFC40 is
 * set, else plane A and B words written at VSRAM 0 (swapped when $FFFC55
 * is set; FC4E added to plane A on stage 6 ($FC42 = 6) section 4 ($FC44
 * = 8)); the horizontal scroll: by DMA from $FFE7B0 ($0200 words) when
 * $FFFC41 is set, else the first line's two words; then VDP register $0B
 * as $8B00, | 4 for the VSRAM DMA, | 2 (and | 1 when $FFFC41 is negative)
 * for the H scroll DMA. Last, unless $FFFCFD is clear or $FFFC3F is set,
 * a palette cycle step when $FFFC16 counts down to it ($000AAE). Its
 * callers (the mode tables at $000490 and $00054A) read no register it
 * leaves.
 */
void sor2_vblank_game(void) {
    sor2_pad_frame();
    uint16_t mode3 = 0x8B00u;
    if (sor2_r8(VSCROLL_DMA) != 0u) {
        mode3 |= 0x0004u;
        dma_with_bus(0x94009328u, 0x96F595D8u, 0x4000u, 0x0090u, 0x40000010u, VSCROLL_BUF);
    } else {
        sor2_vdp_ctrl32(0x40000010u);
        if (sor2_r8(SWAP_PLANES) != 0u) {
            sor2_vdp_data((uint16_t)(sor2_r16(SCROLL_FC26) + sor2_r16(SCROLL_FC4E)));
            sor2_vdp_data(sor2_r16(SCROLL_FC1E));
        } else {
            uint16_t a = 0u;
            if (sor2_r16(STAGE) == 6u && sor2_r16(ROUND) == 8u) a = sor2_r16(SCROLL_FC4E);
            sor2_vdp_data((uint16_t)(a + sor2_r16(SCROLL_FC1E)));
            sor2_vdp_data((uint16_t)(sor2_r16(SCROLL_FC26) + sor2_r16(SCROLL_FC4E) + sor2_r16(SCROLL_FC64)));
        }
    }
    const uint8_t hscroll = sor2_r8(HSCROLL_DMA);
    if (hscroll != 0u) {
        if ((hscroll & 0x80u) != 0u) mode3 |= 0x0001u;
        mode3 |= 0x0002u;
        dma_with_bus(0x94029300u, 0x96F395D8u, 0x5800u, 0x0083u, 0x58000003u, HSCROLL_BUF);
    } else {
        sor2_vdp_ctrl32(0x58000003u);
        if (sor2_r8(SWAP_PLANES) != 0u) {
            sor2_vdp_data(sor2_r16(SCROLL_FC22));
            sor2_vdp_data(sor2_r16(SCROLL_FC1A));
        } else {
            sor2_vdp_data(sor2_r16(SCROLL_FC1A));
            sor2_vdp_data(sor2_r16(SCROLL_FC22));
        }
    }
    sor2_vdp_ctrl(mode3);
    palette_cycle();
}
