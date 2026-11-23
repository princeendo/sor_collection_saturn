"""Synthetic unit tests for Mega Drive / Genesis ROM inspection."""

from __future__ import annotations

import hashlib
import json
import random
import struct
from pathlib import Path

import pytest

from tools.genesis.inspect_rom import (
    ENTROPY_BLOCK_SIZE,
    MMIO_ADDRESSES,
    classify_vector_address,
    compute_rom_checksum,
    inspect_rom,
    main,
    shannon_entropy,
)


def _write_padded_ascii(buf: bytearray, offset: int, length: int, text: str) -> None:
    encoded = text.encode("latin-1")[:length].ljust(length, b" ")
    buf[offset : offset + length] = encoded


def _build_synthetic_rom(
    *,
    payload: bytes = b"\x4e\x71" * 256,
    initial_ssp: int = 0x00FFFE00,
    initial_pc: int = 0x00000200,
    level2_irq: int = 0x00000240,
    level4_irq: int = 0x00FF0100,
    level6_irq: int = 0x00000280,
    traps: dict[int, int] | None = None,
    sram: tuple[int, int, int] | None = None,
    override_checksum: int | None = None,
) -> bytes:
    """Create a deterministic synthetic Mega Drive ROM image in memory."""
    rom = bytearray(0x0200 + len(payload))
    struct.pack_into(">I", rom, 0x0000, initial_ssp)
    struct.pack_into(">I", rom, 0x0004, initial_pc)
    struct.pack_into(">I", rom, 0x0068, level2_irq)
    struct.pack_into(">I", rom, 0x0070, level4_irq)
    struct.pack_into(">I", rom, 0x0078, level6_irq)
    if traps:
        for index, addr in traps.items():
            struct.pack_into(">I", rom, 0x0080 + index * 4, addr)

    _write_padded_ascii(rom, 0x0100, 16, "SEGA MEGA DRIVE")
    _write_padded_ascii(rom, 0x0110, 16, "(C)TEST 1991.AUG")
    _write_padded_ascii(rom, 0x0120, 48, "BARE KNUCKLE TEST")
    _write_padded_ascii(rom, 0x0150, 48, "STREETS OF RAGE TEST")
    _write_padded_ascii(rom, 0x0180, 14, "GM MK-0000 -00")
    _write_padded_ascii(rom, 0x0190, 16, "J6")

    rom[0x0200:] = payload
    struct.pack_into(">II", rom, 0x01A0, 0x00000000, len(rom) - 1)
    struct.pack_into(">II", rom, 0x01A8, 0x00FF0000, 0x00FFFFFF)

    if sram is not None:
        sram_type, sram_start, sram_end = sram
        rom[0x01B0:0x01B2] = b"RA"
        struct.pack_into(">H", rom, 0x01B2, sram_type)
        struct.pack_into(">II", rom, 0x01B4, sram_start, sram_end)
    else:
        _write_padded_ascii(rom, 0x01B0, 12, "")

    _write_padded_ascii(rom, 0x01F0, 16, "JUE")

    checksum = (
        override_checksum
        if override_checksum is not None
        else compute_rom_checksum(bytes(rom))
    )
    struct.pack_into(">H", rom, 0x018E, checksum)
    return bytes(rom)


