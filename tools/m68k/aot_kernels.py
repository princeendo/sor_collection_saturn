"""Guarded native translations of hot decoder paths in the World cartridge.

Match the complete instruction span before substituting a path. Special cases
only handle ordinary mapped memory and complete paths inside a CPU slice.
Any other entry, operand, cartridge revision or refresh mode uses normal AOT.
"""

from __future__ import annotations

import hashlib
import re
from pathlib import Path

# Instruction spans, verified code signatures, and their optimized entry points.
_ROUTINES = (
    (
        0x81DC,
        0x8254,
        "ac846f4fc09604c78f20d0ef08bfd63cb8b234e1c94eac7a2f9a56e6e8f0a797",
        {0x81DC: "symbol", 0x8214: "pixels"},
    ),
    (
        0x85AE,
        0x862E,
        "abe8879227788ceb42668be5cc549134698a27bf80374c79171f1d3e2752aff0",
        {0x85AE: "token", 0x8622: "backref"},
    ),
    (
        0x7FE4,
        0x7FEC,
        "6a0c9b2e5e6609dcce67d826a0b5dd3b0a9c998735aec789f593522e9cff320f",
        {0x7FE4: "dma_wait"},
    ),
    (
        0x10658,
        0x1065E,
        "fab5a9521e4b836c7a0e075a4faf4a91af6df7f59e03c7640678199e7fa58fb0",
        {0x10658: "zram_copy"},
    ),
)
_ROOT = Path(__file__).with_name("kernels")
_TIMING = re.compile(r"T\(([\d, ]+)\);")
_EXIT = re.compile(r"NEXT\((0x[\da-f]+)\);")


class Kernels:
    def __init__(self, rom: bytes) -> None:
        self.entries: dict[int, str] = {}
        self.tables: dict[tuple[int, ...], str] = {}
        for start, end, digest, entries in _ROUTINES:
            if hashlib.sha256(rom[start:end]).hexdigest() == digest:
                for pc, name in entries.items():
                    self.entries[pc] = (_ROOT / f"{name}.inc").read_text()

    def emit(self, pc: int, region: set[int]) -> list[str]:
        if pc not in self.entries:
            return []

        def timing(m: re.Match[str]) -> str:
            costs = tuple(map(int, m[1].split(",")))
            # The final fetch is less than one refresh period after the first.
            # At most one delay is due. Map the phase to the first due fetch.
            starts = [sum(costs[:i]) for i in range(len(costs))]
            assert starts[-1] + 2 < 128
            name = "k_fetch_" + "_".join(map(str, costs[:-1]))
            self.tables[tuple(starts)] = name
            total = sum(costs)
            return f"AOT_PATH({name}, {starts[-1]}u, {total}u); insns += {len(costs)}u;"

        def finish(m: re.Match[str]) -> str:
            target = int(m[1], 16)
            jump = f"blk_{target:06x}" if target in region else "next"
            return f"{{ lim = rdl < budget ? rdl : budget; exit_pc = {target}u; goto {jump}; }}"

        body = _EXIT.sub(finish, _TIMING.sub(timing, self.entries[pc]))
        return ["#ifndef MDRT_TRACE_HOOK", *body.splitlines(), "#endif"]

    def declarations(self) -> list[str]:
        out = (
            ["#include <string.h>", '#include "md_bus.h"', "#ifndef MDRT_TRACE_HOOK"]
            if self.entries
            else ["#ifndef MDRT_TRACE_HOOK"]
        )
        for starts, name in self.tables.items():
            values = [
                next(s for s in starts if s >= phase) for phase in range(starts[-1] + 1)
            ]
            out.append(
                f"static const uint8_t {name}[] = {{ {', '.join(map(str, values))} }};"
            )
        return [*out, "#endif"]
