"""Streets of Rage 1 (World) Saturn size, sound and residency census (M3.1b).

Reads the cartridge and ``run_mdrt --rom-map`` output for the routes of
``research/m3.1b-routes.md`` and reports:

- every compressed stream the routes unpack (Nemesis, Enigma, Kosinski), plus
  the art-cue table's, decoded with this project's decoders; per stage and for
  the whole game;
- the art sent straight from the cartridge by DMA, and which of it is the
  players';
- ``CORE.PAK`` bounds;
- every sound request number, its class and how often the routes send it, and
  the DAC samples' decoded size and the effects' lengths;
- the longest VBlank handlers and the skipped ones (lost ticks);
- residency: each stream started and each cartridge DMA of every route, in
  order, against the packs: ``ART`` (the streams ``pack_sor1.py`` packs,
  ``sor1_layout.json``), ``PLAYERS`` (the direct art) and ``CORE`` (the rest).
  All three stay loaded for the whole game, so an access is mapped when one of
  them holds all of its bytes.

``tools/pack/sor1_census.sh OUT_DIR`` makes the runs and calls this:

    ./invenv.sh python -m tools.pack.sor1_census ROM ZRAM EFFECTS JSON_OUT RUN_PREFIX...

ZRAM is the Z80 RAM after the game's upload. EFFECTS is a ``--frame-extra``
log of the two effect tracks' flags while effect n plays alone from frame
``EFFECT_START + n * EFFECT_EVERY``, with a stop halfway to the next.
"""

from __future__ import annotations

import argparse
import hashlib
import json
from collections import Counter, defaultdict
from collections.abc import Collection, Iterable, Sequence
from pathlib import Path
from typing import Any

from tools.pack import enigma, kosinski, nemesis
from tools.pack.sor2_census import (
    DAC,
    DMA,
    FETCH,
    READ,
    SND,
    ByteSet,
    Event,
    Run,
    fill_runs,
    flag_set,
    load_run,
    or_planes,
)
from tools.z80 import sor1_dac

LAYOUT = Path(__file__).with_name("sor1_layout.json")
KIB = 1024
STAGE_BUDGET = 508 * KIB
PLAYER_BUDGET = 160 * KIB
CORE_BUDGET = 416 * KIB
SFX_BUDGET = 352 * KIB
CONTEXT_NAMES = ["menus", *(f"stage {n}" for n in range(1, 9)), "ending"]
CUE_TABLE, CUES = 0x8672, 31
PLAYER_ART = (0x40000, 0x5ED2A)  # the tables at $01A166 and $01A53E point here
PLAYER_VRAM = (0xB000, 0xB400, 0xB800, 0xBC00)
SOUND_DRIVER = 0x72800
SONGS = range(0x81, 0x92)
EFFECTS = range(0xA0, 0xD0)
EFFECT_TABLE = 0x73B56
SAMPLES = range(0xD0, 0xDC)  # posts $86-$91 to the Z80
COMMANDS = {0xE0: "music fade-out", 0xE1: "stop all", 0xE2: "stop effects"}
# $072D7A: $E3's branch, and all above it. $E9 up are past the priority table
# ($072824), so the queue drops them while a sound of higher priority plays.
STOP_ALL_TOO = range(0xE3, 0x100)
PAUSE_COMMAND = 0xF9  # sequence command that toggles the driver's pause flag
# By the YM2612 key-on code (register $28), which skips 3.
FM_CHANNELS = {2: "FM 3", 4: "FM 4"}
EFFECT_START, EFFECT_EVERY = 1800, 1200
FRAME_CYCLES = 127_840
PCM_RATE = 16_000
Stream = tuple[str, int, int]  # kind, source, Enigma's added word


