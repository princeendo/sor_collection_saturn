"""Synthetic tests for the Satiator results-file reader (EXP-0035, Task 12)."""

from __future__ import annotations

import zlib
from pathlib import Path

import pytest

from tools.saturn import card_result
from tools.saturn.card_result import MAX_FILE_BYTES, check_probe, parse, probe_bytes


def seal(body: bytes) -> bytes:
    return body + f"END {zlib.crc32(body):08x}\n".encode("ascii")


def synthetic(frames: int = 6, histogram: bool = True) -> bytes:
    lines = ["SORB1 sor1-test dump,sample", "STEP 1234", "a report line"]
    for n in range(1, frames + 1):
        convert = 65535 if n == 3 else 100 * n
        lines.append(f"F {n} {1000 + n} {convert} {n % 2 + 1}")
    if histogram:
        lines += ["H 6001234 7", "H 00ff0 12"]
    return seal(("\n".join(lines) + "\n").encode("ascii"))


def test_parse_returns_frames_and_report() -> None:
    result = parse(synthetic())
    assert result.image == "sor1-test"
    assert result.flags == "dump,sample"
    assert result.report == ["STEP 1234", "a report line"]
    assert result.frames[0] == (1, 1001, 100, 2)
    assert result.frames[2] == (3, 1003, 65535, 2)
    assert len(result.frames) == 6
    assert result.histogram == {0x6001234: 7, 0xFF0: 12}


def test_changed_byte_is_rejected() -> None:
    data = bytearray(synthetic())
    data[data.index(b"1234")] ^= 1
    with pytest.raises(ValueError, match="wrong end line"):
        parse(bytes(data))


def test_changed_end_digit_is_rejected() -> None:
    data = bytearray(synthetic())
    data[-2] = ord("0") if data[-2] != ord("0") else ord("1")
    with pytest.raises(ValueError):
        parse(bytes(data))


def test_file_cut_before_end_line_is_rejected() -> None:
    data = synthetic()
    with pytest.raises(ValueError, match="missing end line"):
        parse(data[: data.rindex(b"END ")])
    with pytest.raises(ValueError, match="missing end line"):
        parse(data[:-5])  # cut inside the end line
    with pytest.raises(ValueError):
        parse(b"")


def test_wrong_first_line_tag() -> None:
    with pytest.raises(ValueError, match="first-line tag"):
        parse(seal(b"SORB2 img flags\nF 1 1 1 1\n"))
    with pytest.raises(ValueError, match="first-line tag"):
        parse(seal(b"SORB1\n"))


@pytest.mark.parametrize(
    "bad_line",
    ["F 1 2 3", "F 1 2 3 4 5", "F 1 -2 3 4", "F a 2 3 4", "H xyz 3", "H 10", "H 10 -1"],
)
def test_malformed_f_and_h_lines(bad_line: str) -> None:
    body = f"SORB1 img f\n{bad_line}\n".encode("ascii")
    with pytest.raises(ValueError, match="malformed"):
        parse(seal(body))


def test_frames_must_ascend_from_one() -> None:
    for frames in ("F 2 1 1 1\n", "F 1 1 1 1\nF 3 1 1 1\n", "F 1 1 1 1\nF 1 1 1 1\n"):
        with pytest.raises(ValueError, match="frame"):
            parse(seal(f"SORB1 img f\n{frames}".encode("ascii")))


def test_repeated_histogram_address_and_early_end() -> None:
    with pytest.raises(ValueError, match="repeated"):
        parse(seal(b"SORB1 img f\nH 10 1\nH 10 2\n"))
    with pytest.raises(ValueError, match="END before"):
        parse(seal(b"SORB1 img f\nEND 00000000\nF 1 1 1 1\n"))


def test_oversize_file_is_rejected() -> None:
    body = b"SORB1 img f\n" + b"x" * (MAX_FILE_BYTES + 1) + b"\n"
    with pytest.raises(ValueError, match="limit"):
        parse(seal(body))


def test_file_without_frames_parses() -> None:
    result = parse(seal(b"SORB1 img f\nonly a report\n"))
    assert result.frames == []
    assert result.report == ["only a report"]


def test_window_table_counts_skipped_convert_out() -> None:
    result = parse(synthetic(frames=6, histogram=False))
    table = card_result.window_table(result, (4, 6, 10))
    assert table == [
        # frames 1-4: step 1001..1004, convert 100, 200, skip, 400, vblanks 2+1+2+1
        "frames 1-4: n=4 step mean 1002.5 max 1004 convert mean 233.3 (n=3) vblanks 6",
        "frames 5-6: n=2 step mean 1005.5 max 1006 convert mean 550.0 (n=2) vblanks 3",
    ]


