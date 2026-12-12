"""Streets of Rage 2 (USA) Saturn size census (M2.1a).

Measures, from the USA cartridge and census runs of the host reference, what
the master plan's section 3.2 regions must hold:

- each player pack (``P_<NAME>.PAK``): the character's animation art, which the
  game sends from the cartridge to VRAM $3000 one frame at a time, plus the
  table of DMA source registers that indexes it. VDP1 4bpp patterns take the
  same bytes as the Genesis tiles when no two pieces of a frame share a tile;
  the runs check that on every frame (the ``sat`` events);
- each stage pack (``STG<n>.PAK``): every LZ stream the stage decompresses
  (tiles, block maps, enemy sheets; Saturn format is the decompressed bytes),
  the animation art of the dynamic objects it shows (VRAM $AA00), and the
  cartridge bytes only that stage reads as data (palettes, scripts);
- the revised stage region (master plan section 3.2): the stage base pack
  (LZ streams and stage-only data), ``COMMON.PAK`` (the LZ streams three or
  more stages load: stage cards and HUD) and the object packs
  (``OBJ<k>.PAK``, one per ``$AA00`` art table) of the current
  object-showing section and the next one; three such sections give the
  margin figure;
- ``CORE.PAK`` bounds: below, every cartridge byte the runs read as data
  that is not code, graphics or sound; above, every byte not positively
  attributed to code, graphics, sound or fill. A conservative upper bound
  adds the sound sequence data, DMA sources outside the art tables and LZ
  streams, data reads of graphics bytes and the estimated art blocks.

The runs come from ``tools/pack/sor2_census.sh`` (a ``-DMDRT_TRACE_HOOK`` build
of ``run_mdrt`` with ``--rom-map``), which needs the cartridge and the
untracked whole-game routes; this module only reads their output.

    ./invenv.sh python -m tools.pack.sor2_census ROM OUT_DIR RUN_PREFIX...
"""

from __future__ import annotations

import argparse
import bisect
import hashlib
import json
from collections import Counter, defaultdict
from collections.abc import Iterable, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

# run_mdrt --rom-map flags (tools/host_ref/mdrt/run_mdrt.c).
FETCH = 0x01
READ = 0x02
LZ = 0x04
SND = 0x08
DMA = 0x10
DAC = 0x20
SUM = 0x40  # read by the boot checksum loop: not data (no cartridge on Saturn)
CONTEXTS = 10  # 0 menus (by frame), 1-8 stages, 9 other
STAGES = range(1, 9)

KIB = 1024
PLAYER_BUDGET = 160 * KIB
STAGE_BUDGET = 508 * KIB
CORE_BUDGET = 416 * KIB
CART_BYTES = 4096 * KIB

PLAYER_ART_VRAM = 0x3000
OBJECT_ART_VRAM = 0xAA00
MAP_BUFFER = 0xFF0000
# A stage's first LZ load comes at most this many frames before its first
# block map ($FF0000); loads earlier than that belong to the menus.
MENU_LEAD_FRAMES = 60
# An LZ stream that at least this many stages load is resident, not a
# stage's (the HUD and stage-card art loaded at every stage start).
COMMON_STAGES = 3
FILL_RUN = 256
# Longest art block seen is 2,176 bytes; a gap to the next table target
# longer than this is not taken as the block's length.
MAX_ART_BLOCK = 0x900

# Art tables by the location of their first DMA source block. The player
# tables were matched to characters by the name in the HUD on runs that
# selected each one (M2.1a report); the rest feed VRAM $AA00.
PLAYER_TABLES = {
    0x0FA520: "AXEL",
    0x0F9D54: "MAX",
    0x0FAD6E: "BLAZE",
    0x0FB73A: "SKATE",
}


@dataclass(frozen=True)
class ArtTable:
    """DMA source register blocks stored together, and what they point at."""

    first: int
    last: int  # location of the last 6-byte block
    targets: tuple[int, ...]

    @property
    def table_bytes(self) -> int:
        return self.last + 6 - self.first


@dataclass
class Event:
    kind: str
    frame: int
    ctx: int
    fields: tuple[int, ...]
    section: int = -1  # work RAM $FC44 (dma and lz events)


@dataclass
class Run:
    name: str
    planes: list[bytes]  # CONTEXTS planes of flags, one byte per cartridge byte
    readers: bytes  # little-endian u32 per byte: PC of the last data read
    events: list[Event] = field(default_factory=list)
    sat_total: tuple[int, int, int, int] | None = None


# ---------------------------------------------------------------- static scan


