# EXP-0029 — YM2612 music on the SCSP's own FM

PORT-001, 2026-11-25. Confirmed in the Saturn emulator (Mednafen 1.32.1,
quiet profile, `-sound.volume 0`, audio analysed offline). Not checked on
hardware.

## Question

[EXP-0028](../EXP-0028/README.md) showed that software YM2612 synthesis
(ymfm) costs about 11 SH-2s. Can the game's YM2612 writes instead be
translated into SCSP slot settings, so the SCSP generates the sound and the
SH-2 only keeps registers? What does that cost, and how close does it sound?

## SCSP behaviour used

The behaviour comes from Mednafen's SCSP (`src/ss/scsp.inc`, read only, in
the `night_warriors_deluxe` sibling checkout at
`300c3570cf3811dbf3b2e4fed4e65ee93ff803fb`):

- **Phase modulation.** A slot adds `(stack[X] + stack[Y]) × 2^(MDL-16)`
  wave samples to its read position. `MDL` ≤ 4 means no modulation. The
  sound stack keeps every slot's last two output samples. A slot's output
  enters it four slots later, so slot `s` reads the current sample of any
  slot at or before `s - 5`. With the stack select `X = 32` a slot reads its
  own previous output; with `X = 0` it reads the output before that.
- **Short wave.** Slot register 8, bit 15. With a power-of-two loop end of at
  least 128 samples, every read, modulated or not, wraps inside the loop.
- **Pitch.** The read position advances by `(1024 + FNS) × 2^OCT / 1024`
  wave samples per 44.1 kHz sample.
- **Level.** Output is attenuated by `EnvLevel + TL × 4` in units of
  0.094 dB, the same attenuation unit as the YM2612. The envelope's rates
  (`AR`, `D1R`, `D2R`, `RR`) are 5-bit, clocked at 44.1 kHz.
- **Key on/off.** `KYONEX` applies every slot's key bit at the next sample.
- **Pan.** `DIPAN` 0x1F is left only, 0x0F right only, 0 centred.
  `DISDL` 7 is unity gain.

## Mapping (`src/audio/ym_scsp.c`)

- **Operators.** Operator stage `k` (O1..O4, ymfm order) of channel `c` is
  slot `6k + c`, so a modulator is six slots ahead and its current sample
  is available. Each slot plays a 1,024-sample 16-bit sine with short wave
  on.
- **Algorithms.** ymfm's table gives each operator's inputs. One input
  uses X plus a zero input: slot 30, which has stack writes inhibited. Two
  inputs use X and Y. The SCSP adds them, as the YM2612 does before halving.
- **Modulation scale.** Operator inputs use `MDL` 13. Feedback `FB` uses
  `MDL = FB + 4`, with X = 32 and Y = 0, matching the YM2612's average of
  the last two O1 outputs. Both follow from the YM2612 adding output / 2 to
  a 1,024-step phase, with SCSP samples four times the YM2612's 14-bit
  scale.
- **Pitch.** The phase step is computed as in ymfm (fnum, block, detune,
  multiple), then converted to `OCT`/`FNS`. Frequencies above 11 kHz
  saturate.
- **Envelope.**
  - `TL × 2`; `DL` = SL, and SL 15 becomes 31.
  - The YM effective rate `r` (key scaling applied on the SH-2, SCSP `KRS`
    off) becomes SCSP rate `(r - 1) / 2`. This matches decay speed for the
    SCSP's 44.1 kHz envelope clock against the YM2612's 17.8 kHz one.
- **Carriers.** Carriers send to the mix with the YM L/R bits as pan.
  Channel 6 mutes while the DAC is on. Channel 3 special mode is supported.
- **Key changes.** They are collected per guest frame. A re-trigger is a
  key-off, a one-sample wait, then a key-on.
- **DAC.** An 8-bit ring in sound RAM, played at 22,050 Hz. The SH-2 fills
  it with the held DAC value, 552 samples ahead.
- **PSG.** The tones are square loops. Noise uses the SCSP noise source,
  which is white at 44.1 kHz.