def cue_streams(rom: bytes) -> set[Stream]:
    out: set[Stream] = set()
    for i in range(CUES):
        at = CUE_TABLE + int.from_bytes(rom[CUE_TABLE + 2 * i :][:2], "big")
        for n in range(int.from_bytes(rom[at : at + 2], "big") + 1):
            entry = at + 2 + 6 * n
            out.add(("nem", int.from_bytes(rom[entry : entry + 4], "big"), 0))
    return out


def unpack(rom: bytes, stream: Stream) -> tuple[bytes, int]:
    kind, src, base = stream
    if kind == "nem":
        return nemesis.unpack(rom, src)
    if kind == "kos":
        return kosinski.unpack(rom, src)
    return enigma.unpack(rom, src, base)


def stream_of(ev: Event) -> Stream | None:
    if ev.kind not in ("nem", "eni", "kos"):
        return None
    return ev.kind, ev.fields[0], ev.fields[2] if ev.kind == "eni" else 0


def classify(rom: bytes, number: int) -> str:
    if number in SONGS:
        return "music"
    if number in EFFECTS:
        at = EFFECT_TABLE + 4 * (number - EFFECTS.start)
        head = int.from_bytes(rom[at : at + 4], "big")
        name = f"effect, {FM_CHANNELS[rom[head + 3]]}"
        track = head + int.from_bytes(rom[head + 4 : head + 6], "big")
        return name + (", toggles pause" if rom[track] == PAUSE_COMMAND else "")
    if number in SAMPLES:
        return f"DAC sample ${number + 0xB6 - 0x100:02X}"
    if number in COMMANDS:
        return COMMANDS[number]
    if number in STOP_ALL_TOO:
        return "stop all"
    # Past the end of the driver's song or sample table; $80 and below: no slot.
    return "invalid" if number > SONGS.start else "ignored"


def effect_lengths(lines: Iterable[str]) -> list[int]:
    """Frames each effect's track is active: a lower bound of its sound."""
    out = [0] * len(EFFECTS)
    for line in lines:
        parts = line.split()
        n, at = divmod(int(parts[0]) - EFFECT_START, EFFECT_EVERY)
        flags = [int(p, 16) for p in parts[-2:]]
        if (
            0 <= n < len(out)
            and at < EFFECT_EVERY // 2
            and any(f & 0x80 for f in flags)
        ):
            out[n] += 1
    return out


def sample_values(zram: bytes, rom: bytes) -> dict[str, dict[str, int]]:
    """Decoded length of each request's sample ($81 up); $8A up are in the
    cartridge at $078000 (table first, pointers from there)."""
    image = bytearray(zram + bytes(0x8000 - len(zram)) + rom[0x78000:0x80000])
    out = {}
    for number in range(0x81, 0x92):
        index = number - 0x81
        if number >= 0x8A:
            entry = 0x8000 + 5 * (number - 0x8A)
            ptr = 0x8000 + int.from_bytes(image[entry : entry + 2], "little")
            at = sor1_dac.TABLE_BASE
            image[at : at + 5] = (
                ptr.to_bytes(2, "little") + image[entry + 2 : entry + 5]
            )
            index = 0
        source = sor1_dac.entries(bytes(image))[index]
        values = sor1_dac.decode(bytes(image), index, sor1_dac.DacState(0))
        out[f"{number:02X}"] = {
            "pointer": source.pointer,
            "packed": source.length,
            "values": len(values),
        }
    return out


def handlers(runs: Iterable[Run]) -> dict[str, Any]:
    """Each skipped VBlank in a stage, with the handler that ran before it."""
    lost, longest_kept = [], 0
    for run in runs:
        before: Event | None = None
        for ev in run.events:
            if ev.kind != "vint" or ev.ctx not in range(1, 9):
                continue
            skipped = ev.fields[1]
            if skipped:
                cycles = (
                    before.fields[0] if before and ev.frame - before.frame <= 1 else 0
                )
                lost.append(
                    {
                        "route": run.name,
                        "frame": ev.frame,
                        "stage": ev.ctx,
                        "cycles": cycles,
                    }
                )
                before = None
                continue
            if before:
                longest_kept = max(longest_kept, before.fields[0])
            before = ev
        if before:
            longest_kept = max(longest_kept, before.fields[0])
    return {
        "frame_cycles": FRAME_CYCLES,
        "lost_ticks": lost,
        "longest_without_loss": longest_kept,
    }


