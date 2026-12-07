# Emulator Setup

Use separate homes for Saturn and source-system testing so configuration,
save data and captures stay isolated. Use stock Mednafen 1.32.1 from the
Homebrew `1.32.1_1` arm64 package. See the
[EMU-001 record](../research/experiments/EXP-0001/README.md) for the binary
hash and runtime libraries. Record the binary identity, launch arguments
and relevant settings for each run.

From the repository root, create the Saturn home and initialize its config.
`--help` prints version and base-directory information and may exit with a
nonzero status.

```sh
mkdir -p local/mednafen/saturn/firmware
MEDNAFEN_HOME="$PWD/local/mednafen/saturn" /opt/homebrew/bin/mednafen --help
```

Place locally supplied firmware in `local/mednafen/saturn/firmware/` according
to the region and filenames in the
[Mednafen Saturn documentation](https://mednafen.github.io/documentation/ss.html).
Verify the firmware SHA-256 against that page before boot testing.

## Validation cadence

Use pinned Mednafen as the routine Saturn test target. Group physical
console checks at larger integration or release milestones and keep the
evidence tier for each result. Beetle Saturn shares Mednafen's Saturn
emulation lineage. It can check RetroArch-specific behavior, and timing
agreement between the two provides limited independence.
[Libretro's Beetle Saturn documentation](https://docs.libretro.com/library/beetle_saturn/)

Use Ymir through its Emir core for an independent check on boot, output
and guest state. The two emulators agreed on the synthetic WRAM tests'
functional results and gave different timing results.
[EXP-0015](../research/experiments/EXP-0015/README.md)

## Unattended runs

Use a separate, silent home for unattended boots, replays and captures.
From the repository root, create it and link the existing firmware.
Mednafen creates the quiet home's own configuration, saves and states.

```sh
quiet_home="$PWD/local/mednafen/saturn-quiet"
mkdir -p "$quiet_home"
if [ ! -e "$quiet_home/firmware" ]; then
  ln -s ../saturn/firmware "$quiet_home/firmware"
fi
```

Pass `-sound 1 -sound.volume 0` on every unattended launch. Mednafen
1.32.1 writes WAV and QuickTime capture audio before applying the playback
volume, so `-soundrecord` and `-qtrecord` can capture audio with the
speakers silent. The separate quiet home follows the convention already
documented by the MSHvSF, XvSF and Cyberbots Saturn projects.

After [building the diagnostic](saturn-build.md), set `cue` to the absolute
path of `saturn-diagnostic.cue` in the printed build directory.

```sh
MEDNAFEN_HOME="$quiet_home" \
  /opt/homebrew/bin/mednafen -force_module ss \
  -sound 1 -sound.volume 0 \
  -ss.region_autodetect 0 -ss.region_default na "$cue"
```

This selects the North American NTSC configuration tested in
[EXP-0003](../research/experiments/EXP-0003/README.md). Return sends Start
to the emulated pad on port 1. F9 saves a snapshot under the active home's
`snaps/` directory.

### Route benchmark runs

`tools/saturn/run_bench.sh BUILD_DIR RAW_DIR LABEL [SECONDS]` boots a
`saturn-sor1-bench` image in a working copy of the quiet profile, keeps the
final report frame as `report.png` and leaves Mednafen's backup RAM file in
`sav/`. A `BENCH_DUMP=1` build writes its per-frame timings and final
digests there; read them with
`./invenv.sh python -m tools.saturn.bench_dump summary RUN/sav/*.bkr`
([EXP-0025](../research/experiments/EXP-0025/README.md)). The dump
overwrites the internal backup RAM, so keep such builds to emulator runs.

`MEDNAFEN_ARGS` adds its words to the emulator's command line, before the
script's own options so that those take precedence. Words starting with
`-sound` are refused, so a run cannot be unmuted. With
`MEDNAFEN_ARGS='-ss.dbg_cem full'` Mednafen emulates the SH-2 caches fully,
which predicted the console's route benchmark step times within about 2%
([EXP-0035](../research/experiments/EXP-0035/README.md)); check that
`mednafen.log` shows `CPU Cache Emulation Mode: Full`. It needs no longer run than the default mode.

The script passes `-video.glvsync 0 -video.blit_timesync 0`. With the
defaults, a Mednafen window that is hidden or covered on macOS 26.7.3 stays
near 2% CPU and never finishes the route, which also stalls two instances
started together (EXP-0025). Emulated timing does not depend on host
presentation or load.

`FAST=1` runs a timing image with sound off and the speed throttle off
(`-sound 0 -nothrottle 1`). `SECONDS` is then emulated seconds, and the
script waits `SECONDS / FAST_DIV` wall seconds (default 2). On this host the
emulator ran at about 3 times real time. The final screens of a `FAST=1` run
and a throttled run of the same image were pixel-identical in both cache
modes, also with two instances running at once
([EXP-0035](../research/experiments/EXP-0035/README.md)). So timing runs use
`FAST=1`, need 90 emulated seconds in either cache mode, and may run several
at a time. A run that captures audio stays throttled with sound on and muted.

### SoR2 slice runs end at their target

`tools/saturn/sor2_slice_run.sh`, and the picture scripts that call it, end
the run as soon as the slice holds at `SOR2_STOP_TICK` or halts, if the
image was built with `SOR2_END_MARK=1`. When it holds or halts, the slice
writes `SOR2END`, a reason (`H` held, `S` stopped) and the frame over the
last 16 bytes of the internal backup RAM, once. Mednafen 1.32.1 does not
wait for exit to save backup RAM: it writes `sav/*.bkr` about 3 emulated
seconds after the last write (D-116). The script reads the file every
0.5 s and sends SIGINT when the mark is there. `RUN_DIR/end.txt` gives the
mark and the wall seconds. `SECONDS / FAST_DIV` stays the upper bound. A
build without the mark waits the whole bound, as before.

The mark's switch is a data byte, so builds with and without it have the
same code: their symbol tables are equal and `SOR2.BIN` differs in one
byte. Timing figures therefore do not depend on the mark. The mark
overwrites backup RAM, so do not put such a build on a console.
`sor2_stage1_pictures.sh` builds with it; add `SOR2_END_MARK=1` to the
gate's join and route builds too.

Wall times on this host (Apple silicon, one run at a time, 2026-12-06),
from `c4a91c9` with the mark added. "Before" ran the image built without
the mark, so the run waits the whole bound. "After" ran the image built
with it. The scripts at `c4a91c9` with their own images took the same:
141, 45 and 55 s.

| Run (`SECONDS`) | Before | After | Same result |
| --- | --- | --- | --- |
| 2P route, `SOR2_ROUTE_TICKS=16000`, hold-life (280) | 140 s | 51 s, 52 s | `summary.txt`, `frames.csv`, `heavy.csv` byte-identical (summary `19aa3afe…`) |
| Join, stop tick 2161 (90) | 45 s | 11 s | `wram.bin` `415f7141…7bb1`, frame log identical |
| Picture 4260, whole script (101) | 55 s | 20 s | 0 of 71,680 pixels differ; `saturn-4260.ppm` identical, `213f3f3f…` |
| Picture 45000 without hold-life, whole script (780) | about 394 s (bound 390 s and 4 s, not run) | 146 s | 0 of 71,680 pixels differ |

In the join and picture runs, only the counters that keep going during the
hold (VBlank-in, SMPC interrupts, VDP1 plot ends) differ in `summary.txt`.
In the route run they stop at the halt, so its summary is byte-identical.
Full cache ran at about 5.5 times real time here (45,852 VBlanks in 139 s),
so `FAST_DIV` 2 leaves a wide margin. A run that misses its target still
fails as before (`wram.bin` missing).

`CACHE=default` runs without `-ss.dbg_cem full`. It gave the same join
`wram.bin`, the same pictures at 4260 and 45000 and the same work RAM at
45000. The timing figures differ (logo frame 674 is not late, and the frame
log changes), so timing runs keep full cache. It saves only about 8%:
route 47 and 48 s against 51 and 52 s, picture 45000 133 s against 146 s,
join 10 s against 11 s. Functional runs keep full cache too.

## Interactive runs

Use `local/mednafen/saturn/` when the user is participating in the test.
Mednafen saves explicit setting overrides to the active profile on exit.
Use the [hardware record](hardware_acceptance.md) for console results and
the [Genesis reference profile](genesis.md) for source cartridge runs.
