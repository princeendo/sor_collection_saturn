# EXP-0087 — Stepping ahead: one slow frame no longer costs a refresh

2026-11-30, on `e903e37` (EXP-0086). The visible slowdown on the routes is
not the average frame (about 2,750 of 3,507 ticks on `air`) but single slow
frames: in 98% of slowdown episodes only one frame is slow (EXP-0071). Under
the port's pacing (`PORT_PACING=1`, EXP-0025/0027), a frame in time is
handed over and the display is waited for, so the next frame's step starts
only at the VBlank; a frame that misses its VBlank shows a refresh twice,
and the frames after it run without being shown until the game is back on
its schedule. Both show as hitches.

**Result: `PACING=2` starts the next frame's step at once after a hand-over
and makes its conversion wait for the frame before to be committed. With no
new buffers, refreshes that show no new frame fall from 11,275 to 1,886 on
the whole-game `air` route (and from 1,979 to 404 on Stage 1), and no frame
goes unshown (10,256 before). Slowdown episodes fall from 1,367 to 239. The
cost: the game runs 0.5% slower in game time (867 more refreshes over the
48-minute route), and input reaches the screen up to a frame later. Same
guest runs (work RAM digests equal), Mednafen full cache.**

## Replay before building (Confirmed, host replay of recorded frames)

`tools/saturn/pace_replay.py` (tests in `tests/unit/test_pace_replay.py`)
replays a route's recorded per-frame work (`BENCH_FRAMES=1` records: step
plus conversion) under the current pacing, under step-ahead, and under a
first-in-first-out queue of N converted frames. The current-pacing model
reproduces the recorded runs' refreshes (Stage 1: 21,442 against 21,447
recorded; `air`: 175,107 against 175,199):

| Policy | Stage 1 lost / repeated / skipped | `air` lost / repeated / skipped |
| --- | --- | --- |
| current | 262 / 1,127 / 866 | 927 / 9,242 / 8,316 |
| step ahead | 369 / 369 / 0 | 1,637 / 1,637 / 0 |
| queue of 1 | 1,705 / 1,705 / 0 | 19,163 / 19,163 / 0 |
| queue of 2 | 366 / 367 / 0 | 1,596 / 1,597 / 0 |
| queue of 3 | 333 / 335 / 0 | 1,370 / 1,372 / 0 |

(Lost: refreshes beyond one a frame, the game's slowdown. Repeated:
refreshes that showed no new frame. Skipped: frames never shown. The
model's skip counts are lower than the runs' because its late path is
simplified; the runs below are the measurement.)

Step-ahead matches a queue of two converted frames, which would need a
second set of staged VDP2 changes, a third VDP1 tile store, map and line
scroll copies, and deferred VDP1 command tables. Step-ahead needs none: the
next frame's conversion still runs only after the frame before has been
committed, as on the existing late path.

## Change

- `saturn/port/main.c`: `PORT_PACING=2` (`PACING=2` to `build.sh`):
  `pace_present` hands every frame over and returns at once. The bench
  times the conversion from `saturn_video_convert_start_frt`, so the wait
  for the commit is not counted as conversion.
- `saturn/port/saturn_video.c`/`.h`: `saturn_video_convert_start_frt`, set
  when `saturn_video_present` begins converting, after its existing wait
  for a pending commit (`late_commits`).

