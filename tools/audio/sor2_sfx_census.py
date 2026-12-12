"""INV-003: what complete *SoR2* effects and voices cost in Streamed mode.

The 68000 driver's request entry ($040008, D0.W, D1.B) splits a request by
its high byte (code at $040192):

    $0000          stop; $0001/$0003 fade out; $0002 resume; $0004-$0006,
                   $00E0+ other control (the game makes only $0000-$0002)
    $01xx          music: sound table entry xx
    $02xx          a DAC voice: Z80 sample $8A + xx (sets $FFA514+$19, D-054)
    $03xx          table entry xx on both FM effect channels (slots +$0A, +$0E)
    $04xx          table entry xx on one FM effect channel (slot +$12), the
                   channel picked by D1 (every caller passes D1 = 0: YM2612
                   channel 3, priority byte $FFA00E)
    $06xx, $07xx   table entry xx on the PSG effect channel (slot +$16;
                   tone 3 with D1 = 0, priority byte $FFA010)
    $05xx          ignored

The sound table is 256 longs at $0429CE (offsets from it, 0: none); an entry
starts with a header whose byte +9 is the priority and whose 4-byte slots at
+$0A..+$19 hold sequence offsets (from +9) for the effect channels.

`table` prints the header facts of effect entries $20-$56; `measure` injects
each request into the paused Stage 1 of the host reference (`run_sound`,
`render_bgm_streams.sound_log`), logs the driver's writes, renders them with
ymfm (`render_stream`) at 32 kHz and 16 kHz and reports per request: the
hardware it drives, how long it sounds, whether it ends on its own, and its
PCM bytes as a pre-rendered one-shot. Output is JSON (keep it out of tracked
files: derived from the cartridge; the research record keeps the figures).

    python -m tools.audio.sor2_sfx_census table ROM
    python -m tools.audio.sor2_sfx_census measure ROM WORK OUT.json [REQ ...]
"""

from __future__ import annotations

import argparse
import json
import math
import struct
import sys
from collections.abc import Sequence
from pathlib import Path
from typing import Any

TABLE = 0x0429CE
EFFECT_FIRST, EFFECT_LAST = 0x20, 0x56
SLOTS = {"fm_a": 0x0A, "fm_b": 0x0E, "fm": 0x12, "psg": 0x16}
FRAME_MCLK = 262 * 3420
MCLK_HZ = 53693175
WINDOW_FRAMES = 600  # 10 s after the request: longer counts as not ending
SILENCE = 32  # |sample| at or below this (-60 dBFS) is silent
RATES = (32000, 16000)


def table_entry(rom: bytes, index: int) -> dict[str, Any] | None:
    off = struct.unpack_from(">I", rom, TABLE + 4 * index)[0]
    if off == 0:
        return None
    hdr = TABLE + off
    out = {"index": f"${index:02X}", "address": f"${hdr:06X}", "priority": rom[hdr + 9]}
    for name, at in SLOTS.items():
        seq = hdr + 9 + (rom[hdr + at] | rom[hdr + at + 1] << 8)
        out[name] = f"${seq:06X}"
    return out


def channels(events: Sequence[tuple[int, int, int]]) -> dict[str, Any]:
    """The YM2612 channels keyed on and PSG channels given a volume."""
    fm, psg, addr = set(), set(), 0
    for _, p, v in events:
        if p == 0:
            addr = v
        elif p == 1 and addr == 0x28 and v & 0xF0:
            fm.add((v & 3) + 1 + (3 if v & 4 else 0))
        elif p == 4 and v & 0x90 == 0x90 and v & 0x0F != 0x0F:
            psg.add("noise" if v & 0x60 == 0x60 else (v >> 5 & 3) + 1)
    return {"fm_channels": sorted(fm), "psg_channels": sorted(psg, key=str)}


def audible(left: Sequence[int], right: Sequence[int]) -> int:
    """Samples up to the last one above SILENCE on either side."""
    for i in range(len(left) - 1, -1, -1):
        if abs(left[i]) > SILENCE or abs(right[i]) > SILENCE:
            return i + 1
    return 0


def mean_square(x: Sequence[int], n: int) -> float:
    return sum(v * v for v in x[:n]) / n if n else 0.0