def residency(
    runs: Iterable[Run], streams: Collection[tuple[str, int]], packs: Sequence[ByteSet]
) -> dict[str, Any]:
    """Count the stream starts and cartridge DMAs no resident pack holds."""
    masks = [p.mask() for p in packs]
    seen, missing = 0, []
    for run in runs:
        for ev in run.events:
            stream = stream_of(ev)
            if stream is not None:
                seen += 1
                if stream[:2] not in streams:
                    missing.append((run.name, ev.frame, ev.kind, stream[1]))
            elif ev.kind == "dma":
                src, length = ev.fields[0], ev.fields[1]
                if src >= len(masks[0]):
                    continue  # work RAM
                seen += 1
                if not any(all(m[src : src + length]) for m in masks):
                    missing.append((run.name, ev.frame, "dma", src))
    return {"accesses": seen, "unmapped": len(missing), "first_unmapped": missing[:5]}


def spans(ranges: Iterable[tuple[int, int]], gap: int = 256) -> list[tuple[int, int]]:
    """(start, length) ranges, joined over gaps shorter than `gap`."""
    out: list[tuple[int, int]] = []
    for a, n in sorted(ranges):
        if out and a - sum(out[-1]) < gap:
            out[-1] = (out[-1][0], a + n - out[-1][0])
        else:
            out.append((a, n))
    return out


