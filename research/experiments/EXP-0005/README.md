# EXP-0005 — World cartridge USA and Japan comparison

- **Date** 2026-11-23
- **Task** REG-001
- **Evidence** Confirmed, Source emulator

## Hypothesis and setup

Changing the emulated console region with the World cartridge held fixed
changes the opening presentation. Use the cartridge SHA-256, Genesis Plus GX
build, pad mapping, VDP settings and frame convention from
[EXP-0004](../EXP-0004/README.md). Change only the console option from
`ntsc-u` to `ntsc-j`. Each run starts in a fresh process and directory.

Run from the repository root after building the
[frame-step program](../../../docs/genesis.md#run-frame-exact-cartridge-tests).

```sh
core_dir="$PWD/local/retroarch/genesis/core-src"
rom="$PWD/local/inputs/streets-of-rage-world.gen"
record="$PWD/research/experiments/EXP-0005"
mkdir -p "$record/raw"
for region in ntsc-u ntsc-j; do
  case "$region" in
    ntsc-u) manifest="$record/../EXP-0004/usa-checkpoints.sha256" ;;
    ntsc-j) manifest="$record/japan-checkpoints.sha256" ;;
  esac
  output="$record/raw/replay-$region"
  DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core "$region" "$rom" "$output" \
    360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
    12:S 420:- 60:R 60:- 90:R 60:- || exit
  (cd "$output" && shasum -a 256 -c "$manifest") || exit
  DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core "$region" "$rom" \
    "$record/raw/replay-intro-$region" 120:- 120:- 120:- 120:- \
    120:- 120:- 240:- 240:- || exit
done
```

The second run in each region keeps the pad neutral through frame 1200 so
the opening narration scrolls into view.

## Results

| Checkpoint | USA (`ntsc-u`) | Japan (`ntsc-j`) |
| --- | --- | --- |
| Cold boot, neutral frame 120 | SEGA logo with superscript TM | SEGA logo without superscript TM |
| Scripted title, frame 462 | *Streets of Rage* | *Bare Knuckle* |
| Neutral opening, frames 720 and 1200 | English narration | Japanese narration |
| Sampled title prompt and mode menu | English | English |
| Timing | NTSC, 59.922743404312 frames/s | NTSC, 59.922743404312 frames/s |

Two independent Japan runs matched the 17 checkpoints in the
[Japan manifest](japan-checkpoints.sha256). The USA run matched its
previous manifest. Between regions, frames 360 and 462 differed.
Frame 372 and all 14 checkpoints from the mode menu at frame 474
through frame 1920 matched byte for byte. The scripted inputs reached
character selection, chose Axel and moved him right in the opening
stage in both modes.

The two neutral intro runs for each region matched all eight checkpoints
within that region. The frame 1200 PPM SHA-256 values were
`7f079d7ce6df1a9a30744e88e32484a8c7a6a15c777d16fe7535a24818e3b04f` (USA)
and `5a9fa31c3e672d8df8c3cf168c75de3d8a451bdbfa27624de8f61e8c11a7e919`
(Japan). The cartridge hash matched after both region tests.

This comparison covers the observed opening, menu and early stage route.
Later stages and endings remain open. Captures and logs are local under
`raw/`.
