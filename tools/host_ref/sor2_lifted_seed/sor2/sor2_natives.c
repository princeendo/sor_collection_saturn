/*
 * The second game's native routines by 68000 entry address (EXP-0043), for
 * m68k_set_natives. Sorted by address.
 */
#include "sor2.h"

const m68k_native_entry_t sor2_natives[] = {
    { 0x0007C8u, sor2_0007c8_player_buttons },
    { 0x000800u, sor2_000800_button_timers },
    { 0x00191Cu, sor2_00191c_palette_dma },
    { 0x0019AEu, sor2_0019ae_read_pads_z80_off },
    { 0x0019CCu, sor2_0019cc_read_pads },
    { 0x0019DCu, sor2_0019dc_read_pad },
    { 0x001AF2u, sor2_001af2_draw_text_at },
    { 0x001AFCu, sor2_001afc_draw_text },
    { 0x001B3Cu, sor2_001b3c_score_check },
    { 0x001DAEu, sor2_001dae_life_bars },
    { 0x001DCCu, sor2_001dcc_life_bar },
    { 0x0030C0u, sor2_0030c0_decompress },
    { 0x003162u, sor2_003162_background_scroll },
    { 0x00385Cu, sor2_00385c_scroll_camera },
    { 0x003BE0u, sor2_003be0_draw_column },
    { 0x003CCAu, sor2_003cca_draw_row },
    { 0x004B18u, sor2_004b18_find_touching },
    { 0x0052B4u, sor2_0052b4_find_grab },
    { 0x0053EAu, sor2_0053ea_depth_overlap },
    { 0x00541Au, sor2_00541a_hit_check },
    { 0x00552Cu, sor2_00552c_grab_check },
    { 0x0077D4u, sor2_0077d4_life_step },
    { 0x007B20u, sor2_007b20_type6c_timer },
    { 0x008188u, sor2_008188_sound_timer },
    { 0x00B4CCu, sor2_00b4cc_player },
    { 0x00B558u, sor2_00b558_start_prompt },
    { 0x00BD06u, sor2_00bd06_player_walk },
    { 0x00DD8Au, sor2_00dd8a_run_group },
    { 0x00DE6Au, sor2_00de6a_run_scripts },
    { 0x00DF6Eu, sor2_00df6e_enemy_script },
    { 0x00E21Au, sor2_00e21a_place_script },
    { 0x00E508u, sor2_00e508_count_group },
    { 0x00E610u, sor2_00e610_player1_in_play },
    { 0x00E624u, sor2_00e624_player2_in_play },
    { 0x00EDDCu, sor2_00eddc_move_in_area },
    { 0x00EFA0u, sor2_00efa0_walk_step },
    { 0x00F06Au, sor2_00f06a_face_target },
    { 0x00F234u, sor2_00f234_pick_target },
    { 0x00F342u, sor2_00f342_pick_target_strict },
    { 0x00F496u, sor2_00f496_direction8 },
    { 0x00F520u, sor2_00f520_step_direction },
    { 0x00F5B2u, sor2_00f5b2_keep_distance },
    { 0x010AF0u, sor2_010af0_run_group_f700 },
    { 0x010F0Cu, sor2_010f0c_move_by_speed },
    { 0x01101Au, sor2_01101a_place_linked },
    { 0x013DAAu, sor2_013daa_enemy_walk },
    { 0x0165B2u, sor2_0165b2_enemy_walk2 },
    { 0x020BDCu, sor2_020bdc_object_pass },
    { 0x020D0Eu, sor2_020d0e_build_sprites },
    { 0x020DF4u, sor2_020df4_animate },
    { 0x021DD8u, sor2_021dd8_marker_sprite },
    { 0x021E98u, sor2_021e98_effect_sprite },
    { 0x021F6Au, sor2_021f6a_sort_draw_order },
    { 0x040000u, sor2_040000_sound_frame },
    { 0x040004u, sor2_040004_sound_effects },
};

const uint32_t sor2_native_count = sizeof(sor2_natives) / sizeof(sor2_natives[0]);

/*
 * Resume points (EXP-0100): translated code reaching these blocks calls the
 * function first (m68k_native_resume_t; the translator reads them from the
 * list tools.host_ref.m68k.native_list writes). The interpreter does not use them.
 */
const m68k_native_resume_t sor2_resumes[] = {
    { 0x0030D2u, sor2_0030c0_resume, 0x0030C0u },
};