def test_cli_prints_table(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    path = tmp_path / "SORB0001.TXT"
    path.write_bytes(synthetic())
    assert card_result.main([str(path), "--windows", "3,6"]) == 0
    out = capsys.readouterr().out.splitlines()
    assert out[0] == "image sor1-test flags dump,sample"
    assert out[1].startswith(
        "frames 1-3: n=3 step mean 1002.0 max 1003 convert mean 150"
    )
    assert out[2].startswith("frames 4-6: n=3")


def test_cli_reports_damage_with_status_1(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    path = tmp_path / "bad.txt"
    path.write_bytes(synthetic()[:-10])
    assert card_result.main([str(path)]) == 1
    captured = capsys.readouterr()
    assert captured.out == ""
    assert captured.err.startswith("error: ")
    assert len(captured.err.splitlines()) == 1
    assert card_result.main([str(tmp_path / "absent.txt")]) == 1


# ---- the probe file ----


def test_probe_bytes_shape_and_first_block() -> None:
    data = probe_bytes()
    assert len(data) == 40960
    assert all(b == 0x0A or 0x20 <= b < 0x7F for b in data)
    assert data.count(b"\n") == 20
    # Block 0, byte i: 0x20 + ((i*7 + (i >> 8)) & 0xFF) % 95, the same formula
    # saturn/card/card_text.c uses (checked there against fixed values).
    first = bytearray(0x20 + ((i * 7 + (i >> 8)) & 0xFF) % 95 for i in range(2048))
    first[2047] = 0x0A
    assert data[:2048] == bytes(first)
    assert data[:16] == b" '.5<CJQX_fmt{#*"  # also fixed in tests/c/test_card_text.c
    assert data[19 * 2048 : 19 * 2048 + 16] == b"mt{#*18?FMT[bipw"
    assert probe_bytes(2) == data[:4096]


def probe_file(
    header: bytes = b"SORP1 test build fw 71\n", pattern: bytes | None = None
) -> bytes:
    return seal(header + (probe_bytes() if pattern is None else pattern))


def test_check_probe_accepts_good_file() -> None:
    check_probe(probe_file())


def test_check_probe_rejects_damage() -> None:
    with pytest.raises(ValueError, match="SORP1"):
        check_probe(probe_file(header=b"SORB1 x\n"))
    with pytest.raises(ValueError, match="SORP1"):
        check_probe(seal(b""))
    with pytest.raises(ValueError, match="expected"):
        check_probe(probe_file(pattern=probe_bytes(19)))
    changed = bytearray(probe_bytes())
    changed[5000] = ord("~") if changed[5000] != ord("~") else ord("}")
    with pytest.raises(ValueError, match="byte 5000"):
        check_probe(probe_file(pattern=bytes(changed)))
    good = probe_file()
    with pytest.raises(ValueError, match="end line"):
        check_probe(good[:-4])
    flipped = bytearray(good)
    flipped[100] ^= 1
    with pytest.raises(ValueError, match="end line"):
        check_probe(bytes(flipped))


# ---- truncation and the probe CLI (Task 12b) ----


def test_truncated_line_sets_flag_and_must_be_last() -> None:
    result = parse(seal(b"SORB1 img f\nreport\nF 1 1 1 1\nTRUNCATED\n"))
    assert result.truncated
    assert result.report == ["report"]
    assert result.frames == [(1, 1, 1, 1)]
    assert not parse(synthetic()).truncated
    with pytest.raises(ValueError, match="after TRUNCATED"):
        parse(seal(b"SORB1 img f\nTRUNCATED\nF 1 1 1 1\n"))


def test_cli_probe_flag(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    path = tmp_path / "SORP0001.TXT"
    path.write_bytes(probe_file(header=b"SORP1 card-probe abc1234\n"))
    assert card_result.main(["--probe", str(path)]) == 0
    out = capsys.readouterr().out
    assert out.startswith("probe OK: ")
    assert "SORP1 card-probe abc1234" in out
    path.write_bytes(probe_file()[:-3])
    assert card_result.main(["--probe", str(path)]) == 1
    assert capsys.readouterr().err.startswith("error: ")
    # A bench file is not a probe file, and the reverse.
    path.write_bytes(synthetic())
    assert card_result.main(["--probe", str(path)]) == 1
    path.write_bytes(probe_file())
    assert card_result.main([str(path)]) == 1
