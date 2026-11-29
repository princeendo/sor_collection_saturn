#include <yaul.h>

#include <stdint.h>
#include <string.h>

#include "sampler.h"

#ifdef BENCH_CARD
/* The report's lines also go to the card file (main.c, Task 12b). */
void bench_tee_printf(const char *format, ...) __printflike(1, 2);
#define dbgio_printf bench_tee_printf
#endif

/*
 * Sampling profiler (BENCH_SAMPLE=1, EXP-0035); see sampler.h.
 *
 * Low WRAM: the histogram at SAMPLER_HIST_ADDR and, after it, the
 * per-region totals of the report. Bench builds keep per-frame records at
 * 0x00210000 and the cartridge from 0x00280000; 0x00240000 is kept for a
 * text buffer. The histogram is reached through its cache-through address
 * (0x20000000 above): a cached read of Low WRAM would fill a whole line,
 * which costs several times one uncached read, and evict a line of the
 * game's.
 */
#define SAMPLER_CACHE_THROUGH 0x20000000UL
#define SAMPLER_REGION_ADDR (SAMPLER_HIST_ADDR + 0x8000UL)
enum {
    SAMPLER_REGIONS = 512,   /* region ids counted for the report */
    SAMPLER_FN_MAX = 512,    /* tools/saturn/sample_map.py TABLE_SIZE */
    SAMPLER_CLASSES = 9,     /* tools/saturn/sample_map.py CLASS_NAMES */
    SAMPLER_CLASS_OTHER = 8,
    SAMPLER_TOP_ROWS = 7,    /* two columns of regions */
    /* Below VBlank-in (15) and VBlank-out (14): see sampler_start. */
    SAMPLER_LEVEL = 13
};
_Static_assert(SAMPLER_HIST_ADDR + 2u * (SAMPLER_BUCKETS + 2u) <= SAMPLER_REGION_ADDR,
    "region totals overlap the histogram");
_Static_assert(SAMPLER_REGION_ADDR + 4u * SAMPLER_REGIONS <= SAMPLER_LOW_END,
    "region totals pass the sampler's Low WRAM end");

/* Function map: start (masked as the PC is), region id, class (sample_map.py). */
typedef struct {
    uint32_t start;
    uint16_t id;
    uint8_t cls;
} sampler_fn_t;

static const sampler_fn_t k_sampler_fn[SAMPLER_FN_MAX] = {
#include "sampler_map.inc"
};

/* FRT registers (byte offsets from TIER, 0xFFFFFE10). */
#define FRT_OCIAE 0x08u /* TIER: output compare A interrupt enable */
#define FRT_OCFA 0x08u  /* FTCSR: output compare A flag */
#define FRT_OCRS 0x10u  /* TOCR: 0 selects OCRA at OCRAH/OCRAL */

/*
 * FRT output compare A handler, entered straight from the vector table
 * (the BIOS call behind cpu_intc_ihr_set writes the vector, as for Yaul's
 * own __frt_oci_handler), so the CPU's exception frame is on the stack: the
 * interrupted PC, then SR. While sampler_waiting is set the sample goes to
 * the WAIT bucket, whatever the PC. It also counts every sample in
 * sampler_samples (High WRAM; sampler_waiting is the byte after it), apart
 * from the saturating buckets. It saves the four registers it uses, does not
 * multiply and calls nothing (MACH, MACL, PR and GBR are untouched; T is in
 * the SR that rte restores). It raises its own mask to 15 so that no
 * interrupt splits its FRT accesses (rte restores the mask).
 *
 * The FRT's 16-bit registers share one byte latch (TEMP): reading FRCH
 * latches FRCL there, reading FRCL returns it, and writing OCRAH stores
 * into it until OCRAL is written. Interrupted code may be between its FRCH
 * and FRCL reads (cpu_frt_count_get), so the handler reads the latch first
 * and puts it back last through OCRAH, which writes nothing else.
 *
 * The next compare is the counter now plus SAMPLER_PERIOD_TICKS, so a sample
 * held off by a masked interrupt is taken late and the next follows a period
 * later. The counter is only read: never written, and clear-on-match
 * (FTCSR CCLRA) is written back as read, 0.
 */
