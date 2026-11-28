"""Beam search for a SoR2 USA input route that reaches Jack (EXP-0057).

Each candidate replays the whole route from a cold boot in the host runner
(tools/mdrt/run_mdrt.c with --wram-final) and is scored from work RAM:
spawn-script record, lives, life, X position and enemy life left.

Usage: invenv.sh python research/experiments/EXP-0057/route_search.py \
           RUNNER ROM PREFIX_ROUTE OUT_ROUTE [--chunks N] [--beam K]
"""
import argparse
import multiprocessing
import os
import shutil
import subprocess
import tempfile

SCRIPT_BASE = 0x1F0DB4  # first Stage 1 spawn record ($18 bytes each)
JACK_RECORD = 0x1F0F34
JACK_TILES = 0x0550     # object +$0A & $07FF of Jack (Barbon's too, two sections on)
PLAYER = 0xEF00
ENEMIES = range(0xF100, 0xF700, 0x100)

# 60-frame chunks. B attacks, C jumps; A (special) costs life. Start is left
# out: it pauses the game.
CHUNKS = {
    "walkR": "60:R",
    "walkUR": "60:UR",
    "walkDR": "60:DR",
    "up": "30:U 30:R",
    "down": "30:D 30:R",
    "comboR": " ".join(["4:B 4:-"] * 7) + " 4:R",
    "mashR": " ".join(["6:RB 6:R"] * 5),
    "comboL": "4:L " + " ".join(["4:LB 4:L"] * 7),
    "mashL": " ".join(["6:LB 6:L"] * 5),
    "jkR": "1:RC 14:R 1:RB 20:R 1:RC 14:R 1:RB 8:R",
    "jkL": "1:LC 14:L 1:LB 20:L 1:LC 14:L 1:LB 8:L",
    "upMash": " ".join(["6:UB 6:U"] * 5),
    "downMash": " ".join(["6:DB 6:D"] * 5),
    "wait": "60:-",
    "special": "1:A 59:-",
}


def w16(m, a):
    return int.from_bytes(m[a:a + 2], "big")


def s16(m, a):
    v = w16(m, a)
    return v - 0x10000 if v & 0x8000 else v


def w32(m, a):
    return int.from_bytes(m[a:a + 4], "big")


def state(m):
    ptr = w32(m, 0xFCD2)
    rec = (ptr - SCRIPT_BASE) // 0x18 if ptr >= SCRIPT_BASE else -1
    enemies = [a for a in ENEMIES if w16(m, a)]
    jack = [a for a in enemies if (w16(m, a + 0x0A) & 0x07FF) == JACK_TILES]
    return {
        "rec": rec,
        "lives": s16(m, PLAYER + 0x82),
        "life": s16(m, PLAYER + 0x80),
        "x": w16(m, PLAYER + 0x02),
        "enemy_life": sum(max(0, s16(m, a + 0x80)) for a in enemies),
        "jack": jack[0] if jack else None,
        "jack_life": s16(m, jack[0] + 0x80) if jack else None,
    }


def score(st):
    s = 100000 * st["rec"] + 20000 * st["lives"] + 100 * st["life"]
    s += 10 * st["x"] - 30 * st["enemy_life"]
    if st["jack"] is not None:
        s += 200000 - 300 * max(0, st["jack_life"])
    return s


def run(args):
    runner, rom, spans = args
    work = tempfile.mkdtemp(prefix="search-", dir=os.environ.get("SEARCH_TMP"))
    try:
        final = os.path.join(work, "wram.bin")
        result = subprocess.run(
            [runner, "--natives", "sor2", "--timing", "transfer", "--no-ppm",
             "--wram-final", final, "ntsc-u", rom, os.path.join(work, "run")] + spans,
            capture_output=True, text=True, check=False)
        if result.returncode != 0:
            return None
        with open(final, "rb") as f:
            return state(f.read())
    finally:
        shutil.rmtree(work)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("runner")
    parser.add_argument("rom")
    parser.add_argument("prefix")
    parser.add_argument("output")
    parser.add_argument("--chunks", type=int, default=80)
    parser.add_argument("--beam", type=int, default=6)
    parser.add_argument("--after-jack", type=int, default=10,
                        help="chunks to keep fighting once Jack is on screen")
    options = parser.parse_args()
    with open(options.prefix) as f:
        prefix = f.read().split()
    beam = [([], None)]
    after = None
    with multiprocessing.Pool() as pool:
        for step in range(options.chunks):
            jobs, keys = [], []
            for names, _ in beam:
                for name in CHUNKS:
                    route = names + [name]
                    spans = prefix + " ".join(CHUNKS[n] for n in route).split()
                    jobs.append((options.runner, options.rom, spans))
                    keys.append(route)
            results = pool.map(run, jobs)
            scored = {}
            for route, st in zip(keys, results):
                if st is None:
                    continue
                key = (st["rec"], st["lives"], st["life"], st["x"], st["enemy_life"],
                       st["jack_life"])  # drop routes that reach the same state
                if key not in scored or len(route) < len(scored[key][0]):
                    scored[key] = (route, st)
            beam = sorted(scored.values(), key=lambda item: -score(item[1]))[:options.beam]
            best = beam[0]
            print(step + 1, " ".join(best[0][-6:]), best[1], flush=True)
            with open(options.output + ".chunks", "w") as f:
                f.write(" ".join(best[0]) + "\n")
            if best[1]["jack"] is not None and after is None:
                after = step + options.after_jack
            if after is not None and step >= after:
                break
    route = prefix + " ".join(CHUNKS[n] for n in beam[0][0]).split()
    with open(options.output, "w") as f:
        f.write(" ".join(route) + "\n")
    print("chunks:", " ".join(beam[0][0]))


if __name__ == "__main__":
    main()