def test_inspect_rom_parses_header_vectors_and_preserves_file(tmp_path: Path) -> None:
    rom_bytes = _build_synthetic_rom(
        traps={0: 0x00000220, 15: 0x00FF1234},
        sram=None,
    )
    rom_path = tmp_path / "synthetic.md"
    rom_path.write_bytes(rom_bytes)
    original_sha256 = hashlib.sha256(rom_bytes).hexdigest()

    report = inspect_rom(rom_path)

    assert report.filename == "synthetic.md"
    assert report.size_bytes == len(rom_bytes)
    assert report.sha256 == original_sha256
    assert rom_path.read_bytes() == rom_bytes
    assert hashlib.sha256(rom_path.read_bytes()).hexdigest() == original_sha256

    assert report.header.console == "SEGA MEGA DRIVE"
    assert report.header.copyright == "(C)TEST 1991.AUG"
    assert report.header.domestic_title == "BARE KNUCKLE TEST"
    assert report.header.overseas_title == "STREETS OF RAGE TEST"
    assert report.header.serial == "GM MK-0000 -00"
    assert report.header.io_devices == "J6"
    assert report.header.rom_start == 0x00000000
    assert report.header.rom_end == len(rom_bytes) - 1
    assert report.header.ram_start == 0x00FF0000
    assert report.header.ram_end == 0x00FFFFFF
    assert report.header.sram_present is False
    assert report.header.sram_type is None
    assert report.header.sram_start is None
    assert report.header.sram_end is None
    assert report.header.region == "JUE"
    assert report.header.checksum_valid is True
    assert report.header.declared_checksum == report.header.computed_checksum

    assert report.vectors.initial_ssp.address == 0x00FFFE00
    assert report.vectors.initial_ssp.classification == "wram"
    assert report.vectors.initial_pc.address == 0x00000200
    assert report.vectors.initial_pc.classification == "rom"
    assert report.vectors.level2_ext_irq.classification == "rom"
    assert report.vectors.level4_hblank_irq.classification == "wram"
    assert report.vectors.level6_vblank_irq.classification == "rom"
    assert len(report.vectors.traps) == 16
    assert report.vectors.traps[0].offset == 0x0080
    assert report.vectors.traps[0].classification == "rom"
    assert report.vectors.traps[1].classification == "zero"
    assert report.vectors.traps[15].offset == 0x00BC
    assert report.vectors.traps[15].classification == "wram"


def test_inspect_rom_detects_invalid_checksum_and_odd_length_payload(
    tmp_path: Path,
) -> None:
    odd_payload = b"\x12\x34\x56"
    rom_bytes = _build_synthetic_rom(payload=odd_payload, override_checksum=0xDEAD)
    rom_path = tmp_path / "bad_checksum.bin"
    rom_path.write_bytes(rom_bytes)

    report = inspect_rom(rom_path)

    expected_sum = (0x1234 + 0x5600) & 0xFFFF
    assert report.header.computed_checksum == expected_sum
    assert report.header.declared_checksum == 0xDEAD
    assert report.header.checksum_valid is False


def test_inspect_rom_parses_sram_header_when_present(tmp_path: Path) -> None:
    rom_bytes = _build_synthetic_rom(sram=(0xF820, 0x00200001, 0x0020FFFF))
    rom_path = tmp_path / "with_sram.bin"
    rom_path.write_bytes(rom_bytes)

    report = inspect_rom(rom_path)

    assert report.header.sram_present is True
    assert report.header.sram_type == 0xF820
    assert report.header.sram_start == 0x00200001
    assert report.header.sram_end == 0x0020FFFF


def test_classify_vector_address_variants() -> None:
    rom_size = 0x00080000
    assert classify_vector_address(0, rom_size) == "zero"
    assert classify_vector_address(0x00000200, rom_size) == "rom"
    assert classify_vector_address(0x0007FFFE, rom_size) == "rom"
    assert classify_vector_address(0x00080000, rom_size) == "other"
    assert classify_vector_address(0x00FF0000, rom_size) == "wram"
    assert classify_vector_address(0x00FFFFFF, rom_size) == "wram"
    assert classify_vector_address(0x01000000, rom_size) == "other"


def test_mmio_scan_respects_two_byte_alignment(tmp_path: Path) -> None:
    payload = bytearray(b"\x00" * 512)
    # Place every target MMIO address once at an even (2-byte aligned) offset.
    cursor = 0
    for _, addr in MMIO_ADDRESSES:
        struct.pack_into(">I", payload, cursor, addr)
        cursor += 6

    # Place additional unaligned (odd offset) copies of VDP Control and YM2612
    # that must NOT be counted by the 2-byte aligned scanner.
    struct.pack_into(">I", payload, cursor + 1, 0x00C00004)
    struct.pack_into(">I", payload, cursor + 7, 0x00A04000)

    # Add a second aligned VDP Control occurrence to check count > 1.
    struct.pack_into(">I", payload, cursor + 16, 0x00C00004)

    rom_bytes = _build_synthetic_rom(payload=bytes(payload))
    rom_path = tmp_path / "mmio.bin"
    rom_path.write_bytes(rom_bytes)

    report = inspect_rom(rom_path)
    counts = {match.name: match.count for match in report.mmio_matches}

    assert set(counts) == {name for name, _ in MMIO_ADDRESSES}
    assert counts["vdp_control"] == 2
    assert counts["ym2612"] == 1
    for name, _ in MMIO_ADDRESSES:
        if name != "vdp_control":
            assert counts[name] == 1


