"""Route bot for Streets of Rage 1 (M3.1b-routes).

Drives tools/host_ref/mdrt/bot_server.c as sor2_bot.py does, always as the
lag-free parity reference with life held: from the current state it tries every
pair of 60-frame input chunks, keeps the best by game progress, and runs the
first of the pair. The work RAM addresses are in research/m3.1b-sor1-ref.md.

Usage:
    invenv.sh python -m tools.host_ref.mdrt.sor1_bot SERVER ROM OUT_DIR
        [--style brawl] [--seed 1] [--frames 120000] [--who axel]
        [--p2 mirror] [--resume ROUTE] [--japan]

--resume starts from a recorded route file instead of the boot spans.
OUT_DIR gets route.txt (every span run) and progress.log.
"""

import argparse
import random
import shutil
import tempfile
from pathlib import Path

from tools.host_ref.mdrt.sor2_bot import MOVES, STYLES, Server, mirror, s16, w16

SELECT = {
    "adam": "300:-",
    "axel": "240:- 6:R 54:-",
    "blaze": "240:- 6:R 20:- 6:R 28:-",
}
BOOT = "600:- 12:S 300:- 12:S 300:- 12:S {} 12:S 300:-"
# 2 PLAYERS on the menu: Adam and Axel, or Axel and Blaze with --who blaze.
BOOT_2P = (
    "600:- 12:S 300:- 12:S 150:- 6:D 144:- 12:S 240:- {} 54:- 12:S 60:- 12:-/S 300:-"
)

MODE_STAGE, MODE_PLAY, MODE_CLEAR = 0x14, 0x16, 0x1A
LAST_STAGE = 7
PLAYER = 0xB800
PLAYERS = (0xB800, 0xB880)
OBJECTS = range(0xB900, 0xBF00, 0x80)


def state(m: bytes) -> dict[str, int]:
    # An enemy still fights at life 0; +$3E (last contact) or +$42 (target)
    # tells it from an effect, whose life word is always 0.
    foes = [
        a
        for a in OBJECTS
        if m[a]
        and (
            0 < s16(m, a + 0x32) < 0x400
            or (
                w16(m, a + 0x32) == 0
                and (w16(m, a + 0x3E) in PLAYERS or w16(m, a + 0x42) in PLAYERS)
            )
        )
    ]
    near = [
        abs(s16(m, a + 0x10) - s16(m, PLAYER + 0x10))
        + 2 * abs(s16(m, a + 0x14) - s16(m, PLAYER + 0x14))
        for a in foes
    ]
    return {
        "mode": w16(m, 0xFF00),
        "stage": w16(m, 0xFF02),
        "camera": w16(m, 0xE002),
        "x": s16(m, PLAYER + 0x10),
        "score": int.from_bytes(m[0xFF08:0xFF0C], "big"),
        "lives": m[0xFF20],
        "foes": len(foes),
        "foe_life": sum(s16(m, a + 0x32) + 1 for a in foes),
        "near": min(near, default=0),
    }


def rank(st: dict[str, int], start_camera: int) -> tuple[int, int, int, int]:
    """Stage first, then how far the picture has scrolled, then the fight."""
    return (
        st["stage"],
        abs(st["camera"] - start_camera),
        st["score"],
        -40 * st["foe_life"] - st["near"] if st["foes"] else st["x"],
    )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("server")
    parser.add_argument("rom")
    parser.add_argument("out")
    parser.add_argument("--style", choices=sorted(STYLES), default="brawl")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--frames", type=int, default=120000)
    parser.add_argument("--who", choices=sorted(SELECT), default="axel")
    parser.add_argument("--p2", choices=["none", "mirror"], default="none")
    parser.add_argument("--resume", type=Path, help="route file to continue")
    parser.add_argument("--japan", action="store_true", help="a Japanese console")
    options = parser.parse_args()
    rng = random.Random(options.seed)
    two = options.p2 == "mirror"
    chunks = dict(MOVES, **STYLES[options.style])
    if two:
        chunks = {k: mirror(v) for k, v in chunks.items()}
    names = sorted(chunks)
    if two:
        boot = BOOT_2P.format("6:L/-" if options.who == "blaze" else "6:-/R")
    else:
        boot = BOOT.format(SELECT[options.who])
    if options.resume:
        boot = " ".join(options.resume.read_text().split())
    out = Path(options.out)
    out.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="bot-", dir=out))
    server = Server(options.server, options.rom, True, True, options.japan)
    route = boot.split()
    frame = int(server.ask("run " + boot).split()[1])
    log = (out / "progress.log").open("w")
    stage, start_camera, best, stalled = -1, 0, None, 0
    try:
        while frame < options.frames:
            server.ask(f"wram {work / 'now'}")
            now = state((work / "now").read_bytes())
            if now["mode"] != MODE_PLAY and stage == LAST_STAGE:
                # The name entry (mode $1A) waits for each player. Then idle.
                choice = "ending"
                start = "12:S/S 49:-" if two else "12:S 49:-"
                spans = start if now["mode"] == MODE_CLEAR else "60:-"
                if now["mode"] < MODE_STAGE:  # back at the logo or the title
                    break
            elif now["mode"] != MODE_PLAY:
                choice, spans = "start", "12:S 48:-"
            else:
                if now["stage"] != stage:
                    stage, start_camera = now["stage"], now["camera"]
                    best, stalled = None, 0
                pairs = [(a, b) for a in names for b in names]
                for i, (a, b) in enumerate(pairs):
                    server.ask(f"try {work} {i} {chunks[a]} {chunks[b]}")
                server.ask("wait")
                results = []
                for i, (a, _) in enumerate(pairs):
                    if (work / f"{i}.txt").read_text().split()[2] == "1":
                        log.write(f"{frame} {pairs[i]} faulted\n")
                        continue
                    st = state((work / f"{i}.wram").read_bytes())
                    results.append((rank(st, start_camera), rng.random(), a))
                if not results:
                    log.write(f"{frame} every candidate faulted\n")
                    break
                results.sort(reverse=True)
                key, _, choice = results[0]
                stalled = 0 if best is None or key > best else stalled + 1
                best = key if best is None else max(best, key)
                if stalled >= 8:  # stuck: any chunk of the better half
                    choice = rng.choice(results[: len(results) // 2 + 1])[2]
                    stalled = 4
                spans = chunks[choice]
            reply = server.ask("run " + spans).split()
            frame = int(reply[1])
            route += spans.split()
            fields = " ".join(f"{k} {v:X}" for k, v in now.items())
            log.write(f"{frame} {choice} {fields}\n")
            log.flush()
            if reply[2] == "1":
                log.write(f"{frame} chosen chunk faulted: {' '.join(reply)}\n")
                break
    finally:
        server.close()
        (out / "route.txt").write_text(" ".join(route) + "\n")
        shutil.rmtree(work, ignore_errors=True)
        log.close()
    print(f"frames {frame}, route {out / 'route.txt'}")


if __name__ == "__main__":
    main()
