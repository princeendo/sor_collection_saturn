# EXP-0007 — World cartridge hardware profile and Saturn budget model

- **Date** 2026-11-23
- **Task** ARCH-001
- **Evidence** Confirmed (Host, Source emulator); Modelled (Saturn VDP2/memory budgets)
- **Host** Apple Silicon, macOS 26.7.3 (25G342)

## Setup

Used the verified local copy of
[Streets of Rage (World) (En,Ja)](../../../references/README.md),
`local/inputs/streets-of-rage-world.gen` (524,288 bytes, header product
`MK 00001019-00`, SHA-256
`dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`), and the
pinned Genesis Plus GX v1.7.4 core at
`2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0` (SHA-256
`92319d16ebbb96ddfade91e7e0e088d2f8199c8f5b2ff591d6316ead0c9b6772`).

Rebuilt `local/genesis/step_core` from [step_core.c](../../../tools/genesis/step_core.c)
with optional `--dump-state` support using the command in
[the Genesis guide](../../../docs/genesis.md#run-frame-exact-cartridge-tests).
Each run started in a fresh process with a new run directory. After all runs,
rechecked the cartridge SHA-256 and confirmed it remained unchanged.

```sh
core_dir="$PWD/local/retroarch/genesis/core-src"
rom="$PWD/local/inputs/streets-of-rage-world.gen"
exp4="$PWD/research/experiments/EXP-0004"
exp5="$PWD/research/experiments/EXP-0005"
exp7="$PWD/research/experiments/EXP-0007"
mkdir -p "$exp7/raw"

# 1. Static cartridge inspection (Host)
./invenv.sh python -m tools.genesis.inspect_rom "$rom"

# 2. Backward compatibility check without --dump-state (Source emulator)
DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core ntsc-u "$rom" \
  "$exp7/raw/compat-check" \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
  12:S 420:- 60:R 60:- 90:R 60:-
(cd "$exp7/raw/compat-check" && shasum -a 256 -c "$exp4/usa-checkpoints.sha256")

# 3. Repeated USA and Japan state dumps along the EXP-0004/0005 routes
for run in usa-state-a usa-state-b; do
  DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core --dump-state ntsc-u "$rom" \
    "$exp7/raw/$run" \
    360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
    12:S 420:- 60:R 60:- 90:R 60:-
  (cd "$exp7/raw/$run" && shasum -a 256 -c "$exp4/usa-checkpoints.sha256")
done

DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core --dump-state ntsc-j "$rom" \
  "$exp7/raw/japan-state" \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
  12:S 420:- 60:R 60:- 90:R 60:-
(cd "$exp7/raw/japan-state" && shasum -a 256 -c "$exp5/japan-checkpoints.sha256")

# 4. Extended Stage 1 combat and scroll probes (Source emulator)
DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core --dump-state ntsc-u "$rom" \
  "$exp7/raw/usa-stage1-action" \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
  12:S 420:- 60:R 60:- 90:R 60:- \
  60:R 12:B 20:- 12:C 30:R 12:B 30:R 12:B 60:R 60:-

DYLD_LIBRARY_PATH="$core_dir" ./local/genesis/step_core --dump-state ntsc-u "$rom" \
  "$exp7/raw/usa-stage1-walk" \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
  12:S 420:- 60:R 60:- 90:R 60:- 240:R 240:R 240:R

# 5. Analyze captured states and run Saturn VDP2/memory budget model
./invenv.sh python -m tools.genesis.analyze_state "$exp7/raw/usa-state-a"/frame-*.state
./invenv.sh python -m tools.saturn.vdp2_budget
```

## Static ROM profile (`Confirmed, Host`)

[tools/genesis/inspect_rom.py](../../../tools/genesis/inspect_rom.py) inspected
the cartridge read-only:

- **Header**: Console `SEGA MEGA DRIVE`, copyright `(C)SEGA 1991.MAY`, domestic
  title `BARE KNUCKLE`, overseas title `STREETS OF RAGE`, serial
  `MK 00001019-00`, checksum `0x9409` declared = `0x9409` computed (`valid`),
  I/O `J`, ROM range `0x00000000–0x0007FFFF`, RAM range `0x00FF0000–0x00FFFFFF`,
  SRAM `absent`, region `JUE`.
- **Exception vectors**: Initial SSP `0x00FFFF00` (`wram`), Initial PC
  `0x00000208` (`rom`), Level 2 Ext IRQ / Level 4 HBlank IRQ / Trap 0–15 all
  `0x00000200` (`rom`; word at `0x0200` is not `0x4E73`), Level 6 VBlank IRQ
  `0x00019D16` (`rom`). No vectors point into 68000 WRAM.
- **2-byte aligned `>I` MMIO address references**:
  - VDP: `vdp_control` (`0x00C00004`): 118, `vdp_data` (`0x00C00000`): 38,
    `hv_counter` (`0x00C00008`): 0
  - Audio / Z80: `z80_busreq` (`0x00A11100`): 63, `psg` (`0x00C00011`): 11,
    `z80_ram` (`0x00A00000`): 6, `z80_reset` (`0x00A11200`): 4,
    `ym2612` (`0x00A04000`): 3
  - I/O & TMSS: `io_version` (`0x00A10001`): 7, `pad1_data` (`0x00A10003`): 2,
    `pad1_ctrl` (`0x00A10009`): 1, `pad2_data` (`0x00A10005`): 1,
    `pad2_ctrl` (`0x00A1000B`): 1, `tmss` (`0x00A14000`): 1
- **16 KiB block Shannon entropy (32 blocks)**: 4 low (`< 4.5`), 13 mid
  (`4.5–7.0`), 15 high (`>= 7.0`), overall entropy `7.048` bits/byte, zero-byte
  ratio `0.1699`. Approximately half of the 16 KiB blocks show high entropy
  consistent with compressed graphics or audio data.

## State-dump repeatability (`Confirmed, Source emulator`)

- All 17 PPM checkpoints in `compat-check` (without `--dump-state`),
  `usa-state-a`, and `usa-state-b` matched
  [EXP-0004's USA manifest](../EXP-0004/usa-checkpoints.sha256).
- All 17 PPM checkpoints in `japan-state` matched
  [EXP-0005's Japan manifest](../EXP-0005/japan-checkpoints.sha256).
- Each `.state` file is `1,036,288` bytes (`STATE_SIZE = 0xfd000`) with header
  `GENPLUS-GX 1.7.6`.
- Across `usa-state-a` and `usa-state-b`, every `.state` file had **0 differing
  bytes** outside byte offsets `0x2256e–0x234c1` (`110` bytes per file). Inspection
  of `local/retroarch/genesis/core-src/core/sound/ym2612.c` (`YM2612SaveContext`)
  shows `save_param(&ym2612, sizeof(ym2612))` serializes raw 64-bit host
  `SLOT[s].DT` pointers (subject to macOS ASLR across processes) before writing
  the relocatable `DT` table indices separately. All `work_ram`, `zram`, `io_reg`,
  `sat`, `vram`, `cram`, `vsram`, VDP registers, `68000` registers, and `Z80`
  registers matched byte for byte between cold boots.

## Dynamic VDP, SAT, CRAM, and Z80 profile (`Confirmed, Source emulator`)

All sampled frames ran in **320×224 (`H40`) non-interlaced** mode with
**Shadow/Highlight disabled** (`s/h=False`) and **HBlank IRQ disabled**
(`hint=False`). [tools/genesis/analyze_state.py](../../../tools/genesis/analyze_state.py)
measured:

| Frame / Probe | Region | Plane Size | HScroll / VScroll | Window | VRAM Tiles / BG Unique | Sprites (Linked/Vis/Cells, Max/Line, MaxPx/Line, Prio Hi/Lo) | CRAM Unique / ZRAM Nonzero |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `usa-state-a` 360 (SEGA/intro) | `ntsc-u` (`0xA0`) | `64×64` | `line` / `full` | Off | 1286 / 131 | 1 / 0 / 1, 0, 0, 0/1 | 10 / 7792 |
| `usa-state-a` 462 (Title) | `ntsc-u` (`0xA0`) | `64×64` | `line` / `full` | Off | 1517 / 449 | 61 / 60 / 432, 9, 248, 10/51 | 43 / 7792 |
| `japan-state` 462 (Title) | `ntsc-j` (`0x20`) | `64×64` | `line` / `full` | Off | 1514 / 436 | 68 / 67 / 471, 9, 248, 10/58 | 43 / 7792 |
| `usa-state-a` 474 (Menu fade) | `ntsc-u` (`0xA0`) | `64×32` | `full` / `full` | Off | 66 / 14 | 2 / 1 / 2, 1, 8, 1/1 | 1 / 7792 |
| `usa-state-a` 1098 (Char sel) | `ntsc-u` (`0xA0`) | `64×32` | `full` / `full` | Off | 637 / 237 | 18 / 17 / 98, 7, 120, 0/18 | 31 / 7795 |
| `usa-state-a` 1158 (Axel sel) | `ntsc-u` (`0xA0`) | `64×32` | `full` / `full` | Off | 636 / 237 | 22 / 21 / 94, 8, 152, 0/22 | 31 / 7793 |
| `usa-state-a` 1650 (Stage 1) | `ntsc-u` (`0xA0`) | `64×32` | `full` / `full` | `V=0x04` | 1105 / 379 | 20 / 4 / 76, 10, 160, 0/20 | 38 / 7793 |
| `usa-state-a` 1770 (Stage 1) | `ntsc-u` (`0xA0`) | `64×32` | `full` / `full` | `V=0x04` | 1494 / 379 | 7 / 4 / 41, 2, 40, 0/7 | 38 / 7794 |
| `usa-state-a` 1920 (Stage 1) | `ntsc-u` (`0xA0`) | `64×32` | `full` / `full` | `V=0x04` | 1684 / 379 | 7 / 4 / 41, 2, 40, 0/7 | 38 / 7796 |
| `japan-state` 1920 (Stage 1) | `ntsc-j` (`0x20`) | `64×32` | `full` / `full` | `V=0x04` | 1684 / 379 | 7 / 4 / 41, 2, 40, 0/7 | 38 / 7796 |
| `usa-stage1-action` 1980–2228 | `ntsc-u` (`0xA0`) | `64×32` | `full` / `full` | `V=0x04` | 1684–1685 / 349 | 12–13 / 9–10 / 54–68, 3, 56–72, 0/12–13 | 37–38 / 7794–7796 |
| `usa-stage1-walk` 2160–2640 | `ntsc-u` (`0xA0`) | `64×32` | `full` / `full` | `V=0x04` | 1685 / 352 | 13 / 10 / 54, 3, 56, 0/13 | 37–38 / 7793–7796 |

Key architectural observations from these dumps:

1. **Two VRAM address maps**: Intro/title (`360–462`) places `SATB=0xB800`,
   `HSCB=0xBC00`, `NTAB=0xC000`, `NTWB=0xD000`, `NTBB=0xE000`; menu through
   Stage 1 (`474–2640`) places `NTAB=0xC000`, `NTWB=0xD000`, `NTBB=0xE000`,
   `SATB=0xF000`, `HSCB=0xF400`.
2. **Active Window HUD + Plane A priority**: Stage 1 enables the Window plane
   across the top 4 cell rows (`V=0x04`, 32 px HUD) and marks 200–282 Plane A
   tiles high-priority (foreground props over sprites), while title screens
   mix high- and low-priority sprites (`10/51` USA, `10/58` Japan).
3. **Scroll and HBlank usage**: `HScroll=line` was observed on frames 360 and
   462, shifting to `HScroll=full` (`distinct A=1, B=1`) across the sampled
   Stage 1 frames (moving from `256` to `190`, `184`, and locking at `175` during
   the first enemy wave in `usa-stage1-walk`). `VScroll` remained `full` with
   1–2 distinct values across all sampled frames.
4. **Z80 sound driver footprint**: `zstate=0x01`, `zbank=0x078000`, and
   `7,792–7,796 / 8,192` non-zero Z80 RAM bytes confirm an active Z80 audio
   program and sample bank in ZRAM.

## Saturn VDP2 cycle-pattern & trilogy budget model (`Modelled`)

[tools/saturn/vdp2_budget.py](../../../tools/saturn/vdp2_budget.py) validated
both 320×224 non-interlaced 4 bpp layouts with zero errors or warnings:

- **`sys001` (matching `saturn/diagnostic/subsystems.c`)**: `VALID`. Bank `A0`
  uses `T0=PNDR_NBG0`, `T4=CHPNDR_NBG0`; free slots `A0=6, A1=8, B0=8, B1=8`.
- **`md_three_plane` (proposed Mega Drive bridge)**: `VALID`. `NBG0` (Plane A:
  PND `A0.T0`, patterns `B0.T4`), `NBG1` (Plane B + HBlank line scroll: PND
  `A1.T0`, patterns `B1.T4`), and `NBG2` (Window/HUD: PND `A0.T1`, patterns
  `B0.T5`) reserve `T7=CPU` and leave free slots `A0=6, A1=7, B0=6, B1=7`.

Using the measured [EXP-0006](../EXP-0006/README.md) Yaul High WRAM span
(`84,064 B`) plus modelled runtime (`155,648 B`) and A/V staging (`131,072 B`)
allowances (`370,784 B` total resident baseline), the trilogy memory calculator
reports (`evidence_tier = "Modelled"`):

| Title | ROM Bytes | `stock_direct_resident` | `stock_cd_bank_stream` | `ram_cart_1mib` | `ram_cart_4mib` |
| --- | ---: | --- | --- | --- | --- |
| SoR1 | 524,288 | **FITS** (`+1,202,080` B WRAM) | **FITS** (`+1,202,080` B WRAM) | **FITS** (`+1,726,368` B WRAM, `+524,288` B Cart) | **FITS** (`+1,726,368` B WRAM, `+3,670,016` B Cart) |
| SoR2 | 2,097,152 | **OVERFLOW** (`-370,784` B High WRAM) | **FITS** (`+939,936` B WRAM) | **FITS** (`+677,792` B WRAM, `0` B Cart headroom) | **FITS** (`+1,726,368` B WRAM, `+2,097,152` B Cart) |
| SoR3 | 3,145,728 | **OVERFLOW** (`-1,419,360` B High WRAM) | **FITS** (`+939,936` B WRAM) | **OVERFLOW** (`-370,784` B High WRAM) | **FITS** (`+1,726,368` B WRAM, `+1,048,576` B Cart) |

All three titles share identical modelled video/CRAM/SCSP headroom within
hardware limits (`VDP1`: 147–278 KiB / 512 KiB; `VDP2`: 182–215 KiB / 512 KiB;
`CRAM`: 1,024 / 4,096 B; `SCSP`: 196–393 KiB / 512 KiB).

## Remaining uncertainty

- Later SoR1 stages (for example Stage 2–8 parallax effects or bosses) and the
  SoR2/SoR3 payloads have not yet been statically or dynamically profiled here;
  those enter scope in `PORT-002`, `PORT-003`, and `PORT-004`.
- Physical Saturn confirmation (`HW-001`, physical `SYS-001`) and actual runtime
  stack/heap/SCSP-CPU budgets on hardware remain open before closing `ARCH-001`.