__asm__(
    "    .pushsection .text\n"
    "    .balign 4\n"
    "    .global _sampler_isr\n"
    "_sampler_isr:\n"
    "    mov.l   r0,@-r15\n"
    "    mov.l   r1,@-r15\n"
    "    mov.l   r2,@-r15\n"
    "    mov.l   r3,@-r15\n"
    "    stc     sr,r0\n"
    "    or      #0xF0,r0\n"
    "    ldc     r0,sr\n"
    /* Waiting for the display: the WAIT bucket (out of line, below). */
    "    mov.l   .Lsamp_data,r3\n"
    "    mov.b   @(4,r3),r0\n"
    "    tst     r0,r0\n"
    "    bf      3f\n"
#ifdef BENCH_SAMPLE_SPIKE
    /* EXP-0071: append the PC to the frame's buffer unless it is full. */
    "    mov.l   .Lspk_buf,r0\n"
    "    mov.l   @r0,r2\n"            /* entries so far */
    "    mov.w   .Lspk_cap,r1\n"
    "    cmp/hs  r1,r2\n"
    "    bt      4f\n"
    "    mov.l   @(16,r15),r1\n"      /* the interrupted PC */
    "    add     #1,r2\n"
    "    mov.l   r2,@r0\n"
    "    shll2   r2\n"                /* pc[n] sits at 4 * (n + 1) */
    "    mov.l   r1,@(r0,r2)\n"
    "    bra     4f\n"
    "    nop\n"
#endif
    /* Bucket: ((PC & 0x1FFFFFFF) - BASE) >> 6, or OTHER (SPAN >> 6). */
    "    mov.l   @(16,r15),r1\n"
    "    mov.l   .Lsamp_mask,r0\n"
    "    and     r0,r1\n"
    "    mov.l   .Lsamp_base,r0\n"
    "    sub     r0,r1\n"
    "    mov.l   .Lsamp_span,r0\n"
    "    cmp/hs  r0,r1\n"
    "    bf      1f\n"
    "    mov     r0,r1\n"
    "1:  shlr2   r1\n"
    "    shlr2   r1\n"
    "    shlr2   r1\n"
    "    add     r1,r1\n"
    /* Count it unless the bucket is full (0xFFFF reads as -1, +1 is 0). */
    "2:  mov.l   .Lsamp_hist,r0\n"
    "    mov.w   @(r0,r1),r2\n"
    "    add     #1,r2\n"
    "    tst     r2,r2\n"
    "    bt      4f\n"
    "    mov.w   r2,@(r0,r1)\n"
    "4:  mov.l   @r3,r2\n"
    "    add     #1,r2\n"
    "    mov.l   r2,@r3\n"
#ifdef BENCH_CHAOS
    /*
     * BENCH_CHAOS (EXP-0041): the next period comes from a 16-bit Galois
     * LFSR (taps 0xB400, period 65535) stepped once per interrupt: its low
     * six bits, less 8 above 55, plus 5, so 5 to 60 ticks. The period is
     * kept beside the state and read back below, where every register is
     * busy. No multiply, no further register.
     */
    "    mov.w   @(8,r3),r0\n"          /* the LFSR state */
    "    extu.w  r0,r2\n"
    "    shlr    r2\n"                  /* T: the bit shifted out */
    "    bf      5f\n"
    "    mov.w   .Lchaos_taps,r0\n"
    "    xor     r0,r2\n"
    "    extu.w  r2,r2\n"
    "5:  mov     r2,r0\n"
    "    mov.w   r0,@(8,r3)\n"
    "    and     #63,r0\n"
    "    mov     #55,r2\n"
    "    cmp/hi  r2,r0\n"
    "    bf      6f\n"
    "    add     #-8,r0\n"
    "6:  add     #5,r0\n"
    "    mov.w   r0,@(10,r3)\n"          /* the period, 5 to 60 */
#endif
    /* Next compare: FRC + period, keeping the interrupted code's latch. */
    "    mov.l   .Lsamp_frt,r1\n"
    "    mov.b   @(3,r1),r0\n"          /* FRCL alone: the latch (TEMP) */
    "    mov     r0,r3\n"
    "    mov.b   @(2,r1),r0\n"          /* FRCH, latching FRCL */
    "    extu.b  r0,r2\n"
    "    shll8   r2\n"
    "    mov.b   @(3,r1),r0\n"          /* FRCL */
    "    extu.b  r0,r0\n"
    "    or      r0,r2\n"
#ifdef BENCH_CHAOS
    "    mov.l   .Lsamp_data,r0\n"
    "    mov.w   @(10,r0),r0\n"          /* the period chosen above */
    "    add     r0,r2\n"
#else
    "    add     #37,r2\n"              /* SAMPLER_PERIOD_TICKS */
#endif
    "    mov     r2,r0\n"
    "    shlr8   r0\n"
    "    mov.b   r0,@(4,r1)\n"          /* OCRAH (to the latch) */
    "    mov     r2,r0\n"
    "    mov.b   r0,@(5,r1)\n"          /* OCRAL: OCRA written */
    "    mov.b   @(1,r1),r0\n"          /* FTCSR, OCFA read as 1 */
    "    and     #0xF7,r0\n"            /* clear OCFA only */
    "    mov.b   r0,@(1,r1)\n"
    "    mov     r3,r0\n"
    "    mov.b   r0,@(4,r1)\n"          /* OCRAH: the latch restored */
    "    mov.b   @(1,r1),r0\n"          /* read back: the clear lands before rte */
    "    mov.l   @r15+,r3\n"
    "    mov.l   @r15+,r2\n"
    "    mov.l   @r15+,r1\n"
    "    mov.l   @r15+,r0\n"
    "    rte\n"
    "    nop\n"
    "3:  mov.w   .Lsamp_wait,r1\n"     /* WAIT's byte offset */
    "    bra     2b\n"
    "    nop\n"
    "    .balign 4\n"
    ".Lsamp_mask:  .long 0x1FFFFFFF\n"
    ".Lsamp_base:  .long 0x06004000\n"
    ".Lsamp_span:  .long 0x000FC000\n"
    ".Lsamp_hist:  .long 0x20220000\n"     /* cache-through */
    ".Lsamp_data:  .long _sampler_samples\n"
    ".Lsamp_frt:   .long 0xFFFFFE10\n"
    ".Lsamp_wait:  .short 0x7E02\n"
#ifdef BENCH_SAMPLE_SPIKE
    ".Lspk_cap:    .short 256\n"
    "    .balign 4\n"
    ".Lspk_buf:    .long _sampler_spike\n"
#endif
#ifdef BENCH_CHAOS
    ".Lchaos_taps: .short 0xB400\n"
#endif
    "    .popsection\n"
    "    .pushsection .bss\n"
    "    .balign 4\n"
    "    .global _sampler_samples\n"
    "_sampler_samples:\n"
    "    .space 4\n"
    "    .global _sampler_waiting\n"
    "_sampler_waiting:\n"
    "    .space 4\n"
#ifdef BENCH_CHAOS
    "    .global _sampler_lfsr\n"
    "_sampler_lfsr:\n"                  /* at _sampler_samples + 8 */
    "    .space 2\n"
    "    .global _sampler_period\n"
    "_sampler_period:\n"                /* at _sampler_samples + 10 */
    "    .space 2\n"
#endif
    "    .popsection\n");
