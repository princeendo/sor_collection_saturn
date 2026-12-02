# EXP-0090 — The sound CPU holds the DAC ring when the SH-2 is late

2026-12-01, on `bf99330` (EXP-0089). After EXP-0089, 119 underruns were
counted on the whole-game `air` route: the DAC ring's slot played past the
samples filled, so it played samples one ring length (4,096 samples, 93 ms)
older. This experiment makes the sound CPU fill ahead with the held value
when that is about to happen, and finds the underruns were far more common
than counted.

**Result: the sound CPU's poll now checks how far the ring is filled ahead
of playback; under 64 samples, it fills the next 128 with the held value
(a hold instead of 93 ms-old sound) and counts it. On `air` it fills 12,443
times. The SH-2's counter missed most of these: it reads the lead after the
late frame's own samples arrive, by which time the ring has already run dry
and been refilled. Replaying the recorded frames says the ring ran dry
before about 1,600 flushes (about 8 seconds of stale sound over the
48-minute route, before the model's undercount), not 119. Those
repeats of the sound 93 ms earlier are the likeliest cause of the tearing
heard on the console. Game run, pacing and speed are unchanged.**

## Why the SH-2 under-counted (Confirmed, model; Inferred for the console)

`dac_pace` (ym_scsp.c) runs at each frame's flush, after `dac_release`
has moved `dac_filled` past the new frame's 736 samples. `underruns`
counts `lead < 0` then, which happens only when the frame came more than
736 samples late. Any frame late by less than that let the slot run past
the old fill point and play old ring samples until the release arrived, and
no counter saw it.

`dry_model.py` replays the frames of the run below through EXP-0089's
pacing and, before each flush, compares playback with the samples filled so
far: the ring ran below 128 samples ahead before 2,251 flushes, below 64
before 1,920, and past the fill point before 1,597, for 365,195 samples
(8.3 s) played past it. The model counted 40–60% fewer jumps than the image
in EXP-0089, so the image's figure is likely higher.

## Change

- `tools/audio/scsp_seq68k.py` (and the generated
  `src/audio/scsp_seq68k.inc`): after publishing the clock, `poll`
  compares `FILLED` with the samples now; below the threshold at control
  `+0x10` it calls `fill_to` (the held value) up to now + `GUARD_FILL` (128)
  and adds one to control `+0x0E`. Seven instructions a poll.
- `src/audio/ym_scsp.c`: `ym_scsp_init` writes the threshold
  (`DAC_GUARD_MIN` 64); `SEQ_GUARDS`/`SEQ_GUARD_MIN` name the words.
- `tests/c/test_ym_scsp.c`: `test_underrun_guard_holds_the_ring` stops
  the frames with a sample playing, marks the ring ahead of the fill point,
  runs 3,000 samples, and checks that the counter moved, the fill stays
  ahead of playback and every ring byte played over holds the held value;
  then the next frame jumps forward as before. `test_sequencer_on_68000`
  compares the 68000 with a C reference that has no guard and runs past
  the lead to reach its FM entries, so it sets the threshold to `$8000`
  (off).
- `research/experiments/EXP-0089/sound_counts.py` also prints the guard's
  count and threshold from sound RAM (`SCSP`/`RAM` in the state,
  little-endian words).

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, `air`, new path (EXP-0088), checks every 60
frames (`measure.sh`):

| Image | BIN | Guard fills | Forward jumps | SH-2 underruns | Refreshes | Work RAM |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| EXP-0089 (no guard) | `9eb623b4…` | — | 477 | 119 | 175,613 | `96DE5DCE` |
| guard 128, fill 256 | `edb4026a…` | 10,042 | 480 | 120 | 175,628 | `96DE5DCE` |
| guard 64, fill 128 (kept) | `055974c8…` | 12,443 | 472 | 116 | 175,601 | `96DE5DCE` |

The first setting was lowered because about 30% of the model's low dips
(2,251 under 128 against 1,597 dry) are near misses, where the frame would
have arrived in time and a fill throws away real samples; smaller fills lose
less there, and the program polls far more often than every 64 samples
(a release pass decodes at most 32 writes). The SH-2's counters are
unchanged by the guard, as expected: it changes what the slot plays, not
the timeline.

`pytest` 316 passed; the C sound suite includes the new test.

## Remaining

- The holds themselves are gaps: about 12,000 of at most 128 samples, plus
  472 timeline jumps. Fewer needs fewer late frames (speed).
- Not listened to. A listen belongs to the playtest build; the counts are
  the measure here.

## Reproduction

```sh
e=research/experiments/EXP-0090
$e/measure.sh guard64            # build, run air, print the counters
./invenv.sh python -m tools.saturn.frame_records csv local/exp90/raw/guard64.*/mcs/*.mca > f.csv
./invenv.sh python $e/dry_model.py f.csv
```
