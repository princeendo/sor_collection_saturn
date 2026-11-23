# EXP-0001 — Stock emulator identities and isolated startup

- **Date** 2026-11-23
- **Task** EMU-001
- **Evidence** Confirmed, Host
- **Host** Apple Silicon, macOS 26.7.3 (25G342)

## Tested builds

| Component | Identity | SHA-256 |
| --- | --- | --- |
| Saturn emulator | Mednafen 1.32.1, Homebrew `1.32.1_1` bottle, arm64 | `bd425e50439cfd332ab30d06a440957828806668e3306f287c13c52926f2d73e` |
| Saturn input/video library | Homebrew `sdl2-compat` 2.32.74, arm64 | `ea201d43be1bc0796e66424ec7dccb071f7bf2708d365323958ec31962c2b8df` |
| Genesis frontend | RetroArch 1.22.2 (Git `69a4f0ea`), macOS universal binary, arm64 at runtime | `ed90b54434a2899de0ddbfed59f335255fb462c8691bd970a1a761ebb5656d65` |
| Genesis core | Genesis Plus GX `2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0`, arm64 | `92319d16ebbb96ddfade91e7e0e088d2f8199c8f5b2ff591d6316ead0c9b6772` |

Mednafen reported Apple Clang 17.0.0 (`clang-1700.6.3.2`), zlib 1.2.12,
libiconv 11.1 and FLAC 1.5.0. It was linked against SDL 2.32.10 at build
time and loaded SDL 2.32.74 at runtime. Recheck the runtime after Homebrew
changes. RetroArch reported Clang 16.0.0 (`clang-1600.0.26.3`). The core
was built using the [pinned build command](../../../docs/genesis.md#build-the-core-on-apple-silicon)
with Apple Clang 21.0.0 (`clang-2100.3.34.2`), macOS SDK 27.0 and GNU
Make 3.81.

## Saturn profile initialization

**Hypothesis.** The pinned Saturn emulator recognizes a fresh project
home and initializes the config and data paths there.

From the repository root, with no disc and no firmware in the probe home:

```sh
evidence="$PWD/research/experiments/EXP-0001/raw"
mkdir -p "$evidence/mednafen-home/firmware"
MEDNAFEN_HOME="$evidence/mednafen-home" /opt/homebrew/bin/mednafen --help \
  > "$evidence/mednafen-help.log" 2>&1
```

**Observation.** Help exited 255 after reporting the expected base
directory and the `ss` module. The freshly generated config matched the
probe from SESSION-0001 with SHA-256
`48a7cf6b03224ab6fc485965ec13a0a9d657f678b3f187d3791469686ab228fc`.
The config used relative firmware, save, state and screenshot directories
(`firmware`, `sav`, `mcs`, `snaps`), two gamepad ports, both multitaps
off, region autodetection on with Japan as fallback, and BIOS sanity
checking on.

For the working profile in `local/mednafen/saturn/`, copied the existing
local firmware files from the user's RetroArch system directory. `cmp`
confirmed both copies matched their originals. `shasum -a 256` matched
the [Mednafen firmware table](https://mednafen.github.io/documentation/ss.html)
for both files.

| Project-local firmware file | SHA-256 |
| --- | --- |
| `mpr-17933.bin` | `96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f` |
| `sega_101.bin` | `dcfef4b99605f872b6c3b6d05c045385cdea3d1b702906a0ed930df7bcb7deac` |

## Genesis record and playback smoke test

**Hypothesis.** With isolated settings, the pinned frontend and core
can load a synthetic cartridge, record neutral input, and play that
recording to its end marker.

Initialize the [Genesis profile](../../../docs/genesis.md#initialize-the-isolated-profile)
first. Generate a 64 KiB cartridge containing a header, reset vectors and
a 68000 branch to itself. No retail cartridge or boot ROM is needed.

```sh
evidence="$PWD/research/experiments/EXP-0001/raw"
mkdir -p "$evidence"
./invenv.sh python - "$evidence/genesis-probe.gen" <<'PY'
import struct
import sys
from pathlib import Path

rom = bytearray(65536)
struct.pack_into(">II", rom, 0, 0x00FFFF00, 0x00000200)
rom[0x100:0x110] = b"SEGA GENESIS    "
rom[0x120:0x150] = b"SYNTHETIC EMULATOR PROBE".ljust(48)
rom[0x150:0x180] = rom[0x120:0x150]
rom[0x190:0x1A0] = b"J".ljust(16)
struct.pack_into(">IIII", rom, 0x1A0, 0, len(rom) - 1, 0xFF0000, 0xFFFFFF)
rom[0x1F0:0x200] = b"JUE".ljust(16)
rom[0x200:0x202] = bytes.fromhex("60fe")
struct.pack_into(">H", rom, 0x18E, 0x60FE)
Path(sys.argv[1]).write_bytes(rom)
PY
```

The probe's SHA-256 was
`39d4266b4a3a3c1f351bd8f9bce6b9e79b19221ce06fb6d88152acf69b9e56f1`.
Launch each process with the same profile and cartridge, leaving the pads
neutral. The frame counts below are frontend limits for this smoke test.

```sh
profile="$PWD/local/retroarch/genesis"
evidence="$PWD/research/experiments/EXP-0001/raw"
frontend=/Applications/RetroArch.app/Contents/MacOS/RetroArch
core="$profile/core-src/genesis_plus_gx_libretro.dylib"
env HOME="$profile/home" XDG_CONFIG_HOME="$profile/home" "$frontend" --verbose \
  --config "$profile/retroarch.cfg" -L "$core" --max-frames=120 \
  -R "$evidence/genesis-neutral.bsv" "$evidence/genesis-probe.gen" \
  > "$evidence/genesis-neutral-record.log" 2>&1

env HOME="$profile/home" XDG_CONFIG_HOME="$profile/home" "$frontend" --verbose \
  --config "$profile/retroarch.cfg" -L "$core" --max-frames=240 \
  -P "$evidence/genesis-neutral.bsv" "$evidence/genesis-probe.gen" \
  > "$evidence/genesis-bounded-playback.log" 2>&1
```

**Observation.** Recording and capped playback both exited 0. The
recording log identified cartridge CRC32 `06122373` and reported 59.92
FPS and a 44,100 Hz core sample rate. The logs placed firmware, save
data, core options and playlists under the Genesis profile. The
observed BSV SHA-256 was
`3f73ad9e07d8499093946071f25ec5011e48dd5d288dce39f3be2da593225d9f`.
Playback logged `Input replay movie playback ended.` before the capped
process exited. In an uncapped run with `--eof-exit`, the same marker
appeared but the process stayed open and was terminated manually.

A repeat using the same documented settings in a fresh profile also
recorded and played to the end marker. Its BSV SHA-256 was
`b6f7cd1b77a3ff6b8cdbd877ead0902000af8303c9e99ee6e8123f237b931379`.
The [BSV header frame-count field](https://github.com/libretro/RetroArch/blob/v1.22.2/input/bsv/bsvmovie.h)
was 119 in the first file and 219 in the repeat, with a requested recording
cap of 120 each time. Both logs showed two starts to the same recording
path. The cause of the count difference is open.

## Remaining verification

This record establishes tool identity, profile initialization and replay
file handling. Saturn disc boot and visible pad input are open in
`EMU-002`. The retail cold-start route, non-neutral inputs and independent
checkpoint repeatability are open in `REF-002`.
