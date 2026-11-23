# EXP-0003 — Boot the Saturn diagnostic and verify pad input

- **Date** 2026-11-23
- **Task** EMU-002
- **Evidence** Confirmed, Saturn emulator
- **Host** Apple Silicon, macOS 26.7.3 (25G342)

## Setup

The emulator was stock Mednafen 1.32.1 from the Homebrew `1.32.1_1`
package. The executable SHA-256 was
`bd425e50439cfd332ab30d06a440957828806668e3306f287c13c52926f2d73e`.
The USA/Europe BIOS was `mpr-17933.bin`, SHA-256
`96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f`.
The fresh run homes used copies of the [project profile](../../../docs/mednafen.md)
and had empty save and state directories before each cold boot. Port 1
was a standard emulated Saturn pad with Return mapped to Start. Both
multitaps were disabled. The diagnostic was built with Yaul 1.0.0 and
the tool versions in [EXP-0002](../EXP-0002/README.md).

The macOS UI driver attached to a local application bundle containing a
byte-identical copy of the stock executable. This provided a window
identifier for sending keys. To reproduce the accepted boot manually, set
`cue` to the matching CUE and use the stock executable directly:

```sh
MEDNAFEN_HOME="$PWD/local/mednafen/saturn" \
  /opt/homebrew/bin/mednafen -force_module ss \
  -ss.region_autodetect 0 -ss.region_default na "$cue"
```

## Area field comparison

The ISO from SDK-001 declared `U`. Mednafen autodetected North America
(`0x4`), displayed the BIOS animation and then showed “Game disc unsuitable
for this system.” The application screen never appeared.

The retry tested whether the four area symbols in the order supplied by
Yaul's IP template would boot with the same effective emulator region.
It used the same Makefile, source, compiler and image options, with
`make build NOCOLOR=1 IP_AREAS=JTUE` as the container's build command.
The emulator launch explicitly selected `na` as shown above. Its log
reported `0x4` again. The CUE and program binary matched the first build.
`cmp -l` found exactly four differing ISO bytes at offsets `0x40–0x43`.
The `JTUE` disc advanced from the BIOS to the diagnostic. This comparison
establishes the effect of the area-field change on the tested North
American setup.

## Visible input response

The display showed `SATURN DIAGNOSTIC SDK-001` and
`PORT 1 START PRESSES: 0` before input. Held Return for 700 ms and
released it. The count advanced to 1. Pressed and released Return again
for 120 ms. The count advanced to 2. Both presses used the keyboard
mapping to the emulated pad.

Mednafen F9 snapshots were saved as `saturn-diagnostic-0000.png` through
`saturn-diagnostic-0002.png` in `raw/mednafen-area-variant/snaps/`.
They respectively show counts 0, 1 and 2. The original BIOS rejection
is in `raw/mednafen-home/snaps/saturn-diagnostic-0000.png`.
The two runs' logs are `raw/mednafen-window.log` and
`raw/mednafen-area-variant.log`.

## Verified disc for HW-001

The normal [build command](../../../docs/saturn-build.md) now sets
`IP_AREAS := JTUE`. Its CUE and ISO matched the accepted retry byte for
byte. Use these hashes for the physical console run.

| Output | Bytes | SHA-256 |
| --- | ---: | --- |
| `saturn-diagnostic.cue` | 80 | `216dfb28b93ea1b029e617c3d6b89e8f6e6a7e90280d88f9c6fcc5892e282633` |
| `saturn-diagnostic.iso` | 462,848 | `a13561d47916abca793413cc1d11053cd77bfccaf21d8c02341d2c30cc6d3a9e` |

The physical console and other emulated regions remain untested.
