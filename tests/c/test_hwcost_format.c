/* Host tests for the HW-COST image's arithmetic, text and code generator (EXP-0035). */
#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "../../saturn/hwcost/rows.h"

static void test_cycles(void) {
    /* 50,000 ticks x 8 cycles / 100,000 units = 4.00 cycles. */
    assert(hwcost_cycles_x100(50000u, 100000u, 0u, false) == 400u);
    assert(hwcost_cycles_x100(50000u, 100000u, 12500u, false) == 300u);
    assert(hwcost_cycles_x100(1u, 1u, 0u, true) == UINT32_MAX);
    /* An empty version at or above the measurement is flagged, not shown as 0.00. */
    assert(hwcost_cycles_x100(10u, 100u, 20u, false) == HWCOST_X100_NEG);
    assert(hwcost_cycles_x100(20u, 100u, 20u, false) == HWCOST_X100_NEG);
    assert(hwcost_cycles_x100(21u, 100u, 20u, false) == 8u);
    /* Overflow wins over a negative difference. */
    assert(hwcost_cycles_x100(10u, 100u, 20u, true) == HWCOST_X100_OVF);
    assert(HWCOST_X100_OVF == UINT32_MAX);
    /* Rounded to the nearest hundredth: 1 tick over 3 units is 2.666... */
    assert(hwcost_cycles_x100(1u, 3u, 0u, false) == 267u);
    /* Eight chunks of 60,000 ticks over 16,384 units stay exact in 64 bits. */
    assert(hwcost_cycles_x100(480000u, 16384u, 0u, false) == 23438u);
    assert(hwcost_cycles_x100(5u, 0u, 0u, false) == UINT32_MAX);
}

static void test_format(void) {
    char line[64];
    assert(hwcost_format(line, sizeof(line), "CAL LOOP", 400u) == 22);
    assert(strcmp(line, "CAL LOOP          4.00") == 0);
    assert(hwcost_format(line, sizeof(line), "WR32 HI HOT", 12345u) == 22);
    assert(strcmp(line, "WR32 HI HOT     123.45") == 0);
    assert(hwcost_format(line, sizeof(line), "RD LO CT", 7u) == 22);
    assert(strcmp(line, "RD LO CT          0.07") == 0);
    const int length = hwcost_format(line, sizeof(line), "CODE LO CT", UINT32_MAX);
    assert(length == 22);
    assert(strcmp(line + length - 3, "OVF") == 0);
    assert(strcmp(line, "CODE LO CT         OVF") == 0);
    assert(hwcost_format(line, sizeof(line), "RD HI HOT", HWCOST_X100_NEG) == 22);
    assert(strcmp(line, "RD HI HOT          NEG") == 0);
    /* Too small a buffer writes an empty string and reports failure. */
    assert(hwcost_format(line, 22u, "CAL LOOP", 400u) == -1);
    assert(line[0] == '\0');
}

static void test_format_raw(void) {
    char line[64];
    assert(hwcost_format_raw(line, sizeof(line), "CODE HI", 40961u, 12u, 5121u) == 32);
    assert(strcmp(line, "CODE HI       40961     12  5121") == 0);
    assert(hwcost_format_raw(line, 32u, "CODE HI", 1u, 2u, 3u) == -1);
}

static void test_format_state(void) {
    char line[64];
    assert(hwcost_format_state(line, sizeof(line), 0x0000u, 0x7EF0u, 0x0002u, 0x0003u, 0x07u,
                               0x03u) == 37);
    assert(strcmp(line, "TV 0000 7EF0 ED 0002 0003 SN 07 SS 03") == 0);
    assert(hwcost_format_state(line, 37u, 1u, 2u, 3u, 4u, 5u, 6u) == -1);
    assert(line[0] == '\0');
}

static void test_chunk_overflowed(void) {
    assert(!hwcost_chunk_overflowed(0u, false));
    assert(!hwcost_chunk_overflowed(HWCOST_OVF_TICKS, false));
    assert(hwcost_chunk_overflowed(HWCOST_OVF_TICKS + 1u, false));
    /* A wrapped counter (FTCSR.OVF) overflows whatever the count reads. */
    assert(hwcost_chunk_overflowed(5u, true));
}

static void test_code_fill(void) {
    static uint16_t code[HWCOST_CODE_WORDS];
    hwcost_code_fill(code, false);
    for (unsigned i = 0; i < HWCOST_CODE_INSNS; i++) {
        assert(code[i] == 0x7001u); /* add #1,r0 */
    }
    assert(code[HWCOST_CODE_INSNS] == 0x000Bu);     /* rts */
    assert(code[HWCOST_CODE_INSNS + 1] == 0x0009u); /* nop */

    hwcost_code_fill(code, true);
    assert(code[0] == 0x7001u);
    assert(code[15] == 0x5140u);  /* mov.l @(0,r4),r1 */
    assert(code[31] == 0x5141u);  /* mov.l @(4,r4),r1 */
    assert(code[255] == 0x514Fu); /* mov.l @(60,r4),r1 */
    assert(code[271] == 0x5140u);
    unsigned loads = 0;
    for (unsigned i = 0; i < HWCOST_CODE_INSNS; i++) {
        loads += (code[i] & 0xFFF0u) == 0x5140u;
    }
    assert(loads == HWCOST_CODE_INSNS / 16u);
    assert(code[HWCOST_CODE_INSNS] == 0x000Bu);
}

int main(void) {
    test_cycles();
    test_format();
    test_format_raw();
    test_format_state();
    test_chunk_overflowed();
    test_code_fill();
    return 0;
}
