"""Streets of Rage 2 DAC samples to 8-bit PCM (M2.1b, ``SFX.PAK``).

The Z80 driver plays a sample as a 16-byte delta table and then nibbles:
each nonzero nibble adds its table entry to the DAC value (from $80), a zero
nibble repeats the last delta ``table[0]`` times (0: 256). The time from one
write to the next depends on the two writes' code paths plus 13 T-states per
delay count (EXP-0020). This is the decode of ``tools/host_ref/mdrt/md_dac.c``
(``lookup``, ``dac_next``, ``dac_period_t``) in Python; ``dac_ref.c`` there
prints the C model's writes so the gate can compare them.

A request ``$81 + i`` names entry ``i`` of a table in Z80 RAM, or for
``i >= 9`` a table in the cartridge window (``($1FF8)``, bank ``($1FFA)``),
the window stepping 32 KiB on per whole bank of the counts list the driver's
code points at. ``zram`` is the Z80 RAM as a run leaves it after boot
(``run_mdrt --zram-final``).
"""

from __future__ import annotations

from dataclasses import dataclass

REQUEST_FIRST = 0x81
WINDOWED_FIRST = 5
BANKED_FIRST = 9
MCLK_PER_T = 15
Z80_HZ = 53693175 / MCLK_PER_T
WINDOW = 0x8000
BANK_SIZE = 0x8000
MAX_BANK_STEPS = 16

PATH_H, PATH_L, PATH_H0F, PATH_L0F, PATH_H0R, PATH_L0R, PATH_NONE = range(7)


def period_t(prev: int, nxt: int, delay: int) -> int:
    """T-states from one write to the next (md_dac.c dac_period_t)."""
    if nxt in (PATH_H0R, PATH_L0R):
        base = 219
    else:
        prev_low = prev in (PATH_L, PATH_L0F, PATH_L0R)
        prev_repeat = prev not in (PATH_H, PATH_L)
        first_repeat = nxt in (PATH_H0F, PATH_L0F)
        if not prev_low:
            base = (
                (242 if first_repeat else 218)
                if prev_repeat
                else (218 if first_repeat else 194)
            )
        else:
            base = (
                (294 if first_repeat else 266)
                if prev_repeat
                else (266 if first_repeat else 238)
            )
    return base + 13 * delay


def _find_code(zram: bytes, pattern: bytes, care: bytes) -> int:
    n = len(pattern)
    for a in range(0x30, 0x100 - n + 1):
        if all(not c or zram[a + i] == pattern[i] for i, (c) in enumerate(care)):
            return a
    return -1


def _rd16(z: bytes, a: int) -> int:
    return z[a] | z[a + 1] << 8


@dataclass(frozen=True)
class Play:
    request: int
    rom: int | None  # cartridge address of the delta table, None in Z80 RAM
    zaddr: int  # Z80 address of the delta table
    length: int  # bytes, delta table included
    delay: int
    body: bytes  # the delta table and data


def lookup(zram: bytes, rom: bytes, request: int) -> Play | None:
    """The sample a request plays, or None (stop, empty or unreadable)."""
    iy = _find_code(
        zram, bytes([0xFD, 0x21, 0, 0, 0xFE, 0x05]), bytes([1, 1, 0, 0, 1, 1])
    )
    ix = _find_code(
        zram,
        bytes([0x2A, 0xFA, 0x1F, 0xDD, 0x21, 0, 0, 0xDD, 0xBE, 0x00]),
        bytes([1, 1, 1, 1, 1, 0, 0, 1, 1, 1]),
    )
    table = _rd16(zram, iy + 2) if iy >= 0 else 0x019B
    a = request - REQUEST_FIRST
    relative = False
    window = _rd16(zram, 0x1FFA)
    if a >= WINDOWED_FIRST:
        if a >= BANKED_FIRST:
            table = _rd16(zram, 0x1FF8)
            a -= BANKED_FIRST
            relative = True
        if ix >= 0:
            counts = _rd16(zram, ix + 5)
            step = 0
            while True:
                c = zram[(counts + step) & 0x1FFF]
                if a < c:
                    break
                step += 1
                if step > MAX_BANK_STEPS:
                    return None
                t = window + 0x8000
                window = (t & 0xFFFF) + (t >> 16)
                a -= c
    bank = (window & 0xFF) << 16 | (window & 0x8000)
    mapped = rom[bank : bank + BANK_SIZE] if bank + BANK_SIZE <= len(rom) else None
    entry = []
    for i in range(5):
        z = (table + 5 * a + i) & 0xFFFF
        if z < 0x4000:
            entry.append(zram[z & 0x1FFF])
        elif z >= WINDOW and mapped is not None:
            entry.append(mapped[z - WINDOW])
        else:
            return None
    ptr = entry[0] | entry[1] << 8
    if relative:
        ptr = (ptr + _rd16(zram, 0x1FF8)) & 0xFFFF
    length = entry[2] | entry[3] << 8
    delay = entry[4]
    if length <= 16:
        return None
    end = ptr + length
    if end <= 0x2000:
        return Play(request, None, ptr, length, delay, bytes(zram[ptr:end]))
    if ptr >= WINDOW and end <= 0x10000 and mapped is not None:
        return Play(
            request,
            bank + ptr - WINDOW,
            ptr,
            length,
            delay,
            bytes(mapped[ptr - WINDOW : end - WINDOW]),
        )
    return None


def writes(play: Play) -> list[tuple[int, int]]:
    """(DAC value, master clocks after the first write) of every write."""
    table = play.body[:16]
    out: list[tuple[int, int]] = []
    value = 0x80
    last_delta = 0
    prev = PATH_NONE
    t = 0
    for byte in play.body[16:]:
        for low in (False, True):
            nib = byte & 0x0F if low else byte >> 4
            if nib:
                last_delta = table[nib]
                seq = [(PATH_L if low else PATH_H)]
            else:
                repeats = table[0] or 256
                seq = [PATH_L0F if low else PATH_H0F] + [
                    PATH_L0R if low else PATH_H0R
                ] * (repeats - 1)
            for path in seq:
                value = (value + last_delta) & 0xFF
                if prev != PATH_NONE:
                    t += period_t(prev, path, play.delay) * MCLK_PER_T
                out.append((value, t))
                prev = path
    return out


def to_pcm(ws: list[tuple[int, int]]) -> tuple[bytes, int]:
    """Signed 8-bit PCM at the sample's mean write rate (Hz, rounded), the
    writes' step function resampled at uniform times over the same span."""
    if len(ws) < 2:
        return bytes([(ws[0][0] - 128) & 0xFF]) if ws else b"", 8000
    span = ws[-1][1]
    rate = round((len(ws) - 1) * 53693175 / span)
    n = len(ws)
    out = bytearray(n)
    j = 0
    for i in range(n):
        at = span * i / (n - 1)
        while j + 1 < n and ws[j + 1][1] <= at:
            j += 1
        out[i] = (ws[j][0] - 128) & 0xFF  # the DAC holds a value until the next write
    return bytes(out), rate


def all_plays(zram: bytes, rom: bytes) -> list[Play]:
    return [
        p
        for r in range(REQUEST_FIRST, 0x100)
        if (p := lookup(zram, rom, r)) is not None
    ]
