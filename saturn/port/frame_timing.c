#include <yaul.h>

#include "md_bus.h"
#include "saturn_video.h"

enum {
    SYSTEM_ADDRESS = 0x00200000,
    LOW_BUFFER_ADDRESS = 0x00220000,
    WARMUP_FRAMES = 4,
    SAMPLE_FRAMES = 32,
};

_Static_assert(sizeof(md_system_t) <= LOW_BUFFER_ADDRESS - SYSTEM_ADDRESS,
    "Low WRAM system state overlaps the benchmark buffer");
_Static_assert(LOW_BUFFER_ADDRESS + MD_WRAM_SIZE <= SATURN_VIDEO_SHADOW_ADDR,
    "the benchmark buffer overlaps the video conversion's VRAM mirror");

extern const uint8_t rom_payload[];
extern const uint8_t rom_payload_end[];
extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);

static uint8_t high_buffer[MD_WRAM_SIZE] __aligned(4096);
static volatile uint32_t vblanks;
static volatile uint32_t vblank_ticks;
static volatile uint16_t vblank_frt;

typedef struct {
    uint32_t step_ticks;
    uint32_t step_max;
    uint32_t video_ticks;
    uint32_t vblanks;
    uint32_t cycles;
    uint32_t instructions;
    uint32_t dma_bytes;
    uint32_t digest;
    bool faulted;
} sample_t;

static void
on_vblank_out(void *context)
{
    (void)context;
    const uint16_t tick = cpu_frt_count_get();
    vblank_ticks += (uint16_t)(tick - vblank_frt);
    vblank_frt = tick;
    vblanks++;
}

/* VBlank sampling extends the 16-bit FRT across long runtime steps. */
static uint32_t
timer_ticks(void)
{
    uint32_t count;
    uint32_t ticks;
    do {
        count = vblanks;
        const uint32_t base = vblank_ticks;
        const uint16_t last = vblank_frt;
        ticks = base + (uint16_t)(cpu_frt_count_get() - last);
    } while (count != vblanks);
    return ticks;
}

static uint32_t
hash_bytes(uint32_t digest, const uint8_t *data, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        digest = (digest ^ data[i]) * UINT32_C(16777619);
    }
    return digest;
}

static __attribute__((noinline, noclone)) sample_t
measure(uint8_t *buffer)
{
    md_system_t *const system = (md_system_t *)SYSTEM_ADDRESS;
    static uint8_t vram[MD_VRAM_SIZE];
    md_system_init(system, buffer, vram, rom_payload,
        (uint32_t)(rom_payload_end - rom_payload), false);
    m68k_set_aot(MD_CPU(system), m68k_aot_run);
    vdp1_sync_wait();
    saturn_video_init();

    for (unsigned frame = 0; frame < WARMUP_FRAMES; frame++) {
        md_system_step_frame(system);
        saturn_video_sync(&system->vdp);
    }

    sample_t sample = { 0 };
    const uint32_t vblank_start = vblanks;
    for (unsigned frame = 0; frame < SAMPLE_FRAMES; frame++) {
        const uint32_t before_step = timer_ticks();
        md_system_step_frame(system);
        const uint32_t before_video = timer_ticks();
        saturn_video_sync(&system->vdp);
        const uint32_t after_video = timer_ticks();

        const uint32_t step_ticks = before_video - before_step;
        sample.step_ticks += step_ticks;
        sample.video_ticks += after_video - before_video;
        if (step_ticks > sample.step_max) {
            sample.step_max = step_ticks;
        }
    }

    sample.vblanks = vblanks - vblank_start;
    sample.cycles = (uint32_t)MD_CPU(system)->cycles;
    sample.instructions = (uint32_t)MD_CPU(system)->instructions;
    sample.dma_bytes = (uint32_t)system->vdp.dma_bytes_total;
    sample.digest = hash_bytes(UINT32_C(2166136261), buffer, MD_WRAM_SIZE);
    sample.digest = hash_bytes(sample.digest, system->vdp.vram, MD_VRAM_SIZE);
    sample.faulted = MD_CPU(system)->faulted;
    return sample;
}

static void
on_vblank_in(void *context)
{
    (void)context;
    saturn_video_vblank_in(); /* the conversion's VBlank writes (EXP-0064) */
}

void
user_init(void)
{
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    vdp_sync_vblank_in_set(on_vblank_in, NULL);
    vdp_sync_vblank_out_set(on_vblank_out, NULL);
}

int
main(void)
{
    uint8_t *const low_buffer = (uint8_t *)LOW_BUFFER_ADDRESS;
    sample_t samples[4];
    samples[0] = measure(high_buffer);
    samples[1] = measure(low_buffer);
    samples[2] = measure(low_buffer);
    samples[3] = measure(high_buffer);
    bool parity = samples[0].cycles > 0 && samples[0].dma_bytes > 0;

    vdp1_sync_wait();
    vdp2_scrn_display_clear();
    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL),
        COLOR_RGB1555(1, 0, 4, 16));
    vdp2_tvmd_display_set();
    dbgio_printf("\x1B[H\x1B[2J\n  SATURN WRAM FRAME TIMING\n\n"
        "  %u FRAMES   FRT /128 TICKS\n"
        "         STEP   MAX   VIDEO    VB\n", SAMPLE_FRAMES);
    for (unsigned i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        const sample_t *const sample = &samples[i];
        parity &= !sample->faulted && sample->cycles == samples[0].cycles &&
            sample->instructions == samples[0].instructions &&
            sample->dma_bytes == samples[0].dma_bytes && sample->digest == samples[0].digest;
        dbgio_printf("  %s %7lu %5lu %7lu %5lu\n", i == 0 || i == 3 ? "HIGH" : "LOW ",
            (unsigned long)sample->step_ticks, (unsigned long)sample->step_max,
            (unsigned long)sample->video_ticks, (unsigned long)sample->vblanks);
    }
    dbgio_printf("\n  GUEST CYCLES %lu\n  GUEST INSNS  %lu\n  DMA BYTES    %lu\n"
        "  WRAM/VRAM %08lX %s\n", (unsigned long)samples[0].cycles,
        (unsigned long)samples[0].instructions, (unsigned long)samples[0].dma_bytes,
        (unsigned long)samples[0].digest, parity ? "PASS" : "FAIL");
    dbgio_flush();

    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
}