- **Not modelled.** LFO, SSG-EG and PSG periodic noise. The game never
  writes SSG-EG, AM sensitivity is always 0, and the LFO's pitch modulation
  appears on only a few channel settings.

`tests/c/test_ym_scsp.c` checks the mapping with a recording backend:

- pitch is within 0.1% of the YM frequency;
- rates are monotonic and clamped;
- operator wiring, feedback and carriers are correct for algorithm 4;
- re-triggers have exactly one wait;
- the DAC ring offset is correct.

## Method

`saturn/sound_player` plays a `tools/audio/sound_window.py` window through
the translator, one guest frame per VBlank. It records each frame's
translation time, in FRT/128 ticks, to backup RAM.
`tools/saturn/run_bench.sh` with `KEEP_AUDIO=1` saves Mednafen's recorded
sound. `tools/audio/compare_audio.py --candidate-start-s 12 --skip-silence`
skips the BIOS boot sounds.

```sh
O=local/mdrt/exp28
saturn/sound_player/build.sh "$O/window.snd"        # frames 1801-2580, with DAC and PSG
KEEP_AUDIO=1 tools/saturn/run_bench.sh build/saturn-sound-player.BpXSsq \
  research/experiments/EXP-0029/raw scsp1 40
./invenv.sh python -m tools.audio.compare_audio "$O/gpgx_tail.raw" \
  research/experiments/EXP-0029/raw/scsp1.*/audio.wav --reference-raw-rate 44100 \
  --candidate-start-s 12 --skip-silence --span-s 2 --max-lag-ms 500
```

The FM-only check removes PSG and DAC events (`awk '$2 < 4'`) from both
sides. It compares the SCSP against ymfm for the same frames.

Player image ISO SHA-256
`1d5bbc4c57b68b6f5a4935211610cecf912d829aa8519524bfc177874fac5b8c`, BIN
`33188996050fb00e25d27c5baeb0f837bffd6c91c67646730f95bd37c9d59d88`.

## Results

**Cost.** The 780-frame run (raw `scsp1.h4GXgF`) took a mean of 739 ticks
per frame to translate (0.21 refresh), p50 810, p99 950 and max 1,064.
That is about 1.7% of EXP-0028's 44,703 ticks for software synthesis. Part
of it is filling the DAC ring one byte at a time through a function pointer.

**Fidelity.** The full mix, against Genesis Plus GX for the same frames:

| Rendering | Loudness r | Brightness r | Level |
| --- | ---: | ---: | --- |
| ymfm in software (EXP-0028) | 0.818 | 0.739 | about 3 dB low |
| SCSP translation, Mednafen | 0.803 | 0.542 | 72 dB against 72 dB |

The FM alone, against ymfm with the same writes (raw `scsp-fm.*`), gave
loudness r = 0.912 and brightness r = 0.975 overall. At a steady −115 ms
alignment, each 2 s span gave loudness r = 0.73–0.82, with no drift. The
SCSP was about 2 dB louder.

Listening copies of the same 13 seconds, untracked, are in
`local/mdrt/exp28/listen/`:

- `1-reference-genesis-plus-gx.wav`
- `2-ymfm-software.wav`
- `3-scsp-translation-mednafen.wav`

## Calibration: weight, noise, drums and cost

Colin heard the first version as lacking weight ("oomph").
`tools/audio/band_levels.py` measures RMS in four bands (bass below 150 Hz,
low-mid 150–600 Hz, mid 600–2,500 Hz, high above 2,500 Hz) and an onset
measure. It showed the first version tilted toward the treble against the
reference: bass −0.9 dB, high +1.7 dB.

Each source was then rendered alone on both systems: FM only, DAC only
(samples plus `$2B`), and PSG only. Against ymfm:

| Source | SCSP vs ymfm | Shape |
| --- | ---: | --- |
| FM | +2.3 dB | the same in every band |
| DAC | +1.5 dB | the same |
| PSG | +5.9 dB | mostly high band |

A least-squares fit of the reference's band energies to the ymfm sources
(FM, DAC, PSG) gave FM +3.0 dB and DAC +2.7 dB. It gave the PSG no weight,
because our PSG noise does not line up in time with the console's. The
reference's PSG is quiet.

