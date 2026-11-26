/*
 * Verify AOT DIVU/DIVS helpers and cycle timings against the interpreter
 * across normal divisions, signed edge cases, overflows, and refresh skips.
 */
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "m68k_aot.h"

typedef struct {
    uint8_t rom[64];
} div_ctx_t;

static uint8_t div_r8(void *ctx, uint32_t addr) {
    const div_ctx_t *c = (const div_ctx_t *)ctx;
    return (addr < sizeof(c->rom)) ? c->rom[addr] : 0u;
}
static uint16_t div_r16(void *ctx, uint32_t addr) {
    return (uint16_t)(((uint16_t)div_r8(ctx, addr) << 8) | div_r8(ctx, addr + 1u));
}
static uint32_t div_r32(void *ctx, uint32_t addr) {
    return ((uint32_t)div_r16(ctx, addr) << 16) | div_r16(ctx, addr + 2u);
}
static void div_w8(void *ctx, uint32_t addr, uint8_t val) { (void)ctx; (void)addr; (void)val; }
static void div_w16(void *ctx, uint32_t addr, uint16_t val) { (void)ctx; (void)addr; (void)val; }
static void div_w32(void *ctx, uint32_t addr, uint32_t val) { (void)ctx; (void)addr; (void)val; }

static void init_cpu(m68k_t *cpu, div_ctx_t *ctx, uint16_t op, uint32_t dn, uint16_t sr, uint32_t refresh_at) {
    m68k_bus_t bus = { 0 };
    bus.read8 = div_r8;
    bus.read16 = div_r16;
    bus.read32 = div_r32;
    bus.write8 = div_w8;
    bus.write16 = div_w16;
    bus.write32 = div_w32;
    bus.bus_ctx = ctx;
    bus.fast_rom = ctx->rom;
    bus.fast_rom_size = sizeof(ctx->rom);
    memset(ctx->rom, 0, sizeof(ctx->rom));
    ctx->rom[16] = (uint8_t)(op >> 8);
    ctx->rom[17] = (uint8_t)op;

    m68k_init(cpu, &bus);
    cpu->pc = 16u;
    cpu->sr = sr;
    cpu->d[0] = dn;
    cpu->refresh_period = 128u;
    cpu->refresh_at = refresh_at;
}

static void check_div(bool is_signed, uint32_t dividend, uint16_t divisor, uint16_t sr, uint32_t phase) {
    div_ctx_t ctx_i, ctx_a;
    m68k_t ci, ca;
    uint16_t op = (uint16_t)(0x80C1u | (is_signed ? 0x0100u : 0u)); /* DIVU/S.W D1, D0 */
    init_cpu(&ci, &ctx_i, op, dividend, sr, phase);
    init_cpu(&ca, &ctx_a, op, dividend, sr, phase);
    ci.d[1] = divisor;
    ca.d[1] = divisor;

    m68k_step(&ci);

    uint32_t cyc = 0u;
    uint32_t rdl = aot_refresh_window(&ca);
    if (cyc >= rdl) {
        rdl = cyc + ca.refresh_period;
        cyc += 2u;
    }
    uint32_t div_cyc = 0u;
    if (is_signed) {
        aot_divs(&ca, 0u, (int16_t)divisor, &div_cyc);
        if (cyc + div_cyc >= rdl) rdl += ca.refresh_period;
    } else {
        if (aot_divu(&ca, 0u, divisor, &div_cyc)) {
            if (cyc + div_cyc >= rdl) rdl += ca.refresh_period;
        }
    }
    cyc += div_cyc;
    aot_finish(&ca, 18u, cyc, 1u, rdl);

    assert(ci.d[0] == ca.d[0]);
    assert(ci.sr == ca.sr);
    assert(ci.cycles == ca.cycles);
    assert(ci.refresh_at == ca.refresh_at);
}

int main(void) {
    static const uint32_t k_dividends[] = {
        0u, 1u, 0x12345678u, 0xFFFF0000u, 0x80000000u, 0x7FFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFCu
    };
    static const uint16_t k_divisors[] = {
        1u, 2u, 3u, 5u, 7u, 0x7FFFu, 0x8000u, 0xFFFFu
    };
    static const uint16_t k_srs[] = { 0x2700u, 0x271Fu, 0x270Au, 0x2715u };

    for (size_t di = 0; di < sizeof(k_dividends) / sizeof(k_dividends[0]); di++) {
        for (size_t vi = 0; vi < sizeof(k_divisors) / sizeof(k_divisors[0]); vi++) {
            for (size_t si = 0; si < sizeof(k_srs) / sizeof(k_srs[0]); si++) {
                for (uint32_t phase = 0; phase <= 160u; phase += 16u) {
                    check_div(false, k_dividends[di], k_divisors[vi], k_srs[si], phase);
                    check_div(true, k_dividends[di], k_divisors[vi], k_srs[si], phase);
                }
            }
        }
    }
    printf("ALL test_aot_div CHECKS PASSED\n");
    return 0;
}
