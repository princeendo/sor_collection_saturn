"""Does a song sound in the game as in its stream? Every start of a song in the
recorded games, after all that the route asked for before it (USA's data).

    OUT=/folder ./invenv.sh python research/m4.1d-probes/chain.py [NAME...]

Needs before.py's $OUT/NAME.requests (no name: all). Plays a route's songs and commands
through the driver, a tick a frame, and compares each start, up to the next song, with
the song as the stream's table asks for it, given the same commands (a stream holds what
comes before the first): the FM writes tick by tick (a tick's are those of one copy,
port 7) and the PSG's. Left out: the $3xx and $4xx effects, which have tracks of their
own; the pan of the songs with random pan; the pitch of a channel before its first note.
Then $115's starts by what FM 3's pitch does in ticks 14 to 22, and the notes that a
song plays before it has written its channel's whole instrument.
"""

import collections
import json
import os
import subprocess
import sys
from pathlib import Path
from typing import Any

from tools.pack.render_bgm_streams import FRAME_MCLK, TABLES, tools_dir

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(os.environ["OUT"])
ROM = ROOT / "local/inputs/streets-of-rage-3-usa.md"
TOOL = tools_dir(OUT) / "sor3_sound_log"
RANDOM_PAN = {0x10C, 0x10D, 0x110, 0x113, 0x114}
FIRST = 60
INSTRUMENT = {*range(0x30, 0xA0, 4), 0xB0} - {0x90, 0x94, 0x98, 0x9C}
BEFORE = {
    int(t["request"], 16): t.get("before", "")
    for t in json.loads(TABLES.read_text())["sor3"]["tracks"]
}
Ask = tuple[int, int]  # tick, number
Ticks = list[list[tuple[int, ...]]]


