"""Guarded native translations of hot decoder paths in the World cartridge.

Match the complete instruction span before substituting a path. Special cases
only handle ordinary mapped memory and complete paths inside a CPU slice.
Any other entry, operand, cartridge revision or refresh mode uses normal AOT.
"""

from __future__ import annotations

import hashlib
import re
from pathlib import Path

from tools.host_ref.m68k.aot_loops import Timing, timing_table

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
    (
        0x807E,
        0x8084,
        "c5aea7c9adda7555de1fec73106108a34eeb48c59bcf65400f8037d52f5a1947",
        {0x807E: "words"},
    ),
    (
        0xB9F0,
        0xB9FA,
        "b1dce0941e482da65a2d711012efdda61abd71e95062578f6378758c9301a500",
        {0xB9F0: "offset_words"},
    ),
    (
        0x19B34,
        0x19B48,
        "aedb6ddc693d55a5b05fa0c1793c9812d721adba30c6c3feb2f2be2dec36a1c9",
        {0x19B34: "map_pairs"},
    ),
    (
        0x8394,
        0x83E4,
        "81ee5a740ef72aea8b95a6beb55c4d05c8a0a0dac0093e2750fb837802439493",
        {0x8394: "attributes"},
    ),
    (
        0x19808,
        0x19846,
        "cd0266f4e253a1746b26212cac799b051c36c1d036999519b92259bb5bbc5126",
        {0x19808: "plane_col", 0x1982A: "plane_rows"},
    ),
    (
        0x1955A,
        0x1956E,
        "faafcde39842fd663a7e81e8b444f15e154f3afc007d320880a1e808cd5dabf4",
        {0x1955A: "col_pairs"},
    ),
)
# The World sound driver's YM2612 write routines (EXP-0027): called with
# JSR d16(PC), they run natively at the call site and return there.
_YM_DRIVER = (
    0x731FA,
    0x732D2,
    "f45634a900dbbd6bf9ba4e2688065e9aa16c26aefbdbc581b8adfdff871ea0f5",
)
_YM_ROUTINES = {
    0x73298: "AOT_YM_BUS",
    0x73206: "AOT_YM_R1",
    0x731FA: "AOT_YM_R2",
    0x73286: "AOT_YM_BUSR1",
    0x7326E: "AOT_YM_CHKR2",
}
_ROOT = Path(__file__).with_name("kernels")
_TIMING = re.compile(r"T\(([\d, ]+)\);")
_EXIT = re.compile(r"NEXT\((0x[\da-f]+)\);")
# Bulk timing (EXP-0035): the exact-mode guard, lines that only charge or
# pass a refresh, and the latest time of a device write, which becomes the
# settled time (aot_bulk_time).
_REFRESH_GUARD = "cpu->refresh_period == 128u && "
_REFRESH_ONLY = re.compile(
    r"\s*(AOT_REFRESH\(\);|/\*[^*]*refresh[^*]*\*/|if \([^;]*>= rdl\) rdl \+= \d+u;)\s*"
)
_LATEST = re.compile(r"\(uint32_t\)cpu->cycles \+ cyc \+ ([^()]*)\)")
# A YM2612 driver call site in bulk timing passes no refresh deadline.
_YM_CALL_BULK = (("cyc, rdl);", "cyc);"), ("        rdl = ym.rdl;\n", ""))
# The YM2612 driver in bulk timing: no refresh deadline, and an instruction
# that reaches the Z80 area settles the delay owed at its start, as the
# interpreter has by then.
_YM_DRIVER_BULK = (
    (
        " * translated code charges it: the refresh delay at its start, then any Z80\n"
        " * bus wait, which is also when its access happens, then its cost.",
        " * translated code charges it in bulk timing (EXP-0035): the delay owed\n"
        " * settled at its start if it reaches the Z80 area, then any Z80 bus\n"
        " * wait, which is also when its access happens, then its cost.",
    ),
    (
        "    uint32_t cyc;\n    uint32_t rdl;\n    uint32_t insns;\n} aot_ym_t;",
        "    uint32_t cyc;\n    uint32_t insns;\n} aot_ym_t;",
    ),
    (
        "/* Start an instruction: the refresh delay, as AOT_REFRESH. */\n"
        "static inline void aot_ym_insn(aot_ym_t *k) {\n"
        "    if (k->cyc >= k->rdl) {\n"
        "        k->rdl = k->cyc + k->cpu->refresh_period;\n"
        "        k->cyc += 2u;\n"
        "    }\n",
        "/* Start an instruction. */\nstatic inline void aot_ym_insn(aot_ym_t *k) {\n",
    ),
    (
        "/* A Z80-area access of the current instruction: the wait, then its time. */\n"
        "static inline int32_t aot_ym_access(aot_ym_t *k) {\n",
        "/* A Z80-area access of the current instruction: the settle, the wait, then\n"
        " * its time. */\n"
        "static inline int32_t aot_ym_access(aot_ym_t *k) {\n"
        "    aot_bulk_settle(k->cpu, k->cyc);\n",
    ),
    (
        "    const uint32_t t = (uint32_t)(k->cpu->cycles + k->cyc);\n",
        "    const uint32_t t = aot_bulk_time(k->cpu, k->cyc); /* settled */\n",
    ),
    ("cpu->refresh_period != 128u || ", ""),
    (
        " * JSR to `routine` returning to `ret`. Returns the elapsed cycles, refresh\n"
        " * deadline and instruction count by value:",
        " * JSR to `routine` returning to `ret`. Returns the elapsed cycles and\n"
        " * instruction count by value:",
    ),
    (
        "    uint32_t cyc;\n    uint32_t rdl;\n    uint32_t insns;\n} aot_ym_out_t;",
        "    uint32_t cyc;\n    uint32_t insns;\n} aot_ym_out_t;",
    ),
    ("uint32_t cyc, uint32_t rdl) {", "uint32_t cyc) {"),
    ("cyc, rdl, 0u };", "cyc, 0u };"),
    ("{ k.cyc, k.rdl, k.insns }", "{ k.cyc, k.insns }"),
)


