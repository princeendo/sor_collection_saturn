"""What a C driver with its own structures would do otherwise than SoR3's (USA, the
driver alone).

    OUT=/new/folder ./invenv.sh python research/m4.1d-probes/quirks.py [PART...]

drums: a song's sample track ends at $FFA4B7, but its command $F0 (choose the sample)
clears +$7B, the running $3xx effect's flags. Each song with an effect at 400 and a 1 at
500: the frame of the effect's last write, counted from the 1, beside a cartridge whose
$F0 leaves that byte alone; and the FM 3 writes that differ without the 1.
tracks: the commands on every song's sample track, read from the data.
pause: what sounds again after a 0 and a 2, and the drums when a 1 came before.
level: the first levels of $340 and $4A0 by the request's highest byte.
left: what a song takes over from the one before. Each song 600 frames after each other:
the FM writes that are not those of the song alone, by tick and channel. Left out: the
pitch of a channel before its first note. It cannot see what a song further back left,
or one that played for longer: chain.py does that with the recorded games.
"""

import collections
import os
import subprocess
import sys
from pathlib import Path

from tools.pack.render_bgm_streams import FRAME_MCLK, read_log, tools_dir

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(os.environ["OUT"])
ROM = ROOT / "local/inputs/streets-of-rage-3-usa.md"
SONGS = [0x100 + n for n in range(1, 0x24) if n != 0x1B]
EFFECTS = (0x372, 0x37C, 0x38C)  # long ones
# The bytes that follow a command on a sample track; $F4 and $F8 stop the program.
LENGTHS = {0xF0: 1, 0xF1: 1, 0xF2: 3, 0xF3: 1, 0xF5: 2, 0xF6: 4, 0xF7: 4, 0xF9: 1}
LENGTHS |= {0xFA: 2, 0xFB: 1, 0xFC: 0, 0xFD: 0, 0xFE: 2}
TOOL = tools_dir(OUT) / "sor3_sound_log"