def play(asks: list[Ask], ticks: int, name: str) -> tuple[Ticks, Ticks]:
    """Per tick from the first on: the FM writes (half, register, value), the PSG's."""
    path = OUT / f"{name}.snd"
    text = [f"{FIRST + t}:{n:X}" for t, n in asks]
    run = [str(TOOL), str(ROM), str(FIRST + ticks), str(path), *text]
    subprocess.run(run, check=True, capture_output=True)
    fm: Ticks = [[] for _ in range(ticks + 1)]
    psg: Ticks = [[] for _ in range(ticks + 1)]
    reg, at = [0, 0], -FIRST
    same: dict[tuple[int, ...], tuple[int, ...]] = {}  # one tuple for equal writes
    for line in path.open():
        a, b, c = line.split()
        mclk, port, v = int(a), int(b), int(c, 16)
        if port == 7:
            at += (v - at - FIRST) % 256
        elif port in (0, 2):
            reg[port // 2] = v
        elif port in (1, 3) and at >= 0:
            w = (port // 2, reg[port // 2], v)
            fm[at].append(same.setdefault(w, w))
        elif port == 4 and (now := mclk // FRAME_MCLK - FIRST) >= 0:
            psg[now].append(same.setdefault((v,), (v,)))
    path.unlink()
    return fm, psg


def heard(song: int, fm: Ticks, psg: Ticks) -> tuple[list[list[Any]], list[Any]]:
    """Per tick the writes that count, as (channel, kind, register, value), and
    the notes (tick, channel, registers missing) on an instrument not yet whole."""
    out, bare = [], []
    written: dict[int, set[int]] = collections.defaultdict(set)
    playing, tone, loud = set(), 0, set()
    for t, writes in enumerate(fm):
        now = []
        for half, r, v in writes:
            c = (v & 3) + 1 + 3 * (v >> 2 & 1) if r == 0x28 else (r & 3) + 1 + 3 * half
            if r == 0x28 and v & 0xF0:
                playing.add(c)
                if gone := INSTRUMENT - written[c]:
                    bare.append((t, c, len(gone)))
            if 0x30 <= r < 0xA0 or 0xB0 <= r < 0xB3:
                written[c].add(r & 0xFC)
            if 0xA0 <= r < 0xB0 and c not in playing:
                continue
            if 0xB4 <= r < 0xB7 and song in RANDOM_PAN:
                continue
            kind = "pitch" if 0xA0 <= r < 0xB0 else "FM"
            now.append((c if r >= 0x28 else 0, kind, r, v))
        out.append(now)
    for t, writes in enumerate(psg[: len(out)]):
        for (v,) in writes:
            if v & 0x80:
                tone = v >> 4 & 7
                if tone & 1 and v & 15 != 15:
                    loud.add(tone >> 1)
            if tone >> 1 in loud:
                out[t].append((tone >> 1, "PSG", tone if v & 0x80 else 8, v))
    return out, bare


def main() -> None:
    names = sys.argv[1:] or sorted(p.stem for p in OUT.glob("*.requests"))
    starts: dict[int, int] = collections.Counter()
    wrong: dict[int, list[str]] = collections.defaultdict(list)
    slides: dict[str, list[str]] = collections.defaultdict(list)
    bares: dict[int, set[Any]] = collections.defaultdict(set)
    compared = 0
    for name in names:
        text = (OUT / f"{name}.requests").read_text()
        asks = [(int(t), int(n, 16)) for t, n in (x.split(":") for x in text.split())]
        end = asks[-1][0] + 1000
        fm, psg = play(asks, end, name)
        songs = [i for i, (_, n) in enumerate(asks) if n >= 0x100]
        for i, k in zip(songs, [*songs[1:], len(asks)], strict=True):
            at, song = asks[i]
            until = asks[k][0] if k < len(asks) else end - 1
            there, _ = heard(song, fm[at:until], psg[at:until])
            pairs = [x.split(":") for x in BEFORE[song].split()]
            lead = max((int(n) for n, _ in pairs), default=0)
            ask = [(lead - int(n), int(a, 16)) for n, a in pairs]
            ask += [(lead + t - at, n) for t, n in asks[i : k + 1]]
            last = lead + until - at
            a, b = play(ask, last + 1, name)
            here, bare = heard(song, a[lead:last], b[lead:last])
            starts[song] += 1
            compared += len(there)
            assert len(there) == len(here) == until - at
            told = next((t - at for t, n in asks[i + 1 : k] if n < 0x100), until - at)
            kinds = collections.defaultdict(list)
            for t, (x, y) in enumerate(zip(there, here, strict=True)):
                if x == y:
                    continue
                for c, kind in {w[:2] for w in set(x) ^ set(y)} or {(0, "order")}:
                    kinds[c, kind].append(t)
            for (c, kind), ts in sorted(kinds.items()):
                says = f"{kind} {c}, {len(ts)} ticks, {ts[0]} to {ts[-1]}"
                late = "after its first command: " if ts[0] >= told else ""
                wrong[song].append(f"{name} {at}: {late}{says} of {until - at}")
            bares[song] |= {(t, c, n) for t, c, n in bare}
            if song == 0x115:
                last_of = [dict(w[2:] for w in x if w[0] == 3) for x in there[14:23]]
                pitch = " ".join(f"{x[0xA6]:02X}{x[0xA2]:02X}" for x in last_of)
                slides[pitch].append(f"{name} {at}")
    print(f"{sum(starts.values())} starts of {len(starts)} songs, {compared} ticks")
    for song, n in sorted(starts.items()):
        early = {x[: x.index(":")] for x in wrong[song] if "command" not in x}
        print(f"${song:X}: {n} starts, {n - len(early)} as the stream")
        for line in wrong[song]:
            print("   ", line)
        if bares[song]:
            print("    notes without a whole instrument:", sorted(bares[song])[:8])
    for pitch, found in sorted(slides.items(), key=lambda x: -len(x[1])):
        print(f"$115, {len(found)} starts: {pitch}\n    {', '.join(found)}")


main()
