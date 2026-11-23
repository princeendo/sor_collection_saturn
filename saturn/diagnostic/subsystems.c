#include <yaul.h>

enum {
    WIDTH = 320,
    HEIGHT = 224,
    SPRITE_SIZE = 32,
    TILE_MAP_SIDE = 64,
    TIMING_INTERVALS = 120,
    TONE_SAMPLES = 100,
    TONE_RAM_OFFSET = 0x1000,
    SCSP_SLOT_CONTROL = 0x00,
    SCSP_SLOT_DIRECT_MIX = 0x16,
    SCSP_MASTER_CONTROL = 0x400,
    SCSP_LOOP_FORWARD = 1 << 5,
    SCSP_KEY_ON = 1 << 11,
    SCSP_KEY_EXECUTE = 1 << 12,
};

typedef struct {
    int16_t x;
    bool start_down;
    unsigned int starts;
} player_t;

static vdp1_cmdt_t commands[5] __aligned(32);
static volatile uint32_t frame_count;
static volatile uint32_t timing_sum;
static volatile uint16_t timing_min = UINT16_MAX;
static volatile uint16_t timing_max;

static void
on_vblank_out(void *context)
{
    (void)context;
    static uint16_t previous_tick;
    const uint16_t tick = cpu_frt_count_get();
    if (frame_count > 0 && frame_count <= TIMING_INTERVALS) {
        const uint16_t delta = (uint16_t)(tick - previous_tick);
        timing_sum += delta;
        if (delta < timing_min) {
            timing_min = delta;
        }
        if (delta > timing_max) {
            timing_max = delta;
        }
    }
    previous_tick = tick;
    frame_count++;
    smpc_peripheral_intback_issue();
}

static void
init_tiles(void)
{
    enum { CHARACTERS = VDP2_VRAM_ADDR(0, 0), MAP = VDP2_VRAM_ADDR(0, 0x2000),
        PALETTE = VDP2_CRAM_MODE_0_OFFSET(0, 1, 0) };
    const vdp2_scrn_cell_format_t format = {
        .scroll_screen = VDP2_SCRN_NBG0,
        .cc_count = VDP2_SCRN_CCC_PALETTE_16,
        .character_size = 1,
        .pnd_size = 1,
        .auxiliary_mode = 1,
        .plane_size = 1,
        .cp_table = CHARACTERS,
        .color_palette = PALETTE,
        .map_bases.plane_a = MAP,
        .map_bases.plane_b = MAP,
        .map_bases.plane_c = MAP,
        .map_bases.plane_d = MAP,
    };
    const vdp2_vram_cycp_bank_t cycles = {
        .t0 = VDP2_VRAM_CYCP_PNDR_NBG0,
        .t1 = VDP2_VRAM_CYCP_NO_ACCESS,
        .t2 = VDP2_VRAM_CYCP_NO_ACCESS,
        .t3 = VDP2_VRAM_CYCP_NO_ACCESS,
        .t4 = VDP2_VRAM_CYCP_CHPNDR_NBG0,
        .t5 = VDP2_VRAM_CYCP_NO_ACCESS,
        .t6 = VDP2_VRAM_CYCP_NO_ACCESS,
        .t7 = VDP2_VRAM_CYCP_NO_ACCESS,
    };
    volatile uint16_t *const characters = (volatile uint16_t *)CHARACTERS;
    volatile uint16_t *const map = (volatile uint16_t *)MAP;
    volatile color_rgb1555_t *const palette = (volatile color_rgb1555_t *)PALETTE;

    for (unsigned i = 0; i < 16; i++) {
        characters[i] = 0x1111;
        characters[i + 16] = 0x2222;
    }
    palette[1] = COLOR_RGB1555(1, 4, 7, 12);
    palette[2] = COLOR_RGB1555(1, 6, 11, 17);
    const uint16_t pattern = VDP2_SCRN_PND_CONFIG_1(0, CHARACTERS, PALETTE);
    for (unsigned y = 0; y < TILE_MAP_SIDE; y++) {
        for (unsigned x = 0; x < TILE_MAP_SIDE; x++) {
            map[y * TILE_MAP_SIDE + x] = pattern | (((x / 4) + (y / 4)) & 1);
        }
    }

    vdp2_vram_cycp_bank_set(VDP2_VRAM_BANK_A0, &cycles);
    vdp2_scrn_cell_format_set(&format);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG0, 1);
    vdp2_scrn_display_set(VDP2_SCRN_NBG0_DISP);
}

static void
init_sprite(unsigned index, uint32_t texture, color_rgb1555_t fill)
{
    volatile color_rgb1555_t *const pixels = (volatile color_rgb1555_t *)texture;
    for (unsigned y = 0; y < SPRITE_SIZE; y++) {
        for (unsigned x = 0; x < SPRITE_SIZE; x++) {
            const bool stripe = (x + y) % 8 < 2;
            pixels[y * SPRITE_SIZE + x] =
                stripe ? COLOR_RGB1555(1, 31, 31, 31) : fill;
        }
    }

    vdp1_cmdt_t *const command = &commands[index];
    const vdp1_cmdt_draw_mode_t mode = {
        .bits.color_mode = CMDT_PMOD_CM_RGB_32768_COLORS,
        .bits.end_code_disable = true,
    };
    vdp1_cmdt_normal_sprite_set(command);
    vdp1_cmdt_param_draw_mode_set(command, mode);
    vdp1_cmdt_param_size_set(command, SPRITE_SIZE, SPRITE_SIZE);
    vdp1_cmdt_param_char_base_set(command, texture);
    command->cmd_ya = 112;
}

