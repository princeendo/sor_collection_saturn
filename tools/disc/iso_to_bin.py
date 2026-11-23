"""Convert cooked MODE1/2048 ISO images into raw MODE1/2352 BIN/CUE sets.

Implements ECMA-130 (Yellow Book) Mode 1 sector framing: 12-byte sync, BCD MSF
+ mode header, 2048-byte user data, 4-byte EDC (reflected CRC polynomial
0xD8018001), 8 zero bytes, 172-byte Reed-Solomon P-parity, and 104-byte
Reed-Solomon Q-parity over GF(2^8) with primitive polynomial 0x11D.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
from collections.abc import Iterator, Sequence
from dataclasses import asdict, dataclass
from pathlib import Path

ISO_SECTOR_SIZE = 2048
RAW_SECTOR_SIZE = 2352
PREGAP_SECTORS = 150
FRAMES_PER_SECOND = 75
SECONDS_PER_MINUTE = 60

SYNC_HEADER = b"\x00" + b"\xff" * 10 + b"\x00"
MODE1_BYTE = 0x01
INTERMEDIATE_ZEROES = b"\x00" * 8

EDC_OFFSET = 2064
INTERMEDIATE_OFFSET = 2068
ECC_BASE_OFFSET = 12
P_PARITY_OFFSET = 2076
Q_PARITY_OFFSET = 2248

P_MAJOR_COUNT = 86
P_MINOR_COUNT = 24
P_MAJOR_MULT = 2
P_MINOR_INC = 86

Q_MAJOR_COUNT = 52
Q_MINOR_COUNT = 43
Q_MAJOR_MULT = 86
Q_MINOR_INC = 88

EDC_POLYNOMIAL = 0xD8018001
GF_PRIMITIVE = 0x11D


def _build_luts() -> tuple[tuple[int, ...], tuple[int, ...], tuple[int, ...]]:
    f_lut = [0] * 256
    b_lut = [0] * 256
    edc_lut = [0] * 256
    for i in range(256):
        gf_next = ((i << 1) ^ (GF_PRIMITIVE if i & 0x80 else 0)) & 0xFF
        f_lut[i] = gf_next
        b_lut[i ^ gf_next] = i

        edc = i
        for _ in range(8):
            edc = (edc >> 1) ^ (EDC_POLYNOMIAL if edc & 1 else 0)
        edc_lut[i] = edc
    return tuple(f_lut), tuple(b_lut), tuple(edc_lut)


ECC_F_LUT, ECC_B_LUT, EDC_LUT = _build_luts()


@dataclass(frozen=True)
class ConversionResult:
    """Metadata and SHA-256 digests for a generated MODE1/2352 BIN/CUE image."""

    source_iso: str
    source_bytes: int
    source_sha256: str
    sector_count: int
    bin_path: str
    bin_bytes: int
    bin_sha256: str
    cue_path: str
    cue_bytes: int
    cue_sha256: str
    sha256sums_path: str


def _to_bcd(value: int) -> int:
    if not 0 <= value <= 99:
        raise ValueError(f"BCD value out of 0..99 range: {value}")
    return ((value // 10) << 4) | (value % 10)


def encode_msf_header(lba: int) -> bytes:
    """Return the 4-byte BCD MSF + Mode 1 header for logical block address ``lba``."""
    if lba < 0:
        raise ValueError(f"LBA must be non-negative: {lba}")
    total_frames = lba + PREGAP_SECTORS
    minutes = total_frames // (FRAMES_PER_SECOND * SECONDS_PER_MINUTE)
    if minutes > 99:
        raise ValueError(f"LBA {lba} exceeds 99-minute BCD MSF capacity")
    seconds = (total_frames // FRAMES_PER_SECOND) % SECONDS_PER_MINUTE
    frames = total_frames % FRAMES_PER_SECOND
    return bytes((_to_bcd(minutes), _to_bcd(seconds), _to_bcd(frames), MODE1_BYTE))


def compute_edc(data: bytes | bytearray | memoryview) -> int:
    """Compute the 32-bit ECMA-130 EDC over ``data``."""
    edc = 0
    lut = EDC_LUT
    for byte in data:
        edc = (edc >> 8) ^ lut[(edc ^ byte) & 0xFF]
    return edc


def _iter_codeword_indices(
    major_count: int,
    minor_count: int,
    major_mult: int,
    minor_inc: int,
) -> Iterator[tuple[int, list[int]]]:
    """Yield ``(major, data_offsets)`` relative to sector offset 0x0C."""
    size = major_count * minor_count
    for major in range(major_count):
        index = (major >> 1) * major_mult + (major & 1)
        offsets: list[int] = []
        for _ in range(minor_count):
            offsets.append(index)
            index += minor_inc
            if index >= size:
                index -= size
        yield major, offsets


def _apply_ecc_block(
    sector: bytearray,
    major_count: int,
    minor_count: int,
    major_mult: int,
    minor_inc: int,
    dest_offset: int,
) -> None:
    f_lut = ECC_F_LUT
    b_lut = ECC_B_LUT
    for major, offsets in _iter_codeword_indices(
        major_count, minor_count, major_mult, minor_inc
    ):
        ecc_a = 0
        ecc_b = 0
        for rel in offsets:
            temp = sector[ECC_BASE_OFFSET + rel]
            ecc_b ^= temp
            ecc_a = f_lut[ecc_a ^ temp]
        parity_0 = b_lut[f_lut[ecc_a] ^ ecc_b]
        sector[dest_offset + major] = parity_0
        sector[dest_offset + major + major_count] = parity_0 ^ ecc_b


def _verify_ecc_block(
    sector: bytes | memoryview,
    label: str,
    major_count: int,
    minor_count: int,
    major_mult: int,
    minor_inc: int,
    dest_offset: int,
) -> None:
    f_lut = ECC_F_LUT
    for major, offsets in _iter_codeword_indices(
        major_count, minor_count, major_mult, minor_inc
    ):
        ecc_a = 0
        ecc_b = 0
        for rel in offsets:
            temp = sector[ECC_BASE_OFFSET + rel]
            ecc_b ^= temp
            ecc_a = f_lut[ecc_a ^ temp]
        for parity_offset in (dest_offset + major, dest_offset + major + major_count):
            temp = sector[parity_offset]
            ecc_b ^= temp
            ecc_a = f_lut[ecc_a ^ temp]
        if ecc_a != 0 or ecc_b != 0:
            raise ValueError(
                f"ECMA-130 {label}-parity syndrome failed at codeword {major}"
            )


def encode_mode1_sector(user_data: bytes | memoryview, lba: int) -> bytes:
    """Encode one 2048-byte user sector at ``lba`` into a 2352-byte Mode 1 sector."""
    if len(user_data) != ISO_SECTOR_SIZE:
        raise ValueError(
            f"expected {ISO_SECTOR_SIZE}-byte user sector, got {len(user_data)}"
        )

    sector = bytearray(RAW_SECTOR_SIZE)
    sector[0:12] = SYNC_HEADER
    sector[12:16] = encode_msf_header(lba)
    sector[16:EDC_OFFSET] = user_data
    struct.pack_into("<I", sector, EDC_OFFSET, compute_edc(sector[0:EDC_OFFSET]))
    sector[INTERMEDIATE_OFFSET:P_PARITY_OFFSET] = INTERMEDIATE_ZEROES

    _apply_ecc_block(
        sector,
        P_MAJOR_COUNT,
        P_MINOR_COUNT,
        P_MAJOR_MULT,
        P_MINOR_INC,
        P_PARITY_OFFSET,
    )
    _apply_ecc_block(
        sector,
        Q_MAJOR_COUNT,
        Q_MINOR_COUNT,
        Q_MAJOR_MULT,
        Q_MINOR_INC,
        Q_PARITY_OFFSET,
    )
    return bytes(sector)


def verify_mode1_sector(sector: bytes | memoryview, expected_lba: int) -> None:
    """Verify sync, BCD MSF header, Mode 1 byte, EDC, zeroes, and P/Q ECC syndromes."""
    if len(sector) != RAW_SECTOR_SIZE:
        raise ValueError(
            f"expected {RAW_SECTOR_SIZE}-byte raw sector, got {len(sector)}"
        )
    if bytes(sector[0:12]) != SYNC_HEADER:
        raise ValueError(f"invalid Mode 1 sync header at LBA {expected_lba}")
    expected_header = encode_msf_header(expected_lba)
    if bytes(sector[12:16]) != expected_header:
        raise ValueError(
            f"MSF/mode header mismatch at LBA {expected_lba}: "
            f"expected {expected_header.hex()}, got {bytes(sector[12:16]).hex()}"
        )
    expected_edc = compute_edc(sector[0:EDC_OFFSET])
    actual_edc = struct.unpack_from("<I", sector, EDC_OFFSET)[0]
    if actual_edc != expected_edc:
        raise ValueError(
            f"EDC mismatch at LBA {expected_lba}: "
            f"expected 0x{expected_edc:08X}, got 0x{actual_edc:08X}"
        )
    if bytes(sector[INTERMEDIATE_OFFSET:P_PARITY_OFFSET]) != INTERMEDIATE_ZEROES:
        raise ValueError(f"non-zero intermediate bytes at LBA {expected_lba}")

    _verify_ecc_block(
        sector,
        "P",
        P_MAJOR_COUNT,
        P_MINOR_COUNT,
        P_MAJOR_MULT,
        P_MINOR_INC,
        P_PARITY_OFFSET,
    )
    _verify_ecc_block(
        sector,
        "Q",
        Q_MAJOR_COUNT,
        Q_MINOR_COUNT,
        Q_MAJOR_MULT,
        Q_MINOR_INC,
        Q_PARITY_OFFSET,
    )


def verify_mode1_bin(bin_path: Path, expected_sectors: int | None = None) -> int:
    """Verify every 2352-byte Mode 1 sector in ``bin_path`` and return sector count."""
    if not bin_path.is_file():
        raise ValueError(f"not a regular file: {bin_path}")
    size = bin_path.stat().st_size
    if size == 0 or size % RAW_SECTOR_SIZE != 0:
        raise ValueError(
            f"{bin_path} size ({size} B) is not a non-zero multiple of "
            f"{RAW_SECTOR_SIZE}"
        )
    sector_count = size // RAW_SECTOR_SIZE
    if expected_sectors is not None and sector_count != expected_sectors:
        raise ValueError(
            f"{bin_path} has {sector_count} sectors; expected {expected_sectors}"
        )

    with bin_path.open("rb") as handle:
        for lba in range(sector_count):
            sector = handle.read(RAW_SECTOR_SIZE)
            verify_mode1_sector(sector, lba)
    return sector_count


def convert_iso_to_bin_cue(
    input_iso: Path,
    output_dir: Path,
    stem: str | None = None,
) -> ConversionResult:
    """Convert a MODE1/2048 ISO into MODE1/2352 BIN, CUE, and SHA256SUMS."""
    if not input_iso.is_file():
        raise ValueError(f"not a regular file: {input_iso}")
    iso_size = input_iso.stat().st_size
    if iso_size == 0 or iso_size % ISO_SECTOR_SIZE != 0:
        raise ValueError(
            f"{input_iso} size ({iso_size} B) is not a non-zero multiple "
            f"of {ISO_SECTOR_SIZE}"
        )

    base_stem = stem if stem else input_iso.stem
    if not base_stem or "/" in base_stem or "\\" in base_stem:
        raise ValueError(f"invalid output stem: {base_stem!r}")

    output_dir.mkdir(parents=True, exist_ok=True)
    bin_path = output_dir / f"{base_stem}.bin"
    cue_path = output_dir / f"{base_stem}.cue"
    sums_path = output_dir / "SHA256SUMS"

    source_digest = hashlib.sha256()
    bin_digest = hashlib.sha256()
    sector_count = iso_size // ISO_SECTOR_SIZE

    with input_iso.open("rb") as src, bin_path.open("wb") as dst:
        for lba in range(sector_count):
            user_data = src.read(ISO_SECTOR_SIZE)
            if len(user_data) != ISO_SECTOR_SIZE:
                raise ValueError(f"short read from {input_iso} at sector {lba}")
            source_digest.update(user_data)
            raw_sector = encode_mode1_sector(user_data, lba)
            bin_digest.update(raw_sector)
            dst.write(raw_sector)

    cue_text = (
        f'FILE "{bin_path.name}" BINARY\n'
        f"  TRACK 01 MODE1/{RAW_SECTOR_SIZE}\n"
        "    INDEX 01 00:00:00\n"
    )
    cue_bytes = cue_text.encode("ascii")
    cue_path.write_bytes(cue_bytes)
    cue_sha256 = hashlib.sha256(cue_bytes).hexdigest()
    bin_sha256 = bin_digest.hexdigest()

    sums_text = f"{cue_sha256}  {cue_path.name}\n{bin_sha256}  {bin_path.name}\n"
    sums_path.write_text(sums_text, encoding="ascii")

    return ConversionResult(
        source_iso=str(input_iso),
        source_bytes=iso_size,
        source_sha256=source_digest.hexdigest(),
        sector_count=sector_count,
        bin_path=str(bin_path),
        bin_bytes=sector_count * RAW_SECTOR_SIZE,
        bin_sha256=bin_sha256,
        cue_path=str(cue_path),
        cue_bytes=len(cue_bytes),
        cue_sha256=cue_sha256,
        sha256sums_path=str(sums_path),
    )


def format_result(result: ConversionResult) -> str:
    """Format a human-readable summary of the BIN/CUE conversion."""
    return "\n".join(
        (
            f"Source ISO:  {result.source_iso} ({result.source_bytes} B)",
            f"Source SHA:  {result.source_sha256}",
            f"Sectors:     {result.sector_count} (MODE1/{RAW_SECTOR_SIZE})",
            f"BIN output:  {result.bin_path} ({result.bin_bytes} B)",
            f"BIN SHA:     {result.bin_sha256}",
            f"CUE output:  {result.cue_path} ({result.cue_bytes} B)",
            f"CUE SHA:     {result.cue_sha256}",
            f"SHA256SUMS:  {result.sha256sums_path}",
        )
    )


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=(
            "Convert a MODE1/2048 ISO image into a verified MODE1/2352 BIN/CUE set."
        )
    )
    parser.add_argument("input_iso", type=Path, help="source MODE1/2048 ISO file")
    parser.add_argument(
        "output_dir", type=Path, help="directory to receive .bin, .cue, and SHA256SUMS"
    )
    parser.add_argument(
        "--name",
        default=None,
        help="output filename stem (defaults to input ISO stem)",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        dest="as_json",
        help="emit machine-readable JSON",
    )
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        result = convert_iso_to_bin_cue(args.input_iso, args.output_dir, stem=args.name)
        verify_mode1_bin(Path(result.bin_path), expected_sectors=result.sector_count)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    if args.as_json:
        print(json.dumps(asdict(result), indent=2))
    else:
        print(format_result(result))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