def test_entropy_buckets_classify_zero_mid_and_high_blocks(tmp_path: Path) -> None:
    # Header occupies the first 512 bytes of block 0; pad block 0 with zeros so its
    # Shannon entropy stays well below 4.5 (low-entropy bucket).
    block0_tail = b"\x00" * (ENTROPY_BLOCK_SIZE - 0x0200)
    # 32 distinct symbols repeated uniformly -> log2(32) == 5.0 bits/byte (mid).
    block1 = bytes(range(32)) * (ENTROPY_BLOCK_SIZE // 32)
    # Deterministic pseudo-random block -> ~7.98 bits/byte (high >= 7.0).
    block2 = random.Random(42).randbytes(ENTROPY_BLOCK_SIZE)

    rom_bytes = _build_synthetic_rom(payload=block0_tail + block1 + block2)
    assert len(rom_bytes) == 3 * ENTROPY_BLOCK_SIZE

    rom_path = tmp_path / "entropy.bin"
    rom_path.write_bytes(rom_bytes)

    report = inspect_rom(rom_path)

    assert report.entropy.block_size == ENTROPY_BLOCK_SIZE
    assert report.entropy.total_blocks == 3
    assert report.entropy.low_entropy_blocks == 1
    assert report.entropy.mid_entropy_blocks == 1
    assert report.entropy.high_entropy_blocks == 1
    assert 4.5 <= report.entropy.overall_entropy <= 8.0
    assert report.entropy.zero_byte_ratio == pytest.approx(
        rom_bytes.count(b"\x00") / len(rom_bytes)
    )
    assert shannon_entropy(b"\x00" * 64) == 0.0
    assert shannon_entropy(b"") == 0.0


def test_cli_json_and_text_modes(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    rom_bytes = _build_synthetic_rom(
        sram=(0xF820, 0x00200001, 0x0020FFFF),
        traps={2: 0x00000210},
    )
    rom_path = tmp_path / "cli_rom.bin"
    rom_path.write_bytes(rom_bytes)

    assert main(["--json", str(rom_path)]) == 0
    json_out = json.loads(capsys.readouterr().out)
    assert json_out["filename"] == "cli_rom.bin"
    assert json_out["size_bytes"] == len(rom_bytes)
    assert json_out["header"]["checksum_valid"] is True
    assert json_out["header"]["sram_present"] is True
    assert json_out["vectors"]["initial_pc"]["classification"] == "rom"
    assert json_out["entropy"]["total_blocks"] == 1
    assert len(json_out["mmio_matches"]) == len(MMIO_ADDRESSES)

    assert main([str(rom_path)]) == 0
    text_out = capsys.readouterr().out
    assert "Filename: cli_rom.bin" in text_out
    assert "Overseas Title:    STREETS OF RAGE TEST" in text_out
    assert "valid" in text_out
    assert "SRAM:              present" in text_out
    assert "vdp_control" in text_out
    assert "Overall Entropy:" in text_out
    assert rom_path.read_bytes() == rom_bytes


def test_invalid_inputs_raise_value_error_and_cli_exits_two(tmp_path: Path) -> None:
    missing = tmp_path / "missing.bin"
    with pytest.raises(ValueError, match="does not exist"):
        inspect_rom(missing)

    with pytest.raises(SystemExit) as missing_exit:
        main([str(missing)])
    assert missing_exit.value.code == 2

    directory = tmp_path / "subdir"
    directory.mkdir()
    with pytest.raises(ValueError, match="not a regular file"):
        inspect_rom(directory)

    too_small = tmp_path / "tiny.bin"
    too_small.write_bytes(b"\x00" * 511)
    with pytest.raises(ValueError, match="512"):
        inspect_rom(too_small)

    with pytest.raises(SystemExit) as small_exit:
        main([str(too_small)])
    assert small_exit.value.code == 2


def test_minimum_512_byte_rom_succeeds(tmp_path: Path) -> None:
    rom_bytes = _build_synthetic_rom(payload=b"")
    assert len(rom_bytes) == 512
    rom_path = tmp_path / "min512.bin"
    rom_path.write_bytes(rom_bytes)

    report = inspect_rom(rom_path)

    assert report.size_bytes == 512
    assert report.header.computed_checksum == 0
    assert report.header.checksum_valid is True
    assert report.entropy.total_blocks == 1
