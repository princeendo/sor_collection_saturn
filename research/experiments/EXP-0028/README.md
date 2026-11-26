# EXP-0028 — Cost of Mega Drive audio synthesis on an SH-2

PORT-001, 2026-11-25. Evidence: confirmed on the host and in the Saturn
emulator (Mednafen 1.32.1, quiet profile, `-sound.volume 0`). Not checked on
hardware. One refresh is 3,507 FRT/128 ticks.

## Question

How much SH-2 time does real-time YM2612 FM, SN76489 PSG and Z80 DAC
synthesis take for Streets of Rage? EXP-0027 left the slave SH-2 as the main
unused resource. The architecture keeps authentic Mega Drive audio (no
CD-DA), and the slave was planned for FM and PSG synthesis. This measurement
decides whether the slave can also take video conversion.

## Method

1. **Sound event log.** A host build with `-DMDRT_SOUND_LOG` records every
   write at its master-clock time:
   - each YM2612 port write, through a hook in `md_bus.c`;
   - each PSG write;
   - each modelled DAC sample from the EXP-0021 Z80 driver model.

   `run_mdrt --sound-log` merges them in time order. On the 2,580-frame
   combat route the counts match the emulator's own: 25,466 YM writes
   (11,161 part I pairs and 1,572 part II pairs), 760 PSG writes, and
   266,095 DAC samples. The hook compiles to nothing otherwise, and host
   parity passed (`PARITY OK`).
