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
`mednafen.log` shows `CPU Cache Emulation Mode: Full`. Such a run is slower:
give it 200 seconds (the script's fourth argument).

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

## Interactive runs

Use `local/mednafen/saturn/` when the user is participating in the test.
Mednafen saves explicit setting overrides to the active profile on exit.
Use the [hardware record](hardware_acceptance.md) for console results and
the [Genesis reference profile](genesis.md) for source cartridge runs.
