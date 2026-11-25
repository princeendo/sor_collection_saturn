# EXP-0012 — High and Low WRAM placement of 68000 state and RAM

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 4
- **Evidence** Confirmed, Saturn emulator. User-reported functional pass on Saturn hardware. Hardware timing unknown.
- **Host** Apple Silicon, macOS 26.7.3 (25G342)
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md), `sh2eb-elf-gcc` 11.2.0 at `-O2`

## Question and workload

Following [EXP-0011](../EXP-0011/README.md), test whether moving the 68000
CPU structure or its 64 KiB writable RAM buffer to High WRAM reduces
SH-2 timer ticks. Predict lower counts when either component is in High
WRAM. Use a single [synthetic diagnostic](../../../saturn/diagnostic/wram.c)
to compare placements while holding the code, data, timer divisor and
display state fixed. No cartridge image is read or embedded.

Each measurement zeroes the CPU structure and fills the buffer with the
big-endian word indices `0..32767`. The timed loop uses the shared AOT word
read, add-with-flags and word write helpers to increment each word in
sequence. It sums 16 elapsed intervals of 2,048 words each, using
16-bit subtraction on the master SH-2 free-running counter at divide by
128. Seeding and validation are outside the timed intervals. Validation
checks all 32,768 words and the final A0, D0 and status register.

The linker lists the High WRAM storage at `0x0600c000`. The Low WRAM
storage starts at `0x00200000`, with the same structure layout and 4 KiB
alignment. `HH`, `HL`, `LH` and `LL` name the CPU and buffer placement in
that order. Each placement runs once in each of the four positions.
The order per row is `HH LL HL LH`, `LH HL LL HH`, `HL LH HH LL` and
`LL HH LH HL`. The display is disabled during the measurements and enabled
to report the results. No pad input is used.

## Reproduction

Build in two independent directories using `./saturn/diagnostic/build.sh wram`.
Both produced identical cooked CUE and ISO images. Use the first printed
directory as `out`. The conversion below produced the raw pair used for
both boots. `bchunk` reconstructed the original ISO byte for byte.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `saturn-wram.cue` (cooked) | 74 | `ec496ff4b9d17b058bc5f92249c969d2c6e7c44c744437855003f705d5dc79e0` |
| `saturn-wram.iso` | 522,240 | `a6bd54c1e0d11596ebbc299ce90b582d64a3bd572ce951bdf68cdc06a8195717` |
| `satiator/saturn-wram.cue` (raw) | 74 | `685f8e87ec9b1ea022e497221f4701d63e551e809ed79188ac1eb51b9f3df3dd` |
| `satiator/saturn-wram.bin` | 599,760 | `8f6596a654b0f87a68ea229da510fbe13505f26ce0f4e2a7e23bf71b7325bed2` |

Use preconfigured [quiet-profile](../../../docs/mednafen.md#unattended-runs)
settings. The arm64 Mednafen 1.32.1 binary and North American BIOS matched
the [EXP-0003 identities](../EXP-0003/README.md). Both boots reported
region `0x4`. From the repository root, with `out` set to the absolute
build path, run the following commands. FFmpeg 9.0.1 extracted the final
diagnostic screens for visual comparison.

```sh
./invenv.sh python -m tools.disc.iso_to_bin "$out/saturn-wram.iso" "$out/satiator"
(cd "$out/satiator" && shasum -a 256 -c SHA256SUMS)
bchunk "$out/satiator/saturn-wram.bin" "$out/satiator/saturn-wram.cue" "$out/satiator/roundtrip"
cmp "$out/saturn-wram.iso" "$out/satiator/roundtrip01.iso"

cue="$out/satiator/saturn-wram.cue"
quiet_home="$PWD/local/mednafen/saturn-quiet"
evidence="$PWD/research/experiments/EXP-0012/raw"
mkdir -p "$evidence"
for repeat in 1 2; do
    run=$(mktemp -d "$evidence/matrix-$repeat.XXXXXX")
    cp "$quiet_home/mednafen.cfg" "$run/"
    ln -s "$quiet_home/firmware" "$run/firmware"
    MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
      -force_module ss -sound 1 -sound.volume 0 \
      -ss.region_autodetect 0 -ss.region_default na \
      -qtrecord "$run/capture.mov" "$cue" > "$run/mednafen.log" 2>&1 &
    emulator_pid=$!
    sleep 18
    kill -INT "$emulator_pid"
    wait "$emulator_pid"
    ffmpeg -nostdin -loglevel error -sseof -1 -i "$run/capture.mov" -frames:v 1 \
      -vf 'scale=320:240:flags=neighbor,scale=1280:960:flags=neighbor,setsar=1' "$run/result.png"
done
```

## Emulator results

Both independent cold boots displayed identical results. Values are
timer ticks per 32,768 word updates.

| Round | HH | HL | LH | LL | Validation |
| --- | ---: | ---: | ---: | ---: | --- |
| 1 | 29,743 | 31,522 | 29,781 | 31,507 | PASS |
| 2 | 29,745 | 31,524 | 29,781 | 31,512 | PASS |
| 3 | 29,743 | 31,523 | 29,789 | 31,509 | PASS |
| 4 | 29,744 | 31,524 | 29,786 | 31,507 | PASS |
| Median | 29,743.5 | 31,523.5 | 29,783.5 | 31,508 | |

Moving the buffer to High WRAM reduced median ticks by **5.6%** with the
CPU in High WRAM and **5.5%** with the CPU in Low WRAM. With the buffer
held in place, changing CPU placement moved the median by less than
0.2%, and the direction depended on buffer placement. In this workload,
the buffer accounts for most of the measured placement difference.

The measurement covers sequential word updates through AOT helpers.
Whole-frame throughput, decompression, video synchronization, and
physical Saturn timing still need their own measurements. With the
[EXP-0011 static layout](../EXP-0011/README.md) as the baseline, a 64 KiB
buffer would leave about 20 KiB before the High WRAM ceiling, before
alignment and other runtime allocations. This is a modelled budget.

**Host regression.** `./invenv.sh pytest -q` passed all 71 tests. Clean
rebuilds of both existing diagnostics reproduced the image hashes in
[EXP-0003](../EXP-0003/README.md) and [EXP-0006](../EXP-0006/README.md).

## Saturn hardware report

On 2026-11-25 Colin reported booting the handed-off `saturn-wram`
diagnostic from source commit `bd74b7a` and seeing `PASS` on all four rows.
Each row aggregates the data checks for all four placements, so the
report covers all 16 measurements' validation checks. The handed-off
package is the raw BIN/CUE listed above. The console copy's hashes,
loader and console details, and numeric FRT counts were unrecorded.
