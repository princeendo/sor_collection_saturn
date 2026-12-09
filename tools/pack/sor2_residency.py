"""INV-005: replay *SoR2*'s pack accesses against a residency model.

The Saturn holds a stage's packs in the 508 KiB Low WRAM stage region and
the players' art in two 160 KiB slots (master plan §3.2). This module
replays, in tick order, every LZ stream and cartridge art DMA a route made
(``run_mdrt --rom-map`` events) against a state machine that decides what
is resident from the game's own state per tick (``--frame-extra``: mode
``$FC02``, stage ``$FC42``, section ``$FC44``, player kinds ``$EF0C`` and
``$F00C`` and states ``$EF00`` and ``$F000``, play mode ``$FC18``) and
reports:

- every access that no resident pack (or ``CORE_US.PAK``, always resident)
  holds: must be none;
- each load: the tick its trigger fired, what changed, the tick the pack is
  first read and the screen at both (display off, black, or live play,
  from VDP register 1 and ``--frame-lit``);
- the stage region's peak, in whole 2,048-byte sectors, placed first-fit
  (a load that finds no hole large enough is a failure).

The residency rule (the INV-005 contract, ``research/inv-005-residency-
contract.md``):

- stage region, in a stage or the attract demo (mode $14 or $08, stage
  word below 16): ``COMMON``, ``STG<n>`` and the object packs of the last
  object-showing section at or before the current one and of the next one
  after it, each object pack in one of two fixed slots at the region's top;
- character select (mode $18): ``MENU`` and two player packs
  (``SELECT_REGION``), the other two in the player slots: select animates
  whichever character each cursor is on. Leaving select, each slot takes
  its cursor's character, copied from wherever it is;
- Duel (mode $20): ``MENU``, ``STG1`` (the stream ``$1BBE80`` every Duel
  unpacks) and ``STG<n>`` for the stage option ($FC44 = 2 * (n - 1));
- after Stage 8 has been played and the stage word passes it: ``ENDING``
  and ``MENU`` (the game unpacks menu streams after the ending);
- otherwise (boot, title, menus, options, continue): ``MENU``;
- player slots in play and Duel: slot n is loaded with ``P_<player n's
  kind>`` when player n's state is below $36 (in play, or $34: the
  in-stage "SELECT PLAYER" picker of a joining player, whose kind follows
  the cursor), and keeps it until another pack is wanted there. A pack
  already resident anywhere is copied, not read from the CD.

    ./invenv.sh python -m tools.pack.sor2_residency RUN_DIR PAK_DIR JSON_OUT
"""

from __future__ import annotations

import argparse
import bisect
import hashlib
import json
import sys
from collections.abc import Iterable, Mapping, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from tools.pack import spak

SECTOR = 2048
STAGE_REGION = 508 * 1024
PLAYER_SLOT = 160 * 1024
IN_GAME = 0x14
DEMO = 0x08  # the attract demo plays a stage
SELECT = 0x18
DUEL_MODE = 0x20
PLAY_MODES = (IN_GAME, DEMO)
ENDING_STAGE_WORD = 16  # stage word past Stage 8 ($FC42 = 2 * (n - 1))
OUT_OF_PLAY = 0x36  # a player object's state word: $36 and up, not in play
JOIN_SELECT = 0x34  # the in-stage player select of a joining player
KIND_NAMES = {
    0: "MAX",
    2: "AXEL",
    4: "BLAZE",
    6: "SKATE",
}  # $EF0C / $F00C (checked per run)
PLAYER_VRAM = {0x3000: 1, 0x3A00: 2}
OBJECT_VRAM = 0xAA00
# Select keeps every player pack: these two in the slots, the rest in the
# stage region beside MENU (the chosen ones are copied to the slots after).
SELECT_SLOTS = ("P_MAX", "P_AXEL")
SELECT_REGION = ("P_BLAZE", "P_SKATE")
OBJECT_SLOT = 112_640  # the largest OBJ pack in sectors (OBJ5): two at the region's top
ROUTES = (
    "1p-brawl",
    "1p-air",
    "1p-grapple",
    "2p-ab-brawl",
    "2p-ms-air",
    "char0",
    "char1",
    "char2",
    "char3",
    "duel",
    "continue-gameover",
    "options",
)
EXTRA_ROUTES = (
    "p2-join",
    "attract-idle",
    "duel-stage-02",
    "duel-stage-04",
    "duel-stage-06",
    "duel-stage-08",
    "duel-stage-0a",
    "duel-stage-0c-p2-ko",
    "duel-stage-0e",
)