def find_dma_source_blocks(rom: bytes) -> list[tuple[int, int]]:
    """(location, source) of every ``95xx 96xx 97xx`` block: the three VDP
    DMA source registers, at an even location, for a cartridge source."""
    out = []
    i = rom.find(b"\x95")
    while i != -1 and i + 6 <= len(rom):
        if (
            i % 2 == 0
            and rom[i + 2] == 0x96
            and rom[i + 4] == 0x97
            and rom[i + 5] < 0x20
        ):
            source = ((rom[i + 5] << 16) | (rom[i + 3] << 8) | rom[i + 1]) << 1
            if source:
                out.append((i, source))
        i = rom.find(b"\x95", i + 1)
    return out


def group_tables(blocks: Sequence[tuple[int, int]], gap: int = 64) -> list[ArtTable]:
    """Blocks no more than ``gap`` bytes apart form one table; a table needs
    at least four blocks (fewer are code that happens to match)."""
    tables: list[ArtTable] = []
    group: list[tuple[int, int]] = []

    def close() -> None:
        if len(group) >= 4:
            tables.append(
                ArtTable(
                    group[0][0], group[-1][0], tuple(sorted({s for _, s in group}))
                )
            )

    for loc, src in sorted(blocks):
        if group and loc - group[-1][0] > gap:
            close()
            group = []
        group.append((loc, src))
    if group:
        close()
    return tables


def art_lengths(
    tables: Sequence[ArtTable], observed: dict[int, int]
) -> dict[int, tuple[int, str]]:
    """Each art block's length: as a run DMA'd it ("observed"), else up to
    the next table target when that is no longer than any block
    ("contiguous"), else the table's longest known block ("estimate")."""
    every = sorted({t for table in tables for t in table.targets})
    out: dict[int, tuple[int, str]] = {}
    for table in tables:
        known = [observed[t] for t in table.targets if t in observed]
        longest = max(known) if known else MAX_ART_BLOCK
        for t in table.targets:
            if t in observed:
                out[t] = (observed[t], "observed")
                continue
            i = bisect.bisect_right(every, t)
            gap = every[i] - t if i < len(every) else MAX_ART_BLOCK + 1
            if gap <= MAX_ART_BLOCK:
                out[t] = (gap, "contiguous")
            else:
                out[t] = (longest, "estimate")
    return out


def table_art_bytes(
    table: ArtTable, lengths: dict[int, tuple[int, str]]
) -> tuple[int, int]:
    """(bytes, bytes that are estimates) of a table's art, overlaps counted once."""
    covered = ByteSet.from_ranges(
        max(table.targets) + MAX_ART_BLOCK * 2,
        ((t, lengths[t][0]) for t in table.targets),
    )
    estimated = sum(lengths[t][0] for t in table.targets if lengths[t][1] == "estimate")
    return covered.count(), estimated


# ------------------------------------------------------------- byte sets


class ByteSet:
    """A set of cartridge byte addresses, one bit per byte (bit order is
    the big-endian integer of a 0/1 byte string)."""

    __slots__ = ("bits", "size")

    def __init__(self, size: int, bits: int = 0) -> None:
        self.size = size
        self.bits = bits

    @classmethod
    def from_mask(cls, mask: bytes) -> ByteSet:
        """From a byte string holding 0 or 1 per address."""
        return cls(len(mask), int.from_bytes(mask, "big"))

    @classmethod
    def from_ranges(cls, size: int, ranges: Iterable[tuple[int, int]]) -> ByteSet:
        mask = bytearray(size)
        for start, length in ranges:
            lo, hi = max(0, start), min(size, start + length)
            if hi > lo:
                mask[lo:hi] = b"\x01" * (hi - lo)
        return cls.from_mask(bytes(mask))

    def _all(self) -> int:
        return int.from_bytes(b"\x01" * self.size, "big")

    def __or__(self, other: ByteSet) -> ByteSet:
        return ByteSet(self.size, self.bits | other.bits)

    def __and__(self, other: ByteSet) -> ByteSet:
        return ByteSet(self.size, self.bits & other.bits)

    def __sub__(self, other: ByteSet) -> ByteSet:
        return ByteSet(self.size, self.bits & ~other.bits)

    def __invert__(self) -> ByteSet:
        return ByteSet(self.size, self._all() & ~self.bits)

    def count(self) -> int:
        return self.bits.bit_count()

    def mask(self) -> bytes:
        return self.bits.to_bytes(self.size, "big")

    def ranges(self) -> list[tuple[int, int]]:
        """Maximal runs as (start, length)."""
        m = self.mask()
        out = []
        i = m.find(1)
        while i != -1:
            j = m.find(0, i)
            if j == -1:
                j = len(m)
            out.append((i, j - i))
            i = m.find(1, j)
        return out


