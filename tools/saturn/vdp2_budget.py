"""VDP2 VRAM cycle-pattern validator and modelled Saturn memory-budget calculator.

Targets 320x224 non-interlaced normal scroll screens (NBG0..NBG3) using 4 bpp
(16-color) 8x8 character cells and 1-word pattern name data across partitioned
VDP2 VRAM banks A0, A1, B0, and B1 (8 cycle slots T0..T7 per bank).

All memory-budget outputs are explicitly tagged ``evidence_tier="Modelled"``.
The Yaul High WRAM static baseline uses the measured EXP-0006 span (84,064 B).
"""

from __future__ import annotations

import argparse
import json
from collections.abc import Sequence
from dataclasses import asdict, dataclass
from enum import StrEnum

# ---------------------------------------------------------------------------
# VDP2 hardware constants and cycle-pattern definitions
# ---------------------------------------------------------------------------

BANKS: tuple[str, ...] = ("A0", "A1", "B0", "B1")
PLANES: tuple[str, ...] = ("NBG0", "NBG1", "NBG2", "NBG3")
SLOTS_PER_BANK = 8
EARLY_SLOT_LIMIT = 4  # T0..T3 vs T4..T7 boundary in 320px normal mode
MIN_PNDR_TO_CHPNDR_GAP = 4  # Typical VDP2 pipeline margin (e.g. T0 -> T4)

EVIDENCE_TIER_MODELLED = "Modelled"


class CycleSlot(StrEnum):
    """Valid VDP2 VRAM cycle-pattern tokens for 320x224 normal mode."""

    NO_ACCESS = "NO_ACCESS"
    CPU = "CPU"
    PNDR_NBG0 = "PNDR_NBG0"
    PNDR_NBG1 = "PNDR_NBG1"
    PNDR_NBG2 = "PNDR_NBG2"
    PNDR_NBG3 = "PNDR_NBG3"
    CHPNDR_NBG0 = "CHPNDR_NBG0"
    CHPNDR_NBG1 = "CHPNDR_NBG1"
    CHPNDR_NBG2 = "CHPNDR_NBG2"
    CHPNDR_NBG3 = "CHPNDR_NBG3"
    VCS_NBG0 = "VCS_NBG0"
    VCS_NBG1 = "VCS_NBG1"


VALID_SLOT_TOKENS: frozenset[str] = frozenset(slot.value for slot in CycleSlot)
FREE_SLOT_TOKENS: frozenset[str] = frozenset(
    (CycleSlot.NO_ACCESS.value, CycleSlot.CPU.value)
)
UNSUPPORTED_VCS_TOKENS: frozenset[str] = frozenset(("VCS_NBG2", "VCS_NBG3"))
VCS_CAPABLE_PLANES: frozenset[str] = frozenset(("NBG0", "NBG1"))
LINE_SCROLL_CAPABLE_PLANES: frozenset[str] = frozenset(("NBG0", "NBG1"))

PNDR_TOKEN_BY_PLANE: dict[str, str] = {
    "NBG0": CycleSlot.PNDR_NBG0.value,
    "NBG1": CycleSlot.PNDR_NBG1.value,
    "NBG2": CycleSlot.PNDR_NBG2.value,
    "NBG3": CycleSlot.PNDR_NBG3.value,
}
CHPNDR_TOKEN_BY_PLANE: dict[str, str] = {
    "NBG0": CycleSlot.CHPNDR_NBG0.value,
    "NBG1": CycleSlot.CHPNDR_NBG1.value,
    "NBG2": CycleSlot.CHPNDR_NBG2.value,
    "NBG3": CycleSlot.CHPNDR_NBG3.value,
}
VCS_TOKEN_BY_PLANE: dict[str, str] = {
    "NBG0": CycleSlot.VCS_NBG0.value,
    "NBG1": CycleSlot.VCS_NBG1.value,
}
TOKEN_OWNER_PLANE: dict[str, str] = {
    **{token: plane for plane, token in PNDR_TOKEN_BY_PLANE.items()},
    **{token: plane for plane, token in CHPNDR_TOKEN_BY_PLANE.items()},
    **{token: plane for plane, token in VCS_TOKEN_BY_PLANE.items()},
}


@dataclass(frozen=True)
class BankSchedule:
    """Eight-slot (T0..T7) cycle pattern for one partitioned VDP2 VRAM bank."""

    slots: tuple[str, ...]

    @classmethod
    def idle(cls) -> BankSchedule:
        """Return an 8-slot schedule filled with NO_ACCESS."""
        return cls(slots=(CycleSlot.NO_ACCESS.value,) * SLOTS_PER_BANK)


@dataclass(frozen=True)
class PlaneConfig:
    """Bank mapping and scroll capabilities for one VDP2 normal scroll screen."""

    plane: str
    pnd_bank: str
    pattern_bank: str
    enabled: bool = True
    line_scroll: bool = False
    vertical_cell_scroll: bool = False
    vcs_bank: str | None = None


@dataclass(frozen=True)
class Vdp2Layout:
    """Partitioned VDP2 VRAM cycle layout and active scroll plane configuration."""

    name: str
    banks: dict[str, BankSchedule]
    planes: tuple[PlaneConfig, ...]
    require_cpu_slot: bool = True
    writable_banks: tuple[str, ...] | None = None
    resolution: str = "320x224"
    interlaced: bool = False


@dataclass(frozen=True)
class ValidationResult:
    """Structured VDP2 cycle-pattern validation result."""

    valid: bool
    errors: tuple[str, ...]
    warnings: tuple[str, ...]
    free_slots_by_bank: dict[str, int]


