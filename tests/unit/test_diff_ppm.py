"""Synthetic unit tests for binary P6 PPM comparison and checkpoint dir diffs."""

from __future__ import annotations

import json
from pathlib import Path

import pytest

from tools.host_ref.mdrt.diff_ppm import (
    compare_checkpoint_dirs,
    compare_ppms,
    main,
    parse_ppm,
)


def _make_p6_bytes(
    width: int,
    height: int,
    pixels: bytes,
    *,
    header_comments: bool = False,
) -> bytes:
    if header_comments:
        header = (
            f"P6\n# generated test frame\n{width} # width\n{height}\n"
            f"# max channel\n255\n"
        ).encode("ascii")
    else:
        header = f"P6\n{width} {height}\n255\n".encode("ascii")
    return header + pixels


def _solid_rgb(width: int, height: int, rgb: tuple[int, int, int]) -> bytes:
    return bytes(rgb) * (width * height)


def test_parse_ppm_accepts_comments_and_rejects_malformed_inputs() -> None:
    pixels = bytes((10, 20, 30, 40, 50, 60))
    raw = _make_p6_bytes(2, 1, pixels, header_comments=True)
    parsed = parse_ppm(raw)
    assert parsed.width == 2
    assert parsed.height == 1
    assert parsed.maxval == 255
    assert parsed.pixels == pixels

    # Non-P6 magic
    with pytest.raises(ValueError, match="magic"):
        parse_ppm(b"P3\n1 1\n255\n1 2 3\n")

    # Wrong maxval
    with pytest.raises(ValueError, match="maxval"):
        parse_ppm(b"P6\n1 1\n15\n\x01\x02\x03")

    # Zero dimension
    with pytest.raises(ValueError, match="positive"):
        parse_ppm(b"P6\n0 1\n255\n")

    # Truncated pixel payload
    with pytest.raises(ValueError, match="payload size mismatch"):
        parse_ppm(b"P6\n2 1\n255\n\x01\x02\x03\x04\x05")

    # Trailing extra byte
    with pytest.raises(ValueError, match="payload size mismatch"):
        parse_ppm(b"P6\n1 1\n255\n\x01\x02\x03\x04")

    # Missing header token
    with pytest.raises(ValueError, match="unexpected end"):
        parse_ppm(b"P6\n1 1\n")


def test_compare_ppms_identical_and_differing_pixels(tmp_path: Path) -> None:
    left = tmp_path / "frame-0001.ppm"
    right = tmp_path / "frame-0001-copy.ppm"
    # 2x2 image = 4 pixels, 12 channel bytes
    base = bytes((0, 0, 0, 10, 20, 30, 40, 50, 60, 70, 80, 90))
    left.write_bytes(_make_p6_bytes(2, 2, base))
    right.write_bytes(_make_p6_bytes(2, 2, base, header_comments=True))

    same = compare_ppms(left, right)
    assert same.frame_name == "frame-0001.ppm"
    assert same.dimensions_match is True
    assert same.total_pixels == 4
    assert same.differing_pixels == 0
    assert same.exact_match_pct == pytest.approx(100.0)
    assert same.max_channel_diff == 0
    assert same.mean_abs_channel_error == pytest.approx(0.0)
    assert same.identical is True

    # Differ in 1 pixel: channel diffs (12, 0, 6) -> sum = 18 across 12 channels -> 1.5
    modified = bytes((12, 0, 6, 10, 20, 30, 40, 50, 60, 70, 80, 90))
    right.write_bytes(_make_p6_bytes(2, 2, modified))
    diff = compare_ppms(left, right)
    assert diff.dimensions_match is True
    assert diff.total_pixels == 4
    assert diff.differing_pixels == 1
    assert diff.exact_match_pct == pytest.approx(75.0)
    assert diff.max_channel_diff == 12
    assert diff.mean_abs_channel_error == pytest.approx(18 / 12)
    assert diff.identical is False


def test_compare_ppms_dimension_mismatch(tmp_path: Path) -> None:
    left = tmp_path / "a.ppm"
    right = tmp_path / "b.ppm"
    left.write_bytes(_make_p6_bytes(2, 2, _solid_rgb(2, 2, (1, 2, 3))))
    right.write_bytes(_make_p6_bytes(3, 2, _solid_rgb(3, 2, (1, 2, 3))))

    diff = compare_ppms(left, right)
    assert diff.dimensions_match is False
    assert diff.left_width == 2
    assert diff.left_height == 2
    assert diff.right_width == 3
    assert diff.right_height == 2
    assert diff.total_pixels == 6
    assert diff.differing_pixels == 6
    assert diff.exact_match_pct == pytest.approx(0.0)
    assert diff.max_channel_diff == 255
    assert diff.mean_abs_channel_error == pytest.approx(255.0)
    assert diff.identical is False