def _flag_table(bit: int) -> bytes:
    return bytes(1 if b & bit else 0 for b in range(256))


def flag_set(plane: bytes, bit: int) -> ByteSet:
    return ByteSet.from_mask(plane.translate(_flag_table(bit)))


def or_planes(planes: Iterable[bytes], size: int) -> bytes:
    acc = 0
    for p in planes:
        acc |= int.from_bytes(p, "big")
    return acc.to_bytes(size, "big")


def fill_runs(rom: bytes, min_run: int = FILL_RUN) -> ByteSet:
    """Runs of at least ``min_run`` bytes of $00 or $FF."""
    ranges = []
    for value in (0x00, 0xFF):
        needle = bytes([value]) * min_run
        i = rom.find(needle)
        while i != -1:
            j = i + min_run
            while j < len(rom) and rom[j] == value:
                j += 1
            ranges.append((i, j - i))
            i = rom.find(needle, j)
    return ByteSet.from_ranges(len(rom), ranges)


# --------------------------------------------------------------- run input


def parse_events(
    lines: Iterable[str],
) -> tuple[list[Event], tuple[int, int, int, int] | None]:
    events = []
    total = None
    for line in lines:
        parts = line.split()
        if not parts:
            continue
        if parts[0] == "sat-total":
            total = (int(parts[1]), int(parts[3]), int(parts[5]), int(parts[7]))
            continue
        if (
            parts[0] == "sat2-total"
        ):  # the object window (M2.1b): read by verify_sor2_packs.py
            continue
        kind, frame, ctx = parts[0], int(parts[1]), int(parts[2])
        section = int(parts[7]) if kind in ("dma", "lz") and len(parts) > 7 else -1
        fields: tuple[int, ...]
        if kind == "dma":
            fields = (
                int(parts[3], 16),
                int(parts[4]),
                int(parts[5], 16),
                int(parts[6], 16),
            )
        elif kind == "dac":
            fields = (int(parts[3], 16), int(parts[4]))
        elif kind == "lz":
            fields = (
                int(parts[3], 16),
                int(parts[4]),
                int(parts[5], 16),
                int(parts[6]),
            )
        elif kind == "sat":
            fields = (int(parts[3]), int(parts[4]))
        else:  # lz-nested and anything newer: kept, not used
            fields = tuple(int(p, 16) for p in parts[3:])
        events.append(Event(kind, frame, ctx, fields, section))
    return events, total


def load_run(prefix: Path, rom_size: int) -> Run:
    data = Path(f"{prefix}.map").read_bytes()
    if len(data) != CONTEXTS * rom_size:
        raise ValueError(
            f"{prefix}.map: {len(data)} bytes, expected {CONTEXTS * rom_size}"
        )
    planes = [data[i * rom_size : (i + 1) * rom_size] for i in range(CONTEXTS)]
    readers = Path(f"{prefix}.reader").read_bytes()
    if len(readers) != 4 * rom_size:
        raise ValueError(f"{prefix}.reader: wrong size")
    with Path(f"{prefix}.events").open() as f:
        events, total = parse_events(f)
    return Run(Path(prefix).name, planes, readers, events, total)


def menu_end(events: Sequence[Event]) -> int:
    """The frame the first stage's loads start: MENU_LEAD_FRAMES before the
    first LZ load into the block map buffer (0 when there is none)."""
    for e in events:
        if e.kind == "lz" and e.fields[2] == MAP_BUFFER:
            return max(0, e.frame - MENU_LEAD_FRAMES)
    return 0


# --------------------------------------------------------------- census


@dataclass
class StagePack:
    stage: int
    lz_streams: dict[int, tuple[int, int, int]]  # source -> (packed, unpacked, buffer)
    object_tables: list[int]
    object_art: int
    object_art_estimated: int
    stage_only_data: int
    object_sections: dict[int, list[int]]  # section ($FC44) -> art tables it shows

    @property
    def lz_bytes(self) -> int:
        return sum(u for _, u, _ in self.lz_streams.values())

    @property
    def map_bytes(self) -> int:
        return sum(u for _, u, d in self.lz_streams.values() if d == MAP_BUFFER)

    @property
    def total(self) -> int:
        return self.lz_bytes + self.object_art + self.stage_only_data

    @property
    def base(self) -> int:
        """Everything but the object art: what stays loaded the whole stage."""
        return self.lz_bytes + self.stage_only_data