def _validate_target_mode(layout: Vdp2Layout) -> list[str]:
    errors: list[str] = []
    if layout.resolution != "320x224":
        errors.append(
            f"unsupported resolution {layout.resolution!r}; "
            "validator supports '320x224' normal mode only"
        )
    if layout.interlaced:
        errors.append(
            "interlaced mode is unsupported; validator requires non-interlace"
        )
    return errors


def _validate_banks(
    banks: dict[str, BankSchedule],
) -> tuple[list[str], dict[str, int]]:
    errors: list[str] = []
    free_slots: dict[str, int] = {}

    missing = [bank for bank in BANKS if bank not in banks]
    extra = [bank for bank in banks if bank not in BANKS]
    if missing:
        errors.append(f"missing partitioned VDP2 bank(s): {', '.join(missing)}")
    if extra:
        errors.append(f"unknown VDP2 bank key(s): {', '.join(sorted(extra))}")

    for bank_name in BANKS:
        schedule = banks.get(bank_name)
        if schedule is None:
            free_slots[bank_name] = 0
            continue

        slots = schedule.slots
        if len(slots) != SLOTS_PER_BANK:
            errors.append(
                f"bank {bank_name} has {len(slots)} slot(s); "
                f"expected {SLOTS_PER_BANK} (T0..T7)"
            )

        free_count = 0
        for index, token in enumerate(slots):
            if token in UNSUPPORTED_VCS_TOKENS:
                errors.append(
                    f"bank {bank_name} T{index} uses {token!r}; "
                    "VDP2 hardware only supports VCS on NBG0 and NBG1"
                )
            elif token not in VALID_SLOT_TOKENS:
                errors.append(
                    f"bank {bank_name} T{index} has unknown cycle slot token {token!r}"
                )
            elif token in FREE_SLOT_TOKENS:
                free_count += 1
        free_slots[bank_name] = free_count

    return errors, free_slots


def _validate_slot_collisions(banks: dict[str, BankSchedule]) -> list[str]:
    errors: list[str] = []
    for slot_index in range(SLOTS_PER_BANK):
        seen_tokens: dict[str, str] = {}
        for bank_name in BANKS:
            schedule = banks.get(bank_name)
            if schedule is None or slot_index >= len(schedule.slots):
                continue
            token = schedule.slots[slot_index]
            if token in FREE_SLOT_TOKENS or token not in VALID_SLOT_TOKENS:
                continue
            previous_bank = seen_tokens.get(token)
            if previous_bank is not None:
                errors.append(
                    f"T{slot_index} duplicates {token} across banks "
                    f"{previous_bank} and {bank_name}"
                )
            else:
                seen_tokens[token] = bank_name
    return errors


def _slot_indices_for_token(
    banks: dict[str, BankSchedule], token: str
) -> dict[str, list[int]]:
    hits: dict[str, list[int]] = {}
    for bank_name in BANKS:
        schedule = banks.get(bank_name)
        if schedule is None:
            continue
        indices = [idx for idx, value in enumerate(schedule.slots) if value == token]
        if indices:
            hits[bank_name] = indices
    return hits


def _validate_plane_features(cfg: PlaneConfig) -> list[str]:
    errors: list[str] = []
    plane = cfg.plane
    if plane not in PLANES:
        errors.append(f"unknown VDP2 scroll plane {plane!r}")
        return errors

    if cfg.pnd_bank not in BANKS:
        errors.append(f"{plane} assigns invalid pnd_bank {cfg.pnd_bank!r}")
    if cfg.pattern_bank not in BANKS:
        errors.append(f"{plane} assigns invalid pattern_bank {cfg.pattern_bank!r}")
    if cfg.vcs_bank is not None and cfg.vcs_bank not in BANKS:
        errors.append(f"{plane} assigns invalid vcs_bank {cfg.vcs_bank!r}")

    if cfg.vertical_cell_scroll and plane not in VCS_CAPABLE_PLANES:
        errors.append(
            f"{plane} enables vertical cell scroll (VCS), which VDP2 hardware "
            "does not support on NBG2/NBG3"
        )
    if cfg.line_scroll and plane not in LINE_SCROLL_CAPABLE_PLANES:
        errors.append(
            f"{plane} enables line scroll, which VDP2 hardware "
            "does not support on NBG2/NBG3"
        )
    return errors


def _validate_plane_vcs(
    cfg: PlaneConfig,
    banks: dict[str, BankSchedule],
    pndr_in_bank: list[int],
) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    warnings: list[str] = []
    plane = cfg.plane
    vcs_token = VCS_TOKEN_BY_PLANE.get(plane)
    if vcs_token is None:
        return errors, warnings

    vcs_hits = _slot_indices_for_token(banks, vcs_token)
    if not cfg.vertical_cell_scroll:
        if vcs_hits:
            warnings.append(
                f"{vcs_token} slot is scheduled, "
                f"but {plane} has vertical_cell_scroll=False"
            )
        return errors, warnings

    expected_vcs = (
        vcs_hits.get(cfg.vcs_bank, [])
        if cfg.vcs_bank is not None
        else [idx for indices in vcs_hits.values() for idx in indices]
    )
    if not expected_vcs:
        where = f"bank {cfg.vcs_bank}" if cfg.vcs_bank else "any bank"
        errors.append(
            f"{plane} enables vertical cell scroll, but {where} has no {vcs_token} slot"
        )

    pndr_token = PNDR_TOKEN_BY_PLANE[plane]
    for bank_name, vcs_indices in vcs_hits.items():
        if cfg.vcs_bank is not None and bank_name != cfg.vcs_bank:
            errors.append(
                f"{plane} places {vcs_token} in bank {bank_name}, "
                f"but vcs_bank is {cfg.vcs_bank}"
            )
        if (
            bank_name == cfg.pnd_bank
            and pndr_in_bank
            and min(pndr_in_bank) <= min(vcs_indices)
        ):
            errors.append(
                f"{plane} places {pndr_token} at T{min(pndr_in_bank)} "
                f"before/at {vcs_token} at T{min(vcs_indices)} in bank {bank_name}"
            )
        for vcs_idx in vcs_indices:
            if vcs_idx >= EARLY_SLOT_LIMIT:
                warnings.append(
                    f"{plane} places {vcs_token} in late slot T{vcs_idx} "
                    f"(bank {bank_name}); VDP2 normally schedules VCS in T0..T3"
                )
    return errors, warnings


