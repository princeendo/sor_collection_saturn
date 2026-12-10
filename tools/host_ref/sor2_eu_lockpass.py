"""The SoR2 JP/EU cartridge with its region lock passed, host-only (M2.3-region).

The Europe edition at 60 Hz reports an export NTSC console, which the
JP/EU cartridge locks out ($0057AA); the native game passes that check by
D-132. For a reference to compare with, this copy takes the lock's pass
branch always (`beq` at $0057B2 becomes `bra`), and its header checksum
($00018E: the words from $000200 to the header's end address) is set
again so the boot check passes. Keep the copy under build/: it is
cartridge bytes.

    python -m tools.host_ref.sor2_eu_lockpass JPEU OUT
"""

from __future__ import annotations

import sys
from pathlib import Path

BRANCH = 0x0057B2  # beq.s $580A: a Japanese console passes
BEQ, BRA = 0x67, 0x60


def checksum(rom: bytes | bytearray) -> int:
    end = int.from_bytes(rom[0x1A4:0x1A8], "big")
    return (
        sum(int.from_bytes(rom[a : a + 2], "big") for a in range(0x200, end + 1, 2))
        & 0xFFFF
    )


def lock_pass(rom: bytes) -> bytes:
    out = bytearray(rom)
    if out[BRANCH] != BEQ or checksum(out) != int.from_bytes(out[0x18E:0x190], "big"):
        raise ValueError("not the SoR2 JP/EU cartridge")
    out[BRANCH] = BRA
    out[0x18E:0x190] = checksum(out).to_bytes(2, "big")
    return bytes(out)


def main(argv: list[str]) -> int:
    Path(argv[1]).write_bytes(lock_pass(Path(argv[0]).read_bytes()))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
