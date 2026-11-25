"""Synthetic unit tests for Saturn VDP2 cycle validator and memory-budget calculator."""

from __future__ import annotations

import json

import pytest

from tools.saturn.vdp2_budget import (
    DIRECT_WRAM_BASELINE_BYTES,
    EVIDENCE_TIER_MODELLED,
    EXP0006_YAUL_HIGH_WRAM_SPAN,
    HIGH_WRAM_BYTES,
    LOW_WRAM_BYTES,
    SCSP_RAM_BYTES,
    VDP1_VRAM_BYTES,
    VDP2_CRAM_BYTES,
    VDP2_VRAM_BYTES,
    BankSchedule,
    CycleSlot,
    PlaneConfig,
    Vdp2Layout,
    calculate_memory_budget,
    calculate_trilogy_budgets,
    main,
    md_four_plane_2word_layout,
    md_three_plane_layout,
    sys001_layout,
    validate_vdp2_layout,
)


def _replace_bank(
    layout: Vdp2Layout,
    bank: str,
    slots: tuple[str, ...],
) -> Vdp2Layout:
    banks = dict(layout.banks)
    banks[bank] = BankSchedule(slots=slots)
    return Vdp2Layout(
        name=layout.name,
        banks=banks,
        planes=layout.planes,
        require_cpu_slot=layout.require_cpu_slot,
        writable_banks=layout.writable_banks,
        resolution=layout.resolution,
        interlaced=layout.interlaced,
    )


def test_sys001_layout_validates_with_expected_free_slots() -> None:
    layout = sys001_layout()
    result = validate_vdp2_layout(layout)

    assert result.valid is True
    assert result.errors == ()
    assert result.warnings == ()
    assert result.free_slots_by_bank == {"A0": 6, "A1": 8, "B0": 8, "B1": 8}
    assert layout.banks["A0"].slots == (
        CycleSlot.PNDR_NBG0.value,
        CycleSlot.NO_ACCESS.value,
        CycleSlot.NO_ACCESS.value,
        CycleSlot.NO_ACCESS.value,
        CycleSlot.CHPNDR_NBG0.value,
        CycleSlot.NO_ACCESS.value,
        CycleSlot.NO_ACCESS.value,
        CycleSlot.NO_ACCESS.value,
    )


def test_md_three_plane_layout_validates_with_expected_free_slots() -> None:
    layout = md_three_plane_layout()
    result = validate_vdp2_layout(layout)

    assert result.valid is True
    assert result.errors == ()
    assert result.warnings == ()
    assert result.free_slots_by_bank == {"A0": 6, "A1": 7, "B0": 6, "B1": 7}
    by_plane = {cfg.plane: cfg for cfg in layout.planes}
    assert (by_plane["NBG0"].pnd_bank, by_plane["NBG0"].pattern_bank) == ("A0", "B0")
    assert (by_plane["NBG1"].pnd_bank, by_plane["NBG1"].pattern_bank) == ("A1", "B1")
    assert by_plane["NBG1"].line_scroll is True
    assert (by_plane["NBG2"].pnd_bank, by_plane["NBG2"].pattern_bank) == ("A0", "B0")


def test_md_four_plane_2word_layout_validates_cleanly() -> None:
    layout = md_four_plane_2word_layout()
    result = validate_vdp2_layout(layout)

    assert result.valid is True
    assert result.errors == ()
    assert result.warnings == ()
    assert result.free_slots_by_bank == {"A0": 4, "A1": 4, "B0": 6, "B1": 6}


def test_rejects_unknown_slot_token() -> None:
    layout = _replace_bank(
        sys001_layout(),
        "A0",
        (
            "PNDR_NBG0",
            "BOGUS_SLOT",
            "NO_ACCESS",
            "NO_ACCESS",
            "CHPNDR_NBG0",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
        ),
    )

    result = validate_vdp2_layout(layout)

    assert result.valid is False
    assert any("unknown cycle slot token 'BOGUS_SLOT'" in err for err in result.errors)