def census(
    rom: bytes,
    zram: bytes,
    effects: Sequence[int],
    runs: Sequence[Run],
    packed: Collection[tuple[str, int]],
) -> dict[str, Any]:
    size = len(rom)
    samples = sample_values(zram, rom)
    pcm = {s["pointer"]: s["values"] for s in samples.values()}
    contexts: dict[Stream, set[int]] = defaultdict(set)
    for run in runs:
        for ev in run.events:
            stream = stream_of(ev)
            if stream is not None:
                contexts[stream].add(ev.ctx)
    for stream in cue_streams(rom):
        contexts.setdefault(stream, set())
    lengths = {
        s: tuple(len(x) if isinstance(x, bytes) else x for x in unpack(rom, s))
        for s in contexts
    }
    stream_bytes = ByteSet.from_ranges(size, ((s[1], n[1]) for s, n in lengths.items()))
    # One stream unpacked with two added words is stored twice.
    whole = sum(n[0] for n in lengths.values())

    def total(ctx: int) -> dict[str, int]:
        by: Counter[str] = Counter()
        for s, where in contexts.items():
            if ctx in where:
                by[s[0]] += lengths[s][0]
        return {**by, "total": sum(by.values())}

    plane = or_planes([or_planes(r.planes, size) for r in runs], size)
    fetched, read = flag_set(plane, FETCH), flag_set(plane, READ)
    art = ByteSet.from_ranges(size, [(PLAYER_ART[0], PLAYER_ART[1] - PLAYER_ART[0])])
    direct = flag_set(plane, DMA)
    sound = ByteSet.from_ranges(size, [(SOUND_DRIVER, size - SOUND_DRIVER)])
    graphics = stream_bytes | art
    lower = (read | direct) - graphics - sound - fetched
    lower_with_code = (read | direct) - graphics - sound
    upper = (~(graphics | sound | fetched | fill_runs(rom))) | lower_with_code
    core = ~(graphics | sound)
    with_sound = ~graphics  # one stream, $0795A2, lies among the driver's data
    dma = Counter(
        (ev.fields[3] in PLAYER_VRAM, ev.fields[0], ev.fields[1])
        for r in runs
        for ev in r.events
        if ev.kind == "dma" and ev.fields[0] < size
    )
    outside = [k for k in dma if k[0] and not PLAYER_ART[0] <= k[1] < PLAYER_ART[1]]
    requests: Counter[int] = Counter()
    for r in runs:
        requests.update(ev.fields[0] for ev in r.events if ev.kind == "snd")
    numbers = [*SONGS, *EFFECTS, *SAMPLES, *COMMANDS]
    table = [
        {"number": f"{n:02X}", "class": classify(rom, n), "requests": requests[n]}
        for n in sorted({*numbers, *requests})
    ]
    unseen = ~(graphics | sound | fetched | read | direct | fill_runs(rom))
    return {
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "routes": [r.name for r in runs],
        "streams": {
            "count": Counter(s[0] for s in lengths),
            "packed_bytes": stream_bytes.count(),
            "unpacked_bytes": whole,
            "budget": STAGE_BUDGET,
            "not_in_the_pack": sorted(
                f"{s[1]:06X}" for s in lengths if s[:2] not in packed
            ),
            "not_seen": [f"{s[1]:06X}" for s, w in contexts.items() if not w],
            "by_context": {CONTEXT_NAMES[c]: total(c) for c in range(10)},
        },
        "players": {
            "bytes": art.count(),
            "budget": PLAYER_BUDGET,
            "blocks_seen": sum(1 for k in dma if k[0]),
            "blocks_outside": len(outside),
            "longest_block": max((k[2] for k in dma if k[0]), default=0),
            "read_as_data": (read & art).count(),
            "read_as_data_at": [
                f"{a:06X}-{a + n - 1:06X}" for a, n in spans((read & art).ranges())
            ],
        },
        "core": {
            "lower": lower.count(),
            "lower_with_code_read_as_data": lower_with_code.count(),
            "upper": upper.count(),
            "everything_but_graphics_and_sound": core.count(),
            "with_the_sound_driver_and_its_data": with_sound.count(),
            "code_seen": fetched.count(),
            "budget": CORE_BUDGET,
            "graphics_read_as_data": (read & stream_bytes).count(),
        },
        "unattributed": {
            "bytes": unseen.count(),
            "longest": [
                [f"{a:06X}", n]
                for a, n in sorted(unseen.ranges(), key=lambda r: -r[1])[:12]
            ],
        },
        "sound": {
            "requests": table,
            "driver_and_data_bytes": size - SOUND_DRIVER,
            "read_by_the_driver_not_code": (flag_set(plane, SND) - fetched).count(),
            "read_or_played_bytes": (
                flag_set(plane, SND) | flag_set(plane, DAC)
            ).count(),
        },
        "effects": {
            "frames": {f"{n:02X}": f for n, f in zip(EFFECTS, effects, strict=True)},
            "pcm_bytes_at_16khz_at_least": sum(effects) * PCM_RATE // 60,
            "budget": SFX_BUDGET,
        },
        "samples": {
            "requests": samples,
            "distinct": sum(1 for v in pcm.values() if v),
            "pcm_bytes": sum(pcm.values()),
        },
        "vblank": handlers(runs),
        "residency": residency(runs, packed, [stream_bytes, art, with_sound]),
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("zram", type=Path)
    parser.add_argument("effects", type=Path)
    parser.add_argument("json_out", type=Path)
    parser.add_argument("runs", type=Path, nargs="+", help="--rom-map prefixes")
    args = parser.parse_args(argv)
    rom = args.rom.read_bytes()
    with args.effects.open() as f:
        effects = effect_lengths(f)
    runs = [load_run(p, len(rom)) for p in args.runs]
    streams = json.loads(LAYOUT.read_text())["streams"]
    packed = {(kind, int(at, 16)) for kind, at in streams}
    result = census(rom, args.zram.read_bytes(), effects, runs, packed)
    args.json_out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    return 0 if result["residency"]["unmapped"] == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
