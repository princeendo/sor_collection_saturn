# EXP-0053 — First physical Saturn console run of Streets of Rage 2 and playtest diagnosis

2026-11-27, after [EXP-0052](../EXP-0052/README.md). **Confirmed, Saturn hardware**
for the `SOR2-BENCH`, `SOR2-PROF`, and `SOR2-PLAY` console runs by Colin (Satiator
+ 4 MiB extended RAM cartridge, images built from `2c7ad78` in
`build/hardware-sor2-2c7ad78/`); **Confirmed, Host** for the static/code root
causes in `src/mdrt/md_dac.c`, `src/audio/ym_scsp.c`, `saturn/port/sor2_aot_profile_natives.txt`,
and `src/native/sor2/`; **Hypothesis** for exact per-frame tick splits during
off-route Stage 1 play near Jack.

## Setup

- Images loaded onto Satiator SD card from `2c7ad78` (`GAME=sor2 TIMING=transfer
  PORT_SSHOFF=1 NATIVES=1`, with `4 MiB` extended RAM cartridge in the cartridge slot):
  - `SOR2-PLAY`: `saturn-sor2.bin` (`06d119911e71e144da02f6c1a0732b9bb3f9460c461818b768c0d16cef238b28`)
  - `SOR2-BENCH`: `saturn-sor2-bench.bin` (`7e486b4e93bb5088971bf259f29d7a7d4330de97d304ce3ac552c135c09e5040`)
  - `SOR2-PROF`: `saturn-sor2-bench.bin` (`2ee29b9a950bb990f6a6d845723c5a29b59a6805a04c72858b902bcb2690d4ec`)
- Hardware photos saved locally (untracked) in
  `local/mdrt/exp53/photos/sor2-bench-console.jpg` and `sor2-prof-console.jpg`.

## Console Benchmark & Profiler Results (Confirmed, Saturn hardware)

### `SOR2-BENCH` vs Mednafen 1.32.1 Full Cache (`EXP-0052`)

Final screen totals match the host and emulator reference identically:
`INSNS 57501790`, `CYCLES 1151944191`, `WRAM 3CE1334A DONE`, `VDP2 MAPS 9C7EB20B`,
`TILES BAD 0`, `VSEQ 811C9DC5`, `CHECKS 900 ALL OK`, `REGION A0`, `STACK 1648`,
`SOUND 5351 TRIES 2`, `NOW 68C0`, `RQ 147/147`, `DQ 24/24`.

Budget: `3,507` FRT `/128` ticks/frame (`59.7275` Hz NTSC).

| Window (frames) | Console `Step/F` | Mednafen full `Step/F` | Step ratio | Console `MAX` | Console `Conv/F` | Mednafen `Conv/F` | Conv ratio | Console `VB` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Boot & menus (2,400) | 2,149 | 2,117 | 1.015× | 21,623 | 111 | 80 | 1.39× | 2,655 |
| Crowded street (600) | 2,662 | 2,610 | 1.020× | 5,708 | 415 | 298 | 1.39× | 603 |
| Stage (3,000) | 2,285 | 2,244 | 1.018× | 6,969 | 186 | 125 | 1.49× | 2,996 |
| Quieter fight (600) | 2,041 | 2,007 | 1.017× | 3,361 | 132 | 74 | 1.78× | 600 |
| Stage (1,800) | 2,362 | 2,320 | 1.018× | 7,185 | 245 | 165 | 1.48× | 1,799 |
| Alley (600) | 2,580 | 2,528 | 1.021× | 4,032 | 286 | 200 | 1.43× | 601 |

Key hardware finding: **With the 53 native C routines, `STEP/F` on the physical
Saturn matches Mednafen full-cache mode within `1.5%–2.1%`** (whereas SoR1's
736 KiB AOT-heavy build in [EXP-0034](../EXP-0034/README.md) ran `1.37×–1.61×`
slower on hardware). Mean Street load is `2,662 + 415 = 3,077 / 3,507` ticks
(`87.7%`, with `430` ticks average headroom and `603 / 600` V-Blanks).

### `SOR2-PROF` (`MDRT_PROFILE=1` instrumentation)

`STACK 1684`, `WRAM 3CE1334A INSNS 57501790`.

| Window (frames) | Console `Step/F` | Console `MAX` | Console `Conv/F` | Console `VB` |
| --- | ---: | ---: | ---: | ---: |
| Boot & menus (2,400) | 2,324 | 22,961 | 109 | 2,657 |
| Crowded street (600) | 2,949 | 6,256 | 426 | **623** |
| Stage (3,000) | 2,554 | 7,574 | 185 | 2,991 |
| Quieter fight (600) | 2,292 | 3,766 | 130 | 600 |
| Stage (1,800) | 2,648 | 7,814 | 249 | **1,811** |
| Alley (600) | 2,856 | 4,422 | 281 | 600 |

