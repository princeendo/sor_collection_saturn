"""Resume points in the native list and the translator (EXP-0100)."""

from __future__ import annotations

from tools.host_ref.m68k import aot_recomp
from tools.host_ref.m68k.native_list import (
    natives_from_table,
    resumes_from_table,
    to_list,
)

TABLE = """
const m68k_native_entry_t sor2_natives[] = {
    { 0x0030C0u, sor2_0030c0_decompress },
};
const m68k_native_resume_t sor2_resumes[] = {
    { 0x0030D2u, sor2_0030c0_resume, 0x0030C0u },
};
"""


def test_resume_entries_are_not_natives() -> None:
    assert natives_from_table(TABLE) == [(0x30C0, "sor2_0030c0_decompress")]
    assert resumes_from_table(TABLE) == [(0x30D2, "sor2_0030c0_resume")]


def test_list_round_trip() -> None:
    text = to_list(natives_from_table(TABLE), resumes_from_table(TABLE))
    assert "0030D2 sor2_0030c0_resume resume" in text
    assert aot_recomp.read_natives(text) == {0x30C0: "sor2_0030c0_decompress"}
    assert aot_recomp.read_resumes(text) == {0x30D2: "sor2_0030c0_resume"}


def test_block_at_resume_point_calls_it() -> None:
    # MOVEQ #0,D0 at 0; BRA.S back to 2 (a block entry); RTS never reached.
    rom = bytearray(0x400)
    rom[0x200:0x206] = bytes([0x70, 0x00, 0x52, 0x80, 0x60, 0xFC])
    src, _ = aot_recomp.generate_aot_c(
        bytes(rom),
        seeds=[0x200],
        max_insns=100,
        timing="transfer",
        natives={},
        resumes={0x202: "probe_resume"},
    )
    assert "uint32_t probe_resume(m68k_t *cpu);" in src
    assert "AOT_NATIVE_RESUME(probe_resume, 0x00000202u);" in src
