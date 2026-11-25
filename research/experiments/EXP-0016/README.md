# EXP-0016 — Inline postincrement ADDQ.W in 68000 self-loops

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 8
- **Evidence** Confirmed, Host and Saturn emulator for the synthetic fixture
- **Host** Apple M4 Pro, macOS 26.7.3 (25G342), Apple Clang 21.0.0
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md), `sh2eb-elf-gcc` 11.2.0 at `-O2`
- **Baseline** `15c8c41`, measured images in [EXP-0014](../EXP-0014/README.md) and [EXP-0015](../EXP-0015/README.md)

## Question and implementation

The synthetic frame fixture spends most of its 68000 instructions
incrementing words in a loop with `ADDQ.W #1,(A0)+` and `DBRA`.
Test whether combining the WRAM read, add and write cuts SH-2 ticks
while preserving the guest result.

The first build emitted one shared out-of-line helper for postincrement
`ADDQ.W`. It improved Emir timing and increased Mednafen CPU-step time.
The second build emits the combined operation inline only inside AOT
blocks that branch back to their own entry. Other blocks keep the
shared read, add and write sequence. Both versions use the existing
arithmetic and endian access logic. Buffer wraps, ROM-overlapping reads
and addresses that require the bus use the original access sequence.

## Reproduction

Use the original synthetic ROM and the same `--profile-wram` build
and input sequence as EXP-0014. The ROM SHA-256 is
`109228059c3f8f02be07b78c1912062ebb5a0f0a4a47323aa61474a505fc7f2b`.
All variants generated six AOT blocks and one self-loop for the
same 26 guest instructions.

```sh
fixture_dir=$(mktemp -d "$PWD/build/addq-fixture.XXXXXX")
./invenv.sh python research/experiments/EXP-0014/make_rom.py "$fixture_dir/frame.gen"
shasum -a 256 "$fixture_dir/frame.gen"
./saturn/port/build.sh --profile-wram "$fixture_dir/frame.gen"
```

| Candidate | ISO SHA-256 | Raw BIN SHA-256 |
| --- | --- | --- |
| Shared helper | `f45c9770f24577381a83610fcb38905835486df43d83088bb3907b68a0e80389` | `0dcc4423b8e48e2d5eb1a822162ac1b96a473167bc270386601114ef8be68238` |
| Inline in self-loops | `600a7a531086e14ff9cb4d9fb1cf6fb5a5fa9bcca6319087240c1a18591c886a` | `027fe4091ec15b0d2a2402dbd2418a9caad3707155588b66360d360da468a5a3` |

The raw CUE SHA-256 is
`4e63a70b5929995e4b40015454cb4dae4066385392a5af894047f4d82eecebe3`
for both candidates. The shared-helper patch against the baseline is
in the ignored experiment output at `raw/out-of-line.patch`.

For Mednafen, substitute the emitted build path for `out` and use the
[EXP-0014](../EXP-0014/README.md) two-cold-boot launch, with a 29-second
capture. The current BIOS and stock Mednafen 1.32.1 binary matched
[EXP-0003](../EXP-0003/README.md). Both runs used neutral pads, North
America, an isolated profile and `-sound 1 -sound.volume 0`. FFmpeg
9.0.1 extracted each report frame using nearest-neighbor scaling.
The recorded 10,560-pixel line repeats each report pixel 32 times.
Scaling horizontally to 330 before enlarging preserves the text
glyphs. This exposed a four-tick transcription error in one EXP-0014
baseline row, now corrected.

For Emir, use the pinned arm64 0.4.0 core, staged BIOS and exact
`step_emir` sequence in [EXP-0015](../EXP-0015/README.md), with the
new CUE. The shared-helper variant had one Emir cold run. The inline
variant ran twice.

## Results

Average CPU-step FRT ticks per guest frame, across 32 sampled frames
for each placement, and the refresh count across those 32 frames.

| Emulator | Variant | High WRAM ticks | Low WRAM ticks | Refreshes, either placement |
| --- | --- | ---: | ---: | ---: |
| Mednafen | Baseline | 9,830.33 | 10,103.33 | 128 |
| Mednafen | Shared helper | 10,007.98 | 10,312.53 | 128 |
| Mednafen | Inline in self-loops | 8,695.67 | 8,981.63 | 96 |
| Emir | Baseline | 9,350.83 | 9,350.83 | 96 |
| Emir | Shared helper | 8,915.41 | 8,915.31 | 96 |
| Emir | Inline in self-loops | 8,192.95 | 8,192.83 | 96 |

Inlining in self-loops reduced CPU-step ticks by 11.5% in High WRAM
and 11.1% in Low WRAM in Mednafen, and 12.4% for both placements in
Emir. Mednafen completed each guest frame in three refreshes, down
from four. Emir completed each in three refreshes in all variants.
The inline build produced identical report PNGs over two Mednafen
cold boots (SHA-256
`3eccc154a4e6de37aba07e43ba0cfe0c2333b758fd9fc4462c0d760b7874f219`).
The two Emir cold boots produced identical report PPMs (SHA-256
`1f119b318404cd324a7520527782469652123cc80763636d4d65ee96310dc687`).

Each report showed 4,603,253 guest cycles, 405,633 instructions,
6,304 DMA bytes and WRAM/VRAM digest `29D16975`. The linked synthetic
image's `.text` grew by 192 bytes compared with the baseline. Its
loaded segment ranges and disc size matched. The footprint on larger
translated workloads and gameplay timing remain open.

## Host checks

The interpreter and both AOT variants reproduced the same frame 36 PPM,
SHA-256 `15428e41dc15a5f0c2adbd364f3fd7d1c2f4e602dbde9afd9b956be22aa556d8`.
Use the host compile and run commands in EXP-0014 with the new
`aot_gen.c`. The direct test compares every immediate from 1 to 8
with interpreter results for six operands and five memory routes.
The generated-code test exercises both the loop and ordinary blocks
and compares guest state across large and small cycle budgets.
All 71 host tests passed. The [EXP-0013](../EXP-0013/README.md) normal
synthetic DMA disc rebuilt byte for byte.
