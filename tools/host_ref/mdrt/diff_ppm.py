"""Compare binary P6 PPM frames and frame-checkpoint directories."""

from __future__ import annotations

import argparse
import json
import re
from collections.abc import Sequence
from dataclasses import asdict, dataclass
from pathlib import Path

_WHITESPACE_BYTES = frozenset(b" \t\r\n\v\f")
_FRAME_NAME_RE = re.compile(r"^frame-(\d+)\.ppm$")


@dataclass(frozen=True)
class PpmImage:
    """Decoded binary P6 PPM image."""

    width: int
    height: int
    maxval: int
    pixels: bytes


@dataclass(frozen=True)
class PpmDiff:
    """Pixel and channel comparison metrics for two PPM images."""

    frame_name: str
    left_width: int
    left_height: int
    right_width: int
    right_height: int
    dimensions_match: bool
    total_pixels: int
    differing_pixels: int
    exact_match_pct: float
    max_channel_diff: int
    mean_abs_channel_error: float
    identical: bool


@dataclass(frozen=True)
class DirDiffReport:
    """Comparison summary across two directories of ``frame-*.ppm`` files."""

    left_dir: str
    right_dir: str
    missing_in_left: tuple[str, ...]
    missing_in_right: tuple[str, ...]
    frames: tuple[PpmDiff, ...]
    first_diverging_frame: str | None
    overall_identical: bool


def _skip_ws_and_comments(data: bytes, pos: int) -> int:
    n = len(data)
    while pos < n:
        byte = data[pos]
        if byte in _WHITESPACE_BYTES:
            pos += 1
        elif byte == 0x23:  # '#'
            while pos < n and data[pos] not in (0x0A, 0x0D):
                pos += 1
        else:
            break
    return pos


def _read_header_token(data: bytes, pos: int) -> tuple[str, int]:
    pos = _skip_ws_and_comments(data, pos)
    n = len(data)
    if pos >= n:
        raise ValueError("unexpected end of PPM header")
    start = pos
    while pos < n:
        byte = data[pos]
        if byte in _WHITESPACE_BYTES or byte == 0x23:
            break
        pos += 1
    try:
        token = data[start:pos].decode("ascii", errors="strict")
    except UnicodeDecodeError as exc:
        raise ValueError("non-ASCII token in PPM header") from exc
    return token, pos


def _parse_positive_int(token: str, label: str) -> int:
    try:
        value = int(token, 10)
    except ValueError as exc:
        raise ValueError(f"invalid PPM {label}: {token!r}") from exc
    if value <= 0:
        raise ValueError(f"PPM {label} must be positive, got {value}")
    return value


def parse_ppm(data: bytes) -> PpmImage:
    """Parse a binary P6 PPM byte buffer with ``maxval == 255``."""
    magic, pos = _read_header_token(data, 0)
    if magic != "P6":
        raise ValueError(f"unsupported PPM magic {magic!r}; expected 'P6'")

    width_tok, pos = _read_header_token(data, pos)
    height_tok, pos = _read_header_token(data, pos)
    maxval_tok, pos = _read_header_token(data, pos)

    width = _parse_positive_int(width_tok, "width")
    height = _parse_positive_int(height_tok, "height")
    maxval = _parse_positive_int(maxval_tok, "maxval")
    if maxval != 255:
        raise ValueError(f"unsupported PPM maxval {maxval}; expected 255")

    if pos >= len(data) or data[pos] not in _WHITESPACE_BYTES:
        raise ValueError("missing whitespace separator after PPM maxval")
    pixels = data[pos + 1 :]

    expected_bytes = width * height * 3
    if len(pixels) != expected_bytes:
        raise ValueError(
            f"PPM pixel payload size mismatch: expected {expected_bytes} bytes, "
            f"got {len(pixels)}"
        )
    return PpmImage(width=width, height=height, maxval=maxval, pixels=pixels)


def read_ppm(path: Path) -> PpmImage:
    """Read and parse a binary P6 PPM file from ``path``."""
    if not path.is_file():
        raise ValueError(f"not a regular file: {path}")
    return parse_ppm(path.read_bytes())


def compare_ppms(left: Path, right: Path) -> PpmDiff:
    """Compare two binary P6 PPM files and return per-pixel/channel metrics."""
    left_img = read_ppm(left)
    right_img = read_ppm(right)
    frame_name = left.name

    if (left_img.width, left_img.height) != (right_img.width, right_img.height):
        max_pixels = max(
            left_img.width * left_img.height,
            right_img.width * right_img.height,
        )
        return PpmDiff(
            frame_name=frame_name,
            left_width=left_img.width,
            left_height=left_img.height,
            right_width=right_img.width,
            right_height=right_img.height,
            dimensions_match=False,
            total_pixels=max_pixels,
            differing_pixels=max_pixels,
            exact_match_pct=0.0,
            max_channel_diff=255,
            mean_abs_channel_error=255.0,
            identical=False,
        )

    total_pixels = left_img.width * left_img.height
    lp = left_img.pixels
    rp = right_img.pixels
    if lp == rp:
        return PpmDiff(
            frame_name=frame_name,
            left_width=left_img.width,
            left_height=left_img.height,
            right_width=right_img.width,
            right_height=right_img.height,
            dimensions_match=True,
            total_pixels=total_pixels,
            differing_pixels=0,
            exact_match_pct=100.0,
            max_channel_diff=0,
            mean_abs_channel_error=0.0,
            identical=True,
        )

    differing_pixels = 0
    max_diff = 0
    total_abs_error = 0
    for idx in range(0, len(lp), 3):
        dr = abs(lp[idx] - rp[idx])
        dg = abs(lp[idx + 1] - rp[idx + 1])
        db = abs(lp[idx + 2] - rp[idx + 2])
        if dr or dg or db:
            differing_pixels += 1
            pixel_max = max(dr, dg, db)
            if pixel_max > max_diff:
                max_diff = pixel_max
            total_abs_error += dr + dg + db

    exact_match_pct = ((total_pixels - differing_pixels) / total_pixels) * 100.0
    mean_abs_channel_error = total_abs_error / (total_pixels * 3)
    return PpmDiff(
        frame_name=frame_name,
        left_width=left_img.width,
        left_height=left_img.height,
        right_width=right_img.width,
        right_height=right_img.height,
        dimensions_match=True,
        total_pixels=total_pixels,
        differing_pixels=differing_pixels,
        exact_match_pct=exact_match_pct,
        max_channel_diff=max_diff,
        mean_abs_channel_error=mean_abs_channel_error,
        identical=False,
    )