def _ym_driver_bulk() -> list[str]:
    text = (_ROOT / "ym_driver.h.inc").read_text()
    for old, new in _YM_DRIVER_BULK:
        if text.count(old) != 1:
            raise ValueError(f"YM2612 driver has changed: {old!r}")
        text = text.replace(old, new)
    if "rdl" in text or "refresh" in text:
        raise ValueError("YM2612 driver keeps refresh code in bulk timing")
    # Its one read of the time is in aot_ym_access, after the settle added
    # above; any other would read unsettled time.
    reads = [m.start() for m in re.finditer(r"cpu->cycles\b", text)]
    access = text.index("static inline int32_t aot_ym_access(")
    access_end = text.index("\n}\n", access)
    if len(reads) != 1 or not access < reads[0] < access_end:
        raise ValueError("YM2612 driver reads the time outside aot_ym_access")
    return text.splitlines()


def _stream(rom: bytes, pc: int) -> str | None:
    # Consecutive MOVE.L D1,(A1)[+] or (A1)+,(A2)[+].
    op = rom[pc : pc + 2]
    if op not in (b"\x22\xc1", b"\x22\x81", b"\x24\xd9", b"\x24\x99"):
        return None
    count = 1
    while count < 32 and rom[pc + 2 * count : pc + 2 * count + 2] == op:
        count += 1
    if count < 4:
        return None
    reads = op[0] == 0x24
    cost = 20 if reads else 12
    chunk = 6 if reads else 10
    charges = []
    for i in range(0, count, chunk):
        costs = ", ".join([str(cost)] * min(count - i, chunk))
        charges.append(f"T({costs});")
    values = {
        "COUNT": str(count),
        "BYTES": str(4 * count) + "u",
        "DEST_REG": "2" if reads else "1",
        "READS": str(int(reads)),
        "ADVANCE": str(int(bool(op[1] & 0x40))),
        "MAX_TIME": str((cost + 2) * count) + "u",
        "CHARGE": "\n            ".join(charges),
        "TARGET": hex(pc + count * 2),
    }
    body = (_ROOT / "stream.inc").read_text()
    for name, value in values.items():
        body = body.replace(name, value)
    return body


