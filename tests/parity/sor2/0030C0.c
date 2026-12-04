/*
 * $0030C0 sor2_decompress: the stream in A0, the output in A1. It restores
 * D0-D2 and A2; A0 and A1 (the two ends) are compared with the reference's,
 * and work RAM (the output). The reference decodes the cartridge's stream;
 * the lift copies the packs' output (STG1, COMMON, MENU.PAK), so this also
 * checks tools/pack/sor2_lz.py's output for every stream the route unpacks.
 *
 * @every 1
 * @mutant s/return (sor2_lz_t){src + packed, dst + size};/return (sor2_lz_t){src + packed - 1u, dst + size};/
 * @mutant s/return (sor2_lz_t){src + packed, dst + size};/return (sor2_lz_t){src + packed, dst + size - 2u};/
 * @mutant s/out, size);/out, size - 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_lz_t r = sor2_decompress(in->a[0], in->a[1]);
    return r.src == ref->end.a[0] && r.dst == ref->end.a[1];
}

SOR2_PARITY_ENTRY(0x0030C0u, call, "sor2_decompress", 0u)
