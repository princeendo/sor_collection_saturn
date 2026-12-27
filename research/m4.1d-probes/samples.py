"""The driver, the songs and the samples of the three cartridges, compared.

./invenv.sh python research/m4.1d-probes/samples.py
"""

from pathlib import Path

INPUTS = Path(__file__).resolve().parents[2] / "local/inputs"
NAMES = ("streets-of-rage-3-usa", "streets-of-rage-3-europe", "bare-knuckle-3-japan")
# Not in the game's column of m4.1a-sor3-ref.md's table of effects and voices ("Sound").
NOT_ASKED = (0x01, 0x03, 0x43, 0x44, 0x45, 0x46, 0x48, 0x51)
USA, EUROPE, JAPAN = ((INPUTS / f"{n}.md").read_bytes() for n in NAMES)


def sample(rom: bytes, n: int) -> bytes:
    """Bank $1D0000 + $8000 * (n / 16), entry n % 16: Z80 address, length."""
    bank = 0x1D0000 + (n >> 4) * 0x8000
    entry = bank + 4 * (n & 15)
    at = int.from_bytes(rom[entry : entry + 2], "little")
    length = int.from_bytes(rom[entry + 2 : entry + 4], "little")
    return rom[bank + at - 0x8000 : bank + at - 0x8000 + length] if at else b""


def played(data: bytes) -> int:
    """Bytes the DAC gets: one for each nibble, three for a nibble of 0."""
    return sum((3 if b >> 4 == 0 else 1) + (3 if b & 15 == 0 else 1) for b in data)


same = USA[0x1A8000:0x1D0000]
print("driver, Z80 program, songs, $1A8000-$1CFFFF the same in all three:", end=" ")
print(same == EUROPE[0x1A8000:0x1D0000] == JAPAN[0x1A8000:0x1D0000])
numbers = [n for n in range(0x60) if sample(USA, n)]
print(len(numbers), "samples:", " ".join(f"{n:02X}" for n in numbers))
other = [f"{n:02X}" for n in numbers if sample(USA, n) != sample(JAPAN, n)]
print("other data in Japan:", " ".join(other))
print("Europe as the USA:", all(sample(USA, n) == sample(EUROPE, n) for n in range(96)))
for name, rom in (("USA, Europe", USA), ("Japan", JAPAN)):
    packed = sum(len(sample(rom, n)) for n in numbers)
    whole = sum(played(sample(rom, n)) for n in numbers)
    print(f"{name}: {packed:,} B, {whole:,} B as 8-bit samples", end="")
    print(f"; longest {max(played(sample(rom, n)) for n in numbers):,}")
    rest = sum(played(sample(rom, n)) for n in numbers if n not in NOT_ASKED)
    print(f"  without {' '.join(f'{n:02X}' for n in NOT_ASKED)}: {rest:,} B")
