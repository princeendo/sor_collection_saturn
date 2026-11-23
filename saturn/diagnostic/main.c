#include <yaul.h>

static void
poll_pad_on_vblank(void *context)
{
        (void)context;
        smpc_peripheral_intback_issue();
}

void
user_init(void)
{
        smpc_peripheral_init();
        vdp_sync_vblank_out_set(poll_pad_on_vblank, NULL);

        vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
            VDP2_TVMD_HORZ_NORMAL_A, VDP2_TVMD_VERT_224);
        vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(3, 0x01FFFE),
            COLOR_RGB1555(1, 2, 6, 12));
        vdp2_tvmd_display_set();
}

int
main(void)
{
        smpc_peripheral_digital_t pad = { 0 };
        bool start_was_down = false;
        unsigned int start_count = 0;

        dbgio_init();
        dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
        dbgio_dev_font_load();

        for (;;) {
                smpc_peripheral_process();
                smpc_peripheral_digital_port(1, &pad);

                const bool start_down = pad.connected && pad.pressed.button.start;
                if (start_down && !start_was_down) {
                        start_count++;
                }
                start_was_down = start_down;

                dbgio_puts("\x1B[H\x1B[2J");
                dbgio_puts("\n  SATURN DIAGNOSTIC SDK-001\n\n");
                dbgio_printf("  PORT 1 START PRESSES: %u\n", start_count);
                dbgio_flush();
                vdp2_sync();
                vdp2_sync_wait();
        }
}
