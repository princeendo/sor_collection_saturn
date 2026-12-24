"""Input scripts for sor1_native_run.sh: a whole game of research/m3.1b-routes, cut
at a random tick and gone on with random pads.

Usage: python -m tests.parity.sor1_random_routes OUT_DIR COUNT [SEED]

Half keep the route's name first, so the players' life is held; half begin with
free-, so they can die, continue and see the ranking. Half of each are jp-: cut
from the Japanese recording where that game has one, else the USA recording
played on a Japanese console.
"""

from __future__ import annotations

import random
import sys
from pathlib import Path

ROUTES = Path(__file__).resolve().parents[2] / "research" / "m3.1b-routes"
GAMES = (
    "1p-adam",
    "1p-axel",
    "1p-blaze",
    "2p-bad-ending",
    "2p-blaze",
    "2p-good-ending",
)
TICKS = 12_000  # of random pads
DIRECTIONS = ["", "R", "R", "R", "L", "L", "U", "D", "UR", "DR", "UL", "DL"]
BUTTONS = [""] * 6 + ["B"] * 6 + ["C"] * 3 + ["BC"] * 2 + ["A"]


def pad(rng: random.Random) -> str:
    if rng.random() < 0.003:
        return "S"
    return (rng.choice(DIRECTIONS) + rng.choice(BUTTONS)) or "-"


def script(rng: random.Random, route: str, players: int) -> str:
    steps = [(int(n), pads) for n, pads in (s.split(":") for s in route.split())]
    cut = rng.randrange(2_000, sum(n for n, _ in steps))
    out, t = [], 0
    for n, pads in steps:
        take = min(n, cut - t)
        if take <= 0:
            break
        out.append(f"{take}:{pads}")
        t += take
    t = 0
    while t < TICKS:
        n = rng.choice((2, 2, 4, 6, 12, 30))
        out.append(f"{n}:" + "/".join(pad(rng) for _ in range(players)))
        t += n
    return " ".join(out) + "\n"


def recording(jp: str, game: str) -> Path:
    own = ROUTES / f"{jp}{game}.txt"
    return own if own.exists() else ROUTES / f"{game}.txt"


def main(out_dir: str, count: str, seed: str = "1") -> None:
    rng = random.Random(int(seed))
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    for i in range(int(count)):
        game = GAMES[i % len(GAMES)]
        jp = "jp-" if i // 6 % 2 else ""
        text = recording(jp, game).read_text(encoding="utf-8")
        name = jp + ("free-" if i // 12 % 2 else "")
        path = out / f"{name}{game}-{seed}-{i:03}.txt"
        path.write_text(script(rng, text, int(game[0])), encoding="utf-8")


if __name__ == "__main__":
    main(*sys.argv[1:])
