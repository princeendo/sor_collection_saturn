"""Coverage bot for Streets of Rage 2 USA (EXP-0062).

Drives tools/host_ref/mdrt/bot_server.c: from the current state it tries every
two-chunk continuation of a play style's 60-frame input chunks (each in a
forked child), picks the best by game progress, runs its first chunk, and
repeats. Host-only runs hold player 1's life (--hold-life) so difficulty does
not stop it. Every candidate that faults is saved as a reproducer route.

Usage:
    invenv.sh python -m tools.host_ref.mdrt.sor2_bot SERVER ROM OUT_DIR
        [--style brawl] [--seed 1] [--frames 60000] [--stages 1]
        [--reference] [--boot SPANS] [--p2 mirror]

--reference (M2.2a) runs the server as the lag-free parity reference: the
original 68000 code (no natives), exact timing, --lag-free. --boot replaces
the boot spans (two-port spans, ``TICKS:P1/P2``); --p2 mirror gives player
2 each chunk player 1 gets.

OUT_DIR gets route.txt (every span run), progress.log and failures/.
"""

import argparse
import random
import shutil
import subprocess
import tempfile
from pathlib import Path

# Boot, title and menus to Stage 1 with Axel (EXP-0042's first 1,860 frames).
BOOT = "300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S 200:- 12:S 300:- 12:S"
# M2.2a: the same with 2 PLAYERS chosen on the menu; Axel and Blaze.
BOOT_2P = (
    "300:- 300:- 300:- 12:S 200:- 12:S 150:- 6:D 44:- 12:S 200:- 12:S/S 300:- 12:S"
)

MOVES = {
    "walkR": "60:R",
    "walkUR": "60:UR",
    "walkDR": "60:DR",
    "walkL": "60:L",
    "up": "30:U 30:R",
    "down": "30:D 30:R",
    "wait": "60:-",
}
STYLES = {
    "brawl": {
        "comboR": " ".join(["4:B 4:-"] * 7) + " 4:R",
        "comboL": "4:L " + " ".join(["4:LB 4:L"] * 7),
        "mashR": " ".join(["6:RB 6:R"] * 5),
        "mashL": " ".join(["6:LB 6:L"] * 5),
        "upMash": " ".join(["6:UB 6:U"] * 5),
        "downMash": " ".join(["6:DB 6:D"] * 5),
        "jkR": "1:RC 14:R 1:RB 20:R 1:RC 14:R 1:RB 8:R",
        "special": "1:A 59:-",
        "grandR": "4:R 4:- 4:R 1:RB 47:-",
    },
    "air": {
        "jkR": "1:RC 14:R 1:RB 20:R 1:RC 14:R 1:RB 8:R",
        "jkL": "1:LC 14:L 1:LB 20:L 1:LC 14:L 1:LB 8:L",
        "jumpR": "1:RC 30:R 29:-",
        "jumpB": "1:C 10:- 1:B 48:-",
        "comboR": " ".join(["4:B 4:-"] * 7) + " 4:R",
        "mashR": " ".join(["6:RB 6:R"] * 5),
        "mashL": " ".join(["6:LB 6:L"] * 5),
        "backAtk": "1:BC 59:-",
        "special": "1:A 59:-",
    },
    "grapple": {
        "grabR": "24:R 6:RB 6:R 6:RB 6:R 6:RB 6:-",
        "throwL": "24:R 2:- 1:LB 33:-",
        "grabL": "24:L 6:LB 6:L 6:LB 6:L 6:LB 6:-",
        "comboR": " ".join(["4:B 4:-"] * 7) + " 4:R",
        "mashR": " ".join(["6:RB 6:R"] * 5),
        "mashL": " ".join(["6:LB 6:L"] * 5),
        "fspecial": "4:R 1:RA 55:-",
        "special": "1:A 59:-",
        "jkR": "1:RC 14:R 1:RB 20:R 1:RC 14:R 1:RB 8:R",
    },
}

PLAYER = 0xEF00
ENEMIES = range(0xF100, 0xF700, 0x100)
BAR = 104


def w16(m: bytes, a: int) -> int:
    return int.from_bytes(m[a : a + 2], "big")


def s16(m: bytes, a: int) -> int:
    v = w16(m, a)
    return v - 0x10000 if v & 0x8000 else v


def state(m: bytes) -> dict[str, int]:
    enemies = [a for a in ENEMIES if w16(m, a)]
    total = sum(
        max(0, s16(m, a + 0x80)) + BAR * max(0, s16(m, a + 0x82)) for a in enemies
    )
    return {
        "stage": w16(m, 0xFC42),
        "section": w16(m, 0xFC44),
        "spawn": int.from_bytes(m[0xFCD2:0xFCD6], "big"),
        "x": w16(m, PLAYER + 0x02),
        "life": s16(m, PLAYER + 0x80),
        "lives": s16(m, PLAYER + 0x82),
        "enemy_total": total,
    }


def rank(st: dict[str, int]) -> tuple[int, int, int, int]:
    """Progress first (stage, section, spawn record), then the fight."""
    return (
        st["stage"],
        st["section"],
        st["spawn"],
        10 * st["x"] - 30 * st["enemy_total"] + 100 * st["life"] + 1000 * st["lives"],
    )