def _validate_plane_timing(
    cfg: PlaneConfig,
    pndr_in_bank: list[int],
    chpndr_in_bank: list[int],
) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    warnings: list[str] = []
    if not pndr_in_bank or not chpndr_in_bank:
        return errors, warnings

    plane = cfg.plane
    pndr_token = PNDR_TOKEN_BY_PLANE[plane]
    chpndr_token = CHPNDR_TOKEN_BY_PLANE[plane]
    earliest_pndr = min(pndr_in_bank)
    earliest_chpndr = min(chpndr_in_bank)

    if cfg.pnd_bank == cfg.pattern_bank:
        if earliest_chpndr < earliest_pndr:
            errors.append(
                f"{plane} schedules {chpndr_token} (T{earliest_chpndr}) before "
                f"{pndr_token} (T{earliest_pndr}) in the same bank {cfg.pnd_bank}"
            )
        elif earliest_chpndr - earliest_pndr < MIN_PNDR_TO_CHPNDR_GAP:
            warnings.append(
                f"{plane} has only {earliest_chpndr - earliest_pndr} slot(s) "
                f"between {pndr_token} (T{earliest_pndr}) and {chpndr_token} "
                f"(T{earliest_chpndr}) in bank {cfg.pnd_bank}; "
                "VDP2 pipeline typically separates them by >= 4 slots"
            )
    elif earliest_chpndr < earliest_pndr:
        warnings.append(
            f"{plane} schedules {chpndr_token} (bank {cfg.pattern_bank} "
            f"T{earliest_chpndr}) earlier in the 8-dot cycle than "
            f"{pndr_token} (bank {cfg.pnd_bank} T{earliest_pndr})"
        )
    elif earliest_chpndr - earliest_pndr < MIN_PNDR_TO_CHPNDR_GAP:
        warnings.append(
            f"{plane} has only {earliest_chpndr - earliest_pndr} slot(s) "
            f"between {pndr_token} (bank {cfg.pnd_bank} T{earliest_pndr}) and "
            f"{chpndr_token} (bank {cfg.pattern_bank} T{earliest_chpndr})"
        )

    if plane in ("NBG2", "NBG3") and earliest_pndr >= EARLY_SLOT_LIMIT:
        warnings.append(
            f"{plane} places {pndr_token} in late slot T{earliest_pndr} "
            f"(bank {cfg.pnd_bank}); NBG2/NBG3 PND reads are constrained in T4..T7"
        )
    return errors, warnings


def _validate_single_plane(
    cfg: PlaneConfig,
    banks: dict[str, BankSchedule],
) -> tuple[list[str], list[str]]:
    errors = _validate_plane_features(cfg)
    warnings: list[str] = []
    if cfg.plane not in PLANES or not cfg.enabled:
        return errors, warnings

    plane = cfg.plane
    pndr_token = PNDR_TOKEN_BY_PLANE[plane]
    chpndr_token = CHPNDR_TOKEN_BY_PLANE[plane]
    pndr_hits = _slot_indices_for_token(banks, pndr_token)
    chpndr_hits = _slot_indices_for_token(banks, chpndr_token)

    pndr_in_bank = pndr_hits.get(cfg.pnd_bank, [])
    chpndr_in_bank = chpndr_hits.get(cfg.pattern_bank, [])

    if not pndr_in_bank:
        errors.append(
            f"{plane} is enabled with PND in bank {cfg.pnd_bank}, "
            f"but {cfg.pnd_bank} has no {pndr_token} slot"
        )
    for other_bank in sorted(b for b in pndr_hits if b != cfg.pnd_bank):
        errors.append(
            f"{plane} places {pndr_token} in bank {other_bank}, "
            f"but pnd_bank is {cfg.pnd_bank}"
        )

    if not chpndr_in_bank:
        errors.append(
            f"{plane} is enabled with patterns in bank {cfg.pattern_bank}, "
            f"but {cfg.pattern_bank} has no {chpndr_token} slot"
        )
    for other_bank in sorted(b for b in chpndr_hits if b != cfg.pattern_bank):
        errors.append(
            f"{plane} places {chpndr_token} in bank {other_bank}, "
            f"but pattern_bank is {cfg.pattern_bank}"
        )

    vcs_errors, vcs_warnings = _validate_plane_vcs(cfg, banks, pndr_in_bank)
    errors.extend(vcs_errors)
    warnings.extend(vcs_warnings)

    timing_errors, timing_warnings = _validate_plane_timing(
        cfg, pndr_in_bank, chpndr_in_bank
    )
    errors.extend(timing_errors)
    warnings.extend(timing_warnings)
    return errors, warnings


