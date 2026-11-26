# EXP-0031 — FM and DAC on one timeline: a sound-CPU register sequencer

PORT-001, 2026-11-26. Confirmed in the Saturn emulator (Mednafen 1.32.1,
quiet profile, `-sound.volume 0`, audio analysed offline) and on the host.
Not checked on hardware.

## Problem

Colin heard the beat as "off" in EXP-0030's in-game recording.

In EXP-0030 the two parts of the sound ran on different clocks:

- **FM and PSG changes** reached the SCSP when the SH-2 flushed a frame,
  that is, when the frame's emulation ended. That moment varies from 5 to
  12 ms after the frame starts, and more on late frames.
- **DAC samples** (the drums) played from the ring on the SCSP's own clock,
  1,104 samples ahead. The lead was corrected only when it left 800–2,400
  samples, so it could sit anywhere in a 36 ms band for seconds after a
  late frame.

`offset_sim.py` replays EXP-0030's recorded per-frame timing through that
logic (raw `sound2.AhjcDI`, `bench_dump export`). Over route frames
660–2,580 it computes when each frame's FM sounds relative to the start of
its DAC samples:

| p10 | p50 | p90 | min | max | Frames whose offset changed by > 5 ms |
| ---: | ---: | ---: | ---: | ---: | ---: |
| −30.9 ms | −21.1 ms | −8.2 ms | −43.0 ms | +20.9 ms | 134 / 1,921 |

In the reference, the driver writes FM at the start of the frame, so the
offset is constant at about +1–2 ms. On the Saturn the drums therefore
trailed the music by about 10–33 ms, and the gap wandered.

## Change

1. **Register sequencer on the sound CPU.** `tools/audio/scsp_seq68k.py`
   hand-encodes a 68000 program with labelled branches; no 68000 toolchain
   is in the build image. `src/audio/scsp_seq68k.inc` is the generated
   136-byte program. `ym_scsp_init` writes the 68000 vectors and the
   program to sound RAM, and the port starts it with `smpc_smc_sndon_call`.
   - It keeps time from the clock slot, which now runs at OCT 7. The clock
     slot's 16-bit address wraps every 512 SCSP samples, and its monitored
     step counts 32 samples. Mednafen's `CurrentAddr` is a `uint16`, and
     with LEA `0xFFFF` the loop check never fires, so the count is exact.
   - It publishes the time at sound RAM `0x0F04` for the SH-2.
   - It applies each queued entry once that time reaches the entry's time.
     A queue entry is 8 bytes at `0x11000`, 1,024 entries: time, register
     offset, value. An offset of `0xFFFF` is a busy-wait, about 1.6 samples
     between a key-off and the key-on that follows it.
2. **Timed writes.** After init, `ym_scsp` queues slot writes instead of
   writing registers. A frame's writes take the time of its first sound
   write. The port passes that time from `md_system_frame_mclk` through the
   new `ym_scsp_at`. The time is converted to the DAC ring's timeline like a
   DAC sample, so FM, PSG and DAC share one clock. The flush no longer busy-
   waits a sample on the SH-2. If the queue stays full for 4,096 samples,
   writes are dropped and counted rather than hanging.
3. **Gentler pacing.**
   - The DAC ring's lead target is now 1,800 samples (41 ms). That puts a
     frame's sound about a refresh after its picture is due, close to when
     it is shown.
   - A 16-frame average of the lead is steered by at most 8 samples per
     frame.
   - Below 400 samples, the frame's data was late. The timeline jumps
     forward only to 900 samples, so the catch-up frames do not push it
     past 3,300, near the ring's 4,096, where it would jump back.
   - `pacing_sim.py` compares the rules on this run's frame timing:

   | Rule | Timeline jumps | Frames with late data |
   | --- | ---: | ---: |
   | EXP-0030 (1,104, jump when outside 800–2,400) | 29 (7–38 ms, many paired forward/back) | 16 |
   | 1,800, steered, jump to target | 7 | 9 |
   | **1,800, steered, jump to 900** | **4** (frames 81, 325, 1,326–1,327: loads) | 9 |
4. `reg_write` and `reg_force` are out of line. Inlined at every call in
   `ym_scsp_init` and the flush, the queue path cost 1.6 KB, which pushed
   the bench image past the High WRAM limit.

## Checks

- **Host C tests** (`tests/c/test_ym_scsp.c`):
  - Earlier checks run against a C reference drain of the queue.
  - A new test runs the generated 68000 program on mdrt's 68000 core. The
    sound RAM and register file are mocked, and the slot monitor follows a
    clock at one sample per 256 cycles.
    - A key-on is applied from its time. It lands within one 32-sample
      clock step, plus about one sample for each of the frame's entries
      queued before it. The 68000 takes about 200 cycles per entry.
    - A re-trigger's key-on executes at least one sample after its key-off.
    - Every register matches the translator's shadow copy after draining.
    - The published time follows the clock.
  - A drift test checks that steady rate differences never move the
    timeline by more than 8 samples a frame.
