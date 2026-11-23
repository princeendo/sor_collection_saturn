# EXP-0004 — World cartridge USA cold-start baseline

- **Date** 2026-11-23
- **Task** REF-002
- **Evidence** Confirmed, Source emulator
- **Host** Apple Silicon, macOS 26.7.3 (25G342)

## Setup

The cartridge is [Streets of Rage (World) (En,Ja)](../../../references/README.md),
header product `MK 00001019-00`. The 524,288-byte payload has SHA-256
`dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`.
Verified the archive and its member against the source inventory and
copied the member to `local/inputs/streets-of-rage-world.gen`. The copy
matched its original SHA-256 after the experiment.

Use Genesis Plus GX v1.7.4 at
`2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0`. The core binary matched
[EMU-001](../EXP-0001/README.md) with SHA-256
`92319d16ebbb96ddfade91e7e0e088d2f8199c8f5b2ff591d6316ead0c9b6772`.
Compiled the [frame-step program](../../../tools/genesis/step_core.c)
with Apple Clang 21.0.0 (`clang-2100.3.34.2`). It drives the same core
directly because the macOS RetroArch recording cap varied between runs.

Each launch starts a new process with an empty run directory for
firmware and save data. The console is a Genesis in USA NTSC mode with
automatic VDP timing, BIOS disabled and frameskip disabled. Both ports
use three-button pads, with port 2 neutral. Remaining emulation options
use the pinned core defaults. The core reported 59.922743404312 frames/s
and a 44,100 Hz sample rate.

## Route and frame convention

Frame 1 is the first call to `retro_run()` after loading the cartridge
and setting the two pad types. A span `N:buttons` supplies one pad mask
for exactly N consecutive calls, with a screenshot after the last call
in that span. The program checks that the core calls its video callback
exactly once per call. `-` is neutral, `S` is Start and `R` is Right.
The checkpoint hash covers the PPM header and visible RGB pixels.

Build the program using the [Genesis guide](../../../docs/genesis.md#run-frame-exact-cartridge-tests).
From the repository root, replay twice from independent cold launches.

```sh
core_dir="$PWD/local/retroarch/genesis/core-src"
rom="$PWD/local/inputs/streets-of-rage-world.gen"
record="$PWD/research/experiments/EXP-0004"
mkdir -p "$record/raw"
for run in replay-a replay-b; do
  output="$record/raw/$run"
  DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core ntsc-u "$rom" "$output" \
    360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
    12:S 420:- 60:R 60:- 90:R 60:- || exit
  (cd "$output" && shasum -a 256 -c "$record/usa-checkpoints.sha256") || exit
done
```

## Results

| Frame | Visible checkpoint |
| ---: | --- |
| 462 | English `STREETS OF RAGE` title and Start prompt |
| 474 | One-player, two-player and options menu during fade-in |
| 1098 | One-player character selection with Adam selected |
| 1158 | Axel selected after Right |
| 1770 | Axel standing near the left edge of the opening stage |
| 1860 | Axel closer to the center after holding Right on frames 1771–1860 |
| 1920 | Axel remains near the center after releasing Right |

Two independent cold starts each produced all 17 matching PPM checkpoints
through frame 1920. The [hash manifest](usa-checkpoints.sha256) identifies
the expected output. The pulse and wait lengths define the route and
do not identify the earliest frame of each transition.

For a control, replaced `90:R` on frames 1771–1860 with `90:-`. At frame
1860 Axel remained near the left edge, while the baseline showed him
closer to the center. The preceding frame 1770 matched. This establishes
that the final movement came from the input span.

Raw checkpoints and logs are under `raw/`. They are kept local.
