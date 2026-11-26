"""Band levels and attack strength of audio renderings (EXP-0029 calibration).

For each 16-bit stereo input (WAV, or raw with NAME@RATE), the mono signal
is split with one-pole filters into bass (< 150 Hz), low-mid (150-600 Hz),
mid (600-2,500 Hz) and high (> 2,500 Hz) bands. The script prints each band's
RMS level in dB, and "punch": the mean rise in 10 ms loudness at note onsets,
summed over rises of more than 3 dB. Inputs may be trimmed with
NAME@RATE@START_S@LENGTH_S. It needs no third-party packages.
"""

from __future__ import annotations

import argparse
import math
import sys
from collections.abc import Sequence
from itertools import pairwise
from pathlib import Path

from tools.audio.compare_audio import read_stereo


def lowpass(samples: Sequence[float], rate: int, cutoff: float) -> list[float]:
    """Two cascaded one-pole low-pass filters."""
    a = 1.0 - math.exp(-2.0 * math.pi * cutoff / rate)
    out = []
    y1 = y2 = 0.0
    for x in samples:
        y1 += a * (x - y1)
        y2 += a * (y1 - y2)
        out.append(y2)
    return out


def db(values: Sequence[float]) -> float:
    mean = sum(values) / len(values)
    energy = sum((v - mean) ** 2 for v in values) / len(values)
    return 10.0 * math.log10(energy + 1.0)


def punch(samples: Sequence[float], rate: int) -> float:
    size = int(rate * 0.010)
    loud = []
    for start in range(0, len(samples) - size + 1, size):
        chunk = samples[start : start + size]
        mean = sum(chunk) / size
        loud.append(10.0 * math.log10(sum((v - mean) ** 2 for v in chunk) / size + 1.0))
    rises = [b - a for a, b in pairwise(loud) if b - a > 3.0]
    return sum(rises) / max(1, len(loud)) * 100.0


def analyse(spec: str) -> tuple[str, dict[str, float]]:
    parts = spec.split("@")
    path = Path(parts[0])
    raw_rate = int(parts[1]) if len(parts) > 1 and parts[1] else None
    mono, rate = read_stereo(path, raw_rate)
    if len(parts) > 2:
        start = int(float(parts[2]) * rate)
        mono = mono[start : start + int(float(parts[3]) * rate)]
    x = [float(v) for v in mono]
    lows = {cut: lowpass(x, rate, cut) for cut in (150.0, 600.0, 2500.0)}
    result = {"all": db(x)}

    def band(upper: list[float], lower: list[float]) -> float:
        return db([a - b for a, b in zip(upper, lower, strict=True)])

    result["bass"] = db(lows[150.0])
    result["lowmid"] = band(lows[600.0], lows[150.0])
    result["mid"] = band(lows[2500.0], lows[600.0])
    result["high"] = band(x, lows[2500.0])
    result["punch"] = punch(x, rate)
    return path.name, result


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("inputs", nargs="+")
    args = parser.parse_args(argv)
    names = ("all", "bass", "lowmid", "mid", "high", "punch")
    print(f"{'input':42s} " + " ".join(f"{n:>7s}" for n in names))
    base: dict[str, float] | None = None
    for spec in args.inputs:
        try:
            name, result = analyse(spec)
        except (OSError, ValueError) as error:
            print(f"error: {error}", file=sys.stderr)
            return 1
        print(f"{name[:42]:42s} " + " ".join(f"{result[n]:7.1f}" for n in names))
        if base is None:
            base = result
        else:
            deltas = " ".join(f"{result[n] - base[n]:+7.1f}" for n in names)
            print(f"{'  vs first':42s} {deltas}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