def _validate_nbg2_nbg3_coexistence(
    planes_by_name: dict[str, PlaneConfig],
    banks: dict[str, BankSchedule],
) -> tuple[list[str], list[str]]:
    """Enforce VDP2 priority/slot coexistence constraints on NBG2 and NBG3.

    In 320x224 normal mode:
    - Within a shared bank, if an enabled NBG2/NBG3 plane places CHPNDR before
      PNDR, same-bank ordering flags an error.
    - If NBG2 or NBG3 shares a PND bank with NBG0/NBG1 and places its PNDR
      before an earlier-priority plane's PNDR in the same bank, emit a warning.
    - If NBG2/NBG3 places PNDR in late slots T4..T7 while placing CHPNDR in
      early slots T0..T3 across banks, emit an error because NBG2/NBG3 lack
      NBG0/NBG1 late-cycle buffering.
    """
    errors: list[str] = []
    warnings: list[str] = []

    for plane in ("NBG2", "NBG3"):
        cfg = planes_by_name.get(plane)
        if cfg is None or not cfg.enabled:
            continue
        if cfg.pnd_bank not in BANKS or cfg.pattern_bank not in BANKS:
            continue

        pndr_token = PNDR_TOKEN_BY_PLANE[plane]
        chpndr_token = CHPNDR_TOKEN_BY_PLANE[plane]
        pndr_indices = _slot_indices_for_token(banks, pndr_token).get(cfg.pnd_bank, [])
        chpndr_indices = _slot_indices_for_token(banks, chpndr_token).get(
            cfg.pattern_bank, []
        )
        if not pndr_indices or not chpndr_indices:
            continue

        earliest_pndr = min(pndr_indices)
        earliest_chpndr = min(chpndr_indices)
        if (
            earliest_pndr >= EARLY_SLOT_LIMIT
            and earliest_chpndr < EARLY_SLOT_LIMIT
            and cfg.pnd_bank != cfg.pattern_bank
        ):
            errors.append(
                f"{plane} places {pndr_token} in late slot T{earliest_pndr} "
                f"(bank {cfg.pnd_bank}) with {chpndr_token} in early slot "
                f"T{earliest_chpndr} (bank {cfg.pattern_bank}), violating "
                "NBG2/NBG3 cycle timing"
            )

        pnd_schedule = banks.get(cfg.pnd_bank)
        if pnd_schedule is None:
            continue
        for higher_plane in ("NBG0", "NBG1"):
            higher_cfg = planes_by_name.get(higher_plane)
            if (
                higher_cfg is None
                or not higher_cfg.enabled
                or higher_cfg.pnd_bank != cfg.pnd_bank
            ):
                continue
            higher_pndr = PNDR_TOKEN_BY_PLANE[higher_plane]
            higher_indices = [
                idx for idx, tok in enumerate(pnd_schedule.slots) if tok == higher_pndr
            ]
            if higher_indices and earliest_pndr < min(higher_indices):
                warnings.append(
                    f"{plane} schedules {pndr_token} (T{earliest_pndr}) ahead of "
                    f"higher-priority {higher_plane} ({higher_pndr} "
                    f"T{min(higher_indices)}) in bank {cfg.pnd_bank}"
                )

    return errors, warnings


def _validate_cpu_access(
    layout: Vdp2Layout,
    free_slots: dict[str, int],
) -> list[str]:
    if not layout.require_cpu_slot:
        return []

    errors: list[str] = []
    target_banks = layout.writable_banks if layout.writable_banks is not None else BANKS
    for bank_name in target_banks:
        if bank_name not in BANKS:
            errors.append(f"writable_banks references unknown bank {bank_name!r}")
            continue
        if free_slots.get(bank_name, 0) < 1:
            errors.append(
                f"bank {bank_name} has 0 NO_ACCESS/CPU slots, "
                "blocking runtime CPU VRAM writes during display"
            )
    return errors


