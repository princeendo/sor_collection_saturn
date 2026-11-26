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

## Conclusions

- Translating to the SCSP's FM keeps audio to about 0.2 refresh of SH-2
  time per frame, against more than 11 SH-2s for software synthesis. Its
  loudness tracking matches software synthesis. Timbre is close for FM and
  weaker in the full mix. The likely causes are PSG noise (white at
  44.1 kHz instead of the SN76489's shift register), the 22 kHz hold DAC,
  and half-step envelope rate rounding.
- This is now the working direction for audio. A software core (EXP-0028's
  fallback) is needed only if calibration cannot close the timbre gap.

## Remaining uncertainty

- Hardware: the short-wave mask, FM stack timing and envelope rates come
  from Mednafen's emulation.
- The DAC ring is paced by VBlank, not the SCSP sample clock. A long run
  could drift.
- Writes are applied once per guest frame. Sub-frame write timing is lost,
  which suits this once-per-frame driver but not every game.
- Not yet calibrated: envelope rounding, modulation depth and output levels.
  The PSG noise and LFO are not mapped.
