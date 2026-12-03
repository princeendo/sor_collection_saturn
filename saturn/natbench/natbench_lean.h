/*
 * NATBENCH (EXP-0044): the native routines with their condition-code
 * bookkeeping compiled out, for timing only. build.sh makes one wrapper per
 * source of tools/host_ref/sor2_lifted_seed/sor2 that includes this header, then the source.
 * nat_set_ccr becomes a no-op macro (after native.h has defined the
 * function, whose include guard keeps it from being read again), so the
 * flag computations it would consume are dead code. The routines' names
 * get a lean_ prefix. Their SR is wrong by design; the cycle counts they
 * return are kept (removing them would need changes to the sources).
 */
#ifndef NATBENCH_LEAN_H
#define NATBENCH_LEAN_H

#define sor2_020d0e_build_sprites lean_020d0e_build_sprites
#define sor2_020df4_animate lean_020df4_animate
#define sor2_021dd8_marker_sprite lean_021dd8_marker_sprite
#define sor2_021e98_effect_sprite lean_021e98_effect_sprite
#define sor2_021f6a_sort_draw_order lean_021f6a_sort_draw_order
#define sor2_natives lean_natives
#define sor2_native_count lean_native_count

#include "native/native.h"

#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#define nat_set_ccr(cpu, ccr) ((void)(cpu))

#endif
