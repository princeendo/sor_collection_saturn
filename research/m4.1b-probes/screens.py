"""Section 6 of the record: how much code only menus, story scenes, endings and the
like use. Runs the USA game (used.c), puts each mode against its code, and follows
the calls from the handlers of the modes for what did not run. An estimate."""

from __future__ import annotations

import itertools
import random
from collections import Counter

from common import (
    CHECKSUM,
    REGIONS,
    SOUND,
    Job,
    Used,
    aligned,
    out,
    program,
    run,
    second_controls,
    two_runs,
)
from tools.decomp.editions import DATA_CLASSES, blank

MODES = 0x00040A  # the table of 38 handlers, one for each value of $FFFB00
# Named by what each handler shows. Most come in pairs: one sets up, the next runs.
NAMES = {
    "logo, title": (0x02, 0x04, 0x06, 0x08, 0x0A),
    # Round and scene select, player select, menu, options, ranking (ten scores),
    # Japan's text screen, the players' biographies.
    "menu, selects, options, ranking, biographies": (
        *(0x10, 0x12, 0x14, 0x16, 0x18, 0x1A, 0x1C, 0x1E),
        *(0x34, 0x36, 0x38, 0x44, 0x46),
    ),
    "stage start and clear": (0x28, 0x2A, 0x2C, 0x2E),
    "scenes, story, endings": (0x24, 0x26, 0x3A, 0x3C, 0x3E),
    "result of a battle": (0x40, 0x42),
}
SCREEN = {m // 2 for ms in NAMES.values() for m in ms}
SECTIONS = (3, 3, 3, 3, 8, 8, 5, 4)
MENU = "250:- 6:S 114:- 6:S 114:- 6:S 114:- 6:S 114:- 60:-"  # 790 frames
POKE = 791


def presses(frames: int, buttons: str, seed: int) -> str:
    chance = random.Random(seed)
    kinds = buttons.split()
    spans = (
        f"8:{chance.choice(kinds)}/{chance.choice(kinds)}" for _ in range(frames // 8)
    )
    return f"{MENU} {' '.join(spans)}"


def jobs() -> list[Job]:
    def poke(*words: tuple[int, int]) -> str:
        return " ".join(f"{POKE} {a:X} {v:X}" for a, v in words)

    found: list[Job] = []
    fight = presses(3000, "R R RB B A U D RC", 4)
    for one, two in ((6, 8), (0xA, 4), (0xC, 2)):
        for stage, n in enumerate(SECTIONS):
            for section in range(stage >= 6, n):
                at = poke(
                    *((0xFB04, stage), (0xFB02, section), (0xFB00, 0x0C)),
                    *((0xFF18, one), (0xFF1A, two), (0xDF0C, one), (0xE00C, two)),
                    *((0xDF00, 0x58), (0xE000, 0x58), (0xFB06, 0)),
                )
                name = f"play-{stage}.{section}-{one:X}"
                found.append(("usa", name, fight, True, at))
    slow = presses(6000, "- - - - - - - - - - - - - - - - - - - S", 5)
    for flags in (0, 1):  # $FF88F1 and $FF88F2: which ending
        for scene in range(15):
            at = poke(
                (0x88EC, scene), (0x88F0, flags), (0x88F2, flags << 8), (0xFB00, 0x24)
            )
            found.append(("usa", f"scene-{scene}-{flags}", slow, False, at))
    menus = presses(6000, "- - - U D L R C A B S", 6)
    for mode in sorted(2 * m for m in SCREEN):
        for label, script in (("slow", slow), ("menus", menus)):
            at = poke((0xFB00, mode))
            found.append(("usa", f"mode-{mode:02X}-{label}", script, False, at))
    return found


def main() -> None:
    p = program("usa")
    modes: Counter[int] = Counter()

    kinds = aligned("usa", "jp").kinds[0]
    ff = [x for x, k in enumerate(blank(p.rom)) if k and kinds[x] and p.rom[x] == 0xFF]
    read: set[int] = set()  # of these, by any instruction or by DMA in any run

    def add(u: Used) -> None:
        for pc in u.ran:
            modes[pc] |= u.modes[pc]
        read.update(x for x in ff if u.dma[x] or u.reader[x] not in (0, CHECKSUM))

    for u in two_runs("usa"):
        add(u)
    todo, faults = jobs(), []
    for i in range(0, len(todo), 6):
        for key, u in run(todo[i : i + 6]).items():
            if u is None:
                faults.append(key)
            else:
                add(u)
            (out() / f"{key}.used").unlink(missing_ok=True)
    listed = set(p.owner)
    print("runs", len(todo) + 2, "with a fault (not counted)", faults)
    print(
        "ran",
        len(modes),
        "not listed",
        [f"{x:06X}" for x in sorted(set(modes) - listed)],
    )
    print("FF in runs of 32 or more", len(ff), "of them read in any run", len(read))
    first = [x for x in sorted(read) if x - 1 not in read]
    print("  read from", *(f"{x:06X}" for x in first))
    only = {x for x in ff if kinds[x] == 1 + DATA_CLASSES.index("only")}
    print("  only in the USA", len(only), "read", len(only & read))
    for lo, hi in itertools.pairwise(REGIONS):
        here = {x for x in ff if lo <= x < hi}
        print(f"  {lo:06X}-{hi - 1:06X} {len(here)} read {len(here & read)}")
    driver = listed.intersection(SOUND)
    print("sound driver:", len(driver), "instructions, ran", len(driver & set(modes)))
    for end in (0x2AD8, 0x2F04):
        some = [pc for pc in listed if 0x2A40 <= pc < end]
        print(
            f"from 002A40 to {end:06X}", len(some), "ran", sum(x in modes for x in some)
        )
    seen = 0
    for bits in modes.values():
        seen |= bits
    print("modes seen", [f"{2 * m:02X}" for m in range(64) if seen >> m & 1])

    routines = p.graph.routines
    called: dict[int, set[int]] = {s: set() for s in routines}
    sites: dict[int, set[int]] = {}
    table = [
        int.from_bytes(p.rom[a : a + 4], "big") for a in range(MODES, MODES + 152, 4)
    ]
    # That the main loop calls every mode's handler is no evidence that play does.
    loop = p.graph.tables[MODES]["sites"]
    for t, r in routines.items():
        for site in r.callers - (loop if t in table else set()):
            sites.setdefault(site, set()).add(t)
    for s, r in routines.items():
        called[s] = {t for pc in r.insns for t in sites.get(pc, ())}

    def reach(roots: set[int]) -> set[int]:
        done: set[int] = set()
        todo = [s for s in roots if s in routines]
        while todo:
            if (s := todo.pop()) not in done:
                done.add(s)
                todo += called[s] - done
        return {pc for s in done for pc in routines[s].insns}

    screen = sum(1 << m for m in SCREEN)
    in_play = {pc for pc, bits in modes.items() if bits & ~screen}
    play = {h for m, h in enumerate(table) if m not in SCREEN}
    vectors = {s for s, r in routines.items() if r.how == "vector"}
    resident = in_play | reach(play | vectors | (in_play & set(routines)))
    size = Counter[str]()
    for pc in listed:
        only = modes.get(pc, 0)
        if pc in in_play:
            size["ran in play"] += 1
        elif only:
            size["ran only on screens, play calls it" if pc in resident else ""] += 1
        elif pc in resident:
            size["did not run, play calls it"] += 1
    ran = {pc for pc in modes if pc in listed and pc not in resident}
    called_by = (
        reach({table[m] for m in SCREEN} | (ran & set(routines))) - resident - ran
    )
    del size[""]
    size["ran only on screens"] = len(ran)
    size["did not run, only screens call it"] = len(called_by)
    size["did not run, reached by tables only"] = len(
        listed - resident - ran - called_by
    )
    for k, n in size.items():
        print(f"{n:6} {k}")
    print(sum(size.values()), "in all;", len(ran | called_by), "for screens only")
    for name, ms in NAMES.items():
        mask = sum(1 << m // 2 for m in ms)
        some = {pc for pc in listed - in_play if modes.get(pc, 0) & mask}
        alone = {pc for pc in some if not modes[pc] & ~mask}
        print(f"  {name}: {len(some)} ran, not in play; on this only {len(alone)}")
    pad = second_controls(aligned("usa", "jp"))[1]
    print("sound driver, counted for play:", len(driver & resident))
    both = len(pad & (ran | called_by))
    print("second controls:", len(pad), "of them counted for screens", both)
    never = listed - resident - ran - called_by
    print("reached by tables only, by 32 KiB:", end=" ")
    print(
        {
            f"{k << 15:06X}": n
            for k, n in sorted(Counter(pc >> 15 for pc in never).items())
        }
    )
    print("for screens, by 32 KiB:", end=" ")
    print(
        {
            f"{k << 15:06X}": n
            for k, n in sorted(Counter(pc >> 15 for pc in ran | called_by).items())
        }
    )


main()
