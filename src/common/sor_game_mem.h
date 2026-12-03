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
#define SOR_GAME_CORE_PAK_SIZE (416u * 1024u) /* CORE_*.PAK */
#define SOR_GAME_FIBER_STACK   (4u * 1024u)   /* sor_yield_frame() stack */
#define SOR_GAME_SCRATCH_SIZE  (92u * 1024u)  /* VDP1 builder, VDP2 queues, scroll staging */

extern uint8_t g_wram[SOR_GAME_WRAM_SIZE];
extern uint8_t g_core_pak[SOR_GAME_CORE_PAK_SIZE];
extern uint8_t g_fiber_stack[SOR_GAME_FIBER_STACK];
extern uint8_t g_scratch[SOR_GAME_SCRATCH_SIZE];
#ifdef SOR_FOOTPRINT_OVERFLOW_TEST
extern uint8_t g_footprint_overflow[SOR_FOOTPRINT_OVERFLOW_TEST];
#endif

#endif
