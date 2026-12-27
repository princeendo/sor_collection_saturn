"""What requests do to a song and to effects that already run (USA, the driver alone).

    OUT=/new/folder ./invenv.sh python research/m4.1d-probes/requests.py

First, that every song's and effect's log is the same in the three editions. Then each
row: the requests as FRAME:D0, and what the log holds from a frame on.
"""

import os
import subprocess
from pathlib import Path

from tools.pack.render_bgm_streams import FRAME_MCLK, read_log, tools_dir

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(os.environ["OUT"])
ROM = ROOT / "local/inputs/streets-of-rage-3-usa.md"
JAPAN = "bare-knuckle-3-japan"
CASES = (
    ("an effect ends by itself", "60:101 300:340", 700),
    ("0 during an effect, then 2", "60:101 300:340 305:0 400:2", 700),
    ("the same, then a whole effect", "60:101 300:340 305:0 400:2 1000:340", 1200),
    ("the same, then the song again", "60:101 300:340 305:0 400:2 1000:101", 1200),
    ("a PSG effect ends by itself", "60:101 300:4A0", 700),
    ("0 during a PSG effect, then 2", "60:101 300:4A0 302:0 400:2", 700),
    ("an effect after a 0", "60:101 300:0 400:340", 400),
    ("an effect, low priority", "600:10367", 600),
    ("1 during a high one, then a low one", "60:50367 70:1 600:10367", 600),
    ("the same, then an equal one", "60:50367 70:1 600:50367", 600),
    ("the same, a 0 between", "60:50367 70:1 500:0 600:10367", 600),
    ("PSG: a high one, 1, then a low one", "60:504A3 60:1 600:104A3", 600),
    ("the same, then an equal one", "60:504A3 60:1 600:504A3", 600),
    ("the same, a 0 between", "60:504A3 60:1 500:0 600:104A3", 600),
    ("1", "60:101 300:1", 300),
    ("1, a 0 and a 2 during the fade", "60:101 300:1 400:0 410:2", 300),
    ("3", "60:101 300:3", 600),
    ("3, then 4", "60:101 300:3 600:4", 900),
    ("neither", "60:101", 900),
)


def editions(tool: Path) -> None:
    """Each song and effect for 1,200 frames on the three cartridges."""
    rom, logs = ROM.read_bytes(), []
    table = [rom[0x1AA6E4 + 4 * n :][:4] for n in range(256)]
    for n in (n for n in range(256) if any(table[n])):
        request = n + (0x100 if n < 0x40 else 0x300 if n < 0xA0 else 0x400)
        logs.append(set())
        for name in ("streets-of-rage-3-usa", "streets-of-rage-3-europe", JAPAN):
            log = OUT / "one.snd"
            cart = ROM.with_name(f"{name}.md")
            run = [str(tool), str(cart), "1200", str(log), f"60:{request:X}"]
            subprocess.run(run, check=True, capture_output=True)
            logs[-1].add(log.read_bytes())
    same = sum(len(x) == 1 for x in logs)
    print(f"{len(logs)} songs and effects, {same} with the same log in all editions")


def main() -> None:
    tool = tools_dir(OUT) / "sor3_sound_log"
    editions(tool)
    for title, requests, since in CASES:
        log = OUT / "one.snd"
        run = [str(tool), str(ROM), "3000", str(log), *requests.split()]
        subprocess.run(run, check=True, capture_output=True)
        reg = keys = fm = tone = noise = drums = last = 0
        level = set()
        for mclk, port, v in read_log(log):
            frame = mclk // FRAME_MCLK
            if port == 0:
                reg = v
            if frame < since:
                continue
            fm += port == 3 or (port == 1 and reg != 0x27)
            keys += port == 1 and reg == 0x28 and v & 0xF7 == 0xF2
            tone += port == 4 and v & 0xF0 == 0xD0 and v != 0xDF
            noise += port == 4 and v & 0xF0 == 0xF0 and v != 0xFF
            drums += port == 6
            if (port == 1 and reg == 0x28 and v & 0xF0) or port == 6:
                last = frame
            if port == 1 and reg == 0x4E and v < 0x7F:
                level.add(v)
        print(
            f"{title}: {requests}; from {since}: {fm} FM writes, {keys} notes of FM 3,",
            f"{tone} levels of tone 3, {noise} of noise, {drums} samples,",
            f"last note {last},",
            f"FM 3 level {min(level, default=0)}-{max(level, default=0)}",
        )


main()
