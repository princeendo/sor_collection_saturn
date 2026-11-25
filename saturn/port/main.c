#include <yaul.h>

#include <stdbool.h>
#include <stdint.h>

#include "md_bus.h"
#include "saturn_video.h"

/* Keep CPU and VDP state in Low WRAM while the linker places the 68k RAM buffer in High WRAM. */
#define LOW_WRAM_MD_ADDR 0x00200000UL

extern const uint8_t rom_payload[];
extern const uint8_t rom_payload_end[];
extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);

static uint8_t wram[MD_WRAM_SIZE] __aligned(32);
static volatile uint32_t g_vblank_count;
static volatile uint32_t g_perf_step_ticks;
static volatile uint32_t g_perf_sync_ticks;
static volatile uint32_t g_perf_frames;

static void
on_vblank_out(void *context)
{
    (void)context;
    g_vblank_count++;
    smpc_peripheral_intback_issue();
}

static uint16_t
read_saturn_pad_as_md(unsigned int port, bool *out_l_held)
{
    smpc_peripheral_digital_t pad = { 0 };
    smpc_peripheral_digital_port(port, &pad);
    if (!pad.connected) {
        if (out_l_held != NULL) {
            *out_l_held = false;
        }
        return 0u;
    }

    if (out_l_held != NULL) {
        *out_l_held = pad.pressed.button.l != 0;
    }

    uint16_t mask = 0u;
    if (pad.pressed.button.up) {
        mask |= MD_BTN_UP;
    }
    if (pad.pressed.button.down) {
        mask |= MD_BTN_DOWN;
    }
    if (pad.pressed.button.left) {
        mask |= MD_BTN_LEFT;
    }
    if (pad.pressed.button.right) {
        mask |= MD_BTN_RIGHT;
    }
    if (pad.pressed.button.a || pad.pressed.button.x) {
        mask |= MD_BTN_A;
    }
    if (pad.pressed.button.b || pad.pressed.button.y) {
        mask |= MD_BTN_B;
    }
    if (pad.pressed.button.c || pad.pressed.button.z) {
        mask |= MD_BTN_C;
    }
    if (pad.pressed.button.start) {
        mask |= MD_BTN_START;
    }
    return mask;
}

void
user_init(void)
{
    smpc_peripheral_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    saturn_video_init();
    vdp_sync_vblank_out_set(on_vblank_out, NULL);
}

int
main(void)
{
    md_system_t *const sys = (md_system_t *)LOW_WRAM_MD_ADDR;
    const uint32_t rom_size = (uint32_t)(rom_payload_end - rom_payload);

    /* Sample port 1 L button for Japan Bare Knuckle mode on cold boot. */
    vdp2_sync();
    vdp2_sync_wait();
    smpc_peripheral_process();
    bool japan_mode = false;
    (void)read_saturn_pad_as_md(1, &japan_mode);

    md_system_init(sys, wram, rom_payload, rom_size, japan_mode);
    m68k_set_aot(&sys->cpu, m68k_aot_run);

    for (;;) {
        smpc_peripheral_process();
        md_system_set_pad(sys, 0u, read_saturn_pad_as_md(1, NULL));
        md_system_set_pad(sys, 1u, read_saturn_pad_as_md(2, NULL));

        const uint16_t t0 = cpu_frt_count_get();
        md_system_step_frame(sys);
        const uint16_t t1 = cpu_frt_count_get();

        saturn_video_sync(&sys->vdp);
        const uint16_t t2 = cpu_frt_count_get();

        g_perf_step_ticks = (uint16_t)(t1 - t0);
        g_perf_sync_ticks = (uint16_t)(t2 - t1);
        g_perf_frames++;

        if (sys->cpu.faulted) {
            vdp2_scrn_back_color_set(
                VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL),
                COLOR_RGB1555(1, 24, 0, 0));
            for (;;) {
                vdp2_sync();
                vdp2_sync_wait();
            }
        }
    }
}
