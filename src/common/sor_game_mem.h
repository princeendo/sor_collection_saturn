#ifndef SOR_GAME_MEM_H
#define SOR_GAME_MEM_H

/*
 * The High WRAM regions every game executable holds (master plan §3.2), as
 * .bss arrays: the linker places them and the link map gives their
 * addresses. Nothing may name a fixed High WRAM address for them;
 * saturn/disc/footprint.x checks that they and libyaul's 32 KiB heap fit.
 */

#include <stdint.h>

#define SOR_GAME_WRAM_SIZE     (64u * 1024u)  /* Genesis $FF0000-$FFFFFF at 1:1 offsets */
#define SOR_GAME_FIBER_STACK   (4u * 1024u)   /* sor_yield_frame() stack */
#if !defined(SOR_GAME_ID) || SOR_GAME_ID == 2
/*
 * SoR2 (and the host tools, which only run SoR2). CORE_US.PAK and
 * CORE_JP.PAK are 333,824 B in whole sectors (without the Z80 program), so
 * 328 KiB leaves 2 KiB (High WRAM plan, M2.3-audio);
 * tools/pack/pack_sor2.py reads this figure and fails a pack that grows
 * past it. Nothing uses the scratch area: the renderer has its own arrays
 * (M2.2c High WRAM study, research/m2.2c-high-wram-fit.md).
 */
#define SOR_GAME_CORE_PAK_SIZE (328u * 1024u) /* CORE_*.PAK */
#define SOR_GAME_SCRATCH_SIZE  (32u)
#elif SOR_GAME_ID == 1 && defined(SOR1_SLICE)
/* SoR1's native game (M3.3-slice): CORE.PAK is 192,512 B in whole sectors. */
#define SOR_GAME_CORE_PAK_SIZE (192u * 1024u)
#define SOR_GAME_SCRATCH_SIZE  (32u)
#elif defined(SOR_IMAGE_PAD)
/* A stub with a large image (M4.2a): it keeps no pack, so that __end holds. */
#define SOR_GAME_CORE_PAK_SIZE (32u)
#define SOR_GAME_SCRATCH_SIZE  (32u)
#else
#define SOR_GAME_CORE_PAK_SIZE (416u * 1024u) /* CORE_*.PAK */
#define SOR_GAME_SCRATCH_SIZE  (92u * 1024u)  /* VDP1 builder, VDP2 queues, scroll staging */
#endif

extern uint8_t g_wram[SOR_GAME_WRAM_SIZE];
extern uint8_t g_core_pak[SOR_GAME_CORE_PAK_SIZE];
extern uint8_t g_fiber_stack[SOR_GAME_FIBER_STACK];
extern uint8_t g_scratch[SOR_GAME_SCRATCH_SIZE];
#ifdef SOR_FOOTPRINT_OVERFLOW_TEST
extern uint8_t g_footprint_overflow[SOR_FOOTPRINT_OVERFLOW_TEST];
#endif

#endif