def object_window(
    sections: dict[int, list[int]], k: int, pack_bytes: dict[int, int]
) -> tuple[int, list[int]]:
    """(bytes, sections) of the ``k`` consecutive object-showing sections
    whose object packs together take the most bytes (each pack once)."""
    order = sorted(sections)
    best: tuple[int, list[int]] = (0, [])
    for i in range(max(1, len(order) - k + 1)):
        secs = order[i : i + k]
        size = sum(pack_bytes[f] for f in {f for sec in secs for f in sections[sec]})
        if size > best[0]:
            best = (size, secs)
    return best


def census(
    rom: bytes,
    runs: Sequence[Run],
    player_tables: dict[int, str] | None = None,
    detail: dict[str, Any] | None = None,
) -> dict[str, Any]:
    """The report; ``detail``, when given, also receives the tables, streams
    and byte sets the figures come from (``tools/pack/sor2_layout.py``)."""
    player_tables = PLAYER_TABLES if player_tables is None else player_tables
    n = len(rom)
    blocks = find_dma_source_blocks(rom)
    tables = group_tables(blocks)
    by_first = {t.first: t for t in tables}
    missing = sorted(set(player_tables) - set(by_first))
    if missing:
        raise ValueError(f"player art tables not found at {[hex(m) for m in missing]}")

    # Observed art DMAs (both dynamic windows) give exact block lengths.
    observed: dict[int, int] = {}
    for run in runs:
        for e in run.events:
            if e.kind == "dma" and e.fields[3] in (PLAYER_ART_VRAM, OBJECT_ART_VRAM):
                # The longest DMA of a block is its length (M2.2a: with more runs a
                # shorter, partial DMA of the same block must not shrink it).
                observed[e.fields[0]] = max(observed.get(e.fields[0], 0), e.fields[1])
    lengths = art_lengths(tables, observed)

    def table_of(source: int) -> ArtTable | None:
        for t in tables:
            if source in t.targets:
                return t
        return None

    # Player packs.
    players: dict[str, dict[str, Any]] = {}
    for first, name in player_tables.items():
        table = by_first[first]
        art, est = table_art_bytes(table, lengths)
        start = min(table.targets)
        end = max(t + lengths[t][0] for t in table.targets)
        players[name] = {
            "table": f"{table.first:06X}-{table.last + 5:06X}",
            "art_range": f"{start:06X}-{end - 1:06X}",
            "frames": len(table.targets),
            "frames_observed": sum(1 for t in table.targets if t in observed),
            "art_bytes": art,
            "art_estimated_bytes": est,
            "table_bytes": table.table_bytes,
            "pack_bytes": art + table.table_bytes,
            # Every byte of the art range, holes included, plus the table.
            "worst_case_bytes": end - start + table.table_bytes,
        }

    # Which character each run played (dominant player table after the menus).
    run_characters = {}
    for run in runs:
        start = menu_end(run.events)
        seen: Counter[str] = Counter()
        for e in run.events:
            if e.kind == "dma" and e.fields[3] == PLAYER_ART_VRAM and e.frame >= start:
                t = table_of(e.fields[0])
                seen[player_tables.get(t.first, "?") if t else "?"] += 1
        run_characters[run.name] = seen.most_common(1)[0][0] if seen else None

    # Merged flags.
    planes = [or_planes((r.planes[c] for r in runs), n) for c in range(CONTEXTS)]
    every = or_planes(planes, n)
    fetch = flag_set(every, FETCH)
    read = flag_set(every, READ)
    lz_read = flag_set(every, LZ)
    snd_read = flag_set(every, SND)
    dma = flag_set(every, DMA)
    dac = flag_set(every, DAC)

    # LZ streams by stage (after each run's menus), and the resident ones.
    lz_by_stage: dict[int, dict[int, tuple[int, int, int]]] = defaultdict(dict)
    menu_lz: dict[int, tuple[int, int, int]] = {}
    ending_lz: dict[int, tuple[int, int, int]] = {}
    lz_inputs = []
    for run in runs:
        start = menu_end(run.events)
        # The ending: past Stage 8 (context 9) after the run has played Stage 8.
        # Duel also sets the stage word past 8 but never plays Stage 8.
        stage8 = [e.frame for e in run.events if e.ctx == 8]
        ending_from = max(stage8) if stage8 else None
        for e in run.events:
            if e.kind != "lz":
                continue
            src, packed, dst, unpacked = e.fields
            lz_inputs.append((src, packed))
            if ending_from is not None and e.ctx == 9 and e.frame > ending_from:
                ending_lz[src] = (packed, unpacked, dst)
            elif e.frame < start or e.ctx not in STAGES:
                menu_lz[src] = (packed, unpacked, dst)
            else:
                lz_by_stage[e.ctx][src] = (packed, unpacked, dst)
    stage_count: Counter[int] = Counter()
    for streams in lz_by_stage.values():
        stage_count.update(streams.keys())
    common = {src for src, k in stage_count.items() if k >= COMMON_STAGES}
    common_streams: dict[int, tuple[int, int, int]] = {}
    for streams in lz_by_stage.values():
        for src in list(streams):
            if src in common:
                common_streams[src] = streams.pop(src)

    # Dynamic object art by stage.
    obj_by_stage: dict[int, set[int]] = defaultdict(set)
    obj_by_section: dict[tuple[int, int], set[int]] = defaultdict(set)
    for run in runs:
        for e in run.events:
            if e.kind == "dma" and e.fields[3] == OBJECT_ART_VRAM and e.ctx in STAGES:
                t = table_of(e.fields[0])
                if t is not None:
                    obj_by_stage[e.ctx].add(t.first)
                    obj_by_section[(e.ctx, e.section)].add(t.first)

    # Data only one stage reads (not code, graphics or sound).
    graphics = dma | lz_read | ByteSet.from_ranges(n, lz_inputs)
    for table in tables:
        graphics = graphics | ByteSet.from_ranges(
            n, ((t, lengths[t][0]) for t in table.targets)
        )
        graphics = graphics | ByteSet.from_ranges(n, [(table.first, table.table_bytes)])
    sound = snd_read | dac
    data = read - fetch - graphics - dac
    stage_reads = [flag_set(planes[s], READ) & data for s in range(CONTEXTS)]
    stage_counts = bytearray(n)
    for s in STAGES:
        m = stage_reads[s].mask()
        stage_counts = bytearray(a + b for a, b in zip(stage_counts, m, strict=True))
    one_stage = ByteSet.from_mask(bytes(1 if c == 1 else 0 for c in stage_counts))
    many_stages = ByteSet.from_mask(bytes(1 if c >= 2 else 0 for c in stage_counts))

    def art_of(firsts: Iterable[int]) -> tuple[int, int]:
        art = est = 0
        for first in sorted(firsts):
            a, e = table_art_bytes(by_first[first], lengths)
            art += a
            est += e
        return art, est

    stages = []
    for s in STAGES:
        art, est = art_of(obj_by_stage[s])
        sections = {
            sec: sorted(firsts)
            for (st, sec), firsts in obj_by_section.items()
            if st == s
        }
        stages.append(
            StagePack(
                s,
                dict(sorted(lz_by_stage[s].items())),
                sorted(obj_by_stage[s]),
                art,
                est,
                (one_stage & stage_reads[s]).count(),
                dict(sorted(sections.items())),
            )
        )

    # Revised stage region: base pack + COMMON.PAK + object packs by section.
    object_packs: dict[int, dict[str, Any]] = {}
    for first in sorted({f for firsts in obj_by_stage.values() for f in firsts}):
        table = by_first[first]
        art, est = table_art_bytes(table, lengths)
        object_packs[first] = {
            "art_bytes": art,
            "art_estimated_bytes": est,
            "table_bytes": table.table_bytes,
            "pack_bytes": art + table.table_bytes,
            "stages": [s for s in STAGES if first in obj_by_stage[s]],
        }
    obj_pack_bytes = {f: p["pack_bytes"] for f, p in object_packs.items()}
    common_bytes = sum(u for _, u, _ in common_streams.values())
    region: dict[int, dict[str, Any]] = {}
    for st in stages:
        one = object_window(st.object_sections, 1, obj_pack_bytes)
        two = object_window(st.object_sections, 2, obj_pack_bytes)
        three = object_window(st.object_sections, 3, obj_pack_bytes)
        region[st.stage] = {
            "base_bytes": st.base,
            "objects_current_bytes": one[0],
            "objects_two_sections_bytes": two[0],
            "objects_two_sections": two[1],
            "objects_three_sections_bytes": three[0],
            "region_bytes": st.base + common_bytes + two[0],
            "region_three_sections_bytes": st.base + common_bytes + three[0],
        }

    # CORE bounds.
    core_low_set = data - snd_read
    snd_data = snd_read - fetch - graphics
    fill = fill_runs(rom)
    attributed = fetch | graphics | sound | fill
    core_high_set = ~attributed | core_low_set
    unresolved = ~(attributed | read)
    # What the upper bound leaves out but a pack might still need: graphics
    # DMA'd from outside the art tables and LZ streams, data reads of bytes
    # classed as graphics, and the estimated art blocks (were they data).
    art_set = ByteSet.from_ranges(
        n, ((t, lengths[t][0]) for table in tables for t in table.targets)
    )
    dma_other = dma - art_set - lz_read - ByteSet.from_ranges(n, lz_inputs)
    read_graphics = (read - fetch - dac - snd_read) & graphics
    # Code bytes a run also reads as data (M2.2c-host: $00C86C reads the word at
    # $00C89A + a holder's kind, which can land in $01288A's instructions).
    read_code = (read & fetch) - dac - snd_read
    estimated_art = sum(k for k, how in lengths.values() if how == "estimate")
    core_conservative = (
        core_high_set | snd_data | dma_other | read_graphics
    ).count() + estimated_art

    # Who reads the lower bound's bytes: the first run that read each one.
    readers: Counter[int] = Counter()
    lo_mask = core_low_set.mask()
    for i in (k for k, v in enumerate(lo_mask) if v):
        pc = 0
        for run in runs:
            pc = int.from_bytes(run.readers[4 * i : 4 * i + 4], "little")
            if pc:
                break
        readers[pc] += 1

    if detail is not None:
        detail.update(
            tables=tables,
            lengths=lengths,
            observed=observed,
            stages=stages,
            common_streams=common_streams,
            menu_lz=menu_lz,
            ending_lz=ending_lz,
            core_sets={
                "high": core_high_set,
                "sound_sequence": snd_data,
                "dma_other": dma_other,
                "read_graphics": read_graphics,
                "read_code": read_code,
            },
            route_data=data,
            route_sound=snd_read - fetch,
        )

    sat = [r.sat_total for r in runs if r.sat_total]
    player_max = max(p["pack_bytes"] for p in players.values())
    stage_max = max(s.total for s in stages)
    region_max = max(int(r["region_bytes"]) for r in region.values())
    region_three_max = max(
        int(r["region_three_sections_bytes"]) for r in region.values()
    )
    core_low = core_low_set.count()
    core_high = core_high_set.count()
    players_total = sum(p["pack_bytes"] for p in players.values())
    whole_cache = players_total + sum(s.total for s in stages)
    cache = (
        players_total
        + common_bytes
        + sum(s.base for s in stages)
        + sum(obj_pack_bytes.values())
    )

    if core_conservative <= CORE_BUDGET:
        core_verdict = "confirmed"
    elif core_low > CORE_BUDGET:
        core_verdict = "revise"
    else:
        core_verdict = "provisional"

    return {
        "rom": {"bytes": n, "sha256": hashlib.sha256(rom).hexdigest()},
        "runs": {
            r.name: {
                "character": run_characters[r.name],
                "menu_end_frame": menu_end(r.events),
            }
            for r in runs
        },
        "sprite_sharing": {
            "frames": sum(s[0] for s in sat),
            "cells": sum(s[1] for s in sat),
            "tiles": sum(s[2] for s in sat),
            "frames_with_shared_tiles": sum(s[3] for s in sat),
        },
        "players": players,
        "stages": [
            {
                "stage": s.stage,
                "lz_streams": len(s.lz_streams),
                "lz_unpacked_bytes": s.lz_bytes,
                "lz_block_map_bytes": s.map_bytes,
                "object_tables": [f"{t:06X}" for t in s.object_tables],
                "object_art_bytes": s.object_art,
                "object_art_estimated_bytes": s.object_art_estimated,
                "stage_only_data_bytes": s.stage_only_data,
                "pack_bytes": s.total,
                "object_sections": {
                    str(k): [f"{f:06X}" for f in v]
                    for k, v in s.object_sections.items()
                },
                **region[s.stage],
            }
            for s in stages
        ],
        "object_packs": {f"{f:06X}": p for f, p in object_packs.items()},
        "common_lz": {
            "streams": [f"{src:06X}" for src in sorted(common_streams)],
            "unpacked_bytes": common_bytes,
        },
        "menu_lz": {
            "streams": [f"{src:06X}" for src in sorted(menu_lz)],
            "unpacked_bytes": sum(u for _, u, _ in menu_lz.values()),
        },
        "core": {
            "lower_bytes": core_low,
            "lower_many_stage_bytes": (core_low_set & many_stages).count(),
            "lower_one_stage_bytes": (core_low_set & one_stage).count(),
            "lower_menu_or_other_bytes": (
                core_low_set - many_stages - one_stage
            ).count(),
            "sound_sequence_bytes": snd_data.count(),
            "upper_bytes": core_high,
            "dma_other_bytes": dma_other.count(),
            "read_as_graphics_bytes": read_graphics.count(),
            "read_as_code_bytes": read_code.count(),
            "estimated_art_bytes": estimated_art,
            "upper_conservative_bytes": core_conservative,
            "top_readers": [
                {"pc": f"{pc:06X}", "bytes": k} for pc, k in readers.most_common(15)
            ],
        },
        "attribution": {
            "code_fetched": fetch.count(),
            "graphics": graphics.count(),
            "sound": sound.count(),
            "fill": (fill - fetch - graphics - sound - read).count(),
            "data_read": read.count(),
            "unresolved": unresolved.count(),
        },
        "unresolved_ranges": [
            {"start": f"{a:06X}", "end": f"{a + k - 1:06X}", "bytes": k}
            for a, k in sorted(unresolved.ranges(), key=lambda r: -r[1])
        ],
        "art_lengths": Counter(how for _, how in lengths.values()),
        "verdict": {
            "player_max_bytes": player_max,
            "player": "confirmed" if player_max <= PLAYER_BUDGET else "revise",
            "stage_max_bytes": stage_max,
            "stage": "confirmed" if stage_max <= STAGE_BUDGET else "revise",
            "stage_region_bytes": region_max,
            "stage_region": "fits" if region_max <= STAGE_BUDGET else "exceeds",
            "stage_region_three_sections_bytes": region_three_max,
            "core": core_verdict,
            "cart_cache_whole_packs_bytes": whole_cache,
            "cart_cache_bytes": cache,
            "cart_cache": "fits" if cache <= CART_BYTES else "exceeds",
        },
    }


