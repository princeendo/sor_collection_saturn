/*
 * NATBENCH (EXP-0044): the native routines with NAT_CHECK_ALIGN on the
 * Saturn build: every native memory primitive checks its pointer against
 * its access width and calls nat_align_fail (main.c counts) on a miss.
 * build.sh makes one wrapper per source of tools/host_ref/sor2_lifted_seed/sor2 that includes
 * this header, then the source. The routines' names get a chk_ prefix.
 */
#ifndef NATBENCH_CHECK_H
#define NATBENCH_CHECK_H

#define NAT_CHECK_ALIGN 1
#define NAT_ALIGN_FAIL_HOOK 1
#define sor2_020d0e_build_sprites chk_020d0e_build_sprites
#define sor2_020df4_animate chk_020df4_animate
#define sor2_021dd8_marker_sprite chk_021dd8_marker_sprite
#define sor2_021e98_effect_sprite chk_021e98_effect_sprite
#define sor2_021f6a_sort_draw_order chk_021f6a_sort_draw_order
#define sor2_natives chk_natives
#define sor2_native_count chk_native_count

#include "native/native.h"

#endif
