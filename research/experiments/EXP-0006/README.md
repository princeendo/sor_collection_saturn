# EXP-0006 — Saturn subsystem diagnostic in Mednafen

- **Date** 2026-11-23
- **Task** SYS-001
- **Evidence** Confirmed, Saturn emulator. Static layout verified on host.
- **Host** Apple Silicon, macOS 26.7.3 (25G342)

## Setup

Build with `./saturn/diagnostic/build.sh subsystems` using the
[pinned Yaul toolchain](../EXP-0002/README.md). Two clean builds produced
identical CUE and ISO files. Rebuilding the default target also matched
the [HW-001 boot candidate](../EXP-0003/README.md) byte for byte.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `saturn-subsystems.cue` | 80 | `3c55dc9359fd976b028662d1c4bd7059a73fa83fda1b65db47c6077f85e031b6` |
| `saturn-subsystems.iso` | 466,944 | `118a1db456922dd6f8fd6833c45d5b35fad5eafe384801b1900db2d2adbb7ac6` |

Used the stock Mednafen 1.32.1 arm64 executable and North American BIOS
identified in [EXP-0003](../EXP-0003/README.md). Each BIOS boot started
in a fresh process with clean saves. The diagnostic selected 320 × 224
non-interlaced output. Mednafen reported region `0x4`. Both ports
emulated standard Saturn pads with multitaps disabled.

Set `cue` to the absolute CUE path. From its build directory, verify the
image with `shasum -a 256 -c SHA256SUMS`. Initialize the
[quiet profile](../../../docs/mednafen.md#unattended-runs) and launch
from the repository root.

```sh
quiet_home="$PWD/local/mednafen/saturn-quiet"
evidence="$PWD/research/experiments/EXP-0006/raw"
mkdir -p "$evidence"
run=$(mktemp -d "$evidence/quiet-home.XXXXXX")
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
  -force_module ss -sound 1 -sound.volume 0 \
  -ss.region_autodetect 0 -ss.region_default na \
  -ss.input.port2.gamepad.left 'keyboard 0x0 13' \
  -ss.input.port2.gamepad.right 'keyboard 0x0 15' \
  -ss.input.port2.gamepad.start 'keyboard 0x0 12' \
  -soundrecord "$run/audio.wav" "$cue" > "$run/mednafen.log" 2>&1
```

The UI driver targeted the local application bundle from EXP-0003, which
contains a byte-identical copy of the stock executable. The muted run
had a 65-second cap. F9 saved screenshots under the run home's `snaps/`.

## Graphics, pads and audio

| Control | Expected | Observed in Mednafen |
| --- | --- | --- |
| Cold boot with both pads neutral | Two VDP1 sprites overlap on a stationary NBG0 map | SYS-001 title appeared. Cyan covered orange where they overlapped. Initial sprite X values were 136 and 152. |
| Hold D about 350 ms | Port 1 Right moves orange | Orange moved to X 178. Cyan stayed at X 152. |
| Hold J about 350 ms | Port 2 Left moves cyan | Cyan moved to X 110 on the first pass and 108 on the muted repeat. Orange stayed at X 178. |
| Tap Return twice with a pause | Port 1 Start scrolls and then freezes the tile plane | The tiles moved behind fixed sprites. On the first pass the offset stayed at X 267 from VBlank 2074 to 2709. |
| Tap I twice with a pause | Port 2 Start toggles the SCSP tone | The HUD showed tone on and off. The muted WAV contained the tone during the enabled interval. |

The SCSP loops 100 signed 16-bit samples at unity pitch in slot 0. The
44,100 Hz nominal sample rate predicts a 441 Hz fundamental. Split the
left channel of the 48,000 Hz muted WAV into one-second windows. Estimate
frequency from the number of complete positive-going zero-crossing
intervals divided by their total elapsed time, interpolating crossing
positions between samples. Full tone windows at seconds 26–38 had median
**441.000 Hz** and RMS **1,949.35** in 16-bit sample units. Tone-off
windows at seconds 24 and 40 had RMS **4.40** and **4.39**. Seconds are
measured from the beginning of the WAV, including BIOS boot.

## Timing by target

**Saturn emulator.** The first VBlank-out callback seeds the master SH-2
free-running counter. The next 120 callbacks measure adjacent intervals
with modulo-16-bit subtraction and a clock divisor of 128. Three cold
boots agreed on **3,509** minimum, **3,510** maximum, and **421,129**
total ticks. The mean was **3,509.408** ticks. FFprobe 9.0.1 reported
11,701 frames in 195.583 seconds for the earlier QuickTime capture,
approximately **59.826 fps** or **16.715 ms** per recorded frame.

**Saturn hardware.** VBlank intervals and video cadence are pending a
physical run of this image.

## Memory by target

This static guest layout applies to the same image on either target.
The pinned SDK's `sh2eb-elf-size -A` and `sh2eb-elf-readelf -l`
provided the WRAM sizes and addresses. Graphics and PCM allocations
come from the [diagnostic source](../../../saturn/diagnostic/subsystems.c).

| Memory | Bytes | Scope |
| --- | ---: | --- |
| High WRAM | 83,484 | Linked text, read-only data, data, BSS and uncached sections. They span 84,064 bytes with alignment gaps. |
| VDP1 VRAM | 4,256 | Five 32-byte command slots and two 2,048-byte RGB1555 textures. |
| VDP2 VRAM | 8,256 | Two 32-byte 4 bpp patterns and an 8,192-byte pattern-name page for NBG0. |
| VDP2 CRAM | 4 | Two initialized colors for NBG0. |
| SCSP RAM | 200 | One 100-sample waveform. |

Graphics figures cover the test sprites and tile plane. SDK text
resources and VDP1 framebuffers are outside those counts. Runtime stack
and heap high-water marks remain unmeasured on both targets. The
[hardware record](../../../docs/hardware_acceptance.md) describes the
pending console check. Captures, logs and linker output stay under
ignored `raw/` and `build/` paths.