def log(cart: Path, frames: int, requests: str) -> list[tuple[int, int, int]]:
    """[(frame, register, value)] of the FM writes, $100 more in the second half; the
    PSG's as register $400. The frame is the one in which the tick's copy began."""
    path = OUT / "one.snd"
    run = [str(TOOL), str(cart), str(frames), str(path), *requests.split()]
    subprocess.run(run, check=True, capture_output=True)
    out, reg, tick = [], [0, 0], 0
    for mclk, port, v in read_log(path):
        if port == 7:
            tick = mclk // FRAME_MCLK
        elif port in (0, 2):
            reg[port // 2] = v
        elif port in (1, 3):
            out.append((tick, reg[port // 2] + 0x100 * (port // 2), v))
        elif port == 4:
            out.append((mclk // FRAME_MCLK, 0x400, v))
    return out


def third(writes: list[tuple[int, int, int]]) -> list[tuple[int, int, int]]:
    """Those to FM channel 3."""
    return [w for w in writes if 0x30 <= w[1] < 0xB8 and w[1] & 3 == 2]


def drums() -> None:
    rom = bytearray(ROM.read_bytes())
    # The routine of $F0 without its clr +$7B, over request 6's, which nothing sends.
    rom[0x1A83AA:0x1A83B8] = bytes.fromhex("10181D40001408EE000000014E75")
    rom[0x1A9E82:0x1A9E84] = (0x1A83AA - 0x1A9E82 & 0xFFFF).to_bytes(2, "big")
    mended = OUT / "mended.md"
    mended.write_bytes(rom)
    for song in SONGS:
        said = []
        for effect in EFFECTS:
            both = f"60:{song:X} 400:{effect:X}"
            ends = [third(log(c, 1100, f"{both} 500:1"))[-1][0] for c in (ROM, mended)]
            a, b = (third(log(c, 3000, both)) for c in (ROM, mended))
            other = sum((collections.Counter(a) - collections.Counter(b)).values())
            said.append(f"${effect:X} {ends[0] - 500} ({ends[1] - 500}), {other}")
        print(f"${song:X}: {'; '.join(said)}", flush=True)


def tracks() -> None:
    rom, total, drummed = ROM.read_bytes(), collections.Counter(), []
    for song in SONGS:
        base = 0x1AA6E4
        base += int.from_bytes(rom[base + 4 * (song - 0x100) :][:4], "big")
        at = base + int.from_bytes(rom[base + 44 : base + 46], "little")
        found = collections.Counter()
        while (byte := rom[at]) != 0:
            at += 1 + (LENGTHS[byte] if byte >= 0xF0 else byte < 0x80)
            found[f"${byte:X}" if byte >= 0xF0 else "notes, rests"] += 1
        total += found
        drummed += [song] * ("$F0" in found)
    print("sample tracks:", dict(sorted(total.items())))
    print(len(drummed), "songs with $F0:", *(f"${s:X}" for s in drummed))


def level() -> None:
    for high in (0x00, 0x01, 0x10, 0xFF, 0xF0):
        fm = third(log(ROM, 200, f"60:{high << 24 | 0x340:X}"))
        psg = log(ROM, 120, f"60:{high << 24 | 0x4A0:X}")
        a = [f"{v:02X}" for _, r, v in fm if r == 0x4E]
        b = [f"{v:02X}" for _, r, v in psg if r == 0x400 and 0xF0 <= v < 0xFF]
        print(f"highest byte {high:02X}: $4E", *a[:3], "| noise", *b[:3])


def pause() -> None:
    writes = log(ROM, 600, "60:118 300:0 400:2")
    alone = log(ROM, 600, "60:118")
    for f in (299, 300, 301, 399, 400, 401, 402):
        psg = " ".join(f"{v:02X}" for t, r, v in writes if (t, r) == (f, 0x400))
        keys = [v for t, r, v in writes if t == f and r == 0x28 and v & 0xF0]
        print(f"frame {f}: PSG {psg}; FM key-ons {len(keys)}")
    for f in (300, 301):
        psg = " ".join(f"{v:02X}" for t, r, v in alone if (t, r) == (f, 0x400))
        print(f"frame {f} without the pause: PSG {psg}")
    for ask in ("330:0 340:2", "300:1 330:0 340:2"):
        log(ROM, 420, f"60:105 {ask}")
        drums = [m // FRAME_MCLK for m, p, _ in read_log(OUT / "one.snd") if p == 6]
        print(f"$105, {ask}: drums at", *(f for f in drums if f >= 300))


def channel(reg: int, value: int) -> int:
    """1 to 6, or 0 for the registers of the whole chip."""
    if reg == 0x28:
        return (value & 3) + 1 + 3 * (value >> 2 & 1)
    return (reg & 3) + 1 + 3 * (reg >> 8) if reg & 0xFF >= 0x30 else 0


def song_after(song: int, before: int | None) -> collections.Counter:
    ask = f"60:{before:X} 660:{song:X}" if before else f"660:{song:X}"
    playing, out = set(), collections.Counter()
    for t, r, v in log(ROM, 2660, ask):
        if t < 660 or r == 0x400:
            continue
        c = channel(r, v)
        if r == 0x28 and v & 0xF0:
            playing.add(c)
        if 0xA0 <= r & 0xFF < 0xB0 and c not in playing:
            continue
        out[(t - 660, c, r, v)] += 1
    return out


def left() -> None:
    for song in SONGS:
        alone, found = song_after(song, None), collections.defaultdict(set)
        ticks = collections.defaultdict(set)
        for before in SONGS:
            for t, c, r, _ in song_after(song, before) - alone:
                kind = {4: "level", 10: "pitch", 11: "pan"}.get(r >> 4 & 15, "other")
                found[c, kind].add(before)
                ticks[c, kind].add(t)
        for (c, kind), songs in sorted(found.items()):
            at = sorted(ticks[c, kind])
            print(f"${song:X}: channel {c}, {kind}, {len(at)} ticks,", end=" ")
            print(f"{at[0]} to {at[-1]}, after", *(f"{s:X}" for s in sorted(songs)))
    print(f"{len(SONGS)} songs")


PARTS = {"drums": drums, "tracks": tracks, "pause": pause, "level": level, "left": left}
for part in sys.argv[1:] or PARTS:
    PARTS[part]()