- `tests/unit/test_scsp_seq68k.py` keeps the include in sync with the
  generator. The capstone disassembly of the program matches its comments.
  105 Python tests pass.
- **Paced bench route** (raw `steer.JjDrRT`):
  - `wram 20D29C91`, `vdp2 61F5428E`, 0 tile mismatches, matching the
    reference.
  - Every window ran at 100% (exact VBlank counts).
  - Mean step ticks are unchanged within 3 ticks (combat 2,318 against
    2,316).
  - Frames shown: 353, 729, 802 and 644, as before.
  - High WRAM end `0x060F7A30`.
- **Playable image** (raw `playable.fhtD3I`, High WRAM end `0x060F2990`):
  boots into the opening narration, with music from about 18 s into the
  recording.

Bench BIN SHA-256
`80a33b087cd71f34cee2db31825b6cdecbededff6e9229bf276abb38a18af9d6`; playable
BIN `64e8a6a98dc4ebd445c02ffc71224c688dd8c5de20a9f3843340cf7a8c71414a`.

## Sound

`band_lag.py` finds, in each 1 s window, the lag of the low band (< 150 Hz:
bass and kick) and of the high band (> 2.5 kHz: snare and hats) against
Genesis Plus GX. It covers route seconds 11–43: Saturn recording from
25.0 s, reference `gpgx.raw` from 11.0 s.

- **EXP-0030:** the two bands disagreed by up to ±80–150 ms, window to
  window; p10–p90 of drum minus bass was −84 to +86 ms.
- **This change:** wherever the low band locks on the right beat, the bands
  agree within 1 ms. The overall lag rises smoothly from 276 ms to 325 ms
  with no jumps. That is the Saturn's one frame per 59.83 Hz refresh, about
  0.17% slower than the Mega Drive. A periodic bass line still makes the
  low band lock one beat off in a few windows, in every recording.

Colin listened to `8-steered-route-saturn.wav` against the reference and
confirmed that it sounds right.

Loudness agreement, realigned every 4 s:

| Route seconds | 11–15 | 15–19 | 19–23 | 23–27 | 27–31 | 31–35 | 35–39 | 39–43 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| EXP-0030 | 0.688 | 0.626 | 0.950 | 0.976 | 0.774 | 0.634 | 0.414 | 0.481 |
| EXP-0031 | 0.874 | 0.929 | 0.961 | 0.995 | 0.914 | 0.875 | 0.795 | 0.693 |

The standalone player (`saturn/sound_player`, raw `player.3nKlvs`) scores
loudness r 0.784 against EXP-0029's 0.820 on its 13 s window. Two-second
spans move both ways (0.62–0.85 against 0.61–0.91). The player always ran
one frame per VBlank, with no late frames. Its FM and DAC were never
displaced against each other.

Untracked listening copies in `local/mdrt/exp28/listen/`:

- `8-steered-route-saturn.wav`, this change
- `6-in-game-route-reference.wav`, the reference
- `5-in-game-route-saturn.wav`, EXP-0030
- `7-sequencer-route-saturn.wav`, the sequencer with EXP-0030's pacing

## Commands

```sh
./invenv.sh python -m tools.audio.scsp_seq68k > src/audio/scsp_seq68k.inc
PORT_BENCH=1 BENCH_DUMP=1 BENCH_PACED=1 BENCH_COMBAT=1 ./saturn/port/build.sh
KEEP_AUDIO=1 tools/saturn/run_bench.sh build/saturn-sor1-bench.Tn5rYT \
  research/experiments/EXP-0031/raw steer 110
./invenv.sh python -m tools.saturn.bench_dump export RAW/sav/*.bkr frames.csv
./invenv.sh python research/experiments/EXP-0031/offset_sim.py frames.csv   # EXP-0030 run
./invenv.sh python research/experiments/EXP-0031/pacing_sim.py frames.csv   # seq run
ffmpeg -ss 25.0 -t 32 -i RAW/audio.wav -ar 44100 saturn.wav
./invenv.sh python research/experiments/EXP-0031/band_lag.py \
  local/mdrt/exp28/listen/6-in-game-route-reference.wav saturn.wav 150 550
```

## Open

- **Hardware.** On hardware, check the sound CPU's polling of the slot
  monitor and its OCT 7 clock with LEA `0xFFFF`. The 68000's register reads
  may slow SH-2 sound RAM writes over the B-bus.
- **Batch spread.** The 68000 applies about one entry per sample. A frame
  that rewrites many slots, such as a song start, spreads its key-ons over
  up to about 1 ms.
- **One time per frame.** A frame's writes share the time of its first
  write. The reference spreads some writes over the frame, up to about
  12 ms.
- **Tempo.** One frame per Saturn refresh plays the music 0.17% slower.
