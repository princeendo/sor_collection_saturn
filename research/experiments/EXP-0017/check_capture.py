"""Check a muted PCM diagnostic capture against its complete expected stream."""

from __future__ import annotations

import argparse
import wave
from array import array
from pathlib import Path
from statistics import fmean

SAMPLE_RATE = 44100
PAGE_SAMPLES = 4096
STREAM_PAGES = 72
ACTIVITY_THRESHOLD = 256
MAX_RELATIVE_ERROR = 0.01


def expected_samples() -> array[int]:
    samples = array("h")
    for page in range(STREAM_PAGES):
        step = 43 + 2 * page
        for index in range(PAGE_SAMPLES):
            phase = (index * step) % PAGE_SAMPLES
            samples.append(4 * min(phase, PAGE_SAMPLES - phase) - PAGE_SAMPLES)
    return samples


def check_capture(path: Path) -> None:
    with wave.open(str(path), "rb") as wav:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (
            SAMPLE_RATE,
            2,
            2,
        ):
            raise ValueError("expected 44.1 kHz stereo signed 16-bit PCM")
        samples = array("h", wav.readframes(wav.getnframes()))

    left, right = samples[::2], samples[1::2]
    end = next(
        (
            i + 1
            for i in range(len(left) - 1, -1, -1)
            if max(abs(left[i]), abs(right[i])) > ACTIVITY_THRESHOLD
        ),
        0,
    )
    reference = expected_samples()
    start = end - len(reference)
    if start < 0 or len(left) - end < SAMPLE_RATE // 4:
        raise ValueError("expected the full stream followed by 0.25 s of silence")

    # Every reference page has zero mean. Fit only gain and DC offset.
    ref_energy = sum(sample * sample for sample in reference)
    ref_peak = max(map(abs, reference))
    print(
        f"{path}: {STREAM_PAGES} pages, {len(reference)} samples per channel, "
        f"start sample {start} ({start / SAMPLE_RATE:.6f} s)"
    )
    for name, channel in (("left", left), ("right", right)):
        actual = channel[start:end]
        dc = fmean(actual)
        gain = sum(a * b for a, b in zip(actual, reference, strict=True)) / ref_energy
        error = max(
            abs(a - (gain * b + dc)) for a, b in zip(actual, reference, strict=True)
        )
        limit = MAX_RELATIVE_ERROR * gain * ref_peak
        print(
            f"  {name}: gain {gain:.6f}, DC {dc:.2f}, "
            f"max error {error:.2f} / {limit:.2f}"
        )
        if gain <= 0 or error > limit:
            raise ValueError(f"{name} channel diverges from the reference")
    print("  PASS")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("captures", metavar="WAV", nargs="+", type=Path)
    args = parser.parse_args()
    try:
        for path in args.captures:
            check_capture(path)
    except (ValueError, OSError, wave.Error) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