def sectors(n: int) -> int:
    return -(-n // SECTOR) * SECTOR


# ------------------------------------------------------------------ inputs


@dataclass(frozen=True)
class State:
    mode: int  # $FC03 & $7C
    stage: int  # $FC42 word
    section: int  # $FC44 word
    p1: int  # $EF0C word
    p2: int  # $F00C word
    play: int  # $FC18 word: 0 one player, 1 two, 2 Duel
    p1_state: int  # $EF00 word
    p2_state: int  # $F000 word
    display: bool  # VDP register 1 bit 6
    lit: int  # CRAM colours not black

    @property
    def screen(self) -> str:
        if not self.display:
            return "display-off"
        return "black" if self.lit == 0 else "live"


@dataclass(frozen=True)
class Access:
    tick: int
    kind: str  # "lz" or "art"
    address: int
    length: int  # packed bytes (lz) or DMA bytes (art)
    vram: int  # DMA destination (art), 0 for lz
    stage: int  # $FC42 at the access (-1: not known, use the tick's)
    section: int  # $FC44 at the access


def read_states(ctx_lines: Iterable[str], lit_lines: Iterable[str]) -> dict[int, State]:
    lit = {}
    for line in lit_lines:
        f = line.split()
        if f:
            lit[int(f[0])] = int(f[1])
    out = {}
    for line in ctx_lines:
        f = line.split()
        if not f:
            continue
        b = [int(x, 16) for x in f[-16:]]
        w = [(b[i] << 8) | b[i + 1] for i in range(0, 16, 2)]
        tick = int(f[0])
        out[tick] = State(
            b[1] & 0x7C,
            w[1],
            w[2],
            w[3],
            w[4],
            w[5],
            w[6],
            w[7],
            bool(int(f[1][2:4], 16) & 0x40),
            lit.get(tick, 64),
        )
    return out


def read_accesses(event_lines: Iterable[str]) -> list[Access]:
    """LZ calls and DMAs from the cartridge, in tick order (as written)."""
    out = []
    for line in event_lines:
        f = line.split()
        if not f or f[0] not in ("lz", "dma"):
            continue
        tick, ctx = int(f[1]), int(f[2])
        stage = 2 * (ctx - 1) if 1 <= ctx <= 8 else -1
        if f[0] == "lz":
            out.append(
                Access(tick, "lz", int(f[3], 16), int(f[4]), 0, stage, int(f[7]))
            )
            continue
        src = int(f[3], 16)
        if src >= 0x400000:  # work RAM or VDP: not the cartridge
            continue
        out.append(Access(tick, "art", src, int(f[4]), int(f[6], 16), stage, int(f[7])))
    return out


@dataclass
class PackSet:
    """Each pack's sector-rounded size and what it holds: LZ stream starts
    (an entry whose unpacked size differs from its cartridge bytes) and raw
    ranges."""

    size: dict[str, int] = field(default_factory=dict)
    lz: dict[str, set[int]] = field(default_factory=dict)
    raw: dict[str, list[tuple[int, int]]] = field(default_factory=dict)

    def add(
        self, name: str, size: int, index: Sequence[tuple[int, int, int, int]]
    ) -> None:
        self.size[name] = sectors(size)
        self.lz[name] = {a for a, rom_bytes, _, n in index if rom_bytes != n}
        self.raw[name] = sorted(
            (a, rom_bytes) for a, rom_bytes, _, n in index if rom_bytes == n
        )

    def holds(self, name: str, acc: Access) -> bool:
        if acc.kind == "lz":  # only a stream stored unpacked serves an LZ call
            return acc.address in self.lz[name]
        return self._raw(name, acc.address, acc.length)

    def _raw(self, name: str, address: int, length: int) -> bool:
        ranges = self.raw[name]
        i = bisect.bisect_right(ranges, (address, 1 << 32)) - 1
        return i >= 0 and ranges[i][0] + ranges[i][1] >= address + max(length, 1)

    def holders(self, acc: Access) -> list[str]:
        return [n for n in self.size if self.holds(n, acc)]


def load_packs(pak_dir: Path) -> PackSet:
    packs = PackSet()
    for path in sorted(pak_dir.glob("*.PAK")):
        if path.stem == "SFX" or path.stem.startswith("CORE_JP"):
            continue
        blob = path.read_bytes()
        packs.add(path.stem, len(blob), spak.parse(blob).index)
    return packs


# ------------------------------------------------------------------ the rule


def object_window(sections: Mapping[int, Sequence[str]], section: int) -> list[str]:
    """Objects of the last object-showing section at or before ``section``
    and of the first one after it."""
    order = sorted(sections)
    i = bisect.bisect_right(order, section)
    out: list[str] = []
    for s in order[max(0, i - 1) : i + 1]:
        out += [o for o in sections[s] if o not in out]
    return out


@dataclass
class Rule:
    stage_sections: dict[
        int, dict[int, list[str]]
    ]  # stage 1-8 -> section word -> objects
    kind_names: dict[int, str] = field(default_factory=lambda: dict(KIND_NAMES))

    def stage_region(self, st: State, played_stage8: bool) -> tuple[str, list[str]]:
        """(phase, packs) the stage region holds at this state."""
        if st.mode in PLAY_MODES and st.stage < ENDING_STAGE_WORD:
            n = st.stage // 2 + 1
            objs = object_window(self.stage_sections.get(n, {}), st.section)
            return f"stage {n}", ["COMMON", f"STG{n}", *objs]
        if st.mode == SELECT:
            return "select", ["MENU", *SELECT_REGION]
        if st.mode == DUEL_MODE:
            # Option $FFFD12 = $00-$0E (in $FC44) is stage n = option / 2 + 1's
            # backdrop; every Duel also unpacks $1BBE80, which only STG1 holds.
            n = st.section // 2 + 1
            return f"duel {st.section:02X}", list(
                dict.fromkeys(["MENU", "STG1", f"STG{n}"])
            )
        if st.stage >= ENDING_STAGE_WORD and played_stage8:
            return "ending", ["ENDING", "MENU"]
        return "menus", ["MENU"]

    def select_choice(self, st: State) -> tuple[str | None, str | None]:
        return tuple(  # type: ignore[return-value]
            f"P_{self.kind_names[k]}" if k in self.kind_names else None
            for k in (st.p1, st.p2)
        )

    def slots(self, st: State) -> tuple[str | None, str | None]:
        if st.mode == SELECT:
            return SELECT_SLOTS
        if st.mode not in PLAY_MODES and st.mode != DUEL_MODE:
            return None, None
        if (
            st.mode in PLAY_MODES and st.stage >= ENDING_STAGE_WORD
        ):  # the ending: no player art
            return None, None

        def slot(kind: int, state: int) -> str | None:
            in_play = state < OUT_OF_PLAY and kind in self.kind_names
            return f"P_{self.kind_names[kind]}" if in_play else None

        return slot(st.p1, st.p1_state), slot(st.p2, st.p2_state)


# ------------------------------------------------------------------ the replay


@dataclass
class Load:
    pack: str
    where: str  # "stage", "slot1", "slot2"
    tick: int
    trigger: str  # what changed
    screen: str
    source: str = "cd"  # or "copy": already resident elsewhere
    first_read: int | None = None
    first_read_screen: str | None = None
    dark_before_read: int | None = (
        None  # first display-off/black tick in [tick, first_read]
    )

    @property
    def lead(self) -> int | None:
        return None if self.first_read is None else self.first_read - self.tick


class Region:
    """Whole sectors; evictions before loads. Object packs take one of two
    fixed slots at the top; the rest are placed first-fit from the bottom."""

    def __init__(self, size: int, object_slot: int = OBJECT_SLOT) -> None:
        self.size = size
        self.object_slot = object_slot
        self.at: dict[str, tuple[int, int]] = {}  # pack -> (offset, bytes)

    def place_object(self, name: str, n: int) -> bool:
        if n > self.object_slot:
            return False
        for o in (self.size - self.object_slot, self.size - 2 * self.object_slot):
            if all(
                o + self.object_slot <= p or p + m <= o for p, m in self.at.values()
            ):
                self.at[name] = (o, n)
                return True
        return False

    def used(self) -> int:
        return sum(n for _, n in self.at.values())

    def high_water(self) -> int:
        return max((o + n for o, n in self.at.values()), default=0)

    def place(self, name: str, n: int) -> bool:
        spans = sorted(self.at.values())
        start = 0
        for o, m in [*spans, (self.size, 0)]:
            if o - start >= n:
                self.at[name] = (start, n)
                return True
            start = max(start, o + m)
        return False


@dataclass
class Result:
    route: str
    ticks: int
    accesses: int = 0
    misses: list[dict[str, Any]] = field(default_factory=list)
    unpacked: list[dict[str, Any]] = field(default_factory=list)
    loads: list[Load] = field(default_factory=list)
    peak_region: int = 0
    peak_region_packs: list[str] = field(default_factory=list)
    peak_slot: int = 0
    placement_failures: list[dict[str, Any]] = field(default_factory=list)
    phases: list[tuple[int, str]] = field(default_factory=list)

    @property
    def passed(self) -> bool:
        return not self.misses and not self.unpacked and not self.placement_failures


def _changes(a: State | None, b: State) -> str:
    if a is None:
        return "boot"
    names = [
        ("mode", "mode"),
        ("stage", "stage"),
        ("section", "section"),
        ("p1", "p1 kind"),
        ("p2", "p2 kind"),
        ("p1_state", "p1 state"),
        ("p2_state", "p2 state"),
        ("play", "play mode"),
    ]
    return (
        ",".join(label for attr, label in names if getattr(a, attr) != getattr(b, attr))
        or "same"
    )


def replay(
    route: str,
    states: Mapping[int, State],
    accesses: Sequence[Access],
    packs: PackSet,
    rule: Rule,
    core: str = "CORE_US",
) -> Result:
    res = Result(route, max(states) if states else 0)
    region = Region(STAGE_REGION)
    slots: list[str | None] = [None, None]
    open_loads: dict[str, Load] = {}  # resident pack -> its load
    by_tick: dict[int, list[Access]] = {}
    for acc in accesses:
        by_tick.setdefault(acc.tick, []).append(acc)
    played_stage8 = False
    prev: State | None = None
    pending_dark: list[Load] = []
    phase = None

    def apply(st: State, tick: int, trigger: str) -> None:
        nonlocal phase
        name, want = rule.stage_region(st, played_stage8)
        wanted = rule.slots(st)
        if phase == "select" and name != "select":
            # Leaving select: both cursors' characters go to the slots (copies)
            # before the stage region is overwritten.
            wanted = rule.select_choice(st)
        if name != phase:
            res.phases.append((tick, name))
            phase = name
        was = set(region.at) | {s for s in slots if s is not None}
        for i, p in enumerate(wanted):
            # A slot keeps its pack while its player is out (a death, a menu):
            # it changes only when another pack is wanted there.
            if p is None or p == slots[i]:
                continue
            old = slots[i]
            slots[i] = p
            if old is not None and old not in slots:
                open_loads.pop(old, None)
            res.peak_slot = max(res.peak_slot, packs.size.get(p, 0))
            if packs.size.get(p, 0) > PLAYER_SLOT:
                res.placement_failures.append(
                    {"tick": tick, "pack": p, "why": "larger than a player slot"}
                )
            ld = Load(
                p,
                f"slot{i + 1}",
                tick,
                trigger,
                st.screen,
                "copy" if p in was else "cd",
            )
            res.loads.append(ld)
            open_loads.setdefault(p, ld)
            pending_dark.append(ld)
            was.add(p)
        for p in [p for p in region.at if p not in want]:
            del region.at[p]
            open_loads.pop(p, None)
        for p in want:
            if p in region.at:
                continue
            if p not in packs.size:
                res.placement_failures.append(
                    {"tick": tick, "pack": p, "why": "no such pack"}
                )
                continue
            obj = p.startswith("OBJ")
            if not (
                region.place_object(p, packs.size[p])
                if obj
                else region.place(p, packs.size[p])
            ):
                res.placement_failures.append(
                    {
                        "tick": tick,
                        "pack": p,
                        "why": "no hole",
                        "resident": sorted(region.at),
                        "used": region.used(),
                    }
                )
                continue
            ld = Load(
                p, "stage", tick, trigger, st.screen, "copy" if p in was else "cd"
            )
            res.loads.append(ld)
            open_loads[p] = ld
            pending_dark.append(ld)
        if region.used() > res.peak_region:
            res.peak_region = region.used()
            res.peak_region_packs = sorted(region.at)

    for tick in sorted(states):
        st = states[tick]
        for acc in by_tick.get(tick, []):
            # The stage and section as they were at the access (the hook runs
            # where the game writes them, before it reads the new data).
            at = st
            if acc.stage >= 0 and (acc.stage != st.stage or acc.section != st.section):
                at = State(
                    st.mode,
                    acc.stage,
                    acc.section,
                    st.p1,
                    st.p2,
                    st.play,
                    st.p1_state,
                    st.p2_state,
                    st.display,
                    st.lit,
                )
            if at != prev:
                apply(at, tick, _changes(prev, at))
                prev = at
            res.accesses += 1
            if core in packs.size and packs.holds(core, acc):
                continue
            resident = list(region.at) + [s for s in slots if s is not None]
            hit = [p for p in resident if packs.holds(p, acc)]
            if not hit:
                rec = {
                    "tick": tick,
                    "kind": acc.kind,
                    "address": f"{acc.address:06X}",
                    "length": acc.length,
                    "vram": f"{acc.vram:04X}",
                    "phase": phase,
                    "holders": packs.holders(acc),
                    "resident": resident,
                }
                (res.misses if rec["holders"] else res.unpacked).append(rec)
                continue
            for p in hit:
                ld = open_loads.get(p)
                if ld is not None and ld.first_read is None:
                    ld.first_read = tick
                    ld.first_read_screen = st.screen
        if st.mode == IN_GAME and st.stage == ENDING_STAGE_WORD - 2:
            played_stage8 = True
        if st != prev:
            apply(st, tick, _changes(prev, st))
            prev = st
        if st.screen != "live" and pending_dark:
            for ld in pending_dark:
                if ld.dark_before_read is None and (
                    ld.first_read is None or tick <= ld.first_read
                ):
                    ld.dark_before_read = tick
            pending_dark = [
                ld
                for ld in pending_dark
                if ld.first_read is None and ld.dark_before_read is None
            ]
    return res


# ------------------------------------------------------------------ report


def summarize(res: Result) -> dict[str, Any]:
    loads = [ld for ld in res.loads if ld.first_read is not None]
    live = [ld for ld in loads if ld.screen == "live"]
    return {
        "ticks": res.ticks,
        "accesses": res.accesses,
        "misses": len(res.misses),
        "miss_examples": res.misses[:8],
        "unpacked": len(res.unpacked),
        "unpacked_examples": res.unpacked[:8],
        "placement_failures": res.placement_failures,
        "peak_stage_region_bytes": res.peak_region,
        "peak_stage_region_packs": res.peak_region_packs,
        "peak_player_slot_bytes": res.peak_slot,
        "loads": len(res.loads),
        "loads_read": len(loads),
        "loads_triggered_live": len(live),
        "phases": res.phases,
        "load_table": [
            {
                "pack": ld.pack,
                "where": ld.where,
                "tick": ld.tick,
                "trigger": ld.trigger,
                "screen": ld.screen,
                "source": ld.source,
                "first_read": ld.first_read,
                "first_read_screen": ld.first_read_screen,
                "lead_ticks": ld.lead,
                "dark_before_read": ld.dark_before_read,
            }
            for ld in res.loads
        ],
        "pass": res.passed,
    }


# CD and BGM figures for the arbitration arithmetic
# (research/inv-005-residency-contract.md).
CD_BYTES_PER_S = 150 * SECTOR  # 2x speed, Mode 1 user data
BGM_BYTES_PER_S = 32_000  # .ADP: one byte per stereo sample at 32 kHz (M0.3)
RING_BYTES = 64 * SECTOR  # SAT_LOW_STREAM_SIZE (boot_handoff.h)
FIFO_BYTES = 0x10000  # SAT_AUDIO_FIFO_BYTES (sat_audio_layout.h)
SEEK_S = 1.0  # Estimate: allowance per seek, not measured (two per pack read)
READ_START_RING = 48 * SECTOR  # a live pack read starts only with this much in the ring
READ_START_FIFO = 48 * 1024  # and this much in the Sound RAM FIFO


def read_seconds(n: int, seeks: int = 2) -> float:
    return n / CD_BYTES_PER_S + seeks * SEEK_S


def classify(ld: Mapping[str, Any]) -> str:
    """dark: a display-off or black tick comes at or before the first read
    (the load runs there); live: the first read comes in live play first;
    unread: evicted before any read."""
    if ld["source"] != "cd":
        return "copy"
    if ld["first_read"] is None:
        return "unread"
    dark = ld["dark_before_read"]
    return "dark" if dark is not None and dark <= ld["first_read"] else "live"


def aggregate(
    routes: Mapping[str, Mapping[str, Any]], size: Mapping[str, int]
) -> dict[str, Any]:
    classes: dict[str, int] = {}
    live: list[dict[str, Any]] = []
    dark_window: dict[tuple[str, int], int] = {}
    unread_bytes = 0
    for name, r in routes.items():
        for ld in r["load_table"]:
            c = classify(ld)
            classes[c] = classes.get(c, 0) + 1
            if c == "live":
                live.append({"route": name, **ld, "bytes": size[ld["pack"]]})
            elif c in ("dark", "unread") and ld["dark_before_read"] is not None:
                key = (name, ld["dark_before_read"])
                dark_window[key] = dark_window.get(key, 0) + size[ld["pack"]]
            if c == "unread":
                unread_bytes += size[ld["pack"]]
    worst_dark = max(dark_window.items(), key=lambda kv: kv[1], default=(("", 0), 0))
    objects = [x for x in live if x["pack"].startswith("OBJ")]
    players = [x for x in live if x["pack"].startswith("P_")]
    worst_live = max((x["bytes"] for x in live), default=0)
    start = READ_START_RING + READ_START_FIFO
    full = RING_BYTES + FIFO_BYTES
    return {
        "load_classes": classes,
        "unread_bytes": unread_bytes,
        "largest_dark_window": {
            "route": worst_dark[0][0],
            "tick": worst_dark[0][1],
            "bytes": worst_dark[1],
            "read_s_no_seeks": worst_dark[1] / CD_BYTES_PER_S,
        },
        "live_object_loads": len(objects),
        "live_object_min_lead_ticks": min(
            (x["lead_ticks"] for x in objects), default=None
        ),
        "live_object_max_bytes": max((x["bytes"] for x in objects), default=0),
        "live_player_loads": players,
        "bgm": {
            "buffer_full_s": full / BGM_BYTES_PER_S,
            "buffer_at_read_start_s": start / BGM_BYTES_PER_S,
            "worst_live_pack_bytes": worst_live,
            "worst_live_read_s": read_seconds(worst_live),
            "worst_player_pack_bytes": max(size[p] for p in size if p.startswith("P_")),
            "worst_player_read_s": read_seconds(
                max(size[p] for p in size if p.startswith("P_"))
            ),
            "margin_at_read_start_s": start / BGM_BYTES_PER_S
            - read_seconds(
                max(worst_live, max(size[p] for p in size if p.startswith("P_")))
            ),
            "seek_allowance_s": SEEK_S,
        },
    }


def stage_sections(layout: Mapping[str, Any]) -> dict[int, dict[int, list[str]]]:
    return {
        s["stage"]: {int(k): v for k, v in s["sections"].items()}
        for s in layout["stages"]
    }


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("run_dir", type=Path)
    ap.add_argument("pak_dir", type=Path)
    ap.add_argument("json_out", type=Path)
    ap.add_argument(
        "--layout", type=Path, default=Path(__file__).with_name("sor2_layout.json")
    )
    ap.add_argument("--command", default="")
    args = ap.parse_args(argv)
    packs = load_packs(args.pak_dir)
    rule = Rule(stage_sections(json.loads(args.layout.read_text())))
    report: dict[str, Any] = {
        "command": args.command,
        "inputs_sha256": dict(
            reversed(line.split(maxsplit=1))  # "HASH  PATH" lines (shasum)
            for line in (args.run_dir / "inputs.sha256").read_text().splitlines()
        )
        if (args.run_dir / "inputs.sha256").exists()
        else {},
        "pack_bytes_sectors": packs.size,
        "pack_sha256": {
            p.stem: hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(args.pak_dir.glob("*.PAK"))
        },
        "routes": {},
    }
    ok = True
    for name in ROUTES + EXTRA_ROUTES:
        base = args.run_dir / name
        if not Path(f"{base}.ctx").exists():
            print(f"{name}: no trace", file=sys.stderr)
            ok = ok and name in EXTRA_ROUTES
            continue
        states = read_states(
            Path(f"{base}.ctx").read_text().splitlines(),
            Path(f"{base}.lit").read_text().splitlines(),
        )
        accesses = read_accesses(Path(f"{base}.events").read_text().splitlines())
        res = replay(name, states, accesses, packs, rule)
        s = summarize(res)
        report["routes"][name] = s
        ok = ok and res.passed
        verdict = "PASS" if res.passed else "FAIL"
        print(
            f"{name}: {res.ticks} ticks, {res.accesses} accesses, "
            f"{len(res.misses)} misses, {len(res.unpacked)} unpacked, "
            f"{len(res.placement_failures)} placement failures, "
            f"peak region {res.peak_region:,} B, "
            f"{s['loads_triggered_live']} loads triggered in live play: {verdict}"
        )
    base = max(packs.size["COMMON"] + packs.size[f"STG{n}"] for n in range(1, 9))
    report["stage_region_layout"] = {
        "region_bytes": STAGE_REGION,
        "object_slot_bytes": OBJECT_SLOT,
        "object_slot_offsets": [
            STAGE_REGION - 2 * OBJECT_SLOT,
            STAGE_REGION - OBJECT_SLOT,
        ],
        "largest_base_bytes": base,
        "bound_bytes": base + 2 * OBJECT_SLOT,
    }
    cart, at = (
        {},
        0x02400000,
    )  # 4 MiB cart cache: packs in whole sectors, then the table
    for p in (
        ["MENU", "P_AXEL", "P_BLAZE", "P_MAX", "P_SKATE", "COMMON"]
        + [f"STG{n}" for n in range(1, 9)]
        + [f"OBJ{n}" for n in range(1, 8)]
        + ["ENDING"]
    ):
        cart[p] = {"address": f"0x{at:08X}", "bytes": packs.size[p]}
        at += packs.size[p]
    report["cart_cache"] = {
        "packs": cart,
        "table": f"0x{at:08X}",
        "pack_bytes": at - 0x02400000,
    }
    twelve = {k: v for k, v in report["routes"].items() if k in ROUTES}
    report["aggregate_twelve"] = aggregate(twelve, packs.size)
    report["aggregate_all"] = aggregate(report["routes"], packs.size)
    report["pass"] = ok
    args.json_out.write_text(json.dumps(report, indent=1) + "\n")
    print("RESIDENCY " + ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