_Static_assert(SAMPLER_PERIOD_TICKS == 37 && SAMPLER_BASE == 0x06004000 &&
        SAMPLER_SPAN == 0x000FC000 &&
        (SAMPLER_HIST_ADDR | SAMPLER_CACHE_THROUGH) == 0x20220000UL &&
        2 * SAMPLER_WAIT == 0x7E02,
    "sampler_isr's constants differ from sampler.h");

extern void sampler_isr(void);
/* Defined by the handler's assembly: LTO does not see its uses. */
extern volatile uint32_t sampler_samples;
#ifdef BENCH_CHAOS
extern volatile uint16_t sampler_lfsr;
extern volatile uint16_t sampler_period;
#endif

static volatile uint16_t *const s_hist =
    (volatile uint16_t *)(SAMPLER_HIST_ADDR | SAMPLER_CACHE_THROUGH);

#ifdef BENCH_SAMPLE_SPIKE
_Static_assert(SAMPLER_SPIKE_CAP == 256, "sampler_isr's buffer size differs from sampler.h");
_Static_assert(SAMPLER_LOW_END <= 0x00229000UL, "the Low WRAM histogram reaches cold code");
/* [0]: entries, then the PCs; the handler writes it (High WRAM, cached). */
volatile uint32_t sampler_spike[1 + SAMPLER_SPIKE_CAP] __attribute__((used));
static volatile uint16_t *const s_low_hist =
    (volatile uint16_t *)(SAMPLER_LOW_HIST_ADDR | SAMPLER_CACHE_THROUGH);
