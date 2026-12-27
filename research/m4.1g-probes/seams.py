"""M4.1g-songs: the seams of streams as audio_gate.py's rule on steps sees them.

    python research/m4.1g-probes/seams.py steps STREAM.ADP ...
    python research/m4.1g-probes/seams.py scan S3_12 WORK [LAST]
    python research/m4.1g-probes/seams.py listen OUT WORK

Run in the repository's folder with PYTHONPATH=. (uses local/inputs and
local/vendor-src). `steps`: each seam, and the place of the rejoin on the first
pass, played at 50 positions of the recording's samples between the stream's.
`scan`: the same for a loop begun 0 to LAST (32) frames later. `listen`: S3_12 and
S3_19 with the old join and the new, each against its source before encoding, and
short WAVs of the joins, of the first pass and of the source without a join.
"""

from __future__ import annotations

import math
import sys
import wave
from array import array
from collections.abc import Sequence
from itertools import pairwise
from pathlib import Path
from typing import Any

from tools.pack import adp
from tools.pack import render_bgm_streams as render
from tools.saturn.audio_gate import SEAM_GUARD, SLOT_STEP, WIN, model

GAIN = 0.844  # the output's, as measured in the recordings
POSITIONS = 50


def steps(ch: Sequence[int], at: int) -> tuple[int, float, int, int]:
    """Positions that fail the rule; the worst step / largest around, and both."""
    fails, worst = 0, (0.0, 0, 0)
    for k in range(POSITIONS):
        tau = WIN + 1 + k / POSITIONS - 0.5 - at / SLOT_STEP
        v = [round(GAIN * model(ch, i, tau)) for i in range(2 * WIN + 1)]
        d = [abs(b - a) for a, b in pairwise(v)]
        near = d[WIN - SEAM_GUARD : WIN + SEAM_GUARD + 1]
        around = max(d[1 : WIN - SEAM_GUARD] + d[WIN + SEAM_GUARD + 1 :])
        fails += max(near) > around
        worst = max(worst, (max(near) / max(around, 1), max(near), around))
    return fails, *worst


def seams(blob: bytes) -> list[tuple[str, str, int, float, int, int]]:
    hdr, _, _ = adp.parse(blob)
    if not hdr.looping:
        return []
    out = []
    for name, ch in zip(("left", "right"), adp.playback(blob, 1), strict=True):
        for kind, at in (
            ("wrap", hdr.loop_end),
            ("rejoin", hdr.loop_end + hdr.loop_head_bytes),
            ("first pass", hdr.loop_start + hdr.loop_head_bytes),
        ):
            out.append((kind, name, *steps(ch, at)))
    return out


def show(label: str, blob: bytes) -> None:
    for kind, ch, fails, ratio, near, around in seams(blob):
        print(
            f"{label} {kind:10} {ch:5} fails {fails:2} of {POSITIONS}, "
            f"worst {ratio:.3f} ({near} of {around})",
            flush=True,
        )


def build(name: str, later: int, work: Path) -> tuple[bytes, Any, Any]:
    """The stream begun `later` frames on, and its source (two passes, no join)."""
    game = render.game_table("sor3")
    track = next(t for t in game["tracks"] if t["name"] == name)
    kept: list[Any] = []
    real = render.render_pcm

    def keep(*args: Any) -> Any:
        kept.append(real(*args))
        return kept[-1]

    render.render_pcm = keep
    try:
        render.render_track({**track, "start_later": later}, game, work, work)
    finally:
        render.render_pcm = real
    return (work / "AUDIO" / f"{name}.ADP").read_bytes(), kept[0][0], kept[0][1]


def write_wav(path: Path, left: Any, right: Any, at: int, seconds: int = 5) -> None:
    a, b = max(0, at - seconds * adp.RATE), min(len(left), at + seconds * adp.RATE)
    pcm = array("h", (x for i in range(a, b) for x in (left[i], right[i])))
    if sys.byteorder == "big":
        pcm.byteswap()
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(adp.RATE)
        w.writeframes(pcm.tobytes())
    print(
        f"{path}: {(b - a) / adp.RATE:.2f} s, the place at {(at - a) / adp.RATE:.3f} s"
    )


def rms(v: Sequence[int]) -> int:
    return round(math.sqrt(sum(x * x for x in v) / len(v)))


def step(ch: Sequence[int], at: int) -> int:
    return max(abs(ch[i] - ch[i - 1]) for i in range(max(at - 2, 1), at + 3))


def listen(out: Path, work: Path) -> None:
    out.mkdir(parents=True, exist_ok=True)
    tracks = {t["name"]: t for t in render.game_table("sor3")["tracks"]}
    for name, played in (("S3_12", "rejoin"), ("S3_19", "wrap")):
        for kind, later in (("old", 0), ("new", tracks[name]["start_later"])):
            blob, left, right = build(name, later, work)
            hdr, _, _ = adp.parse(blob)
            pl, pr = adp.playback(blob, 1)
            loop = hdr.loop_end - hdr.loop_start
            rejoin = hdr.loop_end + hdr.loop_head_bytes
            for seam, at in (("wrap", hdr.loop_end), ("rejoin", rejoin)):
                first = at - loop  # the same place without a seam
                src = first if seam == "rejoin" else at  # what is encoded from here on
                n = adp.RATE // 10
                after = rms([pl[at + i] - left[src + i] for i in range(n)])
                plain = rms([pl[first + i] - left[first + i] for i in range(n)])
                print(
                    f"{name} {kind} {seam}: largest step within 2 samples: source "
                    f"{step(left, src)}, stream {step(pl, at)}, first pass "
                    f"{step(pl, first)}; error in the 100 ms after it {after} RMS, "
                    f"at the same place on the first pass {plain}"
                )
                if seam == played:
                    write_wav(out / f"{name}-{kind}-join.wav", pl, pr, at)
                    if kind == "old":
                        write_wav(out / f"{name}-first-pass.wav", pl, pr, first)
                        write_wav(out / f"{name}-source-no-join.wav", left, right, at)


def main() -> None:
    cmd, *args = sys.argv[1:]
    if cmd == "steps":
        for arg in args:
            show(Path(arg).stem, Path(arg).read_bytes())
    elif cmd == "scan":
        for later in range(int(args[2]) + 1 if len(args) > 2 else 33):
            show(f"{args[0]} +{later}", build(args[0], later, Path(args[1]))[0])
    elif cmd == "listen":
        listen(Path(args[0]), Path(args[1]))


if __name__ == "__main__":
    main()