@pytest.mark.parametrize(
    "bad_slots",
    [
        ("PNDR_NBG0", "NO_ACCESS", "NO_ACCESS", "NO_ACCESS", "CHPNDR_NBG0"),
        (
            "PNDR_NBG0",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "CHPNDR_NBG0",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
        ),
    ],
)
def test_rejects_wrong_bank_slot_count(bad_slots: tuple[str, ...]) -> None:
    layout = _replace_bank(sys001_layout(), "A0", bad_slots)

    result = validate_vdp2_layout(layout)

    assert result.valid is False
    assert any("expected 8 (T0..T7)" in err for err in result.errors)


def test_rejects_missing_pndr_for_enabled_plane() -> None:
    layout = _replace_bank(sys001_layout(), "A0", BankSchedule.idle().slots)
    layout = _replace_bank(
        layout,
        "A0",
        (
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "CHPNDR_NBG0",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
        ),
    )

    result = validate_vdp2_layout(layout)

    assert result.valid is False
    assert any("no PNDR_NBG0 slot" in err for err in result.errors)


def test_rejects_missing_chpndr_for_enabled_plane() -> None:
    layout = _replace_bank(
        sys001_layout(),
        "A0",
        (
            "PNDR_NBG0",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
        ),
    )

    result = validate_vdp2_layout(layout)

    assert result.valid is False
    assert any("no CHPNDR_NBG0 slot" in err for err in result.errors)


@pytest.mark.parametrize(
    ("plane", "pndr", "chpndr"),
    [
        ("NBG0", "PNDR_NBG0", "CHPNDR_NBG0"),
        ("NBG2", "PNDR_NBG2", "CHPNDR_NBG2"),
    ],
)
def test_rejects_chpndr_before_pndr_in_same_bank(
    plane: str, pndr: str, chpndr: str
) -> None:
    layout = Vdp2Layout(
        name=f"reversed_{plane}",
        banks={
            "A0": BankSchedule(
                slots=(
                    chpndr,
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    pndr,
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                )
            ),
            "A1": BankSchedule.idle(),
            "B0": BankSchedule.idle(),
            "B1": BankSchedule.idle(),
        },
        planes=(PlaneConfig(plane=plane, pnd_bank="A0", pattern_bank="A0"),),
        require_cpu_slot=True,
    )

    result = validate_vdp2_layout(layout)

    assert result.valid is False
    assert any(
        f"{chpndr} (T0) before {pndr} (T4) in the same bank A0" in err
        for err in result.errors
    )


@pytest.mark.parametrize("plane", ["NBG2", "NBG3"])
def test_rejects_unsupported_vcs_on_nbg2_and_nbg3_config(plane: str) -> None:
    pndr = f"PNDR_{plane}"
    chpndr = f"CHPNDR_{plane}"
    layout = Vdp2Layout(
        name=f"vcs_{plane}",
        banks={
            "A0": BankSchedule(
                slots=(
                    pndr,
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    chpndr,
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                )
            ),
            "A1": BankSchedule.idle(),
            "B0": BankSchedule.idle(),
            "B1": BankSchedule.idle(),
        },
        planes=(
            PlaneConfig(
                plane=plane,
                pnd_bank="A0",
                pattern_bank="A0",
                vertical_cell_scroll=True,
            ),
        ),
        require_cpu_slot=True,
    )

    result = validate_vdp2_layout(layout)

    assert result.valid is False
    assert any("does not support on NBG2/NBG3" in err for err in result.errors)


@pytest.mark.parametrize("vcs_token", ["VCS_NBG2", "VCS_NBG3"])
def test_rejects_unsupported_vcs_nbg2_nbg3_slot_tokens(vcs_token: str) -> None:
    layout = _replace_bank(
        sys001_layout(),
        "A1",
        (
            vcs_token,
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
        ),
    )

    result = validate_vdp2_layout(layout)

    assert result.valid is False
    assert any("only supports VCS on NBG0 and NBG1" in err for err in result.errors)


def test_rejects_nbg2_late_pndr_with_early_cross_bank_chpndr() -> None:
    layout = Vdp2Layout(
        name="nbg2_late_pndr_early_chpndr",
        banks={
            "A0": BankSchedule(
                slots=(
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "PNDR_NBG2",
                    "NO_ACCESS",
                    "CPU",
                )
            ),
            "A1": BankSchedule.idle(),
            "B0": BankSchedule(
                slots=(
                    "NO_ACCESS",
                    "CHPNDR_NBG2",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "CPU",
                )
            ),
            "B1": BankSchedule.idle(),
        },
        planes=(PlaneConfig(plane="NBG2", pnd_bank="A0", pattern_bank="B0"),),
        require_cpu_slot=True,
    )

    result = validate_vdp2_layout(layout)

    assert result.valid is False
    assert any("violating NBG2/NBG3 cycle timing" in err for err in result.errors)


