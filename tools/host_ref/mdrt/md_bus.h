#ifndef MDRT_MD_BUS_H
#define MDRT_MD_BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "m68k.h"
#include "md_dac.h"
#include "md_vdp.h"

typedef enum {
    MD_BTN_UP    = (1u << 0),
    MD_BTN_DOWN  = (1u << 1),
    MD_BTN_LEFT  = (1u << 2),
    MD_BTN_RIGHT = (1u << 3),
    MD_BTN_A     = (1u << 4),
    MD_BTN_B     = (1u << 5),
    MD_BTN_C     = (1u << 6),
    MD_BTN_START = (1u << 7),
    /* Six-button pads only (md_system_t.six_button). */
    MD_BTN_Z     = (1u << 8),
    MD_BTN_Y     = (1u << 9),
    MD_BTN_X     = (1u << 10),
    MD_BTN_MODE  = (1u << 11)
} md_button_t;

enum { MD_WRAM_SIZE = 0x10000 };

/* sound_write ports beyond the YM2612's 0-3: an SN76489 write, and a DAC
 * sample request posted to the Z80 driver (EXP-0033). */
enum { MD_SOUND_PSG = 4, MD_SOUND_DAC_REQUEST = 6 };

/*
 * The emulated CPU's state. A build that defines MD_CPU_ADDR (the Saturn
 * port's CPU_ONCHIP=1, EXP-0085) keeps it at that fixed address instead,
 * the master SH-2's on-chip RAM, so it has no member here; code reaches it
 * through MD_CPU(sys) either way.
 */
typedef struct md_system_t {
#ifndef MD_CPU_ADDR
    m68k_t cpu;
#endif
    md_vdp_t vdp;
    const uint8_t *rom;
    uint32_t rom_size;
    uint8_t *wram;
    uint8_t zram[0x2000];
    uint8_t io_data[3];
    uint8_t io_ctrl[3];
    uint16_t pad_state[2];
    uint8_t region_reg;
    bool z80_busreq;
    bool z80_reset;
    uint64_t frame_count;
    uint64_t z80_ram_reads;
    uint64_t z80_ram_writes;
    uint64_t ym_writes;
    uint64_t psg_writes;
    /*
     * Optional sound output (EXP-0030): called with each YM2612 port write
     * (port 0-3) and SN76489 write (port MD_SOUND_PSG) as the 68000 makes it,
     * including writes made by translated-code kernels. NULL by default.
     */
    void (*sound_write)(void *ctx, uint8_t port, uint8_t value);
    void *sound_ctx;
    /*
     * Master clocks since this frame's line 224 are
     * (cpu time - cycle_base) * 7 + mclk_base, in 32-bit arithmetic; the
     * base moves forward once per frame (EXP-0022). Frame-relative times
     * stay below 2^21, so they are kept as 32-bit values (EXP-0025).
     */
    uint64_t cycle_base;
    int32_t mclk_base;
    /*
     * Low 32 bits of the CPU cycle at which line 261 starts and VBlank
     * ends this frame; follows cycle_base and mclk_base (EXP-0025).
     */
    uint32_t vblank_end_at;
    /* Frame-relative master clock at the start of the current line. */
    int32_t line_mclk0;
    /* The VDP raises no VInt on the first frame after reset. */
    bool vint_armed;
    /*
     * Scanline merging (EXP-0023): while lazy_lines is set, several lines
     * run as one slice, the current line comes from the time, and line-start
     * events up to lines_done (frame line index, 0 = line 224) are applied
     * on demand.
     */
    bool lazy_lines;
    uint16_t lines_done;
    uint16_t lazy_end;
    /* DMA timeline (see md_dma_update): remaining units, type, end time, busy flag. */
    uint32_t dma_remaining;
    uint8_t dma_type;
    bool dma_busy;
    int32_t dma_end_mclk;
    /* VDP write FIFO: frame master clock at which each entry is written out. */
    int32_t fifo_mclk[4];
    uint8_t fifo_idx;
    /* Frame master clock until which the YM2612 status reports busy. */
    int32_t ym_busy_mclk;
    /* Z80 DAC sample driver model (EXP-0021). */
    md_dac_t dac;
    /*
     * No-lag reference (M2.2a, master plan §5.2): before each VBlank, a
     * 68000 that has not reached a work RAM poll loop (the game's frame
     * wait, m68k_at_idle_poll) runs on with the frame clock held, so every
     * logic tick completes inside one video frame. no_lag_catchups counts
     * the frames that needed it, no_lag_cycles the cycles run with the
     * clock held, no_lag_giveups the frames where the CPU had not reached
     * a poll after MD_NO_LAG_LIMIT cycles (the clock then runs on as
     * usual), no_lag_last the frame number of the latest giveup and
     * no_lag_pc the 68000's PC then.
     */
    bool no_lag;
    /*
     * SoR3 only (M4.1a): a poll loop that its flag already lets out is not a
     * wait. SoR3's VBlank handler can last over a frame; it then returns to
     * the loop with the flag clear, and the next VBlank came before the tick
     * had begun: a lost tick. SoR1's and SoR2's recorded runs rest on the
     * plain test, so they keep it.
     */
    bool no_lag_reads_flag;
    uint64_t no_lag_catchups;
    uint64_t no_lag_cycles;
    uint64_t no_lag_giveups;
    uint64_t no_lag_last;
    uint32_t no_lag_pc;
    /*
     * Six-button pads in both ports (M4.1a): the pad counts the falls of TH
     * ($A10003/5 bit 6) and answers the third and fourth in its own way; the
     * count starts again when TH has not changed for about 1.5 ms.
     */
    bool six_button;
    uint8_t pad_th_falls[2];
    int64_t pad_th_mclk[2];
} md_system_t;