Alley slot breakdown (`ticks/f (calls/f)`):
`FRAME 2695 (1)`, `RUN 2662 (6)`, `AOT 2052 (24)`, `IDLE 58 (16)`, `STEP 392 (18)`,
`IRQ 8 (1)`, `VDPW 316 (27)`, `SOUND 159 (1)`, `SNDW 33 (31)`, `NATIV 1480 (18)`,
`VDPD 31/5`, `DMA 198/2`.
Top natives: `0DD8A 350`, `20BDC 273`, `40000 228`, `0B4CC 211`, `0191C 96`,
`10AF0 74`, `03162 63`, `0385C 61`, `40004 30`, `007C8 29`, `019AE 27`, `01DAE 11`.

## Colin's Playtest Observations & Root-Cause Diagnosis

1. **`SOR2-BENCH` mostly full speed; `SOR2-PROF` visibly slowed down:**
   `MDRT_PROFILE=1` adds ~276–287 ticks/frame of `cpu_frt_count_get()` overhead
   (`2662 -> 2949` in Street, pushing average frame time to `3,375 / 3,507` with
   `623/600` VBs and `1811/1800` VBs in Window 5).
2. **`SOR2-PLAY` became sluggish by Jack (Stage 1 Alley/Boss area):**
   - **Off-route AOT cliff -> raw interpreter:** All 53 native functions and
     [`sor2_aot_profile_natives.txt`](../../../saturn/port/sor2_aot_profile_natives.txt)
     were traced only on `EXP-0042`'s 9,300-frame `R / RB` walk-right route.
     Code outside those 2,116 traced blocks is absent from `aot_gen.c` and
     falls back to the C interpreter (`m68k_step`).
   - **Native entry/branch fallbacks:** `$00BD06` only keeps standing and walking
     right native (`Left/Up/Down` resume to 68000); `$00B4CC` `nat_decline`s the
     entire player handler (including the 65-insn area-limit pass) on any state
     beyond the 12 route states (e.g., Grand Upper, throws, specials, weapons);
     `$00DD8A` only covers 2 enemy walk handlers (`$013DAA`, `$0165B2`), so Jack
     (knife throws/jumps/AI), other enemy attacks, and Stage 1-2 rain effects
     drop back to non-AOT interpreted 68000 execution.
3. **Missing Axel voices (Grand Upper), missing enemy death cries, and altered
   Character Select music:**
   - **Root cause (`src/mdrt/md_dac.c` hardcoded to SoR1's Z80 driver):**
     SoR2 uploads its Z80 driver from cartridge ROM `0x0559C2` (`$040DA2`). Unlike
     SoR1 (`DAC_TABLE_BASE = 0x019B`, 9 samples local to Z80 RAM), SoR2 places its
     local DPCM table at **`0x01BF`** (`$81–$84`) and uses a 68000-ROM bank
     switcher (`$01B2`/`$01B8` `LD ($6000),A`) to stream banked samples (`$85+`
     / `$89+` drums, Axel's voices, enemy death cries) from cartridge ROM into
     `$8000–$FFFF`. Inspection of `zrom[0x019B]` in SoR2 confirms every
     `md_dac_sample()` lookup for `$81..$94+` returns `false` (`len = 0`),
     muting **all** PCM drums and voice/death samples across the entire game while
     FM6 stays muted whenever YM register `$2B` (`0x80`) enables DAC.
   - **Secondary cause (`src/audio/ym_scsp.c`):** SoR2's FM driver writes YM2612
     LFO (`$22` + `$B4..$B6` AMS/FMS sensitivity in `sor2_snd_fm.c`), whereas
     `ym_scsp.c` currently leaves `R_LFO = 0` on all FM slots and ignores `$B6`
     panning on `DAC_SLOT`.

## Next Planned Work
1. **SoR2 Audio Fix (`EXP-0054`):** Update Z80 DAC sample decoding/streaming for
   SoR2's `0x01BF` local table + 68000-ROM banked PCM samples (`$6000` bank
   register), plus YM2612 LFO and DAC stereo panning in `ym_scsp.c`.
2. **Real-Play Coverage & Performance (`EXP-0055`):** Trace and benchmark an
   expanded Stage 1 route (8-way movement, Grand Upper/throws/specials, Stage
   1-2 rain & Jack fight) to widen `sor2_aot_profile_natives.txt`, eliminate
   `$00B4CC`/`$00BD06` off-route declines, and cover Jack/enemy attack hotspots.
3. **Hardware Headroom Reserve:** Offload video conversion and/or SCSP audio
   translation to the Slave SH-2 (`~400–500` ticks/frame headroom on console).
