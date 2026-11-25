#include <yaul.h>

enum {
    PAGE_SAMPLES = 4096,
    PAGE_COUNT = 2,
    STREAM_PAGES = 72,
    START_DELAY_VBLANKS = 60,
    STREAM_TIMEOUT_VBLANKS = 600,
    SOUND_RAM = 0x25A00000UL,
    SLOT_REGISTERS = 0x25B00000UL,
    PCM_OFFSET = 0x1000,
    SLOT_CONTROL = 0x00,
    SLOT_DIRECT_MIX = 0x16,
    MASTER_CONTROL = 0x400,
    SLOT_MONITOR = 0x408,
    CALL_ADDRESS_SHIFT = 7,
    CALL_ADDRESS_MASK = 0x0F,
    LOOP_FORWARD = 1 << 5,
    KEY_ON = 1 << 11,
    KEY_EXECUTE = 1 << 12,
};

static volatile uint32_t vblanks;

static void
on_vblank_out(void *context)
{
    (void)context;
    vblanks++;
}

static void
scsp_write(unsigned offset, uint16_t value)
{
    MEMORY_WRITE(16, SLOT_REGISTERS + offset, value);
}

static unsigned
playing_page(void)
{
    return (MEMORY_READ(16, SLOT_REGISTERS + SLOT_MONITOR) >> CALL_ADDRESS_SHIFT) &
        CALL_ADDRESS_MASK;
}

static void
write_page(unsigned slot_page, unsigned stream_page)
{
    volatile int16_t *const samples = (volatile int16_t *)(SOUND_RAM + PCM_OFFSET +
        slot_page * PAGE_SAMPLES * sizeof(int16_t));

    /* Each page has a distinct integer number of triangle-wave periods. */
    const unsigned step = 43u + 2u * stream_page;
    unsigned phase = 0;
    if (stream_page >= STREAM_PAGES) {
        for (unsigned i = 0; i < PAGE_SAMPLES; i++) {
            samples[i] = 0;
        }
        return;
    }
    for (unsigned i = 0; i < PAGE_SAMPLES; i++) {
        const unsigned triangle = phase < PAGE_SAMPLES / 2 ? phase : PAGE_SAMPLES - phase;
        samples[i] = (int16_t)((int)triangle * 4 - PAGE_SAMPLES);
        phase = (phase + step) & (PAGE_SAMPLES - 1);
    }
}

static void
prepare_stream(void)
{
    smpc_smc_sndoff_call();
    scsp_write(MASTER_CONTROL, 0x020F); // 4 Mbit sound RAM, master gain 15.
    scsp_write(SLOT_CONTROL, KEY_EXECUTE);
    scsp_write(SLOT_DIRECT_MIX, 0);
    scsp_write(0x02, PCM_OFFSET);
    scsp_write(0x04, 0);                         // Loop start.
    scsp_write(0x06, PAGE_COUNT * PAGE_SAMPLES);  // Loop end.
    scsp_write(0x08, 0x001F);                    // Maximum attack.
    scsp_write(0x0A, 0x001F);                    // Maximum release.
    scsp_write(0x0C, 0x0100);                    // Direct sound.
    scsp_write(0x0E, 0);
    scsp_write(0x10, 0);                         // Unity pitch.
    scsp_write(0x12, 0);
    scsp_write(0x14, 0);
    scsp_write(SLOT_MONITOR, 0);                 // Monitor slot 0.

    write_page(0, 0);
    write_page(1, 1);
}

static void
wait_vblank(void)
{
    vdp2_sync();
    vdp2_sync_wait();
}

void
user_init(void)
{
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
        VDP2_TVMD_HORZ_NORMAL_A, VDP2_TVMD_VERT_224);
    vdp_sync_vblank_out_set(on_vblank_out, NULL);
}

int
main(void)
{
    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    prepare_stream();
    vdp2_tvmd_display_set();

    dbgio_puts("\x1B[H\x1B[2J\n  SATURN SCSP PCM STREAM\n\n  RUNNING\n");
    dbgio_flush();
    while (vblanks < START_DELAY_VBLANKS) {
        wait_vblank();
    }

    unsigned completed = 0;
    unsigned previous = 0;
    unsigned refills = 0;
    uint16_t max_refill_ticks = 0;
    uint32_t max_poll_gap = 0;
    const uint32_t start = vblanks;
    uint32_t last_poll = start;
    const char *failure = "TIMEOUT";

    scsp_write(SLOT_DIRECT_MIX, 0xE000); // Maximum direct send, centered pan.
    scsp_write(SLOT_CONTROL, LOOP_FORWARD | KEY_EXECUTE | KEY_ON);
    while (vblanks - start < STREAM_TIMEOUT_VBLANKS) {
        const uint32_t now = vblanks;
        const uint32_t gap = now - last_poll;
        if (gap > max_poll_gap) {
            max_poll_gap = gap;
        }
        last_poll = now;

        const unsigned page = playing_page();
        if (page >= PAGE_COUNT) {
            failure = "PAGE OUT OF RANGE";
            break;
        }
        if (page != previous) {
            completed++;
            if (completed == STREAM_PAGES) {
                failure = NULL;
                break;
            }

            const uint16_t before = cpu_frt_count_get();
            write_page(previous, completed + 1);
            const uint16_t ticks = (uint16_t)(cpu_frt_count_get() - before);
            if (ticks > max_refill_ticks) {
                max_refill_ticks = ticks;
            }
            if (playing_page() != page) {
                failure = "PLAYHEAD CROSSED REFILL";
                break;
            }
            refills++;
            previous = page;
        }
        wait_vblank();
    }

    const uint32_t elapsed = vblanks - start;
    scsp_write(SLOT_DIRECT_MIX, 0);
    scsp_write(SLOT_CONTROL, KEY_EXECUTE);
    dbgio_printf("\x1B[H\x1B[2J\n  SATURN SCSP PCM STREAM\n\n"
        "  %s\n\n  COMPLETED PAGES %u / %u\n"
        "  REFILLS         %u\n  MAX REFILL      %u FRT /128\n"
        "  POLL GAP MAX    %lu VBLANKS\n  ELAPSED         %lu VBLANKS\n",
        failure == NULL ? "PASS" : failure, completed, (unsigned)STREAM_PAGES,
        refills, (unsigned)max_refill_ticks, (unsigned long)max_poll_gap,
        (unsigned long)elapsed);
    dbgio_flush();

    for (;;) {
        wait_vblank();
    }
}