/* After the Low WRAM histogram: frames kept, samples kept, samples dropped (full). */
static volatile uint32_t *const s_spike_totals =
    (volatile uint32_t *)((SAMPLER_LOW_HIST_ADDR + 2UL * SAMPLER_LOW_BUCKETS) | SAMPLER_CACHE_THROUGH);

void
sampler_spike_reset(void)
{
    sampler_spike[0] = 0u;
}

static void
hist_add(volatile uint16_t *hist, unsigned index)
{
    const uint16_t n = hist[index];
    if (n != 0xFFFFu) {
        hist[index] = (uint16_t)(n + 1u);
    }
}

void
sampler_spike_keep(void)
{
    const uint32_t n = sampler_spike[0];
    for (uint32_t i = 0u; i < n; i++) {
        const uint32_t pc = sampler_spike[1u + i];
        const unsigned index = sampler_index(pc);
        hist_add(s_hist, index);
        const uint32_t low = (pc & UINT32_C(0x1FFFFFFF)) - (uint32_t)SAMPLER_LOW_BASE;
        if (index == (unsigned)SAMPLER_OTHER &&
            low < ((uint32_t)SAMPLER_LOW_BUCKETS << SAMPLER_LOW_SHIFT)) {
            hist_add(s_low_hist, (unsigned)(low >> SAMPLER_LOW_SHIFT));
        }
    }
    s_spike_totals[0]++;
    s_spike_totals[1] += n;
    if (n >= (uint32_t)SAMPLER_SPIKE_CAP) {
        s_spike_totals[2]++;
    }
    sampler_spike[0] = 0u;
}
#endif

static uint16_t
frt_count(void)
{
    const uint16_t high = MEMORY_READ(8, CPU(FRCH));
    return (uint16_t)((high << 8) | MEMORY_READ(8, CPU(FRCL)));
}

static void
frt_oca_flag_clear(void)
{
    const uint8_t ftcsr = MEMORY_READ(8, CPU(FTCSR));
    MEMORY_WRITE(8, CPU(FTCSR), ftcsr & (uint8_t)~FRT_OCFA);
}

/*
 * The vector is installed with the SDK's cpu_intc_ihr_set (BIOS service at
 * 0x06000310) for CPU_INTC_INTERRUPT_FRT_OCI (0x65, the vector number
 * cpu_frt_init writes to VCRC), not cpu_frt_oca_set, whose C handler hides
 * the interrupted PC. IPRB bits 8-11 set the level of every FRT interrupt;
 * cpu_frt_init sets 15 and the SDK's setter cannot lower it (it clears only
 * bit 11), so it is written here. Level 13 is below the VBlank interrupts,
 * so the VBlank counts and pacing are unaffected, and above the SCU's other
 * sources (SMPC 8, DMA 5-6, sprite end 2), whose handlers are then sampled
 * where they run.
 */
void
sampler_start(void)
{
    memset((void *)(SAMPLER_HIST_ADDR | SAMPLER_CACHE_THROUGH), 0,
        2u * (SAMPLER_BUCKETS + 2u));
#ifdef BENCH_SAMPLE_SPIKE
    memset((void *)(SAMPLER_LOW_HIST_ADDR | SAMPLER_CACHE_THROUGH), 0,
        2u * SAMPLER_LOW_BUCKETS + 12u);
    sampler_spike[0] = 0u;
#endif
    sampler_waiting = 0u;
    sampler_samples = 0u;
#ifdef BENCH_CHAOS
    sampler_lfsr = SAMPLER_CHAOS_SEED;
    sampler_period = SAMPLER_PERIOD_TICKS;
#endif
    const uint8_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    MEMORY_WRITE(8, CPU(TIER), MEMORY_READ(8, CPU(TIER)) & (uint8_t)~FRT_OCIAE);
    cpu_intc_ihr_set(CPU_INTC_INTERRUPT_FRT_OCI, sampler_isr);
    MEMORY_WRITE(16, CPU(IPRB),
        (uint16_t)((MEMORY_READ(16, CPU(IPRB)) & 0xF0FFu) | (SAMPLER_LEVEL << 8)));
    MEMORY_WRITE(8, CPU(TOCR), MEMORY_READ(8, CPU(TOCR)) & (uint8_t)~FRT_OCRS);
    const uint16_t next = (uint16_t)(frt_count() + SAMPLER_PERIOD_TICKS);
    MEMORY_WRITE(8, CPU(OCRAH), (uint8_t)(next >> 8));
    MEMORY_WRITE(8, CPU(OCRAL), (uint8_t)next);
    frt_oca_flag_clear();
    MEMORY_WRITE(8, CPU(TIER), MEMORY_READ(8, CPU(TIER)) | FRT_OCIAE);
    cpu_intc_mask_set(mask);
}