def summarise(events: Sequence[tuple[int, int, int]], inject: int) -> dict[str, Any]:
    """Write counts and timing of the events from the request's frame on."""
    after = [e for e in events if e[0] >= (inject - 1) * FRAME_MCLK]
    out: dict[str, Any] = {
        "fm_writes": sum(1 for _, p, _ in after if p < 4),
        "psg_writes": sum(1 for _, p, _ in after if p == 4),
        "dac_writes": sum(1 for _, p, _ in after if p > 4),
    }
    out.update(channels(after))
    last = after[-1][0] // FRAME_MCLK if after else inject
    out["last_write_frame"] = last - inject
    out["ends"] = last < inject + WINDOW_FRAMES - 30
    return out


BASELINE = 0x0500  # ignored by the driver: the paused stage's own output


def render(
    bin_dir: Path, log: Path, first: int, n: int, rate: int, work: Path
) -> tuple[Sequence[int], Sequence[int]]:
    from tools.pack import render_bgm_streams as rb

    left, right, _ = rb.render_pcm(
        bin_dir, log, first, n, MCLK_HZ, rate, work / "r.raw"
    )
    (work / "r.raw").unlink(missing_ok=True)
    return left, right


def measure_one(
    bin_dir: Path, game: dict[str, Any], request: int, work: Path, base: Path
) -> dict[str, Any]:
    """`base`: the BASELINE request's log, whose render is taken off this one's."""
    from tools.pack import render_bgm_streams as rb

    inject = game["inject_frame"]
    log = rb.sound_log(bin_dir, game, request, inject + WINDOW_FRAMES - 2064, work)
    row: dict[str, Any] = {"request": f"${request:04X}"}
    row.update(summarise(rb.read_log(log), inject))
    first = (inject - 1) * FRAME_MCLK
    last_frame = int(row["last_write_frame"])
    seconds = (max(last_frame, 0) + 2) * FRAME_MCLK / MCLK_HZ + 1.0  # 1 s release tail
    level = {}
    for rate in RATES:
        n = math.ceil(seconds * rate)
        left, right = render(bin_dir, log, first, n, rate, work)
        bl, br = render(bin_dir, base, first, n, rate, work)
        left = [a - b for a, b in zip(left, bl, strict=True)]
        right = [a - b for a, b in zip(right, br, strict=True)]
        k = audible(left, right)
        level[rate] = (k, mean_square(left, k) + mean_square(right, k), left, right)
    log.unlink()
    k, ms, left, right = level[32000]
    if k == 0:
        row["kind"] = "silent"
        return row
    row["seconds"] = round(k / 32000, 3)
    row["peak"] = max(max(map(abs, left[:k])), max(map(abs, right[:k])))
    row["mono"] = all(a == b for a, b in zip(left[:k], right[:k], strict=True))
    ms16 = level[16000][1]
    # Energy a 16 kHz render keeps (its band ends at 8 kHz), in dB below the 32 kHz one.
    row["loss_16k_db"] = round(10 * math.log10(ms / ms16), 2) if ms16 else None
    for rate in (16000, 22050, 32000):
        row[f"bytes_8bit_{rate}"] = math.ceil(row["seconds"] * rate)
    row["kind"] = "+".join(
        x
        for x, n in (
            ("FM", row["fm_channels"]),
            ("PSG", row["psg_channels"]),
            ("DAC", row["dac_writes"]),
        )
        if n
    )
    return row


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    t = sub.add_parser("table")
    t.add_argument("rom", type=Path)
    m = sub.add_parser("measure")
    m.add_argument("rom", type=Path)
    m.add_argument("work", type=Path)
    m.add_argument("out", type=Path)
    m.add_argument("requests", nargs="*", type=lambda s: int(s, 16))
    a = ap.parse_args(argv)
    rom = a.rom.read_bytes()
    if a.cmd == "table":
        rows = [table_entry(rom, i) for i in range(EFFECT_FIRST, EFFECT_LAST + 1)]
        json.dump([r for r in rows if r], sys.stdout, indent=1)
        print()
        return 0
    from tools.pack import render_bgm_streams as rb

    game = json.loads(rb.TABLES.read_text())["sor2"]
    a.work.mkdir(parents=True, exist_ok=True)
    bin_dir = rb.tools_dir(a.work)
    reqs = a.requests or [
        c << 8 | i for c in (4, 7) for i in range(EFFECT_FIRST, EFFECT_LAST + 1)
    ]
    base = rb.sound_log(
        bin_dir, game, BASELINE, game["inject_frame"] + WINDOW_FRAMES - 2064, a.work
    )
    rows = []
    for r in reqs:
        rows.append(measure_one(bin_dir, game, r, a.work, base))
        print(json.dumps(rows[-1]), file=sys.stderr)
    base.unlink()
    a.out.write_text(json.dumps(rows, indent=1) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