def test_compare_checkpoint_dirs_identifies_first_divergence_and_missing(
    tmp_path: Path,
) -> None:
    left_dir = tmp_path / "left"
    right_dir = tmp_path / "right"
    left_dir.mkdir()
    right_dir.mkdir()

    # Non-matching filename should be ignored
    (left_dir / "notes.ppm").write_bytes(b"ignored")

    px_a = _solid_rgb(2, 2, (5, 10, 15))
    px_b = _solid_rgb(2, 2, (5, 10, 25))
    for name in ("frame-0000.ppm", "frame-0001.ppm"):
        (left_dir / name).write_bytes(_make_p6_bytes(2, 2, px_a))
        (right_dir / name).write_bytes(_make_p6_bytes(2, 2, px_a))

    identical_report = compare_checkpoint_dirs(left_dir, right_dir)
    assert identical_report.missing_in_left == ()
    assert identical_report.missing_in_right == ()
    assert len(identical_report.frames) == 2
    assert identical_report.first_diverging_frame is None
    assert identical_report.overall_identical is True

    # Introduce pixel divergence at frame-0002 and missing frames after
    (left_dir / "frame-0002.ppm").write_bytes(_make_p6_bytes(2, 2, px_a))
    (right_dir / "frame-0002.ppm").write_bytes(_make_p6_bytes(2, 2, px_b))
    (left_dir / "frame-0003.ppm").write_bytes(_make_p6_bytes(2, 2, px_a))
    (right_dir / "frame-0004.ppm").write_bytes(_make_p6_bytes(2, 2, px_a))

    diverged = compare_checkpoint_dirs(left_dir, right_dir)
    assert diverged.missing_in_left == ("frame-0004.ppm",)
    assert diverged.missing_in_right == ("frame-0003.ppm",)
    assert [d.frame_name for d in diverged.frames] == [
        "frame-0000.ppm",
        "frame-0001.ppm",
        "frame-0002.ppm",
    ]
    assert diverged.first_diverging_frame == "frame-0002.ppm"
    assert diverged.overall_identical is False

    # If an earlier frame is missing, that missing frame is first_diverging_frame
    (right_dir / "frame-0001.ppm").unlink()
    missing_first = compare_checkpoint_dirs(left_dir, right_dir)
    assert missing_first.missing_in_right == ("frame-0001.ppm", "frame-0003.ppm")
    assert missing_first.first_diverging_frame == "frame-0001.ppm"
    assert missing_first.overall_identical is False


def test_cli_json_text_and_invalid_inputs(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    left_dir = tmp_path / "l"
    right_dir = tmp_path / "r"
    left_dir.mkdir()
    right_dir.mkdir()

    f1 = left_dir / "frame-0000.ppm"
    f2 = right_dir / "frame-0000.ppm"
    f1.write_bytes(_make_p6_bytes(2, 1, bytes((1, 2, 3, 4, 5, 6))))
    f2.write_bytes(_make_p6_bytes(2, 1, bytes((1, 2, 3, 14, 5, 6))))

    # File mode JSON
    assert main(["--json", str(f1), str(f2)]) == 0
    file_json = json.loads(capsys.readouterr().out)
    assert file_json["identical"] is False
    assert file_json["max_channel_diff"] == 10

    # Dir mode JSON
    assert main(["--json", str(left_dir), str(right_dir)]) == 0
    dir_json = json.loads(capsys.readouterr().out)
    assert dir_json["overall_identical"] is False
    assert dir_json["first_diverging_frame"] == "frame-0000.ppm"

    # Text modes
    assert main([str(f1), str(f2)]) == 0
    assert "DIFFER" in capsys.readouterr().out

    assert main([str(left_dir), str(right_dir)]) == 0
    assert "DIVERGED" in capsys.readouterr().out

    # Mismatched file vs dir
    with pytest.raises(SystemExit) as mismatch_exc:
        main([str(f1), str(right_dir)])
    assert mismatch_exc.value.code == 2

    # Missing path
    with pytest.raises(SystemExit) as missing_exc:
        main([str(tmp_path / "nope.ppm"), str(f2)])
    assert missing_exc.value.code == 2

    # Malformed PPM file
    bad = tmp_path / "bad.ppm"
    bad.write_bytes(b"not-a-ppm")
    with pytest.raises(SystemExit) as bad_exc:
        main([str(bad), str(f2)])
    assert bad_exc.value.code == 2
