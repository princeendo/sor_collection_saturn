# EXP-0013 — Separate the runtime WRAM buffer from CPU and VDP state

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 5
- **Baseline** `9ab46dd`
- **Evidence** Confirmed, Host and Saturn emulator for the synthetic fixture
- **Host** Apple Silicon, macOS 26.7.3 (25G342), Apple Clang 21.0.0, Python 3.13.13
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md), `sh2eb-elf-gcc` 11.2.0 at `-O2`

## Question and prediction

[EXP-0012](../EXP-0012/README.md) found a larger timing effect from placing
the 64 KiB RAM buffer in High WRAM than from moving CPU state. Test whether
the runtime produces identical output with that buffer moved to High WRAM
while the CPU and VDP state stay in Low WRAM at `0x00200000`.

The caller supplies one buffer to `md_system_init`. The CPU fast path,
fallback bus and VDP DMA share that buffer. Initialization and reset clear
it. The synthetic cartridge writes a green palette word at `$FFFFFE` and
copies it into CRAM entry 0 using VDP DMA. Predict identical green output
on the host and in the Saturn emulator.

## Build and input

Create an ignored baseline checkout and an original synthetic cartridge.
The filler gives the cartridge a 512 KiB payload.

```sh
experiment=$(mktemp -d "$PWD/build/wram-runtime.XXXXXX")
git archive 9ab46dd | tar -x -C "$experiment"
./invenv.sh python - "$experiment/wram-dma.gen" <<'PY'
import struct
import sys
from pathlib import Path

rom = bytearray(0x80000)
struct.pack_into(">II", rom, 0, 0x00FFFFFC, 0x200)
code = [
    0x33FC, 0x00E0, 0x00FF, 0xFFFE,  # MOVE.W #$00e0,$fffffe.l
    0x33FC, 0x8154, 0x00C0, 0x0004,  # VDP reg 1: display and DMA
    0x33FC, 0x8F02, 0x00C0, 0x0004,  # Auto-increment: two bytes
    0x33FC, 0x9301, 0x00C0, 0x0004,  # DMA length: one word
    0x33FC, 0x9400, 0x00C0, 0x0004,
    0x33FC, 0x95FF, 0x00C0, 0x0004,  # DMA source word address: $7fffff
    0x33FC, 0x96FF, 0x00C0, 0x0004,
    0x33FC, 0x977F, 0x00C0, 0x0004,
    0x23FC, 0xC000, 0x0080, 0x00C0, 0x0004,  # Start DMA to CRAM[0]
    0x60FE,  # BRA.S to itself
]
struct.pack_into(f">{len(code)}H", rom, 0x200, *code)
Path(sys.argv[1]).write_bytes(rom)
PY
shasum -a 256 "$experiment/wram-dma.gen"
(cd "$experiment" && ./saturn/port/build.sh --allow-custom-rom wram-dma.gen)
./saturn/port/build.sh --allow-custom-rom "$experiment/wram-dma.gen"
```

The cartridge SHA-256 is
`10695d531440e06ead095da16d0ff5202d54c197c3044446137e00b90ed30cf5`.
Both builds compiled the same two AOT blocks covering 11 instructions.

| Image | Baseline SHA-256 | Split SHA-256 |
| --- | --- | --- |
| Cooked ISO | `aaab5ae525ba1adac960bff8386d9fc57fbb06eff1ac713a924dd089f4d3db` | `d514b76d5e03a2beb34da5542db339942e8668f95b6273f2876fc45dd368f40c` |
| Raw BIN | `6fb0ed35514445eb52920e609bb1d122f0c15b345114f58e2722c959378238a8` | `e3eb48d5c159f01cde84a23358da70d1a1daec9ab7c341d6c424a5473756038b` |

The cooked CUE SHA-256 is `ee2d8d25208e4f87c0f98893c5074393911468a7306881193c119f5d643756de`.
The raw CUE SHA-256 is `4a097f6ecad0436974cd558389416d87c17457a3e6967ed18efe5b3e303d6712`.
Check each generated `satiator/SHA256SUMS` before boot.

## Host verification

`./invenv.sh pytest -q` passed all 71 tests on the split version. The AOT
parity test exercises initialization with prefilled storage, mirrored
fallback bus access at the end of WRAM, DMA source access, and reset.

Run the following from each source root, substituting a distinct absolute
`run_dir` that does not exist yet.

```sh
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c \
  src/mdrt/md_vdp.c src/mdrt/md_render.c -o "$experiment/host-runner"
"$experiment/host-runner" ntsc-u "$experiment/wram-dma.gen" "$run_dir" 3:-
```

Both cold runs used neutral input for three frames. Both executed 38,359
instructions and 383,581 guest cycles, transferred 2 DMA bytes, and
reported zero CPU faults. The frame 3 PPMs matched byte for byte and
showed RGB `(0, 255, 0)` throughout the 256 × 224 viewport.

## Saturn emulator verification

Use the two printed build directories as absolute paths `baseline` and
`candidate`. Use the [EXP-0012](../EXP-0012/README.md) quiet settings and
the identical stock arm64 Mednafen 1.32.1 binary and North American BIOS.
Each fresh process used neutral pads and region `0x4`.

```sh
evidence="$PWD/research/experiments/EXP-0013/raw"
quiet_home="$PWD/local/mednafen/saturn-quiet"
mkdir -p "$evidence"
for variant in baseline baseline candidate candidate; do
    if [ "$variant" = baseline ]; then out="$baseline"; else out="$candidate"; fi
    run=$(mktemp -d "$evidence/$variant.XXXXXX")
    cp "$quiet_home/mednafen.cfg" "$run/"
    ln -s "$quiet_home/firmware" "$run/firmware"
    (cd "$out/satiator" && shasum -a 256 -c SHA256SUMS)
    MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
      -force_module ss -sound 1 -sound.volume 0 \
      -ss.region_autodetect 0 -ss.region_default na \
      -qtrecord "$run/capture.mov" "$out/satiator/saturn-sor1.cue" > "$run/mednafen.log" 2>&1 &
    emulator_pid=$!
    sleep 16
    kill -INT "$emulator_pid"
    wait "$emulator_pid"
    ffmpeg -nostdin -loglevel error -sseof -1 -i "$run/capture.mov" -frames:v 1 \
      -vf 'scale=320:240:flags=neighbor,setsar=1' "$run/result.png"
    ffmpeg -nostdin -loglevel error -i "$run/result.png" \
      -vf 'crop=1:1:160:120' -pix_fmt rgb24 -f rawvideo - | od -An -tu1
done
shasum -a 256 "$evidence"/*/result.png
```

Each layout booted twice and reached the same green frame. All four
extracted PNGs matched byte for byte, with SHA-256
`24859f3fd75f949f1cb97faaf8f20360702146fce8021fe54bb3b25a9ad7cade`.
The center pixel was RGB `(0, 248, 0)` in each Mednafen capture.
This establishes functional parity for the tested WRAM-to-palette path.
Retail-route behavior, full-frame speed and physical timing remain open.

## Static layout

The linker's symbol table places the split buffer at `0x06096c20` in
High WRAM. The `.bss` section grew by exactly 65,536 bytes. This
synthetic split image's linked sections end at `0x060b5090`. Larger
translated payloads will use more WRAM.
