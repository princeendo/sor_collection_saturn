#ifndef SOR2_PARITY_ENTRY_H
#define SOR2_PARITY_ENTRY_H

/*
 * One lifted entry's parity spec (tests/parity/sor2/XXXXXX.c, named by the
 * entry's address). The file holds, together:
 *   - in its first comment, one directive a line, read by sor2_parity.sh:
 *       @every N      capture every Nth call on the route (about 512 in all)
 *       @sweep ARGS   a sor2_parity --sweep (OFFSET FROM TO [options])
 *       @mutant EXPR  a sed expression on the entry's source in
 *                     src/sor2/game/ that must make some replay fail
 *   - the adapter: calls the lifted C on g_wram with what the 68000 callers
 *     pass, and compares any value its callers read with the reference's
 *     registers at the return (say why in the comment);
 *   - SOR2_PARITY_ENTRY(entry, adapter, name, object register).
 * A worker adding an entry touches only its own spec file, its lifted
 * source and the prototype in sor2_game.h.
 */
#include <stdbool.h>
#include <stdint.h>

#include "replay.h"
#include "sor2_game.h"

typedef bool (*sor2_adapter_fn)(const replay_state_t *in, const replay_result_t *ref);

void sor2_parity_register(uint32_t entry, sor2_adapter_fn fn, const char *name, unsigned obj_reg);

#define SOR2_PARITY_ENTRY(entry, fn, name, obj_reg)                                  \
    __attribute__((constructor)) static void sor2_parity_entry_register(void) {      \
        sor2_parity_register((entry), (fn), (name), (obj_reg));                       \
    }

#endif