The game uses one noise mode: white noise clocked by tone 2 (`7`). The
SN76489 noise is a 16-bit shift register, period 57,337. The SCSP noise
source is white at 44.1 kHz.

These changes followed (raw `scsp2`–`scsp6`):

1. **PSG.** Its level dropped 3 dB (TL + 8). Noise now plays the SN76489
   shift-register sequence: 57,337 8-bit samples in sound RAM, played at the
   shift rate, which is tone 2's frequency for mode 3 and clock / 16 / 2N
   otherwise. A 16-sample loop provides periodic noise.
2. **DAC ring pacing.** Slot 29 is a silent clock. It plays a 65,535-sample
   loop at OCT 5 with EG bypass, so its monitored address (CA, the top four
   bits) advances once per 128 SCSP samples. Each flush measures playback
   from it. When the ring's lead leaves 800–2,400 samples, the ring moves
   back to a 1,104-sample lead, filling forward with the held value or
   overwriting unplayed samples. Before this, VBlank pacing slowly consumed
   the lead. A host test runs slow, fast and burst frame rates.
3. **DAC rate.** The ring plays at 44,100 Hz instead of 22,050 Hz. Each value
   repeats, so the SCSP's linear interpolation smooths only the steps. This
   keeps more of the drums' attack.
4. **Cost.** Slots cache their phase step to skip unchanged pitch
   conversions, and the ring is filled in 32-bit words through an optional
   direct sound RAM pointer. Neither changed the cost much. The host count
   (about 7 SCSP register writes, 12 YM writes and 221 DAC events per frame)
   pointed to the DAC events, each converting its time with a 64-bit
   division. Now only one 64-bit conversion runs per frame, and events use a
   32-bit 0.16 fixed-point offset.

| Run | Loudness r | Brightness r | Bass | High | Mean translation ticks |
| --- | ---: | ---: | ---: | ---: | ---: |
| `scsp1`, first version | 0.803 | 0.542 | −0.9 dB | +1.7 dB | 739 |
| `scsp2`, PSG −5.25 dB, LFSR noise | 0.820 | 0.792 | −0.4 dB | −2.5 dB | — |
| `scsp4`, + clock pacing, 44.1 kHz DAC, PSG −3 dB | 0.820 | 0.809 | −0.1 dB | −1.9 dB | 811 |
| `scsp6`, + 32-bit DAC timing | 0.820 | 0.806 | 0.0 dB | −1.9 dB | **433** (max 785) |
| ymfm in software, for comparison | 0.818 | 0.739 | — | — | 44,703 |

Bass, high and the translation ticks are measured against the reference.

The calibrated capture (`scsp6.LWwnkq`, player ISO SHA-256
`db50a4a72d72da8999918fe49a5823dac35308ff8e0e1ae196a70e4ba59ff47d`, BIN
`b6f5505391de4bf820520ff19ab818bc6ea94a83d6111651bacd6b127856b915`) is
0.9 dB quieter overall. Its bass matches the reference, and low-mid, mid and
high are 1.1–2.0 dB under. Its listening copy is
`local/mdrt/exp28/listen/4-scsp-calibrated-mednafen.wav`.

## Conclusions

- After calibration, translating to the SCSP's FM costs 0.12 refresh of
  SH-2 time per frame on average (0.22 at most), against more than 11 SH-2s
  for software synthesis. Against the reference it matches or exceeds
  ymfm's agreement on both loudness and brightness. The first version
  sounded thin because of a too-loud PSG and white noise.
- This is now the working direction for audio. A software core (EXP-0028's
  fallback) is needed only if calibration cannot close the timbre gap.

## Remaining uncertainty

- Hardware: the short-wave mask, FM stack timing and envelope rates come
  from Mednafen's emulation.
- Writes are applied once per guest frame. Sub-frame write timing is lost,
  which suits this once-per-frame driver but not every game.
- The remaining 1–2 dB darkness above the bass, and sharper onsets than the
  reference, are unexplained. The SCSP restarts an envelope at −60 dB on
  each key-on, while the YM2612 attacks from its current level. LFO
  vibrato is not mapped.
