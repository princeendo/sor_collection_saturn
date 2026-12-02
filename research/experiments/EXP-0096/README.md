# EXP-0096 — The sway fight's spikes were untranslated 68000 code; a larger budget and a re-weighted profile

2026-12-02, on `aef7ba8` (EXP-0095). Frames of the sway fight (stage word
`$0004`, section `$0008`) over 5,000 ticks, and the crowded stretch
(frames 95,400–99,600) that holds nearly all its lost refreshes.

**Result: spike frames run about four times the 68000 code of their
neighbours, and some of it in the interpreter: up to about 590
interpreted instructions inside native calls in one frame (8,100+ ticks).
That code is in the enemy handlers EXP-0093 let the natives run inside,
behind their `+$CE` jump tables. It was in the translator's profile but
below the 9,000-instruction budget. A 12,000 budget (it still fits the
Low WRAM cold area) and profile weights raised to the interpreted work
measured on the host move 82% of the route's interpreted instructions
into translated code. Game run identical (work RAM `100CB2FD`), parity
everywhere. `air`: hitches in play 7.1 → 5.7 → 5.2 a minute; mean step +
conversion 2,492 → 2,484 → 2,478 ticks; the sway fight 3,082 → 3,038
ticks a frame, 190 → 127 lost refreshes.**

## What spike frames do (Confirmed, host and Saturn emulator)

