"""Bulk translations for fixed-cycle, side-effect-free 68000 loop paths."""

from __future__ import annotations

from collections.abc import Sequence
from enum import IntEnum


class Timing(IntEnum):
    """The m68k_timing_t mode translated code is generated for (EXP-0035)."""

    EXACT = 0
    BULK = 1
    TRANSFER = 2

    @property
    def relaxed(self) -> bool:
        """Bulk and transfer charge the refresh delay in bulk: no deadline."""
        return self is not Timing.EXACT


def timing_table(name: str, costs: Sequence[int]) -> list[str]:
    """Exact refresh delays and final deadline for each possible entry phase.

    A due fetch delays that instruction by two cycles and sets the next
    deadline 128 cycles from its original start (the Mega Drive bus model).
    The deadline is relative to group entry, even if overdue at group exit.
    """
    rows = []
    for phase in range(129):
        deadline = phase
        elapsed = 0
        for cost in costs:
            if elapsed >= deadline:
                deadline = elapsed + 128
                elapsed += 2
            elapsed += cost
        rows.append(f"{{{elapsed}u, {deadline}u}}")
    return [
        f"static const uint16_t {name}[129][2] = {{",
        *["    " + ", ".join(rows[i : i + 8]) + "," for i in range(0, 129, 8)],
        "};",
    ]


def checksum_loop(ops: Sequence[int]) -> tuple[int, int, int] | None:
    """ADD.W (An)+,Ds / CMP.L An,Dend / BCC.S back to the ADD."""
    if len(ops) != 3:
        return None
    add, cmp, branch = ops
    addr, accum, limit = add & 7, (add >> 9) & 7, (cmp >> 9) & 7
    if (add & 0xF1F8, cmp & 0xF1FF, branch) != (0xD058, 0xB088 | addr, 0x64FA):
        return None
    return (addr, accum, limit) if accum != limit else None


CHECKSUM_COSTS = (8, 6, 10) * 16  # one group: sixteen ADD.W, CMP.L, BCC.S


def emit_checksum_loop(
    regs: tuple[int, int, int], *, timing: Timing = Timing.EXACT
) -> list[str]:
    """Add sixteen ROM words, leaving short runs and the final branch to AOT.

    In a relaxed timing (EXP-0035) a group costs its plain cycle sum: there
    is no refresh deadline to track.
    """
    addr, accum, limit = regs
    if timing.relaxed:
        guard = ["    {"]
        phase = []
        charge = [f"            cyc += {sum(CHECKSUM_COSTS)}u;"]
        relimit = []
    else:
        guard = ["    if (cpu->refresh_period == 128u) {"]
        phase = [
            "            uint32_t phase = rdl > cyc ? rdl - cyc : 0u;",
            "            if (phase > 128u) break;",
        ]
        charge = [
            "            rdl = cyc + k_checksum_time[phase][1];",
            "            cyc += k_checksum_time[phase][0];",
        ]
        relimit = ["            lim = rdl < budget ? rdl : budget;"]
    return [
        "#ifndef MDRT_TRACE_HOOK",
        *guard,
        f"        uint32_t addr = cpu->a[{addr}];",
        f"        uint32_t sum = (uint16_t)cpu->d[{accum}];",
        "        uint32_t before_last = sum;",
        "        uint32_t groups = 0u;",
        "        while (cyc < budget && budget - cyc >= 400u &&",
        "               addr < cpu->bus.fast_rom_size && (addr & 1u) == 0u &&",
        "               cpu->bus.fast_rom_size - addr >= 32u &&",
        f"               cpu->d[{limit}] >= addr + 32u) {{",
        *phase,
        "            const uint8_t *p = cpu->bus.fast_rom + addr;",
        "            for (unsigned i = 0; i < 15u; i++) sum += aot_be_r16(p + 2u * i);",
        "            before_last = (uint16_t)sum;",
        "            sum = (uint16_t)(sum + aot_be_r16(p + 30u));",
        *charge,
        "            addr += 32u;",
        "            groups++;",
        "        }",
        "        if (groups != 0u) {",
        "            /* CMP keeps X from the final ADD. */",
        "            cpu->sr = (uint16_t)((cpu->sr & ~AOT_SR_X) |",
        "                                 (sum < before_last ? AOT_SR_X : 0u));",
        f"            cpu->a[{addr}] = addr;",
        f"            AOT_DW({accum}) = (uint16_t)sum;",
        f"            aot_cmp_l(cpu, cpu->d[{limit}], addr);",
        "            insns += groups * 48u;",
        *relimit,
        "        }",
        "    }",
        "#endif",
    ]