def _ym_call(rom: bytes, pc: int) -> str | None:
    """A guarded native call at a JSR d16(PC) to a YM2612 write routine."""
    if rom[pc : pc + 2] != b"\x4e\xba" or pc + 4 > len(rom):
        return None
    target = pc + 2 + int.from_bytes(rom[pc + 2 : pc + 4], "big", signed=True)
    routine = _YM_ROUTINES.get(target)
    if routine is None:
        return None
    ret = pc + 4
    return f"""    if (cyc < budget && aot_ym_ready(cpu, {routine}, budget - cyc)) {{
        const aot_ym_out_t ym = aot_ym_call(cpu, {routine}, {ret:#x}u, cyc, rdl);
        cyc = ym.cyc;
        rdl = ym.rdl;
        insns += ym.insns;
        NEXT({ret:#x});
    }}"""


def _descriptor_bit(save: bool) -> str:
    cycles = "8, 6" if save else "8"
    snapshot = (
        "AOT_DW(6) = control | (bit ? AOT_SR_C | AOT_SR_X : 0u) | "
        "(bits == 0u ? AOT_SR_Z : 0u);"
        if save
        else ""
    )
    return f"""bit = bits & 1u;
            bits >>= 1;
            {snapshot}
            if (left == 0u) {{
                T({cycles}, 14, 16, 12, 8, 4);
                bits = (uint32_t)stream[0] | ((uint32_t)stream[1] << 8);
                stream += 2;
                aot_ww16(aot_wram, sp, bits);
                left = 15u;
            }} else {{
                T({cycles}, 10);
                left--;
            }}"""