`host-stats.sh` builds a host as the prep's and writes per-frame counts
(`run_mdrt --frame-stats`); `fit.py` sets them against the Saturn's step
time per frame (`frame_records csv` of EXP-0095's final run). Over the
fight (11,548 frames) a linear fit explains 78% of the step's variance;
native calls correlate most (+0.69, about 35 ticks each). The 46 frames
over 4,500 ticks differ from the rest in 68000 work: translated
instructions 399 → 1,620, interpreted at top level 3.8 → 29, interpreted
inside native calls 4.9 → 41, translated inside native calls 117 → 499,
VDP data writes 24 → 120. Two kinds: about 1,200 translated instructions
inside native calls (step about 6,000 ticks), and about 590 interpreted
ones (frames 98,708 and 99,358, step 8,137 and 8,287).

`step-hist.sh FROM TO` counts interpreted instruction starts by PC
(`MDRT_STEP_HIST`) on a host cut after frame TO. Over the fight, inside
native calls: `$01B6E8–$01B77E` and `$01B314–$01B412`, the targets of the
tables at `$01B6C2` and `$01B2EE`. Over the whole route (frames 515 to
174,180): 433,441 starts with no translated block at top level, 237,582
inside native calls (the frame wait `$001A4E/$001A52`, fast-forwarded,
included in the first).

`hist_entries.py` turns the counts into block entries (an interpreted PC
that no interpreted instruction falls into, a JSR or BSR counted as
falling through to its return, as a native call does not end a
translated block): 1,721 entries, 73 not in the profile. Those in the
profile ranked below the budget: `$01B6F8` at line 3,071 (weight 711),
`$01B324` at 6,114 (weight 15); the 9,000-instruction translation stops
near line 2,800.

## Budget and profile (Confirmed, host)

Translated coverage of the measured interpreted starts (frame wait
excluded), by the PCs in the generated code:

| Budget | Profile | Route | Sway fight |
| ---: | --- | ---: | ---: |
| 9,000 | EXP-0068 | 1% | 0% |
| 12,000 | EXP-0068 | 71% | 60% |
| 9,000 | raised | 47% | 54% |
| 12,000 | raised | 82% | 79% |

`raise_profile.py` sets each entry's weight to at least three times its
interpreted weight (the profile sums three routes): 902 raised, 71 added.
What it pushes below the 12,000 cut is 661 instructions of profile weight
72,853 out of 462 million. 12,000 instructions take 9,000 cold
(Low WRAM `0x00229000–0x002F9800`, 854,016 bytes of the 880,640 to
`0x00300000`). About 4,800 distinct PCs still run interpreted on `air`.

## Changes

- `saturn/port/build.sh`: with `VRAM_HIGH` (the SoR2 default) the budget is
  12,000 instructions.
- `saturn/port/sor2_aot_profile_natives.txt`: weights raised as above (the
  EXP-0068 profile stays in git history).
- New tools here: `host-stats.sh`, `fit.py`, `step-hist.sh`,
  `hist_entries.py`, `raise_profile.py`, `sample-spike.sh`.

## Checks

- Host (Confirmed): parity `PARITY OK` exact (`NATIVE PARITY OK`), bulk,
  transfer, three whole-game routes, with a 12,000 budget and with it and
  the raised profile (`AOT_MAX_INSNS=12000 [AOT_PROFILE=…] parity.sh`).
- Saturn emulator (Confirmed): both images ran the whole `air` route with
  work RAM checks every 60 frames from `local/exp93/prep-runners`, final
  work RAM `100CB2FD`.

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, `air`:

| Image | BIN | Refreshes | Mean step + conv | Repeated in play | Hitches a minute |
| --- | --- | ---: | ---: | ---: | ---: |
| EXP-0095 | `2ba283be…` | 174,932 | 2,492 | 343 | 7.1 |
| 12,000 budget | `d1a3d7b1…` | 174,839 | 2,484 | 274 | 5.7 |
| + raised profile | `a73cb36a…` | 174,827 | 2,478 | 253 | 5.2 |

The sway fight `0004/0008`: 3,082, 190 → 3,053, 141 → 3,038, 127; its
frames over 5,000 ticks 49 → 40 → 39. `0004/000A` 20 → 6 → 6 lost
refreshes (`local/exp96/areas.txt`).

## Profiles (Confirmed, Saturn emulator)

The crowded stretch alone (`sample.sh crowd 95400 99600 2600`,
`local/exp96/profile-crowd.txt`): video 13.3%, bus and VDP 12.2%,
natives and other 38.7%, translated-code helpers 8.6%, regions 7.4%,
interpreter 6.7%. Frames over 4,500 ticks only (`SPIKE=4500
sample-spike.sh`): much the same split, interpreter 7.6%, sound 4.0%.

## VDP traffic in the fight (Confirmed, host)

A throwaway host build logging each 68000-to-VDP DMA and data port write
(frames 94,239–105,787): every frame DMAs the sprite table `$FFEC80` (320
words to VRAM `$D400`), the line scroll table `$FFE7B0` (512 words to
`$D800`), the column scroll `$FFEBB0` (40 words to VSRAM) and the palette
`$FFEC00` (64 words to CRAM); 1,634 DMAs from ROM (`$08xxxx–$09xxxx`, about
660 words each) go to VRAM `$3000`, about one every 7 frames; port writes
are about 14 a frame at `$D1xx`, 7,140 at `$D2xx`, and 64-word bursts at
`$FF00`/`$FF80`. This is the input for the Saturn-native renderer design
that follows this experiment.

## Reproduction

```sh
e=research/experiments/EXP-0096
$e/host-stats.sh
./invenv.sh python -m tools.saturn.frame_records csv RUN/mcs/*.mca > local/exp96/planes.csv
python3 $e/fit.py local/exp96/planes.csv local/exp96/host-stats.csv 94239 105787
$e/step-hist.sh 94239 105787; $e/step-hist.sh 515 174180
R=local/inputs/streets-of-rage-2-usa.md; P=saturn/port/sor2_aot_profile_natives.txt   # the EXP-0068 profile (git show aef7ba8:$P)
./invenv.sh python $e/hist_entries.py $R local/exp96/step-hist-515-174180.txt $P > local/exp96/new-entries-515-174180.txt
python3 $e/raise_profile.py $P local/exp96/new-entries-515-174180.txt 3 > local/exp96/profile-raised.txt
AOT_MAX_INSNS=12000 $e/measure.sh b12k
AOT_MAX_INSNS=12000 AOT_PROFILE=$PWD/local/exp96/profile-raised.txt $e/measure.sh raised
$e/sample.sh crowd 95400 99600 2600; SPIKE=4500 $e/sample-spike.sh spike 94239 105787 2600
```
