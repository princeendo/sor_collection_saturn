/*
 * $0019DC sor2_read_pad: the port in A6, the pad's two bytes at A5. Its
 * caller ($0019CC) reads A5 + 2 and A6, which follow from the inputs;
 * work RAM and the port writes and reads, in order, are compared. Every
 * fourth capture's synthetic pad bytes are equal (the $FFFC6D = $FF path).
 *
 * @every 545
 * @device-reads
 * @mutant s/(low << 2) \& 0xC0u/(low << 1) \& 0xC0u/
 * @mutant s/\& 0x3Fu)/\& 0x7Fu)/
 * @mutant s/high == low ? 0xFFu/high != low ? 0xFFu/
 * @mutant s/(before ^ held) \& held/(before ^ held)/
 * @mutant s/sor2_dev_write(port, 0x40u, 1u)/sor2_dev_write(port, 0x41u, 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_read_pad(in->a[6], in->a[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x0019DCu, call, "sor2_read_pad", 5u)
