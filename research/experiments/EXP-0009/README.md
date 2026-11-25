# EXP-0009 — Clean-room Mega Drive runtime host boot of Streets of Rage (World)

- **Date** 2026-11-25
- **Task** PORT-001 (Checkpoint 1: portable Mega Drive runtime host baseline)
- **Evidence** Confirmed, Host
- **Host** Apple Silicon, macOS 26.7.3 (25G342)

## Setup

Built the clean-room portable C11 Mega Drive runtime (`src/mdrt/`:
[m68k.c](../../../src/mdrt/m68k.c), [md_vdp.c](../../../src/mdrt/md_vdp.c),
[md_bus.c](../../../src/mdrt/md_bus.c), [md_render.c](../../../src/mdrt/md_render.c))
and host PPM driver [run_mdrt.c](../../../tools/mdrt/run_mdrt.c) with
Apple Clang (`-std=c11 -Wall -Wextra -Werror -O2`). Tested the verified
local copy of [Streets of Rage (World) (En,Ja)](../../../references/README.md),
`local/inputs/streets-of-rage-world.gen` (524,288 bytes, SHA-256
`dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`), which
remained byte-identical after all runs.

```sh
mkdir -p local/mdrt research/experiments/EXP-0009/raw
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_vdp.c \
  src/mdrt/md_bus.c src/mdrt/md_render.c -o local/mdrt/run_mdrt

rom="$PWD/local/inputs/streets-of-rage-world.gen"
out="$PWD/research/experiments/EXP-0009/raw"

./local/mdrt/run_mdrt ntsc-u "$rom" "$out/usa" \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
  12:S 420:- 60:R 60:- 90:R 60:-

./local/mdrt/run_mdrt ntsc-j "$rom" "$out/japan" \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
  12:S 420:- 60:R 60:- 90:R 60:-

./local/mdrt/run_mdrt ntsc-u "$rom" "$out/usa-control" \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
  12:S 420:- 60:R 60:- 90:- 60:-

./invenv.sh python -m tools.mdrt.diff_ppm \
  research/experiments/EXP-0007/raw/compat-check "$out/usa"
./invenv.sh python -m tools.mdrt.diff_ppm \
  research/experiments/EXP-0007/raw/japan-state "$out/japan"
```

## Runtime telemetry

| Run | Region | Frames | 68000 Insns | 68000 Cycles | DMA Bytes | ZRAM R / W | YM / PSG W | Faults |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `usa` | `ntsc-u` (`0xA0`) | 1,920 | 27,006,714 | 245,987,961 | 1,800,505 | 5,279 / 31,685 | 17,926 / 86 | 0 |
| `japan` | `ntsc-j` (`0x20`) | 1,920 | 27,007,358 | 245,987,825 | 1,800,505 | 5,277 / 31,685 | 17,922 / 86 | 0 |
| `usa-control` | `ntsc-u` (`0xA0`) | 1,920 | 27,011,324 | 245,988,042 | 1,781,497 | 5,279 / 31,685 | 17,926 / 86 | 0 |

Both regions executed 1,920 frames with **0 CPU faults** and reached Stage 1
without stalling on Z80 RAM or YM2612 polling.

## Reference comparison against Genesis Plus GX (`diff_ppm`)

Compared `usa` against [EXP-0004](../EXP-0004/README.md) (`EXP-0007/raw/compat-check`)
and `japan` against [EXP-0005](../EXP-0005/README.md) (`EXP-0007/raw/japan-state`):

- **First divergence**: `frame-000360.ppm` (`usa`: 41.41% exact match,
  `max_diff=146`, `mean_err=11.9919`; `japan`: 41.28% exact match,
  `max_diff=146`, `mean_err=12.5582`), caused by boot/intro frame-phase offset
  plus the 3-bit color DAC ramp difference below.
- **DAC quantization offset (`<= 17`)**: `md_render.c` maps 3-bit Genesis color
  channels `0..7` to full-range `{0, 36, 73, 109, 146, 182, 219, 255}`, whereas
  Genesis Plus GX (`step_core.c` RGB565 → RGB888) maps normal-mode colors to
  `0..14/15` (`{0, 32, 65, 98, 139, 172, 205, 238}`), creating a constant
  `<= 17` channel offset on non-black pixels.
- **13/17 checkpoints had 0 non-LUT pixel differences** (`max_diff <= 17`):
  - `frame-000372.ppm`: `71,680 / 71,680` (`100.00%` exact, `max_diff=0`)
  - `frame-000462.ppm` (Title): `max_diff=17` (`usa`: 29.92% exact; `japan`: 30.16% exact)
  - `frame-000474.ppm`, `000564`, `000576`, `000666`, `000678`, `001098`,
    `001158`, `001218`, `001230`, `001860`, `001920`: `max_diff` between `4`
    and `17` across both `usa` and `japan`.
- **Remaining 1–3 frame phase offsets (`1650`, `1710`, `1770`)**:
  - `frame-001650.ppm`: `max_diff=49`, `mean_err=5.9315` (`mdrt` frames `1647`
    and `1648` matched `EXP-0007` `1650` with `0` pixels exceeding `18` channel delta).
  - `frame-001710.ppm`: `max_diff=255`, `mean_err=6.9405` (`mdrt` frames `1708`
    and `1709` matched `EXP-0007` `1710` with `0` pixels exceeding `18`).
  - `frame-001770.ppm`: `max_diff=223`, `mean_err=9.6424` (`mdrt` frames `1768`
    and `1769` matched `EXP-0007` `1770` with `0` pixels exceeding `18`).

## Stage 1 input control and USA vs Japan parity

- **Right-input control (`usa` vs `usa-control`)**: Replacing `90:R` with
  `90:-` on frames `1771–1860` kept `frame-001770.ppm` `100.00%` identical
  (`0 / 71,680` differing pixels) and diverged at `frame-001860.ppm`
  (`1,949 / 71,680` differing pixels, `97.28%` match), confirming Axel moved
  only when Right was asserted.
- **USA vs Japan (`usa` vs `japan`)**: `16 / 17` checkpoints matched `100.00%`
  (`0 / 71,680` differing pixels). Only Title `frame-000462.ppm` differed
  (`10,615 / 71,680` differing pixels, `85.19%` match) between *Streets of
  Rage* and *Bare Knuckle* (at `frame-000360.ppm` the SEGA logo screen had
  already faded to the shared intro state under `mdrt`'s boot phase).

## Remaining PORT-001 work

- Port `src/mdrt/` onto Sega Saturn using Yaul (`VDP1` sprites, `VDP2`
  `NBG0`/`NBG1`/`NBG2` planes, `SMPC` two-pad input), measure Master SH-2 frame
  timing against the 16.7 ms NTSC budget (and add AOT 68000 translation if
  needed), and bridge YM2612/PSG/Z80 audio to the SCSP.
