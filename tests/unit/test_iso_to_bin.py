"""Synthetic unit tests for MODE1/2048 ISO to MODE1/2352 BIN/CUE conversion."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

import pytest

from tools.disc.iso_to_bin import (
    ISO_SECTOR_SIZE,
    RAW_SECTOR_SIZE,
    convert_iso_to_bin_cue,
    encode_mode1_sector,
    encode_msf_header,
    main,
    verify_mode1_bin,
    verify_mode1_sector,
)


def _synthetic_iso_bytes(sector_count: int) -> bytes:
    payload = bytearray(sector_count * ISO_SECTOR_SIZE)
    for lba in range(sector_count):
        base = lba * ISO_SECTOR_SIZE
        for offset in range(ISO_SECTOR_SIZE):
            payload[base + offset] = (lba * 37 + offset * 13 + 7) & 0xFF
    return bytes(payload)


def test_msf_bcd_rollover_boundaries() -> None:
    assert encode_msf_header(0) == bytes((0x00, 0x02, 0x00, 0x01))
    assert encode_msf_header(74) == bytes((0x00, 0x02, 0x74, 0x01))
    assert encode_msf_header(75) == bytes((0x00, 0x03, 0x00, 0x01))
    assert encode_msf_header(4350) == bytes((0x01, 0x00, 0x00, 0x01))


def test_encode_and_verify_single_and_multi_sector() -> None:
    raw = _synthetic_iso_bytes(4)
    for lba in range(4):
        user_data = raw[lba * ISO_SECTOR_SIZE : (lba + 1) * ISO_SECTOR_SIZE]
        sector = encode_mode1_sector(user_data, lba)
        assert len(sector) == RAW_SECTOR_SIZE
        assert sector[16:2064] == user_data
        verify_mode1_sector(sector, lba)


@pytest.mark.parametrize(
    "corrupt_offset",
    [
        0,  # Sync header
        13,  # MSF header
        16,  # First user byte
        1024,  # Mid user byte
        2063,  # Last user byte
        2064,  # EDC byte
        2070,  # Intermediate zero byte
        2076,  # P-parity byte
        2200,  # P-parity second half
        2248,  # Q-parity byte
        2351,  # Last Q-parity byte
    ],
)
def test_verify_mode1_sector_detects_single_bit_corruption(
    corrupt_offset: int,
) -> None:
    sector = bytearray(encode_mode1_sector(_synthetic_iso_bytes(1), 0))
    sector[corrupt_offset] ^= 0x01
    with pytest.raises(ValueError):
        verify_mode1_sector(bytes(sector), 0)


def test_convert_iso_to_bin_cue_outputs_deterministic_artifacts(
    tmp_path: Path,
) -> None:
    iso_bytes = _synthetic_iso_bytes(3)
    iso_path = tmp_path / "synthetic-disc.iso"
    iso_path.write_bytes(iso_bytes)
    original_hash = hashlib.sha256(iso_bytes).hexdigest()

    out_a = tmp_path / "out-a"
    out_b = tmp_path / "out-b"
    res_a = convert_iso_to_bin_cue(iso_path, out_a)
    res_b = convert_iso_to_bin_cue(iso_path, out_b)

    assert iso_path.read_bytes() == iso_bytes
    assert res_a.source_sha256 == original_hash
    assert res_a.sector_count == 3
    assert res_a.bin_bytes == 3 * RAW_SECTOR_SIZE
    assert res_a.bin_sha256 == res_b.bin_sha256
    assert res_a.cue_sha256 == res_b.cue_sha256

    bin_a = Path(res_a.bin_path)
    cue_a = Path(res_a.cue_path)
    assert bin_a.read_bytes() == Path(res_b.bin_path).read_bytes()
    assert verify_mode1_bin(bin_a, expected_sectors=3) == 3

    assert cue_a.read_text(encoding="ascii") == (
        'FILE "synthetic-disc.bin" BINARY\n'
        "  TRACK 01 MODE1/2352\n"
        "    INDEX 01 00:00:00\n"
    )
    sums_lines = Path(res_a.sha256sums_path).read_text(encoding="ascii").splitlines()
    assert sums_lines == [
        f"{hashlib.sha256(cue_a.read_bytes()).hexdigest()}  synthetic-disc.cue",
        f"{hashlib.sha256(bin_a.read_bytes()).hexdigest()}  synthetic-disc.bin",
    ]


def test_cli_json_and_text_modes(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    iso_path = tmp_path / "input.iso"
    iso_path.write_bytes(_synthetic_iso_bytes(2))
    out_dir = tmp_path / "pkg"

    rc = main(["--json", "--name", "custom-disc", str(iso_path), str(out_dir)])
    payload = json.loads(capsys.readouterr().out)
    assert rc == 0
    assert payload["sector_count"] == 2
    assert payload["bin_path"].endswith("custom-disc.bin")
    assert payload["cue_path"].endswith("custom-disc.cue")

    out_text = tmp_path / "pkg-text"
    rc_text = main([str(iso_path), str(out_text)])
    text = capsys.readouterr().out
    assert rc_text == 0
    assert "MODE1/2352" in text
    assert "BIN output:" in text


def test_cli_rejects_missing_empty_or_unaligned_iso(tmp_path: Path) -> None:
    with pytest.raises(SystemExit) as missing_exc:
        main([str(tmp_path / "missing.iso"), str(tmp_path / "out")])
    assert missing_exc.value.code == 2

    empty_iso = tmp_path / "empty.iso"
    empty_iso.write_bytes(b"")
    with pytest.raises(SystemExit) as empty_exc:
        main([str(empty_iso), str(tmp_path / "out")])
    assert empty_exc.value.code == 2

    unaligned_iso = tmp_path / "bad.iso"
    unaligned_iso.write_bytes(b"\x00" * (ISO_SECTOR_SIZE + 1))
    with pytest.raises(SystemExit) as unaligned_exc:
        main([str(unaligned_iso), str(tmp_path / "out")])
    assert unaligned_exc.value.code == 2
