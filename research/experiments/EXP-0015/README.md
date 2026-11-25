# EXP-0015 — Independent Saturn emulator check with Emir

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 7
- **Evidence** Confirmed, Saturn emulator for the two synthetic discs
- **Host** Apple M4 Pro, macOS 26.7.3 (25G342), Apple Clang 21.0.0
- **Core** [Emir](https://docs.libretro.com/library/ymir/) 0.4.0, macOS arm64

## Prediction

Emir uses the [Ymir](https://github.com/ymir-emu/Ymir) Saturn implementation.
Repeat the [frame benchmark](../EXP-0014/README.md) and the
[word-update diagnostic](../EXP-0012/README.md) with the original disc pairs.
Expect the same guest results. Compare the placement effect and cadence
separately from correctness.

## Setup

The [Libretro buildbot artifact](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/ymir_libretro.dylib.zip)
was downloaded on 2026-11-25. The HTTP Last-Modified value was
`Wed, 25 Nov 2026 06:17:32 GMT`. The core reported `Emir 0.4.0`
and a nominal video rate of 59.82 Hz. The core binary's Mach-O UUID is
`CD9E7144-E2A0-3BAC-8153-15B9CEE51068`. Verify the archive and binary
before repeating the measurements. The buildbot URL advances over time.

| File | SHA-256 |
| --- | --- |
| Core ZIP | `5887085a2d764cd4cfdd6f8b2fe70565df13f12385a48afa133e289396ea8b24` |
| `ymir_libretro.dylib` | `7ca077227249bad3d456341b4b5755e4b7cdf3103a7be486d94fe347abeda644` |
| `mpr-17933.bin` | `96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f` |
| EXP-0014 frame benchmark BIN | `14ca75d0f088ede021261f5523451c507885d92bd03b87a542c7fffa93283168` |
| EXP-0012 word-update BIN | `8f6596a654b0f87a68ea229da510fbe13505f26ce0f4e2a7e23bf71b7325bed2` |

A first boot with stock RetroArch 1.22.2 (`69a4f0ea`), a new profile,
and a 1,900-frame neutral run reached the BIOS language menu. The
measurement runs use the [frame-step frontend](step_emir.c) for scripted
BIOS input and deterministic captures. Its settings select North America,
SH-2 cache enabled, 100% SH-2 clock, no cartridge, and unthreaded VDP1,
VDP2 and SCSP. The Mednafen recordings used its default backup cartridge.
Both benchmarks access onboard WRAM and do not use the expansion slot.
The frontend discards audio samples.

From the repository root, set `core_dir` to the absolute directory of
the verified dylib and `frame_cue` and `word_cue` to the absolute
`MODE1/2352` CUE paths of the two verified builds. This reuses the
libretro API header from [EMU-001](../EXP-0001/README.md).

```sh
evidence="$PWD/research/experiments/EXP-0015/raw"
header_dir="$PWD/local/retroarch/genesis/core-src/libretro/libretro-common/include"
mkdir -p "$evidence"
clang -std=c11 -Wall -Wextra -Werror -O2 -I "$header_dir" \
  research/experiments/EXP-0015/step_emir.c "$core_dir/ymir_libretro.dylib" \
  "-Wl,-rpath,$core_dir" -o "$evidence/step_emir"
for cue in "$frame_cue" "$word_cue"; do
    (cd "$(dirname "$cue")" && shasum -a 256 -c SHA256SUMS)
    for repeat in 1 2; do
        run=$(mktemp -d "$evidence/emir.XXXXXX")
        ln -s "$PWD/local/mednafen/saturn/firmware/mpr-17933.bin" "$run/mpr-17933.bin"
        "$evidence/step_emir" "$cue" "$run" \
          420:- 2:R 15:- 2:A 95:- 2:A 100:- 2:L 30:- 2:A 180:- 2:S 1700:-
        shasum -a 256 "$run/frame-002552.ppm"
    done
done
```

Each span counts calls to `retro_run` and captures its last frame.
Right and Saturn A select English and exit the language menu. Left
moves to Exit on the clock screen, and Saturn A confirms it. Start
is pulsed during the BIOS transition. The remaining 1,700 frames are
neutral. The Saturn A mapping to RetroPad B was checked against
[Emir's input source](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/apps/ymir-libretro/src/libretro.cpp#L403-L411)
and verified on the menu.

## Full-frame benchmark

The final 320 × 224 PPM from each of two cold boots had SHA-256
`d8dc30e083e029f4548c3d10e68599f8dedf1262fe5788e4b51a197174ff501b`.

| Placement | CPU step total | CPU step max | Video phase total | VBlanks |
| --- | ---: | ---: | ---: | ---: |
| High | 299,227 | 9,403 | 37,660 | 96 |
| Low | 299,226 | 9,403 | 37,660 | 96 |
| Low | 299,227 | 9,404 | 37,658 | 96 |
| High | 299,226 | 9,403 | 37,660 | 96 |

Both placements averaged **9,351 FRT ticks** per CPU step. Each
32-frame sample consumed **96 refreshes**, or **3 per guest frame**.
Mednafen consumed **4 refreshes per guest frame** and reported a
2.70% CPU-step improvement from High WRAM.

Both emulators reported 4,603,253 guest cycles, 405,633 instructions,
6,304 DMA bytes, and WRAM/VRAM FNV-1a `29D16975`. The earlier
EXP-0014 digest transcription has been corrected. A host interpreter
recalculation also produced `29D16975`.

## Word-update diagnostic

The final PPM from each of two cold boots had SHA-256
`1bfe5776870d3ac5022088095ea2fd615d579b4ab6faa25bde108e470a043539`.

| Round | HH | HL | LH | LL | Validation |
| --- | ---: | ---: | ---: | ---: | --- |
| 1 | 29,240 | 29,240 | 30,263 | 30,263 | PASS |
| 2 | 29,237 | 29,239 | 30,263 | 30,263 | PASS |
| 3 | 29,236 | 29,238 | 30,263 | 30,263 | PASS |
| 4 | 29,240 | 29,239 | 30,265 | 30,263 | PASS |

The two letters identify CPU and buffer placement in that order.
With either buffer placement, moving CPU state to High WRAM reduced
median ticks by about **3.4%** in Emir. Holding the CPU placement fixed,
the two buffer placements differed by at most two ticks in a row.
Mednafen's corresponding buffer effect was 5.5–5.6%, and its CPU
placement changed the median by less than 0.2%.

## Validation scope

Emir independently reproduced the functional results and exposed a
difference in timing across emulator configurations. Preserve Mednafen
as the routine benchmark for within-emulator regressions. Use Emir for
a second check on boot, output, and guest state when useful. Absolute
timing and the performance effect of the WRAM split on the console
remain open for a later hardware milestone.
