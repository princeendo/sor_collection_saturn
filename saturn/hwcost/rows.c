/*
 * HW-COST microbenchmarks (EXP-0035): result arithmetic, text and the
 * generated code runs (host and Saturn), then the measured loops and the
 * timing harness (Saturn only, under __sh__).
 */
#include "rows.h"

enum { LABEL_COLUMNS = 12, VALUE_COLUMNS = 10 };

uint32_t
hwcost_cycles_x100(uint32_t ticks, uint32_t units, uint32_t overhead_ticks, bool overflowed)
{
    if (overflowed || units == 0u) {
        return HWCOST_X100_OVF;
    }
    if (ticks <= overhead_ticks) {
        return HWCOST_X100_NEG;
    }
    const uint64_t net = ticks - overhead_ticks;
    /* One FRT clock/8 tick is 8 SH-2 cycles. */
    const uint64_t value = (net * 800u + units / 2u) / units;
    return value < HWCOST_X100_NEG ? (uint32_t)value : HWCOST_X100_NEG - 1u;
}

bool
hwcost_chunk_overflowed(uint32_t ticks, bool counter_wrapped)
{
    return counter_wrapped || ticks > HWCOST_OVF_TICKS;
}

/* Writes v in decimal; returns its length (at most 10). */
static size_t
put_uint(char *out, uint32_t v)
{
    char digits[10];
    size_t n = 0;
    do {
        digits[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v != 0u);
    for (size_t i = 0; i < n; i++) {
        out[i] = digits[n - 1u - i];
    }
    return n;
}

/* Appends text right-aligned in `width` columns; returns the new length. */
static size_t
put_right(char *out, size_t at, const char *text, size_t length, size_t width)
{
    for (; length < width; width--) {
        out[at++] = ' ';
    }
    for (size_t i = 0; i < length; i++) {
        out[at++] = text[i];
    }
    return at;
}

static size_t
put_label(char *out, const char *label)
{
    size_t at = 0;
    for (; at < LABEL_COLUMNS && label[at] != '\0'; at++) {
        out[at] = label[at];
    }
    for (; at < LABEL_COLUMNS; at++) {
        out[at] = ' ';
    }
    return at;
}

static int
refuse(char *out, size_t cap)
{
    if (cap > 0u) {
        out[0] = '\0';
    }
    return -1;
}

int
hwcost_format(char *out, size_t cap, const char *label, uint32_t cycles_x100)
{
    char value[16];
    size_t length;
    if (cycles_x100 == HWCOST_X100_OVF || cycles_x100 == HWCOST_X100_NEG) {
        const char *marker = cycles_x100 == HWCOST_X100_OVF ? "OVF" : "NEG";
        for (length = 0; length < 3u; length++) {
            value[length] = marker[length];
        }
    } else {
        length = put_uint(value, cycles_x100 / 100u);
        const uint32_t hundredths = cycles_x100 % 100u;
        value[length++] = '.';
        value[length++] = (char)('0' + hundredths / 10u);
        value[length++] = (char)('0' + hundredths % 10u);
    }
    const size_t total = LABEL_COLUMNS + (length > VALUE_COLUMNS ? length : VALUE_COLUMNS);
    if (cap <= total) {
        return refuse(out, cap);
    }
    size_t at = put_label(out, label);
    at = put_right(out, at, value, length, VALUE_COLUMNS);
    out[at] = '\0';
    return (int)at;
}

int
hwcost_format_raw(char *out, size_t cap, const char *label, uint32_t ticks,
                  uint32_t overhead_ticks, uint32_t max_chunk_ticks)
{
    static const size_t widths[3] = { 7u, 7u, 6u };
    const uint32_t values[3] = { ticks, overhead_ticks, max_chunk_ticks };
    char digits[3][10];
    size_t lengths[3];
    size_t total = LABEL_COLUMNS;
    for (size_t i = 0; i < 3u; i++) {
        lengths[i] = put_uint(digits[i], values[i]);
        /* Keep one space between columns even when a number is wide. */
        total += lengths[i] < widths[i] ? widths[i] : lengths[i] + 1u;
    }
    if (cap <= total) {
        return refuse(out, cap);
    }
    size_t at = put_label(out, label);
    for (size_t i = 0; i < 3u; i++) {
        const size_t width = lengths[i] < widths[i] ? widths[i] : lengths[i] + 1u;
        at = put_right(out, at, digits[i], lengths[i], width);
    }
    out[at] = '\0';
    return (int)at;
}

/* Appends text and then v as `digits` upper-case hex digits. */
static size_t
put_hex(char *out, size_t at, const char *text, uint32_t v, unsigned digits)
{
    for (; *text != '\0'; text++) {
        out[at++] = *text;
    }
    for (unsigned i = digits; i-- > 0;) {
        out[at++] = "0123456789ABCDEF"[(v >> (4u * i)) & 0xFu];
    }
    return at;
}

int
hwcost_format_state(char *out, size_t cap, uint16_t tvmd_before, uint16_t tvmd_after,
                    uint16_t edsr_before, uint16_t edsr_after, uint8_t sndoff,
                    uint8_t sshoff)
{
    enum { LENGTH = 37 };
    if (cap <= LENGTH) {
        return refuse(out, cap);
    }
    size_t at = put_hex(out, 0, "TV ", tvmd_before, 4u);
    at = put_hex(out, at, " ", tvmd_after, 4u);
    at = put_hex(out, at, " ED ", edsr_before, 4u);
    at = put_hex(out, at, " ", edsr_after, 4u);
    at = put_hex(out, at, " SN ", sndoff, 2u);
    at = put_hex(out, at, " SS ", sshoff, 2u);
    out[at] = '\0';
    return (int)at;
}

void
hwcost_code_fill(uint16_t *code, bool mix)
{
    for (uint32_t i = 0; i < HWCOST_CODE_INSNS; i++) {
        /* mov.l @(disp,r4),r1 is 0101 0001 0100 dddd, disp in longwords. */
        const bool load = mix && i % 16u == 15u;
        code[i] = load ? (uint16_t)(0x5140u | ((i / 16u) % 16u)) : 0x7001u;
    }
    code[HWCOST_CODE_INSNS] = 0x000Bu;     /* rts */
    code[HWCOST_CODE_INSNS + 1] = 0x0009u; /* nop */
}

#if defined(__sh__)

#include <yaul.h>

enum {
    FTCSR_OVF = 0x02,
    FTCSR_CCLRA = 0x01,
};

/*
 * The measured loops. Every routine starts on a 16-byte line with its loop
 * label at the entry. SH7604 timings (one cycle unless noted): dt; bf is 3
 * cycles when taken; a load or store is one issue cycle plus any bus wait.
 */
__asm__(
    "    .pushsection .text\n"

    "    .balign 16\n"
    "    .global _hwcost_ret\n"
    "_hwcost_ret:\n"
    "    rts\n"
    "    nop\n"

    "    .balign 16\n"
    "    .global _hwcost_cal\n"
    "_hwcost_cal:\n"
    "1:  dt     r5\n"
    "    bf     1b\n"
    "    rts\n"
    "    nop\n"

    "    .balign 16\n"
    "    .global _hwcost_add4\n"
    "_hwcost_add4:\n"
    "1:  add    #1,r0\n"
    "    add    #1,r0\n"
    "    add    #1,r0\n"
    "    add    #1,r0\n"
    "    dt     r5\n"
    "    bf     1b\n"
    "    rts\n"
    "    nop\n"

    "    .balign 16\n"
    "    .global _hwcost_skip\n"
    "_hwcost_skip:\n"
    "1:  add    #64,r4\n"
    "    dt     r5\n"
    "    bf     1b\n"
    "    rts\n"
    "    nop\n"

    "    .balign 16\n"
    "    .global _hwcost_rd32\n"
    "_hwcost_rd32:\n"
    "1:  mov.l  @(0,r4),r0\n"
    "    mov.l  @(4,r4),r1\n"
    "    mov.l  @(8,r4),r2\n"
    "    mov.l  @(12,r4),r3\n"
    "    mov.l  @(16,r4),r0\n"
    "    mov.l  @(20,r4),r1\n"
    "    mov.l  @(24,r4),r2\n"
    "    mov.l  @(28,r4),r3\n"
    "    mov.l  @(32,r4),r0\n"
    "    mov.l  @(36,r4),r1\n"
    "    mov.l  @(40,r4),r2\n"
    "    mov.l  @(44,r4),r3\n"
    "    mov.l  @(48,r4),r0\n"
    "    mov.l  @(52,r4),r1\n"
    "    mov.l  @(56,r4),r2\n"
    "    mov.l  @(60,r4),r3\n"
    "    add    #64,r4\n"
    "    dt     r5\n"
    "    bf     1b\n"
    "    rts\n"
    "    nop\n"

    "    .balign 16\n"
    "    .global _hwcost_wr32\n"
    "_hwcost_wr32:\n"
    "1:  mov.l  r0,@(0,r4)\n"
    "    mov.l  r0,@(4,r4)\n"
    "    mov.l  r0,@(8,r4)\n"
    "    mov.l  r0,@(12,r4)\n"
    "    mov.l  r0,@(16,r4)\n"
    "    mov.l  r0,@(20,r4)\n"
    "    mov.l  r0,@(24,r4)\n"
    "    mov.l  r0,@(28,r4)\n"
    "    mov.l  r0,@(32,r4)\n"
    "    mov.l  r0,@(36,r4)\n"
    "    mov.l  r0,@(40,r4)\n"
    "    mov.l  r0,@(44,r4)\n"
    "    mov.l  r0,@(48,r4)\n"
    "    mov.l  r0,@(52,r4)\n"
    "    mov.l  r0,@(56,r4)\n"
    "    mov.l  r0,@(60,r4)\n"
    "    add    #64,r4\n"
    "    dt     r5\n"
    "    bf     1b\n"
    "    rts\n"
    "    nop\n"

    "    .balign 16\n"
    "    .global _hwcost_wr16\n"
    "_hwcost_wr16:\n"
    "1:  mov.w  r0,@(0,r4)\n"
    "    mov.w  r0,@(2,r4)\n"
    "    mov.w  r0,@(4,r4)\n"
    "    mov.w  r0,@(6,r4)\n"
    "    mov.w  r0,@(8,r4)\n"
    "    mov.w  r0,@(10,r4)\n"
    "    mov.w  r0,@(12,r4)\n"
    "    mov.w  r0,@(14,r4)\n"
    "    mov.w  r0,@(16,r4)\n"
    "    mov.w  r0,@(18,r4)\n"
    "    mov.w  r0,@(20,r4)\n"
    "    mov.w  r0,@(22,r4)\n"
    "    mov.w  r0,@(24,r4)\n"
    "    mov.w  r0,@(26,r4)\n"
    "    mov.w  r0,@(28,r4)\n"
    "    mov.w  r0,@(30,r4)\n"
    "    add    #32,r4\n"
    "    dt     r5\n"
    "    bf     1b\n"
    "    rts\n"
    "    nop\n"

    "    .balign 16\n"
    "    .global _hwcost_wr8\n"
    "_hwcost_wr8:\n"
    "1:  mov.b  r0,@(0,r4)\n"
    "    mov.b  r0,@(1,r4)\n"
    "    mov.b  r0,@(2,r4)\n"
    "    mov.b  r0,@(3,r4)\n"
    "    mov.b  r0,@(4,r4)\n"
    "    mov.b  r0,@(5,r4)\n"
    "    mov.b  r0,@(6,r4)\n"
    "    mov.b  r0,@(7,r4)\n"
    "    mov.b  r0,@(8,r4)\n"
    "    mov.b  r0,@(9,r4)\n"
    "    mov.b  r0,@(10,r4)\n"
    "    mov.b  r0,@(11,r4)\n"
    "    mov.b  r0,@(12,r4)\n"
    "    mov.b  r0,@(13,r4)\n"
    "    mov.b  r0,@(14,r4)\n"
    "    mov.b  r0,@(15,r4)\n"
    "    add    #16,r4\n"
    "    dt     r5\n"
    "    bf     1b\n"
    "    rts\n"
    "    nop\n"

    "    .popsection\n");

static void
ccr_set(hwcost_ccr_t ccr)
{
    /* Four-way, cache on, ID, OD and TW clear. */
    cpu_cache_way_mode_set(CPU_CACHE_MODE_4_WAY);
    if (ccr == HWCOST_CCR_OD) {
        cpu_cache_repl_disable(CPU_CACHE_TYPE_D);
    } else if (ccr == HWCOST_CCR_ID) {
        cpu_cache_repl_disable(CPU_CACHE_TYPE_I);
    }
}

/*
 * Times one chunk from a zeroed counter. A chunk past HWCOST_OVF_TICKS,
 * or one that wrapped the counter (FTCSR.OVF), overflows the row.
 */
static uint32_t
chunk_ticks(hwcost_fn_t fn, uintptr_t p, uint32_t n, uint32_t calls, bool *overflowed)
{
    cpu_frt_count_set(0);
    MEMORY_WRITE_AND(8, CPU(FTCSR), (uint8_t)~(FTCSR_OVF | FTCSR_CCLRA));
    for (uint32_t i = 0; i < calls; i++) {
        fn(p, n);
    }
    const uint16_t ticks = cpu_frt_count_get();
    const bool wrapped = (MEMORY_READ(8, CPU(FTCSR)) & FTCSR_OVF) != 0u;
    *overflowed |= hwcost_chunk_overflowed(ticks, wrapped);
    return ticks;
}

/* One untimed chunk's worth of calls at the row's first address (HOT rows). */
static void
warm_up(bool warm, hwcost_fn_t fn, uintptr_t p, uint32_t n, uint32_t calls)
{
    for (uint32_t i = 0; warm && i < calls; i++) {
        fn(p, n);
    }
}

void
hwcost_measure(const hwcost_row_t *row, hwcost_result_t *result)
{
    const uint8_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    ccr_set(row->ccr);

    *result = (hwcost_result_t){ 0 };
    cpu_cache_purge();
    warm_up(row->warm, row->empty, row->base, row->empty_n, row->calls);
    for (uint32_t c = 0; c < row->chunks; c++) {
        result->overhead_ticks += chunk_ticks(row->empty, row->base + c * row->chunk_stride,
            row->empty_n, row->calls, &result->overflowed);
    }
    cpu_cache_purge();
    warm_up(row->warm, row->fn, row->base, row->n, row->calls);
    for (uint32_t c = 0; c < row->chunks; c++) {
        const uint32_t ticks = chunk_ticks(row->fn, row->base + c * row->chunk_stride,
            row->n, row->calls, &result->overflowed);
        result->ticks += ticks;
        if (ticks > result->max_chunk_ticks) {
            result->max_chunk_ticks = ticks;
        }
    }

    ccr_set(HWCOST_CCR_NORMAL);
    cpu_cache_purge();
    cpu_intc_mask_set(mask);
}

#endif /* __sh__ */