def mirror(spans: str) -> str:
    """Give player 2 player 1's buttons in every span."""
    out = []
    for span in spans.split():
        ticks, _, pads = span.partition(":")
        p1 = pads.partition("/")[0]
        out.append(f"{ticks}:{p1}/{p1}")
    return " ".join(out)


class Server:
    def __init__(
        self,
        path: str,
        rom: str,
        hold_life: bool,
        reference: bool = False,
        japan: bool = False,
    ) -> None:
        args = (
            [path, "--timing", "exact", "--lag-free"]
            if reference
            else [path, "--natives", "sor2", "--timing", "transfer"]
        )
        if hold_life:
            args.append("--hold-life")
        if japan:
            args.append("--japan")
        self.proc = subprocess.Popen(
            [*args, rom],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            text=True,
            bufsize=1,
        )

    def ask(self, line: str) -> str:
        assert self.proc.stdin is not None and self.proc.stdout is not None
        self.proc.stdin.write(line + "\n")
        self.proc.stdin.flush()
        return self.proc.stdout.readline().strip()

    def close(self) -> None:
        self.ask("quit") if self.proc.poll() is None else None
        self.proc.wait()


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("server")
    parser.add_argument("rom")
    parser.add_argument("out")
    parser.add_argument("--style", choices=sorted(STYLES), default="brawl")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--frames", type=int, default=60000)
    parser.add_argument(
        "--stages", type=int, default=1, help="stop on reaching this many stages"
    )
    parser.add_argument("--no-hold-life", action="store_true")
    parser.add_argument(
        "--reference", action="store_true", help="lag-free 68000 reference (M2.2a)"
    )
    parser.add_argument("--boot", default=BOOT, help="boot spans (two-port)")
    parser.add_argument("--p2", choices=["idle", "mirror"], default="idle")
    options = parser.parse_args()
    rng = random.Random(options.seed)
    chunks = dict(MOVES, **STYLES[options.style])
    if options.p2 == "mirror":
        chunks = {k: mirror(v) for k, v in chunks.items()}
    names = sorted(chunks)
    out = Path(options.out)
    (out / "failures").mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="bot-", dir=out))
    server = Server(
        options.server, options.rom, not options.no_hold_life, options.reference
    )
    route = options.boot.split()
    reply = server.ask("run " + options.boot)
    frame = int(reply.split()[1])
    log = (out / "progress.log").open("w")
    best_seen, stalled, failures = None, 0, 0
    try:
        while frame < options.frames:
            pairs = [(a, b) for a in names for b in names]
            for i, (a, b) in enumerate(pairs):
                server.ask(f"try {work} {i} {chunks[a]} {chunks[b]}")
            server.ask("wait")
            results = []
            for i, (a, b) in enumerate(pairs):
                fields = (work / f"{i}.txt").read_text().split()
                faulted = fields[2] == "1"
                if faulted:
                    failures += 1
                    tag = f"f{frame}-{a}-{b}"
                    (out / "failures" / f"{tag}.txt").write_text(
                        " ".join(route + f"{chunks[a]} {chunks[b]}".split())
                        + "\n"
                        + f"frame {fields[1]} pc {fields[3]} "
                        f"opcode {fields[4]} native {fields[5]}\n"
                    )
                    continue
                st = state((work / f"{i}.wram").read_bytes())
                results.append((rank(st), rng.random(), a, st))
            for p in work.iterdir():
                p.unlink()
            if not results:
                log.write(f"{frame} every candidate faulted\n")
                break
            results.sort(reverse=True)
            key, _, choice_name, st = results[0]
            choice: str | None = choice_name
            if (
                best_seen is not None
                and key[:3] == best_seen[:3]
                and key[3] <= best_seen[3]
            ):
                stalled += 1
            else:
                stalled = 0
            best_seen = max(best_seen, key) if best_seen else key
            if stalled >= 8:  # stuck: break ties at random among the top half
                choice = rng.choice(results[: max(1, len(results) // 2)])[2]
                stalled = 0
            if st["lives"] < 0:
                choice = None
            spans = (
                chunks[choice]
                if choice
                else ("12:S/S 48:-" if options.p2 == "mirror" else "12:S 48:-")
            )
            reply_fields = server.ask("run " + spans).split()
            frame = int(reply_fields[1])
            route += spans.split()
            log.write(
                f"{frame} {choice} stage {st['stage']} section {st['section']} "
                f"spawn {st['spawn']:06X} x {st['x']} enemies {st['enemy_total']} "
                f"lives {st['lives']} faults {failures}\n"
            )
            log.flush()
            if reply_fields[2] == "1":
                log.write(f"{frame} chosen chunk faulted: {' '.join(reply_fields)}\n")
                break
            if st["stage"] >= 2 * options.stages:
                break
    finally:
        server.close()
        (out / "route.txt").write_text(" ".join(route) + "\n")
        shutil.rmtree(work, ignore_errors=True)
        log.close()
    print(f"frames {frame}, faults {failures}, route {out / 'route.txt'}")


if __name__ == "__main__":
    main()
