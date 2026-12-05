/*
 * $0019CC sor2_read_pads: no inputs. Its caller ($0019AE) reads no
 * register it leaves; work RAM and the port writes and reads, in order,
 * are compared.
 *
 * @every 272
 * @device-reads
 * @mutant s/sor2_read_pad(PORT1, PAD1)/sor2_read_pad(PORT2, PAD1)/
 * @mutant s/sor2_read_pad(PORT2, PAD2)/sor2_read_pad(PORT2, PAD1)/
 * @mutant s/0x00u, 1u);/0x01u, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_read_pads();
    return true;
}

SOR2_PARITY_ENTRY(0x0019CCu, call, "sor2_read_pads", 5u)