`PORT_PACING=1` was kept as the default at first; its image is unchanged
(control BIN `723488f7…`, rebuilt from this tree's parent). **Since
2026-11-30 `PORT_PACING=2` is the default** (`main.c`,
`docs/saturn-build.md`): the default Stage 1 bench image is byte-identical
to the `PACING=2` image measured here (`37bb6cac…`), and the playable SoR2
build compiles. `PACING=1` builds the earlier pacing.

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, 4 MiB cartridge, `FAST=1`, slave stopped,
`research/experiments/EXP-0081/build.sh LABEL ROUTE paced PORT_SSHOFF=1
[PACING=2]` (`BENCH_FRAMES=1`).

| Route, pacing | BIN | Frames | Refreshes | Lost | Repeated | Skipped | Step | Conversion |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Stage 1, 1 | `723488f7…` | 21,180 | 21,447 | 267 | 1,979 | 1,712 | 2,369.5 | 203.3 |
| Stage 1, 2 | `37bb6cac…` | 21,180 | 21,584 | 404 | 404 | 0 | 2,355.9 | 199.1 |
| `air`, 1 | `29872eeb…` | 174,180 | 175,199 | 1,019 | 11,275 | 10,256 | 2,523.6 | 226.4 |
| `air`, 2 | `1f2d8c8d…` | 174,180 | 176,066 | 1,886 | 1,886 | 0 | 2,508.8 | 224.1 |

(Repeated = refreshes − frames shown. Conversion averages the shown frames.)

- **Same guest runs.** Stage 1: both end with `INSNS 118256233`, `WRAM
  09530CF6 DONE`, `VDP2 MAPS 31299693`, `TILES BAD 0`, `VFIN 4FE16BAD`,
  `CHECKS 2118 ALL OK` (`local/exp87/raw/s1-ahead.G4nSBh/report.png`).
  `air`: both records end with work RAM `A26E02BF`.
- **Slowdown episodes** (`frame_records summary`, runs of frames over a
  refresh): `air` 1,367 episodes losing 8,658 refreshes → 239 losing 1,892.
  The worst, frames 103,084–104,714 in Stage 3's opening range, loses 309 →
  252 refreshes; the boot frames 4–159 are the same (264 → 265).
- **Game speed by window** (`air`, ends 35,640 / 59,760 / 82,500 / 103,080
  / 116,700 / 137,160 / 152,340 / 174,180): 99.3 / 99.6 / 100.0 / 99.5 /
  96.6 / 99.6 / 99.9 / 100.0% → 98.8 / 99.1 / 99.6 / 99.3 / 95.0 / 99.1 /
  99.6 / 99.9%. Without dropped frames the game no longer catches up after
  a burst, so it runs slower where frames are slow on average (the
  103,081–116,700 window).
- **The step got slightly faster** (−14.8 ticks a frame on `air`): no frame
  waits for its own VBlank, so the cache is not cooled by the wait loop, or
  less sound catch-up runs; not separated.
- **Pictures.** Sixteen screenshots through Stage 1 with `PACING=2`
  (`local/exp87/raw/s1-ahead-pics.VhA47n/sheet.png`) and the control at 60
  and 80 s (`local/exp87/cmp.png`): planes, sprites, HUD and fades draw as in
  the control.

## Not done

- **A deeper queue** (three converted frames: 1,370 repeated refreshes on
  `air` against step-ahead's 1,637) would need the second staging set and
  third copies above, for 267 refreshes more.
- **Audio:** sound is produced with each step, now up to a frame earlier
  relative to the picture; not measured.

## Reproduction

```sh
b=research/experiments/EXP-0081/build.sh
$b ah-s1 s1 paced PORT_SSHOFF=1 PACING=2
$b ah-air air paced PORT_SSHOFF=1 PACING=2
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh build/saturn-sor2-bench.XXXXXX local/exp87/raw s1-ahead 480
research/experiments/EXP-0081/run.sh build/saturn-sor2-bench.XXXXXX ah-air 2600
./invenv.sh python -m tools.saturn.frame_records csv STATE > frames.csv
./invenv.sh python -m tools.saturn.pace_replay frames.csv
./invenv.sh python -m tools.saturn.frame_records summary STATE --ends 35640,59760,82500,103080,116700,137160,152340,174180
```

Run states: `local/slave-sh2/raw/{ctl-air,ah-air}.*`, `local/exp85/raw/s1-ctl.*`,
`local/exp87/raw/s1-ahead.*`.