static void
init_sprites(void)
{
    const vdp1_env_t environment = {
        .bpp = VDP1_ENV_BPP_16,
        .color_mode = VDP1_ENV_COLOR_MODE_RGB_PALETTE,
        .erase_points = { { 0, 0 }, { WIDTH, HEIGHT } },
    };
    const int16_vec2_t clip = INT16_VEC2_INITIALIZER(WIDTH - 1, HEIGHT - 1);
    vdp1_env_set(&environment);
    vdp1_sync_interval_set(0);
    vdp2_sprite_priority_set(0, 6);
    vdp1_cmdt_system_clip_coord_set(&commands[0]);
    vdp1_cmdt_param_vertex_set(&commands[0], CMDT_VTX_SYSTEM_CLIP, &clip);
    vdp1_cmdt_local_coord_set(&commands[1]);
    init_sprite(2, VDP1_VRAM(0x1000), COLOR_RGB1555(1, 31, 15, 3));
    init_sprite(3, VDP1_VRAM(0x1000 + SPRITE_SIZE * SPRITE_SIZE * 2),
        COLOR_RGB1555(1, 3, 23, 31));
    vdp1_cmdt_end_set(&commands[4]);
}

static void
scsp_write(unsigned offset, uint16_t value)
{
    MEMORY_WRITE(16, 0x25B00000UL + offset, value);
}

static void
init_tone(void)
{
    smpc_smc_sndoff_call();
    volatile int16_t *const pcm = (volatile int16_t *)(0x25A00000UL + TONE_RAM_OFFSET);
    for (int i = 0; i < TONE_SAMPLES; i++) {
        const int phase = i < TONE_SAMPLES / 2 ? i : TONE_SAMPLES - i;
        pcm[i] = (int16_t)(phase * 160 - 4000);
    }

    scsp_write(SCSP_MASTER_CONTROL, 0x020F); // 4 Mbit sound RAM, master gain 15.
    scsp_write(SCSP_SLOT_CONTROL, SCSP_KEY_EXECUTE);
    scsp_write(0x02, TONE_RAM_OFFSET);
    scsp_write(0x04, 0);            // Loop start.
    scsp_write(0x06, TONE_SAMPLES); // Loop end.
    scsp_write(0x08, 0x001F);       // Maximum attack.
    scsp_write(0x0A, 0x001F);       // Maximum release.
    scsp_write(0x0C, 0x0100);       // Direct sound, no envelope.
    scsp_write(0x0E, 0);
    scsp_write(0x10, 0);            // Unity pitch.
    scsp_write(0x12, 0);
    scsp_write(0x14, 0);            // No effects send.
    scsp_write(SCSP_SLOT_DIRECT_MIX, 0);
}

static void
set_tone(bool active)
{
    scsp_write(SCSP_SLOT_DIRECT_MIX, active ? 0xE000 : 0);
    scsp_write(SCSP_SLOT_CONTROL, SCSP_LOOP_FORWARD | SCSP_KEY_EXECUTE |
        (active ? SCSP_KEY_ON : 0));
}

static bool
read_player(unsigned port, player_t *player)
{
    smpc_peripheral_digital_t pad = { 0 };
    smpc_peripheral_digital_port(port, &pad);

    if (pad.connected) {
        const int16_t x = player->x + 2 * (pad.pressed.button.right - pad.pressed.button.left);
        if (x >= 0 && x <= WIDTH - SPRITE_SIZE) {
            player->x = x;
        }
    }
    const bool start_down = pad.connected && pad.pressed.button.start;
    const bool start_edge = start_down && !player->start_down;
    player->start_down = start_down;
    player->starts += start_edge;
    return start_edge;
}

void
user_init(void)
{
    smpc_peripheral_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
        VDP2_TVMD_HORZ_NORMAL_A, VDP2_TVMD_VERT_224);
}

int
main(void)
{
    player_t p1 = { .x = 136 };
    player_t p2 = { .x = 152 };
    bool scrolling = false;
    bool tone = false;
    unsigned int scroll_x = 0;

    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    init_tiles();
    init_sprites();
    init_tone();
    vdp_sync_vblank_out_set(on_vblank_out, NULL);
    vdp2_tvmd_display_set();

    for (;;) {
        smpc_peripheral_process();
        if (read_player(1, &p1)) {
            scrolling = !scrolling;
        }
        if (read_player(2, &p2)) {
            tone = !tone;
            set_tone(tone);
        }
        scroll_x = (scroll_x + scrolling) % 512;
        vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG0, (fix16_t)(scroll_x << 16));

        vdp1_sync_wait();
        commands[2].cmd_xa = p1.x;
        commands[3].cmd_xa = p2.x;
        vdp1_sync_cmdt_put(commands, sizeof(commands) / sizeof(commands[0]), 0);
        vdp1_sync_render();
        vdp1_sync();

        dbgio_puts("\x1B[H\x1B[2J\n  SATURN SUBSYSTEMS SYS-001\n\n");
        dbgio_printf("  P1 X %3d  START %u  SCROLL %s\n", p1.x, p1.starts,
            scrolling ? "ON" : "OFF");
        dbgio_printf("  P2 X %3d  START %u  TONE   %s\n", p2.x, p2.starts,
            tone ? "ON" : "OFF");
        dbgio_printf("  NBG0 X %3u  VBLANK %lu\n", scroll_x, (unsigned long)frame_count);
        if (frame_count > TIMING_INTERVALS) {
            dbgio_printf("\n  FRT /128  MIN %u  MAX %u\n", timing_min, timing_max);
            dbgio_printf("  %u INTERVALS  SUM %lu\n", TIMING_INTERVALS,
                (unsigned long)timing_sum);
        }
        dbgio_flush();
        vdp2_sync();
        vdp2_sync_wait();
    }
}
