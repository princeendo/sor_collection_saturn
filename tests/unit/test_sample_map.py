"""The sampling profiler's function map and region listing (EXP-0035)."""

from tools.saturn.sample_map import (
    TABLE_SIZE,
    c_include,
    check,
    classify,
    parse_nm,
    region_blocks,
    table,
)


def test_classify_names_by_prefix() -> None:
    assert classify("_rgn_143.lto_priv.0") == (0, 143)
    assert classify("_exec_one.constprop.0") == (1, 0)
    assert classify("_m68k_step") == (1, 0)
    assert classify("_md_bus_read8") == (2, 0)
    assert classify("_saturn_video_present.constprop.0") == (3, 0)
    assert classify("_saturn_sound_frame") == (4, 0)
    assert classify("_ym_scsp_write") == (4, 0)
    assert classify("_aot_finish.lto_priv.0") == (5, 0)
    assert classify("_main") == (6, 0)
    assert classify("___ashlsi3_r0") == (7, 0)
    assert classify("_user_init") == (8, 0)


def test_classify_names_static_functions_by_source_file() -> None:
    assert classify("_ea_resolve.constprop.0") == (1, 0)  # m68k.c
    assert classify("_vdp_copy_tiles") == (2, 0)  # md_vdp.c
    assert classify("_md_cram_to_rgb1555") == (3, 0)  # saturn_video.c
    assert classify("_update_plane_dirty.constprop.0") == (3, 0)
    assert classify("___vdp2_commit") == (3, 0)  # the SDK's VDP calls
    assert classify("_sound_write") == (4, 0)  # saturn_sound.c
    assert classify("_dac_entry.constprop.0") == (4, 0)  # ym_scsp.c
    assert classify("_md_dac_sample.part.0") == (4, 0)  # the DAC model
    assert classify("_memset.part.0") == (7, 0)
    assert classify("_maintenance") == (8, 0)


def test_parse_nm_keeps_text_symbols_sorted_by_address() -> None:
    text = (
        "06004100 T _main\n"
        "06004000 t _rgn_3\n"
        "060cd3c8 r _CSWTCH.126\n"
        "060f0000 B _s_system\n"
        "         U _undefined\n"
        "06004080 T _exec_one\n"
    )
    assert parse_nm(text) == [
        (0x06004000, "_rgn_3"),
        (0x06004080, "_exec_one"),
        (0x06004100, "_main"),
    ]


def test_table_merges_runs_and_folds_cache_through_addresses() -> None:
    symbols = [
        (0x06004000, "_start"),
        (0x06004010, "_main"),
        (0x06004100, "_rgn_1"),
        (0x06004200, "_rgn_2"),
        (0x26004300, "_cpu_cache_purge"),
    ]
    assert table(symbols) == [
        (0x06004000, 0, 8),
        (0x06004010, 0, 6),
        (0x06004100, 1, 0),
        (0x06004200, 2, 0),
        (0x06004300, 0, 8),
    ]


def test_table_leaves_out_code_outside_the_sampled_high_wram() -> None:
    # Cold translated code in Low WRAM (EXP-0066) is never in a bucket.
    symbols = [
        (0x00229000, "_rgn_7"),
        (0x00229100, "_rgn_8"),
        (0x06004000, "_start"),
        (0x06004100, "_rgn_1"),
        (0x06100000, "_past_the_span"),
    ]
    assert table(symbols) == [(0x06004000, 0, 8), (0x06004100, 1, 0)]


def test_include_is_padded_to_a_fixed_size() -> None:
    text = c_include(table([(0x06004000, "_main")]))
    assert text.count("{ 0x") == TABLE_SIZE
    assert "{ 0x06004000u, 0u, 6u }," in text
    assert text.count("{ 0xFFFFFFFFu, 0u, 8u },") == TABLE_SIZE - 1
    assert c_include([]).count("{ 0x") == TABLE_SIZE


def test_include_rejects_a_full_table() -> None:
    symbols = [(0x06004000 + 0x40 * i, f"_rgn_{i}") for i in range(600)]
    try:
        c_include(table(symbols))
    except ValueError:
        pass
    else:
        raise AssertionError("600 functions should not fit")


def test_check_compares_the_table_with_the_symbols() -> None:
    nm_text = "06004000 T _main\n06004100 t _rgn_7\n"
    inc = c_include(table(parse_nm(nm_text)))
    assert check(nm_text, inc) == 0
    moved = "06004000 T _main\n06004104 t _rgn_7\n"
    assert check(moved, inc) == 1


def test_region_blocks_reads_labels_under_each_region() -> None:
    aot_c = (
        "static uint32_t rgn_7(m68k_t *cpu, uint32_t budget, uint32_t lab) {\n"
        "    goto dispatch;\n"
        "blk_00ae12:\n"
        "    cyc += 4u;\n"
        "blk_00ae3a:\n"
        "    goto blk_00ae12;\n"
        "}\n"
        "uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles) {\n"
        "blk_00beef:\n"
        "}\n"
    )
    assert region_blocks(aot_c) == {7: [0xAE12, 0xAE3A]}
