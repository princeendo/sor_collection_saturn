"""Bulk translations for fixed-cycle, side-effect-free 68000 loop paths."""

from __future__ import annotations

from collections.abc import Sequence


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


def emit_checksum_loop(regs: tuple[int, int, int]) -> list[str]:
    """Add sixteen ROM words, leaving short runs and the final branch to AOT."""
    addr, accum, limit = regs
    return [
        "#ifndef MDRT_TRACE_HOOK",
        "    if (cpu->refresh_period == 128u) {",
        f"        uint32_t addr = cpu->a[{addr}];",
        f"        uint32_t sum = (uint16_t)cpu->d[{accum}];",
        "        uint32_t before_last = sum;",
        "        uint32_t groups = 0u;",
        "        while (cyc < budget && budget - cyc >= 400u &&",
        "               addr < cpu->bus.fast_rom_size && (addr & 1u) == 0u &&",
        "               cpu->bus.fast_rom_size - addr >= 32u &&",
        f"               cpu->d[{limit}] >= addr + 32u) {{",
        "            uint32_t phase = rdl > cyc ? rdl - cyc : 0u;",
        "            if (phase > 128u) break;",
        "            const uint8_t *p = cpu->bus.fast_rom + addr;",
        "            for (unsigned i = 0; i < 15u; i++) sum += aot_be_r16(p + 2u * i);",
        "            before_last = (uint16_t)sum;",
        "            sum = (uint16_t)(sum + aot_be_r16(p + 30u));",
        "            rdl = cyc + k_checksum_time[phase][1];",
        "            cyc += k_checksum_time[phase][0];",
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
        "            lim = rdl < budget ? rdl : budget;",
        "        }",
        "    }",
        "#endif",
    ]
