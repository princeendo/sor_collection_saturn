# EXP-0014 — Full-frame timing with High and Low WRAM

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 6
- **Evidence** Confirmed, Saturn emulator for the synthetic workload. Host interpreter/AOT parity.
- **Host** Apple Silicon, macOS 26.7.3 (25G342), Apple Clang 21.0.0, Python 3.13.13
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md), `sh2eb-elf-gcc` 11.2.0 at `-O2`

## Question and prediction

[EXP-0012](../EXP-0012/README.md) found a reduction in word-update
cost with High WRAM. [EXP-0013](../EXP-0013/README.md) verified the
buffer split in the normal runtime path. Predict fewer SH-2 ticks in
the CPU step when the 64 KiB buffer is in High WRAM. Measure whether
the savings also reduce the number of Saturn refreshes per guest frame.

The [synthetic cartridge](make_rom.py) repeatedly increments the 32,768
words in WRAM, with a 16-word VDP DMA from WRAM to a VRAM tile after
each 1,024-word chunk. Both placements use the same disc, linked AOT
code and Saturn video bridge. CPU and VDP state remain at `0x00200000`.
The buffers are both 4 KiB aligned, at `0x06095000` (High, from the
linker symbol table) and `0x00220000` (Low).

Each measurement resets guest state and reinitializes Saturn video,
then runs four warm-up frames and 32 sampled frames with neutral pads.
The four measurements run High, Low, Low, High. The master SH-2 free-running
timer uses divide by 128. The VBlank-out callback extends its 16-bit
counter. The CPU step spans `md_system_step_frame` and the video phase
spans `saturn_video_sync`, including its VDP and VBlank waits. Counters
and the WRAM/VRAM digest are collected after frame 36. The report checks
guest cycle count, instruction count, DMA bytes, digest and fault state
across the four measurements.

## Build and launch

```sh
fixture_dir=$(mktemp -d "$PWD/build/wram-frame-fixture.XXXXXX")
./invenv.sh python research/experiments/EXP-0014/make_rom.py "$fixture_dir/frame.gen"
shasum -a 256 "$fixture_dir/frame.gen"
./saturn/port/build.sh --profile-wram "$fixture_dir/frame.gen"
```

| Input or output | SHA-256 |
| --- | --- |
| `frame.gen` | `109228059c3f8f02be07b78c1912062ebb5a0f0a4a47323aa61474a505fc7f2b` |
| Cooked ISO | `6d4b31dc2b727c053466888d5ba4b2b96aa3548c932de271a5685fd62b06f57f` |
| Cooked CUE | `82182f45b00681ed1350c4627bcab7a9c3c434f7b6f4d7fbba45ab205ee94e42` |
| Raw BIN | `14ca75d0f088ede021261f5523451c507885d92bd03b87a542c7fffa93283168` |
| Raw CUE | `4e63a70b5929995e4b40015454cb4dae4066385392a5af894047f4d82eecebe3` |

The AOT compiler generated six blocks covering 26 instructions,
including one self-loop. `bchunk` recovered the original ISO byte for
byte from the `MODE1/2352` pair. Use the printed build directory as the
absolute path `out`. Use the [EXP-0003](../EXP-0003/README.md) Mednafen
1.32.1 binary and North American BIOS. Each cold boot used region 0x4
and a new emulator home. The first exploratory 22-second launch ended
at 20.91 seconds of recorded video with a blank screen. The final build
marks the completed report with a blue backdrop, first visible in the
22-second sample. The longer capture below records the completed report.

```sh
quiet_home="$PWD/local/mednafen/saturn-quiet"
evidence="$PWD/research/experiments/EXP-0014/raw"
mkdir -p "$evidence"
run=$(mktemp -d "$evidence/quiet-home.XXXXXX")
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
(cd "$out/satiator" && shasum -a 256 -c SHA256SUMS)
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
  -force_module ss -sound 1 -sound.volume 0 -ss.region_autodetect 0 -ss.region_default na \
  -qtrecord "$run/capture.mov" "$out/satiator/saturn-wram-frame.cue" > "$run/mednafen.log" 2>&1 &
emulator_pid=$!
sleep 32
kill -INT "$emulator_pid"
wait "$emulator_pid"
ffmpeg -nostdin -loglevel error -sseof -1 -i "$run/capture.mov" -frames:v 1 \
  -vf 'scale=320:240:flags=neighbor,scale=1280:960:flags=neighbor,setsar=1' "$run/result.png"
```

## Results

Two cold boots of the final build produced byte-identical report PNGs,
SHA-256 `79864af38b37d926c4d31edbb0037269eac9790eff99a0a68290ddb1602e2543`.

| Placement | CPU step total | CPU step max | Video phase total | VBlanks |
| --- | ---: | ---: | ---: | ---: |
| High | 314,570 | 9,892 | 134,608 | 128 |
| Low | 323,302 | 10,156 | 125,874 | 128 |
| Low | 323,307 | 10,156 | 125,871 | 128 |
| High | 314,571 | 9,892 | 134,607 | 128 |

The timer columns are ticks, with totals over 32 sampled frames.
The High WRAM CPU step averaged **9,830 ticks** per frame versus
**10,103 ticks** in Low WRAM, a **2.70%** reduction. Both placements
consumed **128 refreshes for 32 frames** and averaged about 14,037 ticks
across both phases. The longer video phase with High WRAM is consistent
with reaching the same VBlank wait earlier. At the
[measured NTSC cadence](../EXP-0006/README.md) this is about 15 guest
frames per second for this workload.

All four measurements reported 4,603,253 guest cycles, 405,633
instructions, 6,304 DMA bytes, zero faults and WRAM/VRAM FNV-1a
`29D16975`. This test uses continuous synthetic memory traffic with
one dirty tile per chunk. Gameplay, audio and physical console timing
have separate workloads and verification.

## Host checks

Compile the host runner with the interpreter and AOT configurations.
Run each for 36 neutral frames in a distinct new output directory.
Both sets of counters matched the Saturn report and the host frame 36
PPMs were byte-identical.

```sh
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c \
  src/mdrt/md_render.c -o "$fixture_dir/interpreter"
clang -std=c11 -Wall -Wextra -Werror -O2 -DMDRT_ENABLE_AOT -Isrc/mdrt \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c \
  src/mdrt/md_render.c "$out/aot_gen.c" -o "$fixture_dir/aot"
"$fixture_dir/interpreter" ntsc-u "$fixture_dir/frame.gen" "$fixture_dir/interpreter-run" 36:-
"$fixture_dir/aot" ntsc-u "$fixture_dir/frame.gen" "$fixture_dir/aot-run" 36:-
cmp "$fixture_dir/interpreter-run/frame-000036.ppm" "$fixture_dir/aot-run/frame-000036.ppm"
```

`./invenv.sh pytest -q` passed all 71 tests. The normal build mode
reproduced the [EXP-0013](../EXP-0013/README.md) split images.
