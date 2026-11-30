"""Make the B or C disc of a SLAVE_SPRITES=1 route image (EXP-0081).

``saturn/port/build.sh`` with ``SLAVE_SPRITES=1`` puts ``MODE.BIN`` on the
disc: one sector holding ``SLVMODE=`` and a mode byte (``A``). The program
reads it at boot, so the three modes run the same executable at the same
addresses. This copies the build's MODE1/2048 ISO with the mode byte
changed and writes its MODE1/2352 BIN/CUE under ``OUT/satiator``, the
layout ``tools/saturn/run_bench.sh`` expects.

    python -m tools.saturn.slave_mode BUILD_DIR C OUT_DIR
"""

from __future__ import annotations

import argparse
import shutil
import sys
from collections.abc import Sequence
from pathlib import Path

from tools.disc.iso_to_bin import convert_iso_to_bin_cue, verify_mode1_bin

MAGIC = b"SLVMODE="
MODES = b"ABCE"
SECTOR = 2048


def mode_offsets(iso: bytes) -> list[int]:
    """Offsets of the mode byte: sector starts holding the magic."""
    return [
        at + len(MAGIC)
        for at in range(0, len(iso) - SECTOR + 1, SECTOR)
        if iso[at : at + len(MAGIC)] == MAGIC and iso[at + len(MAGIC)] in MODES
    ]


def set_mode(iso: bytes, mode: str) -> bytes:
    if len(mode) != 1 or mode.encode() not in [bytes([m]) for m in MODES]:
        raise ValueError(f"mode must be one of A, B, C, E: {mode!r}")
    found = mode_offsets(iso)
    if len(found) != 1:
        raise ValueError(f"expected one MODE.BIN sector, found {len(found)}")
    out = bytearray(iso)
    out[found[0]] = ord(mode)
    return bytes(out)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    parser.add_argument("build_dir", type=Path)
    parser.add_argument("mode")
    parser.add_argument("out_dir", type=Path)
    args = parser.parse_args(argv)
    isos = sorted(args.build_dir.glob("*.iso"))
    if len(isos) != 1:
        print(f"expected one ISO in {args.build_dir}", file=sys.stderr)
        return 2
    try:
        patched = set_mode(isos[0].read_bytes(), args.mode)
    except ValueError as error:
        print(error, file=sys.stderr)
        return 2
    args.out_dir.mkdir(parents=True, exist_ok=True)
    iso_out = args.out_dir / isos[0].name
    iso_out.write_bytes(patched)
    satiator = args.out_dir / "satiator"
    if satiator.exists():
        shutil.rmtree(satiator)
    result = convert_iso_to_bin_cue(iso_out, satiator)
    verify_mode1_bin(Path(result.bin_path), expected_sectors=result.sector_count)
    print(f"mode {args.mode}: {result.bin_path} {result.bin_sha256}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
