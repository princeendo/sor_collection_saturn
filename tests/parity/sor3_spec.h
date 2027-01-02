#ifndef SOR3_SPEC_H
#define SOR3_SPEC_H

/*
 * One row of SoR3's lift queue in the parity run: tests/parity/sor3/XXXXXX.c, or
 * JPXXXXXX.c for Japan's own. Its first comment holds the directives that
 * tools/decomp/sor3_parity.py reads; then comes
 *
 *     SOR3_SPEC(01C8F6) {
 *         return sor3_pointer(in->a[0]) == (uint16_t)ref->end.d[0];
 *     }
 *
 * which calls the lifted C on g_wram with what the original's callers pass (`in`: the
 * registers at the entry) and compares what they read after it (`ref->end`: the
 * original's registers at its end). docs/m4.2-lifting-guide.md has the whole of it.
 */
#include <stdbool.h>
#include <stdint.h>

#include "replay.h"
#include "sor3_game.h"

typedef bool (*sor3_spec_fn)(const replay_state_t *in, const replay_result_t *ref);
void sor3_spec_register(const char *row, sor3_spec_fn fn);

/* How many return addresses the original dropped (ADDQ #4,A7 before its RTS: 1). A spec
 * whose original drops one must ask, or the replay fails. */
unsigned sor3_spec_dropped(void);

/* The last stream of the cartridge that starts at least 5 bytes before `at`, or 0: the queue of
 * tiles has the place in the packed bytes, the C the stream's address. */
uint32_t sor3_spec_stream_before(uint32_t at);

/* A condition code at the original's end, for callers that branch on it. */
static inline bool sor3_flag(const replay_result_t *ref, char flag) {
    const unsigned bit = flag == 'C' ? 0u : flag == 'V' ? 1u : flag == 'Z' ? 2u : flag == 'N' ? 3u : 4u;
    return (ref->end.sr >> bit & 1u) != 0u;
}

#define SOR3_SPEC(row)                                                                \
    static bool sor3_spec_##row(const replay_state_t *in, const replay_result_t *ref); \
    __attribute__((constructor)) static void sor3_spec_add_##row(void) {               \
        sor3_spec_register(#row, sor3_spec_##row);                                     \
    }                                                                                  \
    static bool sor3_spec_##row(const replay_state_t *in, const replay_result_t *ref)

#endif /* SOR3_SPEC_H */