# --------------------------------------------------------------- report


def kib(n: int) -> str:
    return f"{n / KIB:,.1f} KiB"


def markdown(result: dict[str, Any], command: str) -> str:
    r = result
    rom = r["rom"]
    v = r["verdict"]
    lines = [
        "# SoR2 USA size census (M2.1a)",
        "",
        f"Cartridge: {rom['bytes']:,} bytes, SHA-256 `{rom['sha256']}`.",
        "",
        f"Command: `{command}`",
        "",
        "## Verdict",
        "",
        "| Region | Budget | Measured | Verdict |",
        "| --- | ---: | ---: | --- |",
        (
            f"| Player pack (largest) | {kib(PLAYER_BUDGET)} | "
            f"{kib(v['player_max_bytes'])} | {v['player']} |"
        ),
        (
            f"| Stage pack holding all its art (largest) | {kib(STAGE_BUDGET)} | "
            f"{kib(v['stage_max_bytes'])} | {v['stage']} |"
        ),
        (
            "| Stage region: base + `COMMON.PAK` + two sections' objects (largest) | "
            f"{kib(STAGE_BUDGET)} | {kib(v['stage_region_bytes'])} | "
            f"{v['stage_region']} |"
        ),
        (
            "| Stage region with three sections' objects (margin) | "
            f"{kib(STAGE_BUDGET)} | {kib(v['stage_region_three_sections_bytes'])} | |"
        ),
        (
            f"| `CORE.PAK` (lower to conservative upper) | {kib(CORE_BUDGET)} | "
            f"{kib(r['core']['lower_bytes'])} to "
            f"{kib(r['core']['upper_conservative_bytes'])} | {v['core']} |"
        ),
        (
            f"| 4 MiB cart cache (P + COMMON + STG bases + OBJ) | {kib(CART_BYTES)} | "
            f"{kib(v['cart_cache_bytes'])} | {v['cart_cache']} |"
        ),
        "",
        "## Player packs",
        "",
        (
            "| Pack | Art table | Art range | Frames (seen) | Art | "
            "of it estimated | Table | Pack | Worst case |"
        ),
        "| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |",
    ]
    for name, p in r["players"].items():
        lines.append(
            f"| `P_{name}.PAK` | `{p['table']}` | `{p['art_range']}` | "
            f"{p['frames']} ({p['frames_observed']}) "
            f"| {p['art_bytes']:,} | {p['art_estimated_bytes']:,} | "
            f"{p['table_bytes']:,} | {kib(p['pack_bytes'])} "
            f"| {kib(p['worst_case_bytes'])} |"
        )
    lines += [
        "",
        "## Stage packs holding all their art",
        "",
        (
            "| Pack | LZ streams | LZ unpacked (of it block maps) | "
            "Object art ($AA00) | Stage-only data | Pack |"
        ),
        "| --- | ---: | ---: | ---: | ---: | ---: |",
    ]
    for s in r["stages"]:
        lines.append(
            f"| `STG{s['stage']}.PAK` | {s['lz_streams']} | "
            f"{s['lz_unpacked_bytes']:,} ({s['lz_block_map_bytes']:,}) | "
            f"{s['object_art_bytes']:,} | {s['stage_only_data_bytes']:,} | "
            f"{kib(s['pack_bytes'])} |"
        )
    lines += [
        "",
        "## Revised stage region",
        "",
        "| Object pack (art table) | Art | Table | Pack | Stages |",
        "| --- | ---: | ---: | ---: | --- |",
    ]
    for first, p in r["object_packs"].items():
        lines.append(
            f"| `${first}` | {p['art_bytes']:,} | {p['table_bytes']:,} | "
            f"{p['pack_bytes']:,} | {', '.join(str(s) for s in p['stages'])} |"
        )
    lines += [
        "",
        (
            f"`COMMON.PAK`: {len(r['common_lz']['streams'])} LZ streams loaded by "
            f"{COMMON_STAGES} or more stages, "
            f"{r['common_lz']['unpacked_bytes']:,} bytes unpacked. "
            f"Menu LZ streams: {len(r['menu_lz']['streams'])}, "
            f"{r['menu_lz']['unpacked_bytes']:,} bytes."
        ),
        "",
        (
            "| Stage | Base | Objects, one section | Two sections (which) | "
            "Three sections | Region | Region, three |"
        ),
        "| --- | ---: | ---: | ---: | ---: | ---: | ---: |",
    ]
    for s in r["stages"]:
        two_objs = ", ".join(str(x) for x in s["objects_two_sections"]) or "-"
        lines.append(
            f"| {s['stage']} | {s['base_bytes']:,} | {s['objects_current_bytes']:,} | "
            f"{s['objects_two_sections_bytes']:,} ({two_objs}) | "
            f"{s['objects_three_sections_bytes']:,} | {kib(s['region_bytes'])} | "
            f"{kib(s['region_three_sections_bytes'])} |"
        )
    c = r["core"]
    a = r["attribution"]
    lines += [
        "",
        "## `CORE.PAK` bounds",
        "",
        (
            f"- Lower: {c['lower_bytes']:,} bytes read as data on the runs "
            f"({c['lower_many_stage_bytes']:,} by two or more stages, "
            f"{c['lower_one_stage_bytes']:,} by one, "
            f"{c['lower_menu_or_other_bytes']:,} only in menus or elsewhere)."
        ),
        (
            f"- Sound sequence data read by the sound driver: "
            f"{c['sound_sequence_bytes']:,} bytes (not in either bound)."
        ),
        (
            f"- Upper: {c['upper_bytes']:,} bytes not attributed to code, "
            "graphics, sound or fill."
        ),
        (
            f"- Conservative upper: {c['upper_conservative_bytes']:,} bytes: "
            "the upper bound plus the sound sequence data, "
            f"{c['dma_other_bytes']:,} bytes DMA'd from outside the art tables "
            "and LZ streams, "
            f"{c['read_as_graphics_bytes']:,} bytes of graphics also read as data, "
            f"and {c['estimated_art_bytes']:,} bytes of estimated art blocks."
        ),
        "",
        (
            "Attribution of the cartridge: "
            f"code {a['code_fetched']:,}, graphics {a['graphics']:,}, "
            f"sound {a['sound']:,}, fill {a['fill']:,}, "
            f"data read {a['data_read']:,}, unresolved {a['unresolved']:,}."
        ),
        "",
        "Top data readers: "
        + ", ".join(f"`${x['pc']}` {x['bytes']:,}" for x in c["top_readers"]),
        "",
        "## Unresolved ranges (largest 25)",
        "",
        "| Start | End | Bytes |",
        "| --- | --- | ---: |",
    ]
    for u in r["unresolved_ranges"][:25]:
        lines.append(f"| `${u['start']}` | `${u['end']}` | {u['bytes']:,} |")
    s = r["sprite_sharing"]
    lines += [
        "",
        (
            f"Sprite tile sharing in the player window: {s['frames']:,} frames, "
            f"{s['cells']:,} cells, {s['tiles']:,} distinct tiles, "
            f"{s['frames_with_shared_tiles']} frames with shared tiles."
        ),
        "",
    ]
    return "\n".join(lines)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("rom", type=Path)
    parser.add_argument("out_dir", type=Path)
    parser.add_argument("runs", nargs="+", type=Path, help="--rom-map prefixes")
    parser.add_argument("--command", default="", help="recorded in the report")
    args = parser.parse_args(argv)
    rom = args.rom.read_bytes()
    runs = [load_run(p, len(rom)) for p in args.runs]
    result = census(rom, runs)
    args.out_dir.mkdir(parents=True, exist_ok=True)
    (args.out_dir / "census.json").write_text(json.dumps(result, indent=2) + "\n")
    report = markdown(result, args.command)
    (args.out_dir / "census.md").write_text(report)
    print(report)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