class Kernels:
    def __init__(self, rom: bytes, *, timing: Timing = Timing.EXACT) -> None:
        self.rom = rom
        # Bulk and transfer timing emit the same kernels (EXP-0035). A path
        # ends before the budget and raises no bus request, so a transfer
        # run never ends inside or right after it; it leaves the region
        # through out_open, as code between test points does.
        self.relaxed = timing.relaxed
        self.out = "out_open" if timing is Timing.TRANSFER else "out"
        self.bulk_emitted = False
        self.entries: dict[int, str] = {}
        # Entries with their own bulk template, used as written (EXP-0035).
        self.bulk_forms: set[int] = set()
        self.tables: dict[tuple[int, ...], str] = {}
        start, end, digest = _YM_DRIVER
        self.ym = hashlib.sha256(rom[start:end]).hexdigest() == digest
        for start, end, digest, entries in _ROUTINES:
            if hashlib.sha256(rom[start:end]).hexdigest() == digest:
                for pc, name in entries.items():
                    path = _ROOT / f"{name}.inc"
                    bulk_path = _ROOT / f"{name}_bulk.inc"
                    if self.relaxed and bulk_path.exists():
                        path = bulk_path
                        self.bulk_forms.add(pc)
                    self.entries[pc] = path.read_text()

    def _template(self, pc: int) -> str | None:
        template = self.entries.get(pc) or _stream(self.rom, pc)
        if template is None and self.ym:
            template = _ym_call(self.rom, pc)
        return template

    def is_call_entry(self, pc: int) -> bool:
        """A call site translated as its own block so its kernel can run."""
        return self.ym and _ym_call(self.rom, pc) is not None

    def targets_for_entry(self, pc: int) -> list[int]:
        template = self._template(pc)
        if template is None:
            return []
        return list(dict.fromkeys(int(m[1], 16) for m in _EXIT.finditer(template)))

    def static_target_seeds(self) -> list[int]:
        seen: dict[int, None] = {}
        for template in self.entries.values():
            for m in _EXIT.finditer(template):
                seen[int(m[1], 16)] = None
        return list(seen)

    def emit(self, pc: int, region: set[int]) -> list[str]:
        template = self._template(pc)
        if template is None:
            return []
        if self.relaxed:
            return self._emit_bulk(template, region, pc in self.bulk_forms)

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
            jump = f"blk_{target:06x}" if target in region else "out"
            return (
                f"{{ lim = rdl < budget ? rdl : budget; "
                f"exit_pc = {target}u; goto {jump}; }}"
            )

        if "TAKE_BIT" in template:
            template = template.replace("TAKE_BIT_SAVE", _descriptor_bit(True))
            template = template.replace("TAKE_BIT", _descriptor_bit(False))
        body = _EXIT.sub(finish, _TIMING.sub(timing, template))
        return ["#ifndef MDRT_TRACE_HOOK", *body.splitlines(), "#endif"]

    def _emit_bulk(self, template: str, region: set[int], own_form: bool) -> list[str]:
        """A kernel in bulk timing (EXP-0035): each instruction costs its plain
        cycles and lim is the budget. A template written for bulk timing
        (own_form) is used as it is; any other one that still keeps a
        refresh deadline or reads the time in a way not rewritten here is an
        error."""

        def timing(m: re.Match[str]) -> str:
            costs = tuple(map(int, m[1].split(",")))
            return f"cyc += {sum(costs)}u; insns += {len(costs)}u;"

        def finish(m: re.Match[str]) -> str:
            target = int(m[1], 16)
            jump = f"blk_{target:06x}" if target in region else self.out
            return f"{{ exit_pc = {target}u; goto {jump}; }}"

        if "TAKE_BIT" in template:
            template = template.replace("TAKE_BIT_SAVE", _descriptor_bit(True))
            template = template.replace("TAKE_BIT", _descriptor_bit(False))
        body = _EXIT.sub(finish, _TIMING.sub(timing, template))
        body = body.replace(_REFRESH_GUARD, "")
        body = _LATEST.sub(r"aot_bulk_time(cpu, cyc + \1))", body)
        for old, new in _YM_CALL_BULK:
            body = body.replace(old, new)
        lines = [ln for ln in body.splitlines() if not _REFRESH_ONLY.fullmatch(ln)]
        timed = ("rdl", "refresh") if own_form else ("rdl", "refresh", "cpu->cycles")
        if any(word in line for line in lines for word in timed):
            raise ValueError(f"kernel without a bulk form: {lines}")
        self.bulk_emitted = True
        return ["#ifndef MDRT_TRACE_HOOK", *lines, "#endif"]

    def declarations(self) -> list[str]:
        if self.relaxed:
            if not self.bulk_emitted and not self.ym:
                return []
            out = ["#include <string.h>", '#include "md_bus.h"']
            if self.ym:
                out.extend(["#ifndef MDRT_TRACE_HOOK", *_ym_driver_bulk(), "#endif"])
            return out
        out = (
            ["#include <string.h>", '#include "md_bus.h"', "#ifndef MDRT_TRACE_HOOK"]
            if self.tables
            else ["#ifndef MDRT_TRACE_HOOK"]
        )
        if 0x7FE4 in self.entries:
            out.extend(timing_table("k_poll_time", (8, 8, 10) * 16))
        if self.ym:
            if not self.tables:
                out.append('#include "md_bus.h"')
            out.extend((_ROOT / "ym_driver.h.inc").read_text().splitlines())
        for starts, name in self.tables.items():
            values = [
                next(s for s in starts if s >= phase) for phase in range(starts[-1] + 1)
            ]
            out.append(
                f"static const uint8_t {name}[] = {{ {', '.join(map(str, values))} }};"
            )
        return [*out, "#endif"]