def test_rejects_missing_cpu_or_no_access_slot_when_required() -> None:
    full_bank_a0 = (
        "PNDR_NBG0",
        "PNDR_NBG1",
        "PNDR_NBG2",
        "PNDR_NBG3",
        "CHPNDR_NBG0",
        "CHPNDR_NBG1",
        "CHPNDR_NBG2",
        "CHPNDR_NBG3",
    )
    planes = tuple(
        PlaneConfig(plane=plane, pnd_bank="A0", pattern_bank="A0")
        for plane in ("NBG0", "NBG1", "NBG2", "NBG3")
    )
    packed_required = Vdp2Layout(
        name="packed_a0",
        banks={
            "A0": BankSchedule(slots=full_bank_a0),
            "A1": BankSchedule.idle(),
            "B0": BankSchedule.idle(),
            "B1": BankSchedule.idle(),
        },
        planes=planes,
        require_cpu_slot=True,
    )

    rejected = validate_vdp2_layout(packed_required)
    assert rejected.valid is False
    assert rejected.free_slots_by_bank["A0"] == 0
    assert any("bank A0 has 0 NO_ACCESS/CPU slots" in err for err in rejected.errors)

    packed_optional = Vdp2Layout(
        name="packed_a0_static",
        banks=packed_required.banks,
        planes=planes,
        require_cpu_slot=False,
    )
    accepted = validate_vdp2_layout(packed_optional)
    assert accepted.valid is True


def test_valid_vcs_on_nbg0_passes_and_reversed_vcs_fails() -> None:
    valid_vcs = Vdp2Layout(
        name="nbg0_with_vcs",
        banks={
            "A0": BankSchedule(
                slots=(
                    "VCS_NBG0",
                    "PNDR_NBG0",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "NO_ACCESS",
                    "CHPNDR_NBG0",
                    "NO_ACCESS",
                    "CPU",
                )
            ),
            "A1": BankSchedule.idle(),
            "B0": BankSchedule.idle(),
            "B1": BankSchedule.idle(),
        },
        planes=(
            PlaneConfig(
                plane="NBG0",
                pnd_bank="A0",
                pattern_bank="A0",
                vertical_cell_scroll=True,
                vcs_bank="A0",
            ),
        ),
        require_cpu_slot=True,
    )
    assert validate_vdp2_layout(valid_vcs).valid is True

    reversed_vcs = _replace_bank(
        valid_vcs,
        "A0",
        (
            "PNDR_NBG0",
            "VCS_NBG0",
            "NO_ACCESS",
            "NO_ACCESS",
            "NO_ACCESS",
            "CHPNDR_NBG0",
            "NO_ACCESS",
            "CPU",
        ),
    )
    bad = validate_vdp2_layout(reversed_vcs)
    assert bad.valid is False
    assert any("before/at VCS_NBG0" in err for err in bad.errors)


def test_hardware_capacity_constants() -> None:
    assert HIGH_WRAM_BYTES == 1_048_576
    assert LOW_WRAM_BYTES == 1_048_576
    assert VDP1_VRAM_BYTES == 524_288
    assert VDP2_VRAM_BYTES == 524_288
    assert VDP2_CRAM_BYTES == 4_096
    assert SCSP_RAM_BYTES == 524_288
    assert EXP0006_YAUL_HIGH_WRAM_SPAN == 84_064


def test_sor1_fits_stock_direct_resident_with_positive_headroom() -> None:
    budget = calculate_memory_budget("SoR1", "stock_direct_resident")

    assert budget.evidence_tier == EVIDENCE_TIER_MODELLED
    assert budget.rom_bytes == 524_288
    assert budget.wram_fits is True
    assert budget.overall_fits is True
    assert budget.wram_total_used_bytes == DIRECT_WRAM_BASELINE_BYTES + 524_288
    assert budget.wram_total_headroom_bytes == (
        HIGH_WRAM_BYTES + LOW_WRAM_BYTES - (DIRECT_WRAM_BASELINE_BYTES + 524_288)
    )
    assert budget.wram_total_headroom_bytes > 0
    assert budget.regions["high_wram"].headroom_bytes > 0
    assert budget.regions["low_wram"].headroom_bytes == 524_288


