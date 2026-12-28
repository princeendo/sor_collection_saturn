#include "sat_loading.h"

#include "sat_diag.h"
#include "sat_video.h"

#define NOTE ((volatile sat_loading_note_t *)SAT_LOADING_NOTE)
#define VDP2_TVMD 0x25F80000UL

static sat_bar_t s_bar;
static uint32_t s_shown; /* pixels */
static bool s_up;
static vdp2_registers_t s_boot_regs;

static void
bar_draw(uint32_t px)
{
    const uint32_t first = SAT_LOADING_BAR_PAL << 16 | (SAT_LOADING_BAR_CHARS & 0x7FFFFUL) / 32u;
    for (uint32_t c = 0; c < SAT_LOADING_BAR_CELLS; c++) {
        const uint32_t left = px > 8u * c ? px - 8u * c : 0u;
        MEMORY_WRITE(32, SAT_LOADING_BAR_AT + 4u * c, first + (left < 8u ? left : 8u));
    }
    s_shown = px;
}

/* In the VBlank handler, because the reads do not come back between frames. */
static void
on_vblank_in(void *context)
{
    sat_video_on_vblank_in(context);
    const uint32_t px = sat_bar_step(&s_bar);
    if (px != s_shown) {
        bar_draw(px);
    }
}

static void
up(void)
{
    s_up = true;
    s_shown = 0xFFFFu;
    vdp_sync_vblank_in_set(on_vblank_in, NULL);
}

void
sat_loading_begin(uint32_t bytes)
{
    const uint16_t *const from = (const uint16_t *)vdp2_regs_get();
    volatile uint16_t *const to = (volatile uint16_t *)&NOTE->regs;
    for (unsigned i = 0; i < sizeof(vdp2_registers_t) / 2u; i++) {
        to[i] = from[i];
    }
    NOTE->magic = SAT_LOADING_MAGIC;
    sat_bar_begin(&s_bar, 0u, SAT_LOADING_GAME_FROM, bytes);
    up();
    sat_diag()->loading_shown++;
}

void
sat_loading_take(uint32_t bytes)
{
    if (NOTE->magic != SAT_LOADING_MAGIC) {
        return;
    }
    s_boot_regs = *vdp2_regs_get();
    const volatile uint16_t *const from = (const volatile uint16_t *)&NOTE->regs;
    uint16_t *const to = (uint16_t *)vdp2_regs_get();
    for (unsigned i = 0; i < sizeof(vdp2_registers_t) / 2u; i++) {
        to[i] = from[i];
    }
    sat_bar_begin(&s_bar, SAT_LOADING_GAME_FROM, 8u * SAT_LOADING_BAR_CELLS, bytes);
    up();
    /* RAMCTL is the one register that Yaul's start has written over the picture (D-166). */
    sat_diag()->loading_kept += vdp2_regs_get()->ramctl == s_boot_regs.ramctl;
}

void
sat_loading_read(uint32_t bytes)
{
    if (s_up) {
        sat_bar_read(&s_bar, bytes);
    }
}

bool
sat_loading_up(void)
{
    return s_up;
}

void
sat_loading_cancel(void)
{
    if (!s_up) {
        return;
    }
    s_up = false;
    vdp_sync_vblank_in_set(sat_video_on_vblank_in, NULL);
    NOTE->magic = 0u;
}

void
sat_loading_end(void)
{
    if (!s_up) {
        return;
    }
    sat_loading_cancel();
    *vdp2_regs_get() = s_boot_regs;
    sat_video_wait_vblank();
    MEMORY_WRITE(16, VDP2_TVMD, 0u);
    cpu_dmac_memset(0, (void *)VDP2_VRAM_ADDR(0, 0), 0u, VDP2_VRAM_SIZE);
    cpu_dmac_memset(0, (void *)VDP2_CRAM_MODE_0_OFFSET(0, 0, 0), 0u, 0x1000u);
    sat_video_unmask(); /* in the next VBlank, with the registers */
}