def validate_vdp2_layout(layout: Vdp2Layout) -> ValidationResult:
    """Validate a VDP2 320x224 normal scroll layout against hardware cycle rules.

    Rules enforced (errors set ``valid=False``):
    1. All four partitioned banks (``A0``, ``A1``, ``B0``, ``B1``) must exist and
       contain exactly 8 slots (``T0..T7``) using known ``CycleSlot`` tokens.
       ``VCS_NBG2`` and ``VCS_NBG3`` are rejected explicitly as unsupported.
    2. Each enabled plane (``NBG0..NBG3``) must have at least one ``PNDR_<plane>``
       in its assigned ``pnd_bank`` and one ``CHPNDR_<plane>`` in its assigned
       ``pattern_bank`` (4 bpp, 1-word PND in 320px normal mode), without bank
       mismatches or simultaneous cross-bank slot collisions at the same ``Ti``.
    3. ``NBG2`` and ``NBG3`` restrictions:
       - Vertical cell scroll (``VCS``) and line scroll are unsupported on
         ``NBG2`` and ``NBG3``.
       - Within any bank, ``CHPNDR_<plane>`` must not appear before ``PNDR_<plane>``.
       - ``NBG2``/``NBG3`` cannot place ``PNDR`` in late slots ``T4..T7`` while
         placing ``CHPNDR`` in early slots ``T0..T3`` across banks.
    4. When ``require_cpu_slot`` is ``True``, every writable bank (or all four
       banks if ``writable_banks`` is ``None``) must retain at least one
       ``NO_ACCESS`` or ``CPU`` slot.

    Returns:
        ``ValidationResult`` with ``valid``, ``errors``, ``warnings``, and
        ``free_slots_by_bank`` (counting ``NO_ACCESS`` + ``CPU`` slots per bank).
    """
    errors: list[str] = []
    warnings: list[str] = []

    errors.extend(_validate_target_mode(layout))
    bank_errors, free_slots = _validate_banks(layout.banks)
    errors.extend(bank_errors)
    errors.extend(_validate_slot_collisions(layout.banks))

    planes_by_name: dict[str, PlaneConfig] = {}
    for cfg in layout.planes:
        if cfg.plane in planes_by_name:
            errors.append(f"duplicate PlaneConfig for {cfg.plane}")
            continue
        planes_by_name[cfg.plane] = cfg
        plane_errors, plane_warnings = _validate_single_plane(cfg, layout.banks)
        errors.extend(plane_errors)
        warnings.extend(plane_warnings)

    co_errors, co_warnings = _validate_nbg2_nbg3_coexistence(
        planes_by_name, layout.banks
    )
    errors.extend(co_errors)
    warnings.extend(co_warnings)

    # Warn if a valid non-free token exists for a plane not enabled in layout.planes.
    enabled_planes = {plane for plane, cfg in planes_by_name.items() if cfg.enabled}
    for bank_name in BANKS:
        schedule = layout.banks.get(bank_name)
        if schedule is None:
            continue
        for idx, token in enumerate(schedule.slots):
            owner = TOKEN_OWNER_PLANE.get(token)
            if owner is not None and owner not in enabled_planes:
                warnings.append(
                    f"bank {bank_name} T{idx} schedules {token}, "
                    f"but {owner} is not enabled"
                )

    errors.extend(_validate_cpu_access(layout, free_slots))

    return ValidationResult(
        valid=not errors,
        errors=tuple(errors),
        warnings=tuple(warnings),
        free_slots_by_bank=free_slots,
    )