2. **Synthesis.**
   - YM2612: [ymfm](https://github.com/aaronsgiles/ymfm) at
     `81aec25ccbb98f4873a255f7551ac4dadac59b4a` (BSD-3-Clause), unmodified,
     at the chip's own rate: 7,670,453 / 144 = 53,267 Hz, 888.9 samples per
     guest frame.
   - DAC samples are written to register `$2A`, keeping the 68000's address
     latch.
   - PSG: the project's own `src/audio/sn76489.c`.
3. **Reference check.** `tools/audio/render_sound.cpp` renders the log.
   `tools/genesis/step_core.c --audio` records Genesis Plus GX's output for
   the same route. `tools/audio/compare_audio.py` compares the two over
   10 ms windows. It measures loudness as RMS dB after removing each window's
   DC offset; ymfm keeps the YM2612 DAC's offset. It measures brightness as
   the zero-crossing rate.
4. **Saturn benchmark.** `tools/audio/sound_window.py` packs a window of
   frames. It adds a preamble of each register's last value before the
   window. `saturn/audio_bench/` renders the window one guest frame at a
   time on the master SH-2. It times FM (register, DAC and sample work), PSG,
   mixing to 16-bit stereo, and the copy into sound RAM. It also digests
   every sample. Yaul's C++ compiler has no standard headers, so
   `saturn/audio_bench/compat/` supplies the few that ymfm needs.
   `tools/audio/audio_bench_host.cpp` runs the same core on the host for the
   reference digest.

```sh
clang -std=c11 -O2 -Isrc/mdrt -DMDRT_SOUND_LOG tools/mdrt/run_mdrt.c src/mdrt/m68k.c \
  src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c -o "$O/run_sound"
"$O/run_sound" --sound-log "$O/combat.sound" ntsc-u local/inputs/streets-of-rage-world.gen \
  "$O/run" <2,580-frame combat route, as tools/mdrt/route_parity.sh --combat>
./invenv.sh python -m tools.audio.sound_window "$O/combat.sound" "$O/window_short.snd" 2461 2580
saturn/audio_bench/build.sh "$O/window_short.snd"
tools/saturn/run_bench.sh build/saturn-audio-bench.vgCpoO research/experiments/EXP-0028/raw ymfm-short 240
./invenv.sh python -m tools.audio.audio_bench_dump research/experiments/EXP-0028/raw/ymfm-short.*/sav/*.bkr
```

Window SHA-256 for frames 2461–2580:
`bcd1636ce20137f36dc26f902c0400dd1c415a2b3974b6a77680217de2bf0a2a`
(27,486 records). Image ISO SHA-256
`76412ead0c5333c3fa72f9722bceec7172ebf87f554a800b4af052113f892422`, BIN
`ff593f1031c1211c26d9cdb78750b749578057d340cfe49c55df5c667db693c9`.

## Accuracy against the reference

For the whole route, against Genesis Plus GX (best lag +20 ms), loudness
gives r = 0.986 and brightness r = 0.793. Each 5 s span of the first 30 s
scores 0.84–0.98 for loudness, about 3 dB quieter, which is a mix gain.

The combat stretch (frames 1801–2580, rendered after the full run-up) gives
loudness r = 0.818 and brightness r = 0.739. Leaving out the DAC lowers
loudness to 0.662, so the modelled drum samples are right and matter.
Leaving out the PSG keeps loudness at 0.814 and raises brightness to 0.808.
The PSG level or tone is probably slightly off. The windowed benchmark core
matches a full-run render of the same frames (loudness r = 0.990), so the
preamble starts the chip correctly.

## Result

The Saturn run (raw `ymfm-short.sldvYu`) ended with sample digest
`B820BA8D`, identical to the host build. Times per guest frame, in FRT/128
ticks:

| Part | Mean | p50 | p90 | Max | Refreshes (mean) |
| --- | ---: | ---: | ---: | ---: | ---: |
| FM, YM2612 and DAC (ymfm) | 39,731 | 41,927 | 42,753 | 48,238 | 11.33 |
| PSG | 4,404 | 4,450 | 4,459 | 4,570 | 1.26 |
| Mix to 16-bit stereo | 303 | 302 | 306 | 307 | 0.09 |
| Copy to sound RAM | 265 | 265 | 267 | 267 | 0.08 |
| **Total** | **44,703** | 46,900 | 47,793 | 53,192 | **12.75** |

ymfm needs about 5,700 SH-2 cycles per output sample: 39,731 × 128 cycles
for 889 samples, 6 channels and 4 operators each. That is about 11 times a
whole SH-2's time per frame. The full 780-frame window (frames 1801–2580)
would have needed about 166 s of emulated time and did not finish within
the 120 s run limit (raw `ymfm.OkM52t`).

## Conclusions

- Unmodified ymfm cannot run in real time on one SH-2, or on both. Real-time
  FM needs about a 15× cut in cost per frame to fit in less than one SH-2.
  The main levers are these:
  - **A lower output rate.** 22,050 Hz is 368 samples per frame instead of
    889, which requires a core whose envelope and phase timing do not depend
    on running at 53 kHz.
  - **Skipping silent channels and operators.**
  - **Per-algorithm code that fits the 4 KiB cache.** ymfm's YM2612 path is
    36 KB of code.
  - **Fixed-point table lookups.**

  That points to the project-written core recorded as the fallback in the
  plan.
- The PSG costs 1.26 refreshes because it steps the divided chip clock
  (about 4.2 ticks per output sample). Stepping whole half-periods would
  make it a small fraction of that.
- Mixing and sound RAM writes are small: 0.17 refreshes together at 53 kHz.
- **Another option: let the SCSP synthesize the FM.** It has 32 slots with
  their own envelopes and FM inputs. Translating YM2612 register writes into
  SCSP slot settings would cost almost no SH-2 time. How faithful SCSP FM can
  be to YM2612 FM has not been measured.
- Whether the slave SH-2 can share audio with video conversion depends on
  which of these routes the FM takes. With software FM, an optimized core at
  22 kHz would likely use most of the slave.

## Remaining uncertainty

- All figures are Mednafen's. Cache and bus costs on hardware may differ.
- The reference comparison uses loudness and brightness envelopes, not
  sample-level agreement. The PSG mix level is not yet matched.
- The cost of a cache-sized custom core at lower rates is estimated, not
  measured.