enum { MD_NO_LAG_LIMIT = 256 * 128000 }; /* about 256 frames of 68000 time */

#ifdef MD_CPU_ADDR
#define MD_CPU(sys) ((void)(sys), (m68k_t *)(MD_CPU_ADDR))
#else
#define MD_CPU(sys) (&(sys)->cpu)
#endif

/* The caller supplies writable WRAM and VRAM that remain valid for the system's lifetime. */
void md_system_init(md_system_t *sys, uint8_t wram[static MD_WRAM_SIZE],
                    uint8_t vram[static MD_VRAM_SIZE],
                    const uint8_t *rom, uint32_t rom_size, bool is_japan);
bool md_bus_write_stream(md_system_t *sys, uint32_t port, const uint8_t *src,
                         uint32_t bytes, uint32_t latest);
bool md_bus_can_write_vram_pairs(const md_system_t *sys, uint32_t ctrl_port,
                                 uint32_t data_port, uint16_t ctrl_hi, uint32_t latest);
void md_bus_write_vram_pair32(md_system_t *sys, uint16_t ctrl_lo,
                              uint16_t ctrl_hi, uint32_t data);
#ifdef MDRT_PORT_CHECK
/*
 * Host check of SoR2's VDP port decoder (src/sor2/render/sor2_vdp_port.h),
 * NULL when unused: every VDP port write the 68000 makes ($C00000-$C00007
 * and mirrors; size 1 or 2, a long arriving as two words), before the VDP
 * takes it, and every control port (status) or data port read.
 */
extern void (*mdrt_port_write)(uint32_t addr, uint32_t value, uint8_t size);
extern void (*mdrt_port_read)(uint32_t addr, uint8_t size);
#endif
/* Select the 68000 timing mode: after md_system_init, before the first frame. */
void md_system_set_timing(md_system_t *sys, m68k_timing_t mode);
void md_system_reset(md_system_t *sys);
void md_system_set_pad(md_system_t *sys, uint8_t port, uint16_t mask);
/*
 * A European console (M4.1a): $A10001 reads $E0 and the VDP status has its PAL
 * bit. Call it after md_system_init. shortcut: a frame keeps 262 lines, not
 * 313, so the 68000 has a sixth less time a tick than on the console; add the
 * lines when a run must show which ticks a PAL console loses.
 */
void md_system_set_pal(md_system_t *sys);
/* The cartridge's product code ($180) starts with code. */
static inline bool md_rom_is(const uint8_t *rom, uint32_t size, const char *code) {
    const size_t len = strlen(code);
    return size >= 0x180u + len && memcmp(rom + 0x180u, code, len) == 0;
}

#define MD_CODE_SOR1 "MK 00001019-"
#define MD_CODE_SOR2 "GM MK-1054 "
#define MD_CODE_SOR3 "GM MK-1539 "    /* USA and Europe */
#define MD_CODE_SOR3_JP "GM   G-4116-" /* Bare Knuckle III */

static inline bool md_rom_is_sor3(const uint8_t *rom, uint32_t size) {
    return md_rom_is(rom, size, MD_CODE_SOR3) || md_rom_is(rom, size, MD_CODE_SOR3_JP);
}

/* Turn the no-lag reference on or off (see md_system_t.no_lag). */
void md_system_set_no_lag(md_system_t *sys, bool on);
/* No-lag only: run the 68000, the frame clock held, until it is in a work
 * RAM poll loop, as md_system_step_frame does first (a no-op once there).
 * The host whole-game run (tests/parity/sor2_native_run.c) compares there. */
void md_system_finish_logic(md_system_t *sys);
void md_system_step_frame(md_system_t *sys);
/* Master clocks since the current frame started (line 224). */
int64_t md_system_frame_mclk(const md_system_t *sys);
/* Master clocks since power-on (frame_count whole frames plus the above). */
int64_t md_system_abs_mclk(const md_system_t *sys);
/*
 * A 68000 read of Z80 RAM at offset zoff (mirrored): the byte, with the
 * driver's $1FF6 brought up to date from the DAC model first (EXP-0061).
 */
uint8_t md_system_zram_read(md_system_t *sys, uint32_t zoff);
/* The 68000 takes or releases the Z80 bus ($A11100) now, or at the given
 * master clock of this frame (for code that keeps its own time). */
void md_system_set_busreq(md_system_t *sys, bool held);
void md_system_set_busreq_at(md_system_t *sys, bool held, int32_t frame_mclk);

enum { MD_SYSTEM_FRAME_MCLK = 262 * 3420 }; /* master clocks in a frame */

/*
 * md_system_set_busreq_at's work when the DAC model needs no call
 * (md_dac_bus_quick): true when done, false (nothing changed) when the
 * caller must make the request through md_system_set_busreq_at or the bus
 * (EXP-0075). Inline, so that native routines need not link md_bus.c.
 */
static inline bool md_system_set_busreq_quick(md_system_t *sys, bool held, int32_t frame_mclk) {
    if (held == sys->z80_busreq) {
        return true;
    }
    if (!md_dac_bus_quick(&sys->dac, held,
                          (int64_t)sys->frame_count * MD_SYSTEM_FRAME_MCLK + frame_mclk)) {
        return false;
    }
    sys->z80_busreq = held;
    return true;
}
/* Emit the DAC writes due before the end of the last completed frame. */
size_t md_system_dac_drain(md_system_t *sys, md_dac_write_t *out, size_t cap);

/* When set (run_mdrt --pad-log), called on the first pad data port read
 * ($A10003 or $A10005) of each frame with the frame and the master clocks
 * since that frame's line 224 (the VBlank start). */
extern void (*g_md_pad_read_hook)(uint64_t frame, int32_t mclk);

#endif /* MDRT_MD_BUS_H */
