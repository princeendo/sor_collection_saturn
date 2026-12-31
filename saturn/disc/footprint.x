/*
 * Link-footprint check (master plan §3.2, M0.2). Follows the main link
 * script on the link line (as saturn/port/aot_cold.x did). The executable's
 * High WRAM regions are .bss arrays (src/common/sor_game_mem.c), so __end is
 * the end of everything the program owns; libyaul's malloc pool is __end ..
 * 0x06100000 and must keep at least 32 KiB. The binary is the loaded image,
 * which ends with .uncached (Yaul places code there), capped at 400 KiB so it
 * fits the 508 KiB staging area. __exec_max: SOR3.BIN's own cap, its staging
 * area's size (Makefile; SAT_SOR3_MAX_BYTES in src/common/boot_handoff.h).
 */
/* __route_allow: a route test image's built-in pads (SOR2_ROUTE, never
 * shipped) may take that much of the pool; the probe's heap_high_water
 * shows the game still allocates nothing there. */
ASSERT (__end <= 0x060F8000 + (DEFINED (__route_allow) ? __route_allow : 0), "footprint: __end > 0x060F8000 leaves the heap under 32 KiB (master plan 3.2)")
ASSERT (LOADADDR (.uncached) + SIZEOF (.uncached) - 0x06004000 <= (DEFINED (__exec_max) ? __exec_max : 409600), "footprint: executable image over its limit, 400 KiB or SoR3's 847872 bytes (master plan 3.2)")
