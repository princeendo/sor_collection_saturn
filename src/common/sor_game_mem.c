#include "sor_game_mem.h"

uint8_t g_wram[SOR_GAME_WRAM_SIZE] __attribute__((aligned(32)));
uint8_t g_core_pak[SOR_GAME_CORE_PAK_SIZE] __attribute__((aligned(32)));
uint8_t g_fiber_stack[SOR_GAME_FIBER_STACK] __attribute__((aligned(32)));
uint8_t g_scratch[SOR_GAME_SCRATCH_SIZE] __attribute__((aligned(32)));

#ifdef SOR_FOOTPRINT_OVERFLOW_TEST
/* Negative test of saturn/disc/footprint.x: pushes __end past its limit. */
uint8_t g_footprint_overflow[SOR_FOOTPRINT_OVERFLOW_TEST] __attribute__((aligned(32)));
#endif
