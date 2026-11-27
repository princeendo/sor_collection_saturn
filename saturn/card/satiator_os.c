/*
 * The vendored libsatiator, compiled for size (EXP-0035, Task 12b). The
 * benchmark's High WRAM is tight and the card calls run once, at the end, so
 * the images build this file in place of satiator.c; the vendored file is
 * included unchanged.
 */
#if defined(__GNUC__) && !defined(__clang__) && defined(__sh__)
#pragma GCC optimize ("Os")
#endif

#include "../vendor/libsatiator/satiator.c"