void
sampler_stop(void)
{
    const uint8_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    MEMORY_WRITE(8, CPU(TIER), MEMORY_READ(8, CPU(TIER)) & (uint8_t)~FRT_OCIAE);
    frt_oca_flag_clear();
    cpu_intc_mask_set(mask);
}

uint32_t
sampler_total(void)
{
    return sampler_samples;
}

uint16_t
sampler_count(unsigned index)
{
    return index <= (unsigned)SAMPLER_WAIT ? s_hist[index] : 0u;
}

/*
 * Totals by class (sample_map.py CLASS_NAMES: R region, I interpreter, B bus
 * and VDP, V video, S sound, A translated-code helpers, M main, L library,
 * O other code in the image) and the regions with the most samples. Each
 * bucket goes to the function that contains its first byte. The class
 * totals plus OTHER plus WAIT equal SAMPLES unless a bucket saturated.
 */
void
sampler_report(void)
{
    /* Opaque to the optimizer: both links compile the same code. */
    const sampler_fn_t *fn = k_sampler_fn;
    __asm__("" : "+r"(fn));
    uint32_t *const regions = (uint32_t *)SAMPLER_REGION_ADDR;
    uint32_t classes[SAMPLER_CLASSES] = { 0 };
    memset(regions, 0, 4u * SAMPLER_REGIONS);

    unsigned next = 0u;
    const sampler_fn_t *cur = NULL;
    for (unsigned b = 0u; b < (unsigned)SAMPLER_BUCKETS; b++) {
        const uint32_t addr = (uint32_t)SAMPLER_BASE + ((uint32_t)b << SAMPLER_BUCKET_SHIFT);
        while (next < (unsigned)SAMPLER_FN_MAX && fn[next].start <= addr) {
            cur = &fn[next++];
        }
        const uint16_t n = s_hist[b];
        if (n == 0u) {
            continue;
        }
        const unsigned cls = (cur != NULL && cur->cls < SAMPLER_CLASSES) ? cur->cls : (unsigned)SAMPLER_CLASS_OTHER;
        classes[cls] += n;
        if (cls == 0u && cur->id < SAMPLER_REGIONS) {
            regions[cur->id] += n;
        }
    }

    unsigned top_id[2u * SAMPLER_TOP_ROWS];
    uint32_t top_n[2u * SAMPLER_TOP_ROWS];
    for (unsigned k = 0u; k < 2u * SAMPLER_TOP_ROWS; k++) {
        unsigned best = 0u;
        for (unsigned r = 1u; r < (unsigned)SAMPLER_REGIONS; r++) {
            if (regions[r] > regions[best]) {
                best = r;
            }
        }
        top_id[k] = best;
        top_n[k] = regions[best];
        regions[best] = 0u;
    }

    /* The final frame's sprites would cover the right half: hide them. */
    for (unsigned i = 0u; i < 8u; i++) {
        vdp2_sprite_priority_set((vdp2_sprite_register_t)i, 0);
    }
    dbgio_printf("  SAMPLES %lu OTHER %u WAIT %u\n", (unsigned long)sampler_total(),
        (unsigned)s_hist[SAMPLER_OTHER], (unsigned)s_hist[SAMPLER_WAIT]);
    dbgio_printf("  R%lu I%lu B%lu V%lu S%lu\n", (unsigned long)classes[0],
        (unsigned long)classes[1], (unsigned long)classes[2], (unsigned long)classes[3],
        (unsigned long)classes[4]);
    dbgio_printf("  A%lu M%lu L%lu O%lu\n", (unsigned long)classes[5],
        (unsigned long)classes[6], (unsigned long)classes[7], (unsigned long)classes[8]);
    for (unsigned row = 0u; row < SAMPLER_TOP_ROWS; row++) {
        const unsigned right = row + SAMPLER_TOP_ROWS;
        if (top_n[row] == 0u) {
            break;
        }
        dbgio_printf("  R%-3u %5lu", top_id[row], (unsigned long)top_n[row]);
        if (top_n[right] != 0u) {
            dbgio_printf("     R%-3u %5lu", top_id[right], (unsigned long)top_n[right]);
        }
        dbgio_printf("\n");
    }
}
