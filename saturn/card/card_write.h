/*
 * Write a results file to the Satiator's SD card (EXP-0035, Task 12), over the
 * vendored libsatiator (saturn/vendor/libsatiator). The logic compiles on the
 * host against a fake of the library's calls (tests/c/test_card_write.c).
 */
#ifndef CARD_WRITE_H
#define CARD_WRITE_H

#include <stdint.h>

enum {
    CARD_OK = 0,
    CARD_NONE = -1,
    CARD_OPEN = -2,
    CARD_WRITE = -3,
    CARD_CLOSE = -4,
    CARD_ALIGN = -5
};

/*
 * Write a new file PREFIXnnnn.TXT, stepping nnnn from 0001 while the name
 * exists (CARD_OPEN with -FR_EXIST after 9999). Data goes out in pieces of at
 * most 2048 bytes, stopping at the first short or failed write; then the file
 * is synced and closed. Call only after the final screen is shown: disc
 * emulation ends and the disc must not be read again. It calls nothing that
 * needs interrupts enabled (the library masks them inside each command).
 *
 * `data` must be 4-byte aligned (CARD_ALIGN is returned, before any card
 * command, if it is not): the library moves data in 32-bit words. It may also
 * read up to 3 bytes past data + size, so the caller's buffer must have that
 * much slack (round its size up to a multiple of 4).
 *
 * Returns a CARD_ code. out_name receives the name once a file is open.
 * *detail (may be NULL) receives:
 *   CARD_OK:    the first decimal number in the firmware version text, or 0 if
 *               there is none or the text cannot be read;
 *   CARD_WRITE: the library's return of the failed write: a negative code, or
 *               the byte count of a short write;
 *   CARD_ALIGN: the low two bits of the address of `data`;
 *   otherwise:  the negative code of the failing call (-1 from the mode switch
 *               means no Satiator; -100 means a wait timed out).
 */
int card_write_new(const char prefix[4], const void *data, uint32_t size, char out_name[13],
                   int *detail);

/*
 * Optional progress hook (the card probe shows each step with it; NULL, the
 * default, calls nothing). card_write_new calls it between library calls,
 * never inside one:
 *   CARD_NONE  before the mode switch (name NULL, bytes 0);
 *   CARD_OPEN  before each open, with the name it tries;
 *   CARD_WRITE before each piece and after the last, with the bytes written so
 *              far (once, with 0, for an empty file);
 *   CARD_CLOSE before the sync and close.
 */
extern void (*card_write_progress)(int step, const char *name, uint32_t bytes);

#endif
