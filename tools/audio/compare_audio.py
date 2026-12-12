"""Compare two renderings of the same route's audio (EXP-0028).

Both inputs are 16-bit stereo: a WAV file, or raw samples with --raw-rate.
Each is reduced to 10 ms windows of loudness (RMS in dB, mono, without the
window's DC offset) and
zero-crossing rate (a brightness measure). The script finds the time offset
that best aligns the loudness envelopes and reports Pearson correlations of
both measures, overall and per span of seconds. It needs no third-party
packages.
"""

from __future__ import annotations

import argparse
import math
import struct
import sys
from collections.abc import Sequence
from itertools import pairwise
from pathlib import Path

WINDOW_S = 0.010


def read_stereo(path: Path, raw_rate: int | None) -> tuple[list[int], int]:
    """Mono samples (left + right) and the sample rate."""
    data = path.read_bytes()
    if raw_rate is not None:
        rate = raw_rate
        body = data
    else:
        if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
            raise ValueError(f"{path}: not a WAV file")
        at = 12
        rate = 0
        body = b""
        while at + 8 <= len(data):
            tag = data[at : at + 4]
            size = int.from_bytes(data[at + 4 : at + 8], "little")
            if tag == b"fmt ":
                channels, rate = struct.unpack_from("<HI", data, at + 10)
                if channels != 2:
                    raise ValueError(f"{path}: expected stereo")
            elif tag == b"data":
                body = data[at + 8 : at + 8 + size]
            at += 8 + size + (size & 1)
    pairs = struct.unpack(f"<{len(body) // 2}h", body[: len(body) // 4 * 4])
    return [pairs[i] + pairs[i + 1] for i in range(0, len(pairs), 2)], rate


def windows(samples: Sequence[int], rate: int) -> tuple[list[float], list[float]]:
    """Per-window loudness in dB and zero-crossing rate."""
    size = int(rate * WINDOW_S)
    loud: list[float] = []
    zcr: list[float] = []
    for start in range(0, len(samples) - size + 1, size):
        raw = samples[start : start + size]
        # Remove the window's mean: a DC offset is not heard.
        mean = sum(raw) / size
        chunk = [v - mean for v in raw]
        energy = sum(v * v for v in chunk) / size
        loud.append(10.0 * math.log10(energy + 1.0))
        crossings = sum(1 for a, b in pairwise(chunk) if (a < 0) != (b < 0))
        zcr.append(crossings / size)
    return loud, zcr


def pearson(a: Sequence[float], b: Sequence[float]) -> float:
    n = min(len(a), len(b))
    if n < 2:
        return float("nan")
    ma = sum(a[:n]) / n
    mb = sum(b[:n]) / n
    cov = sum((a[i] - ma) * (b[i] - mb) for i in range(n))
    va = sum((a[i] - ma) ** 2 for i in range(n))
    vb = sum((b[i] - mb) ** 2 for i in range(n))
    return cov / math.sqrt(va * vb) if va > 0 and vb > 0 else float("nan")


def shifted(
    a: list[float], b: list[float], lag: int
) -> tuple[list[float], list[float]]:
    """Align b against a, b delayed by lag windows (negative: advanced)."""
    if lag >= 0:
        return a[: len(a) - lag] if lag else a, b[lag:]
    return a[-lag:], b


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--reference-raw-rate", type=int)
    parser.add_argument("--candidate-raw-rate", type=int)
    parser.add_argument("--max-lag-ms", type=int, default=200)
    parser.add_argument("--span-s", type=float, default=5.0)
    parser.add_argument(
        "--candidate-start-s",
        type=float,
        default=0.0,
        help="ignore the candidate before this time (e.g. console boot sounds)",
    )
    parser.add_argument(
        "--reference-skip-silence",
        action="store_true",
        help="with --skip-silence, also drop the reference's leading silence",
    )
    parser.add_argument(
        "--skip-silence",
        action="store_true",
        help="drop the candidate's leading windows quieter than 30 dB",
    )
    args = parser.parse_args(argv)
    try:
        ref, ref_rate = read_stereo(args.reference, args.reference_raw_rate)
        cand, cand_rate = read_stereo(args.candidate, args.candidate_raw_rate)
    except (OSError, ValueError, struct.error) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    ref_loud, ref_zcr = windows(ref, ref_rate)
    cand_loud, cand_zcr = windows(cand, cand_rate)
    first = int(args.candidate_start_s / WINDOW_S)
    cand_loud, cand_zcr = cand_loud[first:], cand_zcr[first:]
    if args.skip_silence:
        start = next((i for i, v in enumerate(cand_loud) if v > 30.0), 0)
        cand_loud, cand_zcr = cand_loud[start:], cand_zcr[start:]
        print(f"skipped {start * WINDOW_S:.2f} s of leading silence")
        if args.reference_skip_silence:
            start = next((i for i, v in enumerate(ref_loud) if v > 30.0), 0)
            ref_loud, ref_zcr = ref_loud[start:], ref_zcr[start:]
            print(
                f"skipped {start * WINDOW_S:.2f} s of the reference's leading silence"
            )
    max_lag = int(args.max_lag_ms / 1000 / WINDOW_S)
    best = max(
        range(-max_lag, max_lag + 1),
        key=lambda lag: pearson(*shifted(ref_loud, cand_loud, lag)),
    )
    ref_l, cand_l = shifted(ref_loud, cand_loud, best)
    ref_z, cand_z = shifted(ref_zcr, cand_zcr, best)
    print(
        f"reference {len(ref) / ref_rate:.2f} s at {ref_rate} Hz, "
        f"candidate {len(cand) / cand_rate:.2f} s at {cand_rate} Hz"
    )
    print(f"best lag {best * WINDOW_S * 1000:+.0f} ms")
    print(
        f"loudness r {pearson(ref_l, cand_l):.3f}, "
        f"brightness r {pearson(ref_z, cand_z):.3f}"
    )
    span = int(args.span_s / WINDOW_S)
    print("span(s)    loud_r  bright_r  ref_dB  cand_dB")
    for start in range(0, min(len(ref_l), len(cand_l)) - span + 1, span):
        a, b = ref_l[start : start + span], cand_l[start : start + span]
        za, zb = ref_z[start : start + span], cand_z[start : start + span]
        print(
            f"{start * WINDOW_S:5.0f}-{(start + span) * WINDOW_S:<4.0f} "
            f"{pearson(a, b):7.3f} {pearson(za, zb):9.3f} "
            f"{sum(a) / span:7.1f} {sum(b) / span:8.1f}"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