def _frame_sort_key(name: str) -> tuple[int, int, str]:
    match = _FRAME_NAME_RE.match(name)
    if match is not None:
        return (0, int(match.group(1)), name)
    return (1, 0, name)


def _discover_frames(directory: Path) -> dict[str, Path]:
    if not directory.is_dir():
        raise ValueError(f"not a directory: {directory}")
    return {path.name: path for path in directory.glob("frame-*.ppm") if path.is_file()}


def compare_checkpoint_dirs(left_dir: Path, right_dir: Path) -> DirDiffReport:
    """Compare ``frame-*.ppm`` checkpoints across two directories."""
    left_frames = _discover_frames(left_dir)
    right_frames = _discover_frames(right_dir)

    all_names = sorted(left_frames.keys() | right_frames.keys(), key=_frame_sort_key)
    missing_in_left = tuple(name for name in all_names if name not in left_frames)
    missing_in_right = tuple(name for name in all_names if name not in right_frames)

    diffs: list[PpmDiff] = []
    first_diverging: str | None = None
    for name in all_names:
        left_path = left_frames.get(name)
        right_path = right_frames.get(name)
        if left_path is None or right_path is None:
            if first_diverging is None:
                first_diverging = name
            continue
        diff = compare_ppms(left_path, right_path)
        diffs.append(diff)
        if not diff.identical and first_diverging is None:
            first_diverging = name

    overall_identical = (
        not missing_in_left and not missing_in_right and first_diverging is None
    )
    return DirDiffReport(
        left_dir=str(left_dir),
        right_dir=str(right_dir),
        missing_in_left=missing_in_left,
        missing_in_right=missing_in_right,
        frames=tuple(diffs),
        first_diverging_frame=first_diverging,
        overall_identical=overall_identical,
    )


def format_ppm_diff(diff: PpmDiff) -> str:
    """Format a single ``PpmDiff`` summary for human reading."""
    status = "IDENTICAL" if diff.identical else "DIFFER"
    dims = (
        f"{diff.left_width}x{diff.left_height}"
        if diff.dimensions_match
        else (
            f"{diff.left_width}x{diff.left_height} != "
            f"{diff.right_width}x{diff.right_height}"
        )
    )
    return (
        f"{diff.frame_name}: {status} ({dims}, "
        f"{diff.differing_pixels}/{diff.total_pixels} differing px, "
        f"{diff.exact_match_pct:.2f}% match, "
        f"max_diff={diff.max_channel_diff}, "
        f"mean_err={diff.mean_abs_channel_error:.4f})"
    )


def format_dir_report(report: DirDiffReport) -> str:
    """Format a ``DirDiffReport`` summary for human reading."""
    lines = [
        f"Left dir:  {report.left_dir}",
        f"Right dir: {report.right_dir}",
        f"Overall:   {'IDENTICAL' if report.overall_identical else 'DIVERGED'}",
        f"First div: {report.first_diverging_frame or 'none'}",
    ]
    if report.missing_in_left:
        lines.append(f"Missing in left:  {', '.join(report.missing_in_left)}")
    if report.missing_in_right:
        lines.append(f"Missing in right: {', '.join(report.missing_in_right)}")
    for diff in report.frames:
        lines.append(f"  {format_ppm_diff(diff)}")
    return "\n".join(lines)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Compare two binary P6 PPM images or frame-* checkpoint dirs."
    )
    parser.add_argument(
        "--json",
        action="store_true",
        dest="as_json",
        help="emit machine-readable JSON",
    )
    parser.add_argument("left", type=Path, help="left PPM file or checkpoint directory")
    parser.add_argument(
        "right", type=Path, help="right PPM file or checkpoint directory"
    )
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    left: Path = args.left
    right: Path = args.right

    if not left.exists():
        parser.error(f"left path does not exist: {left}")
    if not right.exists():
        parser.error(f"right path does not exist: {right}")

    try:
        if left.is_dir() and right.is_dir():
            dir_report = compare_checkpoint_dirs(left, right)
            if args.as_json:
                print(json.dumps(asdict(dir_report), indent=2))
            else:
                print(format_dir_report(dir_report))
            return 0
        if left.is_file() and right.is_file():
            file_diff = compare_ppms(left, right)
            if args.as_json:
                print(json.dumps(asdict(file_diff), indent=2))
            else:
                print(format_ppm_diff(file_diff))
            return 0
    except (OSError, ValueError) as error:
        parser.error(str(error))

    parser.error("LEFT and RIGHT must both be regular files or both be directories")
    return 2  # pragma: no cover


if __name__ == "__main__":
    raise SystemExit(main())
