"""Inspect Mega Drive / Genesis ROM headers, vectors, MMIO references, and entropy."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import struct
from collections import Counter
from collections.abc import Sequence
from dataclasses import asdict, dataclass
from pathlib import Path

MIN_ROM_BYTES = 512
HEADER_END_OFFSET = 0x0200
ENTROPY_BLOCK_SIZE = 16384
LOW_ENTROPY_THRESHOLD = 4.5
HIGH_ENTROPY_THRESHOLD = 7.0
WRAM_START = 0x00FF0000
WRAM_END = 0x00FFFFFF

TRAP_BASE_OFFSET = 0x0080
TRAP_COUNT = 16

NAMED_VECTORS: tuple[tuple[str, int], ...] = (
    ("initial_ssp", 0x0000),
    ("initial_pc", 0x0004),
    ("level2_ext_irq", 0x0068),
    ("level4_hblank_irq", 0x0070),
    ("level6_vblank_irq", 0x0078),
)

MMIO_ADDRESSES: tuple[tuple[str, int], ...] = (
    ("vdp_data", 0x00C00000),
    ("vdp_control", 0x00C00004),
    ("hv_counter", 0x00C00008),
    ("psg", 0x00C00011),
    ("io_version", 0x00A10001),
    ("pad1_data", 0x00A10003),
    ("pad1_ctrl", 0x00A10009),
    ("pad2_data", 0x00A10005),
    ("pad2_ctrl", 0x00A1000B),
    ("z80_ram", 0x00A00000),
    ("ym2612", 0x00A04000),
    ("z80_busreq", 0x00A11100),
    ("z80_reset", 0x00A11200),
    ("tmss", 0x00A14000),
)


@dataclass(frozen=True)
class VectorEntry:
    """One decoded Motorola 68000 exception vector entry."""

    name: str
    offset: int
    address: int
    classification: str


@dataclass(frozen=True)
class VectorTable:
    """Key Motorola 68000 exception vectors from $0000-$00FF."""

    initial_ssp: VectorEntry
    initial_pc: VectorEntry
    level2_ext_irq: VectorEntry
    level4_hblank_irq: VectorEntry
    level6_vblank_irq: VectorEntry
    traps: tuple[VectorEntry, ...]


@dataclass(frozen=True)
class MegaDriveHeader:
    """Standard Mega Drive / Genesis ROM header fields from $0100-$01FF."""

    console: str
    copyright: str
    domestic_title: str
    overseas_title: str
    serial: str
    declared_checksum: int
    computed_checksum: int
    checksum_valid: bool
    io_devices: str
    rom_start: int
    rom_end: int
    ram_start: int
    ram_end: int
    sram_present: bool
    sram_type: int | None
    sram_start: int | None
    sram_end: int | None
    region: str


@dataclass(frozen=True)
class MmioMatch:
    """Occurrence count of one 32-bit big-endian MMIO address at 2-byte alignment."""

    name: str
    address: int
    count: int


@dataclass(frozen=True)
class EntropySummary:
    """16 KiB block Shannon entropy summary across a ROM image."""

    block_size: int
    total_blocks: int
    low_entropy_blocks: int
    mid_entropy_blocks: int
    high_entropy_blocks: int
    overall_entropy: float
    zero_byte_ratio: float


@dataclass(frozen=True)
class RomReport:
    """Read-only structural inspection report for one Mega Drive ROM."""

    filename: str
    size_bytes: int
    sha256: str
    vectors: VectorTable
    header: MegaDriveHeader
    mmio_matches: tuple[MmioMatch, ...]
    entropy: EntropySummary


def classify_vector_address(addr: int, rom_size: int) -> str:
    """Classify a 68000 vector address as zero, wram, rom, or other."""
    if addr == 0:
        return "zero"
    if WRAM_START <= addr <= WRAM_END:
        return "wram"
    if addr < rom_size:
        return "rom"
    return "other"


def _read_vector(raw: bytes, name: str, offset: int) -> VectorEntry:
    (addr,) = struct.unpack_from(">I", raw, offset)
    return VectorEntry(
        name=name,
        offset=offset,
        address=addr,
        classification=classify_vector_address(addr, len(raw)),
    )


def parse_vectors(raw: bytes) -> VectorTable:
    """Parse key 68000 exception vectors from the first 256 bytes of a ROM."""
    if len(raw) < MIN_ROM_BYTES:
        raise ValueError(f"ROM smaller than {MIN_ROM_BYTES} bytes: {len(raw)}")

    named = {name: _read_vector(raw, name, offset) for name, offset in NAMED_VECTORS}
    traps = tuple(
        _read_vector(raw, f"trap_{index}", TRAP_BASE_OFFSET + index * 4)
        for index in range(TRAP_COUNT)
    )
    return VectorTable(
        initial_ssp=named["initial_ssp"],
        initial_pc=named["initial_pc"],
        level2_ext_irq=named["level2_ext_irq"],
        level4_hblank_irq=named["level4_hblank_irq"],
        level6_vblank_irq=named["level6_vblank_irq"],
        traps=traps,
    )


def _decode_header_text(raw: bytes, start: int, end: int) -> str:
    return raw[start:end].decode("latin-1").strip("\x00 \t\r\n")


def compute_rom_checksum(raw: bytes) -> int:
    """Compute big-endian 16-bit word sum mod 65536 from $0200 to ROM end."""
    body = raw[HEADER_END_OFFSET:]
    if len(body) % 2:
        body += b"\x00"
    total = sum(int(word) for (word,) in struct.iter_unpack(">H", body))
    return total & 0xFFFF


def parse_header(raw: bytes) -> MegaDriveHeader:
    """Parse standard Mega Drive header fields ($0100-$01FF) and verify checksum."""
    if len(raw) < MIN_ROM_BYTES:
        raise ValueError(f"ROM smaller than {MIN_ROM_BYTES} bytes: {len(raw)}")

    (declared_checksum,) = struct.unpack_from(">H", raw, 0x018E)
    computed_checksum = compute_rom_checksum(raw)
    rom_start, rom_end = struct.unpack_from(">II", raw, 0x01A0)
    ram_start, ram_end = struct.unpack_from(">II", raw, 0x01A8)

    sram_present = raw[0x01B0:0x01B2] == b"RA"
    sram_type: int | None = None
    sram_start: int | None = None
    sram_end: int | None = None
    if sram_present:
        (sram_type,) = struct.unpack_from(">H", raw, 0x01B2)
        sram_start, sram_end = struct.unpack_from(">II", raw, 0x01B4)

    return MegaDriveHeader(
        console=_decode_header_text(raw, 0x0100, 0x0110),
        copyright=_decode_header_text(raw, 0x0110, 0x0120),
        domestic_title=_decode_header_text(raw, 0x0120, 0x0150),
        overseas_title=_decode_header_text(raw, 0x0150, 0x0180),
        serial=_decode_header_text(raw, 0x0180, 0x018E),
        declared_checksum=declared_checksum,
        computed_checksum=computed_checksum,
        checksum_valid=computed_checksum == declared_checksum,
        io_devices=_decode_header_text(raw, 0x0190, 0x01A0),
        rom_start=rom_start,
        rom_end=rom_end,
        ram_start=ram_start,
        ram_end=ram_end,
        sram_present=sram_present,
        sram_type=sram_type,
        sram_start=sram_start,
        sram_end=sram_end,
        region=_decode_header_text(raw, 0x01F0, 0x0200),
    )


def _count_aligned_u32(raw: bytes, target: int) -> int:
    pattern = struct.pack(">I", target)
    count = 0
    pos = 0
    while (idx := raw.find(pattern, pos)) != -1:
        if idx % 2 == 0:
            count += 1
        pos = idx + 1
    return count


def scan_mmio_references(raw: bytes) -> tuple[MmioMatch, ...]:
    """Count 2-byte aligned big-endian 32-bit occurrences of key MMIO addresses."""
    return tuple(
        MmioMatch(name=name, address=address, count=_count_aligned_u32(raw, address))
        for name, address in MMIO_ADDRESSES
    )


def shannon_entropy(data: bytes) -> float:
    """Compute Shannon entropy of bytes in bits per byte (0.0 to 8.0)."""
    length = len(data)
    if length == 0:
        return 0.0
    counts = Counter(data)
    entropy = 0.0
    for count in counts.values():
        probability = count / length
        entropy -= probability * math.log2(probability)
    return 0.0 if entropy == 0.0 else entropy


def summarize_entropy(
    raw: bytes, block_size: int = ENTROPY_BLOCK_SIZE
) -> EntropySummary:
    """Summarize per-block Shannon entropy buckets and zero-byte ratio."""
    if block_size <= 0:
        raise ValueError(f"block_size must be positive, got {block_size}")
    if not raw:
        raise ValueError("cannot summarize entropy of empty bytes")

    low_blocks = 0
    mid_blocks = 0
    high_blocks = 0
    total_blocks = 0

    for offset in range(0, len(raw), block_size):
        block_entropy = shannon_entropy(raw[offset : offset + block_size])
        total_blocks += 1
        if block_entropy < LOW_ENTROPY_THRESHOLD:
            low_blocks += 1
        elif block_entropy < HIGH_ENTROPY_THRESHOLD:
            mid_blocks += 1
        else:
            high_blocks += 1

    return EntropySummary(
        block_size=block_size,
        total_blocks=total_blocks,
        low_entropy_blocks=low_blocks,
        mid_entropy_blocks=mid_blocks,
        high_entropy_blocks=high_blocks,
        overall_entropy=shannon_entropy(raw),
        zero_byte_ratio=raw.count(b"\x00") / len(raw),
    )


def inspect_rom(path: Path) -> RomReport:
    """Read a Mega Drive ROM file read-only and return its structural report."""
    if not path.exists():
        raise ValueError(f"ROM file does not exist: {path}")
    if not path.is_file():
        raise ValueError(f"not a regular file: {path}")

    raw = path.read_bytes()
    if len(raw) < MIN_ROM_BYTES:
        raise ValueError(
            f"ROM smaller than {MIN_ROM_BYTES}-byte header/vector area "
            f"({len(raw)} bytes): {path}"
        )

    return RomReport(
        filename=path.name,
        size_bytes=len(raw),
        sha256=hashlib.sha256(raw).hexdigest(),
        vectors=parse_vectors(raw),
        header=parse_header(raw),
        mmio_matches=scan_mmio_references(raw),
        entropy=summarize_entropy(raw),
    )


def _format_vector(entry: VectorEntry) -> str:
    return f"0x{entry.address:08X} ({entry.classification}) @ 0x{entry.offset:04X}"


def format_report(report: RomReport) -> str:
    """Format a human-readable structural report without dumping raw ROM bytes."""
    header = report.header
    vectors = report.vectors
    entropy = report.entropy

    lines = [
        f"Filename: {report.filename}",
        f"Size: {report.size_bytes} bytes",
        f"SHA-256: {report.sha256}",
        "",
        "Vectors:",
        f"  Initial SSP:       {_format_vector(vectors.initial_ssp)}",
        f"  Initial PC:        {_format_vector(vectors.initial_pc)}",
        f"  Level 2 Ext IRQ:   {_format_vector(vectors.level2_ext_irq)}",
        f"  Level 4 HBlank:    {_format_vector(vectors.level4_hblank_irq)}",
        f"  Level 6 VBlank:    {_format_vector(vectors.level6_vblank_irq)}",
    ]

    non_zero_traps = [trap for trap in vectors.traps if trap.classification != "zero"]
    if non_zero_traps:
        zero_count = len(vectors.traps) - len(non_zero_traps)
        lines.append(f"  Traps (non-zero, {zero_count} zero):")
        for trap in non_zero_traps:
            lines.append(f"    {trap.name}: {_format_vector(trap)}")
    else:
        lines.append("  Traps 0-15:        all zero")

    checksum_status = "valid" if header.checksum_valid else "INVALID"
    lines.extend(
        [
            "",
            "Header:",
            f"  Console:           {header.console or '(empty)'}",
            f"  Copyright:         {header.copyright or '(empty)'}",
            f"  Domestic Title:    {header.domestic_title or '(empty)'}",
            f"  Overseas Title:    {header.overseas_title or '(empty)'}",
            f"  Serial:            {header.serial or '(empty)'}",
            (
                f"  Checksum:          0x{header.declared_checksum:04X} declared / "
                f"0x{header.computed_checksum:04X} computed ({checksum_status})"
            ),
            f"  I/O Devices:       {header.io_devices or '(empty)'}",
            f"  ROM Range:         0x{header.rom_start:08X}-0x{header.rom_end:08X}",
            f"  RAM Range:         0x{header.ram_start:08X}-0x{header.ram_end:08X}",
        ]
    )

    if (
        header.sram_present
        and header.sram_type is not None
        and header.sram_start is not None
        and header.sram_end is not None
    ):
        lines.append(
            f"  SRAM:              present (type=0x{header.sram_type:04X}, "
            f"0x{header.sram_start:08X}-0x{header.sram_end:08X})"
        )
    else:
        lines.append("  SRAM:              absent")

    lines.append(f"  Region:            {header.region or '(empty)'}")
    lines.extend(["", "MMIO References (2-byte aligned >I):"])
    for match in report.mmio_matches:
        lines.append(f"  {match.name:<14} (0x{match.address:08X}): {match.count}")

    lines.extend(
        [
            "",
            f"Entropy ({entropy.block_size}-byte blocks):",
            f"  Total Blocks:      {entropy.total_blocks}",
            f"  Low (<4.5):        {entropy.low_entropy_blocks}",
            f"  Mid (4.5-7.0):     {entropy.mid_entropy_blocks}",
            f"  High (>=7.0):      {entropy.high_entropy_blocks}",
            f"  Overall Entropy:   {entropy.overall_entropy:.3f} bits/byte",
            f"  Zero-Byte Ratio:   {entropy.zero_byte_ratio:.4f}",
        ]
    )
    return "\n".join(lines)


def build_parser() -> argparse.ArgumentParser:
    """Create the CLI argument parser."""
    parser = argparse.ArgumentParser(
        description="Inspect a Mega Drive / Genesis ROM without modifying it."
    )
    parser.add_argument(
        "rom_path",
        metavar="ROM_PATH",
        type=Path,
        help="path to the Mega Drive / Genesis ROM file",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        dest="as_json",
        help="emit machine-readable JSON",
    )
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    """Run the ROM inspection CLI entrypoint."""
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        report = inspect_rom(args.rom_path)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    if args.as_json:
        print(json.dumps(asdict(report), indent=2))
        return 0

    print(format_report(report))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