def ym_poll_loop(ops: Sequence[int], rom: object) -> tuple[int, int] | None:
    """BTST.B #7,(An) / BNE.S -6 polling the YM2612 busy flag."""
    if len(ops) != 2:
        return None
    btst, branch = ops
    if (btst & 0xFFF8) != 0x0810 or branch != 0x66FA:
        return None
    return (btst & 7, 0)


def emit_ym_poll_loop(an: int, *, timing: Timing = Timing.EXACT) -> list[str]:
    """Skip busy YM2612 poll iterations until ym_busy_mclk or slice end.

    In a relaxed timing (EXP-0035) each BTST samples at the settled time of
    its start plus the Z80 bus wait, and a skipped BTST leaves Z clear.
    """
    if timing.relaxed:
        return [
            "#ifndef MDRT_TRACE_HOOK",
            "    if (cpu->bus.fast_md != NULL &&",
            "        cpu->irq_on_run_only && "
            f"(cpu->a[{an}] & 0xFFFFFFu) == 0xA04000u) {{",
            "        const md_system_t *md = cpu->bus.fast_md;",
            "        const uint32_t wait = "
            "(md->z80_busreq && !md->z80_reset) ? 1u : 0u;",
            "        uint32_t spun = 0u;",
            "        while (cyc < budget && budget - cyc >= 30u) {",
            "            uint32_t sample = aot_bulk_time(cpu, cyc) + wait;",
            "            int32_t mclk = "
            "(int32_t)(sample - (uint32_t)md->cycle_base) * 7 + md->mclk_base;",
            "            if (mclk >= md->ym_busy_mclk) break;",
            "            cyc += 22u + wait;",
            "            spun += 2u;",
            "        }",
            "        if (spun != 0u) {",
            "            insns += spun;",
            "            cpu->sr &= (uint16_t)~AOT_SR_Z;",
            "        }",
            "    }",
            "#endif",
        ]
    return [
        "#ifndef MDRT_TRACE_HOOK",
        "    if (cpu->bus.fast_md != NULL && cpu->refresh_period == 128u &&",
        f"        cpu->irq_on_run_only && (cpu->a[{an}] & 0xFFFFFFu) == 0xA04000u) {{",
        "        const md_system_t *md = cpu->bus.fast_md;",
        "        const uint32_t wait = (md->z80_busreq && !md->z80_reset) ? 1u : 0u;",
        "        uint32_t spun = 0u;",
        "        while (cyc < budget && budget - cyc >= 30u) {",
        "            uint32_t r_cyc = cyc + (cyc >= rdl ? 2u : 0u);",
        "            uint32_t sample = r_cyc + wait;",
        (
            "            int32_t mclk = "
            "(int32_t)(uint32_t)(cpu->cycles + sample - md->cycle_base) * 7"
            " + md->mclk_base;"
        ),
        "            if (mclk >= md->ym_busy_mclk) break;",
        "            if (cyc >= rdl) { rdl = cyc + 128u; cyc += 2u; }",
        "            cyc += 12u + wait;",
        "            AOT_REFRESH();",
        "            cyc += 10u;",
        "            spun += 2u;",
        "        }",
        "        if (spun != 0u) {",
        "            insns += spun;",
        "            lim = rdl < budget ? rdl : budget;",
        "        }",
        "    }",
        "#endif",
    ]