def test_sor2_and_sor3_overflow_stock_direct_resident() -> None:
    sor2 = calculate_memory_budget("SoR2", "stock_direct_resident")
    sor3 = calculate_memory_budget("SoR3", "stock_direct_resident")

    expected_sor2_headroom = (
        HIGH_WRAM_BYTES + LOW_WRAM_BYTES - (DIRECT_WRAM_BASELINE_BYTES + 2_097_152)
    )
    expected_sor3_headroom = (
        HIGH_WRAM_BYTES + LOW_WRAM_BYTES - (DIRECT_WRAM_BASELINE_BYTES + 3_145_728)
    )

    assert sor2.evidence_tier == EVIDENCE_TIER_MODELLED
    assert sor2.wram_fits is False
    assert sor2.overall_fits is False
    assert sor2.wram_total_headroom_bytes == expected_sor2_headroom == -370_784
    assert sor2.regions["high_wram"].headroom_bytes == -370_784
    assert sor2.regions["high_wram"].fits is False

    assert sor3.evidence_tier == EVIDENCE_TIER_MODELLED
    assert sor3.wram_fits is False
    assert sor3.overall_fits is False
    assert sor3.wram_total_headroom_bytes == expected_sor3_headroom == -1_419_360
    assert sor3.regions["high_wram"].headroom_bytes == -1_419_360
    assert sor3.regions["high_wram"].fits is False


def test_sor2_and_sor3_fit_stock_cd_bank_stream_and_ram_cart_4mib() -> None:
    for game in ("SoR2", "SoR3"):
        cd_stream = calculate_memory_budget(game, "stock_cd_bank_stream")
        assert cd_stream.evidence_tier == EVIDENCE_TIER_MODELLED
        assert cd_stream.wram_fits is True
        assert cd_stream.overall_fits is True
        assert cd_stream.regions["ext_ram_cart"].capacity_bytes == 0
        assert all(region.headroom_bytes >= 0 for region in cd_stream.regions.values())

        cart_4m = calculate_memory_budget(game, "ram_cart_4mib")
        assert cart_4m.evidence_tier == EVIDENCE_TIER_MODELLED
        assert cart_4m.wram_fits is True
        assert cart_4m.overall_fits is True
        assert cart_4m.regions["ext_ram_cart"].fits is True
        assert cart_4m.regions["ext_ram_cart"].headroom_bytes > 0

    sor3_1m = calculate_memory_budget("SoR3", "ram_cart_1mib")
    assert sor3_1m.overall_fits is False
    assert sor3_1m.regions["high_wram"].headroom_bytes == -370_784


def test_calculate_trilogy_budgets_covers_all_combinations() -> None:
    scenarios = calculate_trilogy_budgets()
    assert len(scenarios) == 12
    assert all(
        scenario.evidence_tier == EVIDENCE_TIER_MODELLED for scenario in scenarios
    )


def test_cli_json_and_text_exit_zero(capsys: pytest.CaptureFixture[str]) -> None:
    assert main(["--json"]) == 0
    payload = json.loads(capsys.readouterr().out)
    assert payload["evidence_tier"] == EVIDENCE_TIER_MODELLED
    assert payload["exp0006_yaul_high_wram_span_bytes"] == EXP0006_YAUL_HIGH_WRAM_SPAN
    assert payload["vdp2_layouts"]["sys001"]["validation"]["valid"] is True
    assert payload["vdp2_layouts"]["md_three_plane"]["validation"]["valid"] is True
    assert len(payload["memory_budgets"]) == 12

    assert main([]) == 0
    text_out = capsys.readouterr().out
    assert "Layout: sys001" in text_out
    assert "Layout: md_three_plane" in text_out
    assert "Evidence tier: Modelled" in text_out
    assert "SoR1 [stock_direct_resident]" in text_out
    assert "SoR2 [stock_cd_bank_stream]" in text_out
    assert "SoR3 [ram_cart_4mib]" in text_out
