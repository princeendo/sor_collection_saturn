/*
 * The closed-form shift helpers of translated code must match the bit-by-bit
 * reference (aot_shift) in result and in every condition code, for every
 * size and count (EXP-0025).
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "m68k_aot.h"

typedef uint32_t (*shift_fn)(m68k_t *cpu, uint32_t val, uint32_t n);

static const struct {
    shift_fn fn;
    uint8_t type; /* 0 arithmetic, 1 logical */
    bool left;
    uint8_t sz;
} k_cases[] = {
    { aot_lsl_b, 1u, true, 1u },  { aot_lsl_w, 1u, true, 2u },  { aot_lsl_l, 1u, true, 4u },
    { aot_lsr_b, 1u, false, 1u }, { aot_lsr_w, 1u, false, 2u }, { aot_lsr_l, 1u, false, 4u },
    { aot_asl_b, 0u, true, 1u },  { aot_asl_w, 0u, true, 2u },  { aot_asl_l, 0u, true, 4u },
    { aot_asr_b, 0u, false, 1u }, { aot_asr_w, 0u, false, 2u }, { aot_asr_l, 0u, false, 4u },
};

static void check(unsigned c, uint32_t val, uint32_t n, uint16_t sr_in) {
    m68k_t a;
    m68k_t b;
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    a.sr = sr_in;
    b.sr = sr_in;
    const uint32_t fast = k_cases[c].fn(&a, val, n);
    const uint32_t ref = aot_shift(&b, k_cases[c].type, k_cases[c].left, k_cases[c].sz, val, n);
    if (fast != ref || a.sr != b.sr) {
        printf("case %u val %08X n %u sr %04X: fast %08X/%04X ref %08X/%04X\n", c,
               (unsigned)val, (unsigned)n, sr_in, (unsigned)fast, a.sr, (unsigned)ref, b.sr);
        assert(0);
    }
}

int main(void) {
    for (unsigned c = 0; c < sizeof(k_cases) / sizeof(k_cases[0]); c++) {
        for (uint32_t n = 0; n < 64u; n++) {
            for (unsigned x = 0; x < 2u; x++) {
                const uint16_t sr = x ? 0x271Fu : 0x2700u;
                if (k_cases[c].sz < 4u) {
                    /* Every byte or word value; high garbage must be ignored. */
                    const uint32_t top = (k_cases[c].sz == 1u) ? 0x100u : 0x10000u;
                    for (uint32_t val = 0; val < top; val++) {
                        check(c, val, n, sr);
                    }
                    check(c, 0xABCD0000u | 0x8001u, n, sr);
                } else {
                    uint32_t val = 0x12345678u;
                    for (unsigned i = 0; i < 20000u; i++) {
                        check(c, val, n, sr);
                        val = val * 1664525u + 1013904223u;
                    }
                    static const uint32_t k_edges[] = {
                        0u, 1u, 2u, 0x7FFFFFFFu, 0x80000000u, 0x80000001u, 0xFFFFFFFFu,
                        0xFFFFFFFEu, 0x40000000u, 0xC0000000u, 0x00010000u, 0x0000FFFFu,
                    };
                    for (unsigned i = 0; i < sizeof(k_edges) / sizeof(k_edges[0]); i++) {
                        check(c, k_edges[i], n, sr);
                    }
                }
            }
        }
    }
    printf("ALL test_aot_shift CHECKS PASSED\n");
    return 0;
}