def sys001_layout() -> Vdp2Layout:
    """Return the VDP2 layout matching saturn/diagnostic/subsystems.c (SYS-001).

    NBG0 4 bpp 1-word PND and character patterns reside in Bank A0 with
    ``T0=PNDR_NBG0``, ``T4=CHPNDR_NBG0``, and ``NO_ACCESS`` in all other slots.
    """
    return Vdp2Layout(
        name="sys001",
        banks={
            "A0": BankSchedule(
                slots=(
                    CycleSlot.PNDR_NBG0.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CHPNDR_NBG0.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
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
                enabled=True,
            ),
        ),
        require_cpu_slot=True,
    )


def md_three_plane_layout() -> Vdp2Layout:
    """Return the proposed Mega Drive 3-plane Saturn VDP2 layout.

    Mapping:
    - ``NBG0`` (Mega Drive Plane A): PND in Bank A0 (T0), patterns in Bank B0 (T4).
    - ``NBG1`` (Mega Drive Plane B + HBlank line scroll): PND in Bank A1 (T0),
      patterns in Bank B1 (T4). Note: line scroll tables are fetched in HBlank
      and do not consume active-display T0..T7 cycle slots.
    - ``NBG2`` (Mega Drive Window / HUD): PND in Bank A0 (T1), patterns in
      Bank B0 (T5).
    All four banks preserve free ``NO_ACCESS``/``CPU`` slots for runtime updates.
    """
    return Vdp2Layout(
        name="md_three_plane",
        banks={
            "A0": BankSchedule(
                slots=(
                    CycleSlot.PNDR_NBG0.value,
                    CycleSlot.PNDR_NBG2.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CPU.value,
                )
            ),
            "A1": BankSchedule(
                slots=(
                    CycleSlot.PNDR_NBG1.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CPU.value,
                )
            ),
            "B0": BankSchedule(
                slots=(
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CHPNDR_NBG0.value,
                    CycleSlot.CHPNDR_NBG2.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CPU.value,
                )
            ),
            "B1": BankSchedule(
                slots=(
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CHPNDR_NBG1.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CPU.value,
                )
            ),
        },
        planes=(
            PlaneConfig(
                plane="NBG0",
                pnd_bank="A0",
                pattern_bank="B0",
                enabled=True,
                line_scroll=False,
            ),
            PlaneConfig(
                plane="NBG1",
                pnd_bank="A1",
                pattern_bank="B1",
                enabled=True,
                line_scroll=True,
            ),
            PlaneConfig(
                plane="NBG2",
                pnd_bank="A0",
                pattern_bank="B0",
                enabled=True,
                line_scroll=False,
            ),
        ),
        require_cpu_slot=True,
    )


def md_four_plane_2word_layout() -> Vdp2Layout:
    """Return the 4-plane 2-word-PND Mega Drive Saturn VDP2 layout.

    Uses 2-word PND (``pnd_size = 2``) so each cell carries full 2,048-tile
    addressing plus H/V flip and 4-bit palette index:
    - ``NBG0`` (Plane A low-prio): PND ``A0`` (T0..T1), patterns ``B0`` (T4).
    - ``NBG1`` (Plane B): PND ``A1`` (T0..T1), patterns ``B1`` (T4).
    - ``NBG2`` (Plane A high-prio): PND ``A0`` (T2..T3), patterns ``B0`` (T6).
    - ``NBG3`` (Window / HUD): PND ``A1`` (T2..T3), patterns ``B1`` (T6).
    Every bank retains at least 4 ``NO_ACCESS``/``CPU`` slots.
    """
    return Vdp2Layout(
        name="md_four_plane_2word",
        banks={
            "A0": BankSchedule(
                slots=(
                    CycleSlot.PNDR_NBG0.value,
                    CycleSlot.PNDR_NBG0.value,
                    CycleSlot.PNDR_NBG2.value,
                    CycleSlot.PNDR_NBG2.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CPU.value,
                )
            ),
            "A1": BankSchedule(
                slots=(
                    CycleSlot.PNDR_NBG1.value,
                    CycleSlot.PNDR_NBG1.value,
                    CycleSlot.PNDR_NBG3.value,
                    CycleSlot.PNDR_NBG3.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CPU.value,
                )
            ),
            "B0": BankSchedule(
                slots=(
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CHPNDR_NBG0.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CHPNDR_NBG2.value,
                    CycleSlot.CPU.value,
                )
            ),
            "B1": BankSchedule(
                slots=(
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CHPNDR_NBG1.value,
                    CycleSlot.NO_ACCESS.value,
                    CycleSlot.CHPNDR_NBG3.value,
                    CycleSlot.CPU.value,
                )
            ),
        },
        planes=(
            PlaneConfig(
                plane="NBG0",
                pnd_bank="A0",
                pattern_bank="B0",
                enabled=True,
                line_scroll=True,
            ),
            PlaneConfig(
                plane="NBG1",
                pnd_bank="A1",
                pattern_bank="B1",
                enabled=True,
                line_scroll=True,
            ),
            PlaneConfig(
                plane="NBG2",
                pnd_bank="A0",
                pattern_bank="B0",
                enabled=True,
                line_scroll=False,
            ),
            PlaneConfig(
                plane="NBG3",
                pnd_bank="A1",
                pattern_bank="B1",
                enabled=True,
                line_scroll=False,
            ),
        ),
        require_cpu_slot=True,
    )


# ---------------------------------------------------------------------------
# Saturn hardware capacities and modelled memory-budget calculator
# ---------------------------------------------------------------------------

HIGH_WRAM_BYTES = 1_048_576  # 1 MiB
LOW_WRAM_BYTES = 1_048_576  # 1 MiB
VDP1_VRAM_BYTES = 524_288  # 512 KiB
VDP2_VRAM_BYTES = 524_288  # 512 KiB
VDP2_CRAM_BYTES = 4_096  # 4 KiB
SCSP_RAM_BYTES = 524_288  # 512 KiB
CART_1MIB_BYTES = 1_048_576  # 1 MiB external RAM cart
CART_4MIB_BYTES = 4_194_304  # 4 MiB external RAM cart

# Measured static High WRAM span from EXP-0006 (saturn-subsystems ELF).
EXP0006_YAUL_HIGH_WRAM_SPAN = 84_064

# Modelled runtime, staging, and hardware buffer allowances.
RUNTIME_WORK_BYTES = 155_648  # 64 KiB SH-2 stack/heap + 64 KiB 68K + 8 KiB Z80 + state
AV_STAGING_BYTES = 131_072  # 128 KiB VDP1/VDP2/SCSP DMA staging buffer
DIRECT_WRAM_BASELINE_BYTES = (
    EXP0006_YAUL_HIGH_WRAM_SPAN + RUNTIME_WORK_BYTES + AV_STAGING_BYTES
)  # 370,784 B
CD_STREAM_RESIDENT_BANK_BYTES = 262_144  # 256 KiB common resident MD code/HUD bank
CD_STREAM_STAGE_CACHE_CAP_BYTES = 524_288  # Up to 512 KiB double-buffered stage stream

VDP1_CMDT_AND_HUD_BYTES = 16_384  # 8 KiB CMDT + 4 KiB CLUTs + 4 KiB HUD
VDP2_PND_AND_SCROLL_BYTES = 83_968  # 3-plane PND pages + HBlank line scroll + dbgio
VDP2_CRAM_ACTIVE_BYTES = 1_024  # 512 RGB1555 colors (MD CRAM + HUD/fade palettes)
SCSP_DRIVER_BYTES = 65_536  # 64 KiB Saturn sound driver and mixer tables

MEMORY_STRATEGIES: tuple[str, ...] = (
    "stock_direct_resident",
    "stock_cd_bank_stream",
    "ram_cart_1mib",
    "ram_cart_4mib",
)


@dataclass(frozen=True)
class GameSpec:
    """Trilogy entry cartridge size and active audio/video footprint estimates."""

    title_id: str
    name: str
    rom_bytes: int
    vdp1_sprite_bytes: int
    vdp2_tileset_bytes: int
    scsp_sample_bytes: int


TRILOGY_GAMES: tuple[GameSpec, ...] = (
    GameSpec(
        title_id="SoR1",
        name="Streets of Rage",
        rom_bytes=524_288,
        vdp1_sprite_bytes=131_072,
        vdp2_tileset_bytes=98_304,
        scsp_sample_bytes=131_072,
    ),
    GameSpec(
        title_id="SoR2",
        name="Streets of Rage 2",
        rom_bytes=2_097_152,
        vdp1_sprite_bytes=196_608,
        vdp2_tileset_bytes=131_072,
        scsp_sample_bytes=262_144,
    ),
    GameSpec(
        title_id="SoR3",
        name="Streets of Rage 3",
        rom_bytes=3_145_728,
        vdp1_sprite_bytes=262_144,
        vdp2_tileset_bytes=131_072,
        scsp_sample_bytes=327_680,
    ),
)
GAMES_BY_ID: dict[str, GameSpec] = {game.title_id: game for game in TRILOGY_GAMES}


@dataclass(frozen=True)
class RegionBudget:
    """Exact modelled utilization and headroom for one Saturn memory region."""

    region: str
    used_bytes: int
    capacity_bytes: int
    headroom_bytes: int
    fits: bool


@dataclass(frozen=True)
class MemoryBudgetScenario:
    """Modelled Saturn memory budget for one trilogy title and memory strategy."""

    game: str
    title_name: str
    strategy: str
    rom_bytes: int
    evidence_tier: str
    regions: dict[str, RegionBudget]
    wram_total_used_bytes: int
    wram_total_capacity_bytes: int
    wram_total_headroom_bytes: int
    wram_fits: bool
    overall_fits: bool
    notes: tuple[str, ...]


def _make_region(region: str, used_bytes: int, capacity_bytes: int) -> RegionBudget:
    return RegionBudget(
        region=region,
        used_bytes=used_bytes,
        capacity_bytes=capacity_bytes,
        headroom_bytes=capacity_bytes - used_bytes,
        fits=used_bytes <= capacity_bytes,
    )


def _allocate_cpu_memory(
    rom_bytes: int, strategy: str
) -> tuple[int, int, int, int, tuple[str, ...]]:
    """Return (high_wram, low_wram, cart_used, cart_capacity, notes) for a strategy."""
    if strategy == "stock_direct_resident":
        cart_cap = 0
        cart_used = 0
        low_wram = min(rom_bytes, LOW_WRAM_BYTES)
        rom_spill = max(0, rom_bytes - low_wram)
        high_wram = DIRECT_WRAM_BASELINE_BYTES + rom_spill
        notes = (
            "Entire ROM plus EXP-0006 runtime and staging placed directly in WRAM.",
        )
        return high_wram, low_wram, cart_used, cart_cap, notes

    if strategy == "stock_cd_bank_stream":
        cart_cap = 0
        cart_used = 0
        resident_rom = min(rom_bytes, CD_STREAM_RESIDENT_BANK_BYTES)
        streamed_remainder = max(0, rom_bytes - resident_rom)
        stage_buffer = min(streamed_remainder, CD_STREAM_STAGE_CACHE_CAP_BYTES)
        high_wram = EXP0006_YAUL_HIGH_WRAM_SPAN + RUNTIME_WORK_BYTES + resident_rom
        low_wram = AV_STAGING_BYTES + stage_buffer
        notes = (
            f"Resident core/common bank ({resident_rom:,} B) in High WRAM; "
            f"CD stage stream buffer ({stage_buffer:,} B) + staging in Low WRAM.",
        )
        return high_wram, low_wram, cart_used, cart_cap, notes

    if strategy in ("ram_cart_1mib", "ram_cart_4mib"):
        cart_cap = CART_1MIB_BYTES if strategy == "ram_cart_1mib" else CART_4MIB_BYTES
        cart_used = min(rom_bytes, cart_cap)
        after_cart = max(0, rom_bytes - cart_used)
        low_wram = min(after_cart, LOW_WRAM_BYTES)
        after_low = max(0, after_cart - low_wram)
        high_wram = DIRECT_WRAM_BASELINE_BYTES + after_low
        notes = (
            f"ROM mapped to external RAM cart first ({cart_used:,} / {cart_cap:,} B), "
            f"spilling {after_cart:,} B to WRAM.",
        )
        return high_wram, low_wram, cart_used, cart_cap, notes

    raise ValueError(f"unknown memory strategy: {strategy!r}")


def calculate_memory_budget(
    game: GameSpec | str, strategy: str
) -> MemoryBudgetScenario:
    """Compute a deterministic modelled Saturn memory budget for a game and strategy.

    Parameters:
        game: ``GameSpec`` or title id (``"SoR1"``, ``"SoR2"``, ``"SoR3"``).
        strategy: One of ``MEMORY_STRATEGIES``.

    Returns:
        ``MemoryBudgetScenario`` tagged with ``evidence_tier="Modelled"``.
    """
    spec = GAMES_BY_ID[game] if isinstance(game, str) else game
    high_wram, low_wram, cart_used, cart_cap, notes = _allocate_cpu_memory(
        spec.rom_bytes, strategy
    )

    regions: dict[str, RegionBudget] = {
        "high_wram": _make_region("high_wram", high_wram, HIGH_WRAM_BYTES),
        "low_wram": _make_region("low_wram", low_wram, LOW_WRAM_BYTES),
        "ext_ram_cart": _make_region("ext_ram_cart", cart_used, cart_cap),
        "vdp1_vram": _make_region(
            "vdp1_vram",
            VDP1_CMDT_AND_HUD_BYTES + spec.vdp1_sprite_bytes,
            VDP1_VRAM_BYTES,
        ),
        "vdp2_vram": _make_region(
            "vdp2_vram",
            VDP2_PND_AND_SCROLL_BYTES + spec.vdp2_tileset_bytes,
            VDP2_VRAM_BYTES,
        ),
        "vdp2_cram": _make_region("vdp2_cram", VDP2_CRAM_ACTIVE_BYTES, VDP2_CRAM_BYTES),
        "scsp_ram": _make_region(
            "scsp_ram",
            SCSP_DRIVER_BYTES + spec.scsp_sample_bytes,
            SCSP_RAM_BYTES,
        ),
    }

    wram_total_used = high_wram + low_wram
    wram_total_capacity = HIGH_WRAM_BYTES + LOW_WRAM_BYTES
    wram_total_headroom = wram_total_capacity - wram_total_used
    wram_fits = regions["high_wram"].fits and regions["low_wram"].fits
    overall_fits = all(region.fits for region in regions.values())

    return MemoryBudgetScenario(
        game=spec.title_id,
        title_name=spec.name,
        strategy=strategy,
        rom_bytes=spec.rom_bytes,
        evidence_tier=EVIDENCE_TIER_MODELLED,
        regions=regions,
        wram_total_used_bytes=wram_total_used,
        wram_total_capacity_bytes=wram_total_capacity,
        wram_total_headroom_bytes=wram_total_headroom,
        wram_fits=wram_fits,
        overall_fits=overall_fits,
        notes=notes,
    )


def calculate_trilogy_budgets() -> tuple[MemoryBudgetScenario, ...]:
    """Calculate modelled budgets across SoR1, SoR2, SoR3 and all four strategies."""
    return tuple(
        calculate_memory_budget(game, strategy)
        for game in TRILOGY_GAMES
        for strategy in MEMORY_STRATEGIES
    )


# ---------------------------------------------------------------------------
# CLI reporting
# ---------------------------------------------------------------------------


def build_report_payload() -> dict[str, object]:
    """Build the full JSON-serializable validation and memory-budget payload."""
    presets = (sys001_layout(), md_three_plane_layout(), md_four_plane_2word_layout())
    layouts_payload: dict[str, object] = {}
    for layout in presets:
        result = validate_vdp2_layout(layout)
        layouts_payload[layout.name] = {
            "resolution": layout.resolution,
            "interlaced": layout.interlaced,
            "require_cpu_slot": layout.require_cpu_slot,
            "banks": {
                bank_name: list(layout.banks[bank_name].slots) for bank_name in BANKS
            },
            "planes": [asdict(plane) for plane in layout.planes],
            "validation": asdict(result),
        }

    budgets = calculate_trilogy_budgets()
    return {
        "evidence_tier": EVIDENCE_TIER_MODELLED,
        "exp0006_yaul_high_wram_span_bytes": EXP0006_YAUL_HIGH_WRAM_SPAN,
        "vdp2_layouts": layouts_payload,
        "memory_budgets": [asdict(scenario) for scenario in budgets],
    }


def _format_vdp2_section(layout: Vdp2Layout, result: ValidationResult) -> list[str]:
    status = "VALID" if result.valid else "INVALID"
    lines = [
        f"Layout: {layout.name} ({layout.resolution}, non-interlaced) -> {status}",
        "  Free slots (NO_ACCESS/CPU): "
        + ", ".join(f"{bank}={result.free_slots_by_bank[bank]}" for bank in BANKS),
    ]
    for bank in BANKS:
        slots = " ".join(layout.banks[bank].slots)
        lines.append(f"  Bank {bank}: {slots}")
    if result.errors:
        lines.extend(f"  ERROR: {error}" for error in result.errors)
    if result.warnings:
        lines.extend(f"  WARNING: {warning}" for warning in result.warnings)
    return lines


def format_text_report() -> str:
    """Render a concise human-readable report for VDP2 presets and budgets."""
    lines: list[str] = [
        "=== VDP2 VRAM Cycle-Pattern Validation (320x224 non-interlaced, 4bpp) ==="
    ]
    for layout in (
        sys001_layout(),
        md_three_plane_layout(),
        md_four_plane_2word_layout(),
    ):
        lines.extend(_format_vdp2_section(layout, validate_vdp2_layout(layout)))

    lines.append("")
    lines.append(
        f"=== Saturn Memory-Budget Model (Evidence tier: {EVIDENCE_TIER_MODELLED}) ==="
    )
    lines.append(
        "Baseline EXP-0006 High WRAM span: "
        f"{EXP0006_YAUL_HIGH_WRAM_SPAN:,} B | "
        f"WRAM: {HIGH_WRAM_BYTES + LOW_WRAM_BYTES:,} B | "
        f"VDP1: {VDP1_VRAM_BYTES:,} B | "
        f"VDP2: {VDP2_VRAM_BYTES:,} B | "
        f"CRAM: {VDP2_CRAM_BYTES:,} B | "
        f"SCSP: {SCSP_RAM_BYTES:,} B"
    )
    for scenario in calculate_trilogy_budgets():
        verdict = "FITS" if scenario.overall_fits else "OVERFLOW"
        cart = scenario.regions["ext_ram_cart"]
        lines.append(
            f"{scenario.game} [{scenario.strategy}] ({scenario.evidence_tier}): "
            f"{verdict} | ROM={scenario.rom_bytes:,} B | "
            f"WRAM={scenario.wram_total_used_bytes:,}/"
            f"{scenario.wram_total_capacity_bytes:,} B "
            f"(headroom {scenario.wram_total_headroom_bytes:+,} B) | "
            f"Cart={cart.used_bytes:,}/{cart.capacity_bytes:,} B "
            f"(headroom {cart.headroom_bytes:+,} B)"
        )
        region_parts = [
            f"{name}={reg.used_bytes:,}/{reg.capacity_bytes:,} "
            f"({reg.headroom_bytes:+,})"
            for name, reg in scenario.regions.items()
        ]
        lines.append("  Regions: " + " | ".join(region_parts))
    return "\n".join(lines)


def build_parser() -> argparse.ArgumentParser:
    """Create the CLI argument parser."""
    parser = argparse.ArgumentParser(
        description=(
            "Validate VDP2 320x224 cycle patterns and calculate modelled "
            "Sega Saturn memory budgets for the Streets of Rage trilogy."
        )
    )
    parser.add_argument(
        "--json",
        action="store_true",
        dest="as_json",
        help="emit machine-readable JSON",
    )
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    """CLI entry point."""
    args = build_parser().parse_args(argv)
    if args.as_json:
        print(json.dumps(build_report_payload(), indent=2))
    else:
        print(format_text_report())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
