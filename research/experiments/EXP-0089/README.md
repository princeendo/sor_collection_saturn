# EXP-0089 — The sway area's cost, and the sound timeline under step-ahead pacing

2026-12-01, on `7c74448` (EXP-0088). Two questions from EXP-0088 and the
console report of audible tearing: what is left in the worst stage area
(stage word `$0004`, section `$0008`, the line-scroll sway), and how the
DAC ring's timeline behaves now that pacing steps ahead (EXP-0087).

**Result: the sway area has no single cost left. Its line-scroll
conversion is about 47 ticks a frame, and the rest is the general load of a
long fight, spread as in EXP-0071. Nothing is changed there. The sound
timeline's jumps were tuned for the old pacing's catch-up bursts; resuming
at the full lead and steering faster cuts forward jumps (audible gaps) on
the whole-game `air` route from 1,171 to 477 and underruns (stale ring
samples played) from 250 to 119, with the same latency and the same game
run.**

## The sway area (Confirmed, Saturn emulator)

`sample.sh sway 95000 99000 1700`: the new path's sway area (frames
94,239–105,787, EXP-0088), Mednafen 1.32.1 full cache. Busy samples:
`saturn_video_present` 11.9%, `main` 5.5%, `md_run_to` 3.8%, the sprite
builder native 3.8%, `vdp_start_dma` 3.5%, `m68k_aot_run` 3.4%; the
`$003354` native is 0.66%. Classes: other (natives, Yaul) 32%, video 12%,
bus and VDP 12%, regions 11%, helpers 10%, interpreter 7%.

- Within `saturn_video_present` (64-byte buckets, disassembly of the
  image), the hottest bucket is the line-scroll loop (224 lines, two
  guest VRAM reads and two VDP2 stores a line): 1.4% of the samples, about
  47 ticks a frame. Skipping plane B's unchanged words would save about 6.
  The next two are a 32-bit copy loop (the map shadow).
- `vdp_start_dma` is the 68000-to-VRAM DMA copy, already batched
  (EXP-0023/0025).
- `main`'s hot bucket is the benchmark's own work RAM checksum (64 KiB,
  `bench_wram_checksum`), outside the timed step and conversion but in
  real time: on `nat3-air` (checks every 60 frames) the frame after a check
  loses refreshes at 18.3 per 1,000 against 6.5 elsewhere, about 34 of its
  1,437. The sampled image here used checks every 10 frames
  (`sor2_route_prep`'s default), so `local/exp88/prep-air` was regenerated
  with `--every 60` (host digest `96DE5DCE` unchanged).

## The sound timeline (Confirmed, Saturn emulator)

The DAC ring (4,096 samples at 44,100 Hz) is filled about `DAC_LEAD` = 1,800
samples ahead of playback; FM and PSG changes are timed on the same
timeline (EXP-0031). A guest frame adds 736 samples and a refresh plays
735.75, so each lost refresh takes 736 from the lead. Below 400 the
timeline jumped forward to 900 (a gap: the last value is held), above
3,300 it jumped back, and between them the average was steered by at most
8 samples a frame. The resume point of 900 left room for the catch-up
frames the old pacing ran after a slow frame. Step-ahead pacing runs none,
so after a jump the lead stayed low and the next lost refresh jumped again.

Counters read from the run's save state (`sound_counts.py`: `s_ym` from
the image's `nm`; offsets of `ym_scsp_t` from the SH-2 compiler):

| `air`, new path, checks every 60 | BIN | Forward jumps | Underruns | Back jumps | Refreshes |
| --- | --- | ---: | ---: | ---: | ---: |
| `DAC_RESUME_LEAD` 900, `DAC_NUDGE` 8 | `21a916bb…` | 1,171 | 250 | 0 | 175,613 |
| 1,800 and 32 | `9eb623b4…` | 477 | 119 | 0 | 175,613 |

Both end with work RAM `96DE5DCE`. (The sampled run above, with checks
every 10 frames and the sampler, had 1,722 and 271.)

**Model first** (`dac_model.py`): the recorded frames replayed under
step-ahead timing through `dac_pace`'s rules predict 758 → 302 forward
jumps and 75 → 35 underruns for this change (−60%, −53%; measured −59%,
−52%). The model counts fewer events than the image (its flush times omit
the checks and the sequencer clock's granularity), so it ranks settings.
A larger lead (2,200, resume 2,000) would give about 222 jumps for 9 ms
more latency; the lead was kept, as the C tests and the sound's timing
against the picture are built on 1,800.

What is left: the deficit itself is fixed (about 20 seconds of held sound
over the 48-minute route, one 736-sample frame per lost refresh), now paid
more often in shifts of up to 32 samples (0.7 ms) a frame. Of the model's
remaining underruns, 23 of 37 follow a single frame of more than three
refreshes (stage loads), which no pacing setting absorbs.

## Changes

- `src/audio/ym_scsp.c`: `DAC_RESUME_LEAD` 900 → 1,800, `DAC_NUDGE` 8 →
  32, with the reason in the comment.
- `tests/c/test_ym_scsp.c`: the drift test's bound follows `DAC_NUDGE`
  (4 × 32). The C suite (17) passes.

## Not done

- **Underruns on load frames:** the ring plays stale samples when the SH-2
  is more than about two refreshes late. The sound CPU could write the held
  value ahead of the play position when it reaches the fill point (plan
  part D, "the sound CPU's drain loop watching the clock").
- Not listened to: the counts are the measure; a console or captured
  listen is for the playtest build.

## Reproduction

```sh
e=research/experiments/EXP-0089
$e/sample.sh sway 95000 99000 1700
./invenv.sh python -m tools.saturn.sample_profile local/exp89/raw/sway.*/mcs/*.mca BUILD/sampler.nm
./invenv.sh python -m tools.saturn.sor2_route_prep research/experiments/EXP-0068/route-all-air.txt \
  local/exp88/prep-air --every 60 --ends 23820,36360,56820,81060,108960,125040,151440,174180
$e/measure.sh dac-base   # tree before the change
$e/measure.sh dac-new    # this commit
./invenv.sh python -m tools.saturn.frame_records csv local/exp89/raw/dac-base.*/mcs/*.mca > base.csv
./invenv.sh python $e/dac_model.py base.csv
```
