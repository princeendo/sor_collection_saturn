"""High-level model of the Streets of Rage (World) Z80 DAC sample driver.

The 68000 uploads a small Z80 program and its samples into Z80 RAM, then
posts a request ``$81 + index`` at ``$1FFF``. The driver (EXP-0020):

1. reads a 5-byte entry at ``$019B + 5 * index``: sample pointer, byte
   length, and a delay count for the output rate;
2. copies the sample's first 16 bytes to ``$001E`` as a delta table;
3. starts the DAC value at ``$80`` and walks the remaining bytes, high
   nibble first. A nonzero nibble ``n`` adds ``table[n]`` (mod 256), stores
   it at ``$002E`` as the last delta, and writes the DAC. A zero nibble
   writes ``table[0]`` more samples, each adding the last delta again
   (``table[0] == 0`` repeats 256 times).

The last delta at ``$002E`` persists between samples. Requests ``$8A`` and
above read a table from the banked ROM window; this model covers
``$81`` to ``$89``.
"""

from __future__ import annotations

import argparse
import itertools
import struct
import sys
import wave
from dataclasses import dataclass
from pathlib import Path

TABLE_BASE = 0x019B
DELTA_TABLE = 0x001E
LAST_DELTA = 0x002E
REQUEST_FIRST = 0x81
LOCAL_SAMPLES = 9


@dataclass(frozen=True)
class SampleEntry:
    index: int
    pointer: int
    length: int
    delay: int


def entries(zram: bytes) -> list[SampleEntry]:
    out = []
    for i in range(LOCAL_SAMPLES):
        ptr, length, delay = struct.unpack_from("<HHB", zram, TABLE_BASE + 5 * i)
        out.append(SampleEntry(i, ptr, length, delay))
    return out


@dataclass
class DacState:
    last_delta: int


@dataclass(frozen=True)
class DacWrite:
    value: int
    # Code path: "H"/"L" for a nonzero high/low nibble; "H0f"/"L0f" for the
    # first and "H0r"/"L0r" for later repeats of a zero nibble.
    path: str


# Z80 T-states between consecutive DAC writes, excluding the 13 T-states per
# delay count of the DJNZ loop, keyed by (previous path, next path). Measured
# against Genesis Plus GX in EXP-0020 (2.6% of intervals are longer while
# the 68000 holds the Z80 bus).
PERIOD_BASE = {
    ("H", "L"): 194,
    ("L", "H"): 238,
    ("H", "L0f"): 218,
    ("L", "H0f"): 266,
    ("H0r", "L"): 218,
    ("L0r", "H"): 266,
    ("H0r", "L0f"): 242,
    ("L0r", "H0f"): 294,
}
REPEAT_PERIOD_BASE = 219
DJNZ_T = 13


def period_t(prev: str, nxt: str, delay: int) -> int:
    """Z80 T-states from one DAC write to the next."""
    if nxt.endswith("r"):
        base = REPEAT_PERIOD_BASE
    else:
        base = PERIOD_BASE[(prev.replace("0f", "0r"), nxt)]
    return base + DJNZ_T * delay


def decode_writes(zram: bytes, index: int, state: DacState) -> list[DacWrite]:
    """Return the DAC writes the driver makes for one request."""
    entry = entries(zram)[index]
    if entry.length == 0:
        return []
    table = zram[entry.pointer : entry.pointer + 16]
    data = zram[entry.pointer + 16 : entry.pointer + entry.length]
    value = 0x80
    out: list[DacWrite] = []

    def nibble(n: int, half: str) -> None:
        nonlocal value
        if n != 0:
            state.last_delta = table[n]
            value = (value + state.last_delta) & 0xFF
            out.append(DacWrite(value, half))
            return
        repeats = table[0] or 256
        for i in range(repeats):
            value = (value + state.last_delta) & 0xFF
            out.append(DacWrite(value, half + ("0f" if i == 0 else "0r")))

    for byte in data:
        nibble(byte >> 4, "H")
        nibble(byte & 0x0F, "L")
    return out


def decode(zram: bytes, index: int, state: DacState) -> list[int]:
    """Return the DAC values the driver writes for one request."""
    return [w.value for w in decode_writes(zram, index, state)]


def write_times_t(writes: list[DacWrite], delay: int) -> list[int]:
    """Z80 T-state offset of each write from the first, without bus stalls."""
    times = [0] if writes else []
    for prev, nxt in itertools.pairwise(writes):
        times.append(times[-1] + period_t(prev.path, nxt.path, delay))
    return times


def write_wav(path: Path, values: list[int], rate: int) -> None:
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(1)
        w.setframerate(rate)
        w.writeframes(bytes(values))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("zram", type=Path, help="8 KiB Z80 RAM image after upload")
    parser.add_argument("--wav-dir", type=Path)
    parser.add_argument("--rate", type=int, default=17000)
    args = parser.parse_args(argv)
    zram = args.zram.read_bytes()
    for entry in entries(zram):
        values = decode(zram, entry.index, DacState(0))
        print(
            f"${REQUEST_FIRST + entry.index:02X} ptr=${entry.pointer:04X} "
            f"len={entry.length} delay={entry.delay} samples={len(values)}"
        )
        if args.wav_dir is not None and values:
            args.wav_dir.mkdir(parents=True, exist_ok=True)
            name = f"sample-{REQUEST_FIRST + entry.index:02x}.wav"
            write_wav(args.wav_dir / name, values, args.rate)
    return 0


if __name__ == "__main__":
    sys.exit(main())
