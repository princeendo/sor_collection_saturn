/* sor2_data.c as the launcher builds it (SOR2_DATA_TWO_HITS, M1.3-sound): with the
 * two remembered ranges a lookup gives what a search gives. Arguments: two packs
 * of raw entries, [address, address + 300) for each address in k_at, whose bytes
 * are address * 7 + address / 256 in the first and one more in the second
 * (tests/unit/test_jukebox_model.py builds them). */
#define SOR2_DATA_TWO_HITS
#include "../../src/sor2/game/sor2_data.c"

#include <assert.h>
#include <stdio.h>
#include <string.h>

uint8_t g_wram[SOR_GAME_WRAM_SIZE];
const uint8_t *sor2_fault(uint32_t addr, uint32_t len) { (void)addr; (void)len; return 0; }

static const uint32_t k_at[] = { 0x040000u, 0x040200u, 0x041000u, 0x0432F0u, 0x050000u };
#define COUNT (sizeof(k_at) / sizeof(k_at[0]))

static uint8_t pack[2][8192];

static void walk(unsigned extra) {
    static uint32_t seed = 1u;
    uint32_t found = 0u;
    for (unsigned n = 0; n < 500u; n++) {
        seed = seed * 1103515245u + 12345u;
        const uint32_t start = k_at[(seed >> 16) % COUNT], off = (seed >> 8) % 320u, len = 1u + (seed >> 28);
        const uint8_t *const p = sor2_data_or_null(start + off, len);
        assert((p != 0) == (off + len <= 300u));
        for (uint32_t i = 0; p != 0 && i < len; i++) {
            const uint32_t a = start + off + i;
            assert(p[i] == (uint8_t)(a * 7u + a / 256u + extra));
        }
        found += p != 0;
    }
    assert(found > 250u);
}

int main(int argc, char **argv) {
    uint32_t size[2];
    assert(argc == 3);
    for (unsigned k = 0; k < 2u; k++) {
        FILE *const f = fopen(argv[1 + k], "rb");
        assert(f != 0);
        size[k] = (uint32_t)fread(pack[k], 1, sizeof(pack[k]), f);
        (void)fclose(f);
    }
    for (unsigned n = 0; n < 200u; n++) { /* nothing of the pack before is remembered */
        assert(sor2_open_core(pack[n & 1u], size[n & 1u]) == SAT_SPAK_OK);
        walk(n & 1u);
    }
    /* Two ranges in turn: found again when a search finds nothing. */
    const uint8_t *const a = sor2_data_or_null(k_at[0], 4u), *const b = sor2_data_or_null(k_at[3], 4u);
    memset(s_page_first, 0, sizeof(s_page_first));
    for (unsigned n = 0; n < 4u; n++) {
        assert(sor2_data_or_null(k_at[0], 4u) == a && sor2_data_or_null(k_at[3], 4u) == b);
    }
    assert(sor2_data_or_null(k_at[4], 4u) == 0);
    return 0;
}
