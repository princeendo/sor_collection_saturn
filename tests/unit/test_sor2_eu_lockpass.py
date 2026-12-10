"""tools/host_ref/sor2_eu_lockpass.py on a synthetic cartridge."""

import pytest

from tools.host_ref import sor2_eu_lockpass as L


def _cart() -> bytes:
    rom = bytearray(0x8000)
    rom[0x1A4:0x1A8] = (len(rom) - 1).to_bytes(4, "big")
    rom[L.BRANCH : L.BRANCH + 2] = b"\x67\x56"
    rom[0x18E:0x190] = L.checksum(rom).to_bytes(2, "big")
    return bytes(rom)


def test_the_branch_always_passes_and_the_checksum_holds() -> None:
    out = L.lock_pass(_cart())
    assert out[L.BRANCH] == L.BRA
    assert L.checksum(out) == int.from_bytes(out[0x18E:0x190], "big")


def test_another_cartridge_is_refused() -> None:
    with pytest.raises(ValueError):
        L.lock_pass(bytes(0x8000))
