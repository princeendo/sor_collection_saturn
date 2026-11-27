# EXP-0035 — Sampling profiler (`SOR1-SAMP`)

PORT-001, 2026-11-26. This section belongs in the EXP-0035 record. It adds a
statistical profiler to the route benchmark and runs it in Mednafen in both
cache modes. The aim is to see which translated regions and runtime
functions take the master SH-2's time, so that a console run can be compared
with Mednafen region by region.

## What the image does

- **Switch.** `BENCH_SAMPLE=1` (`build.sh`, `Makefile`: `-DBENCH_SAMPLE`,
  `sampler.c`). It replaces the `MDRT_PROFILE` report and cannot be combined
  with `MDRT_PROFILE` or `BENCH_DUMP` (`#error`). With the switch off, the
  image is byte-identical to the image built before this change (below).
- **Window.** Sampling starts when the last window (combat, frames
  1921–2580) starts, where the profile slots are reset, and stops after the
  route.
- **Timer.** The master SH-2's FRT output compare A interrupts every 37
  FRT/128 ticks (4,736 cycles). The next compare is set from the counter at
  each sample, so a sample held off by masked interrupts is taken late, not
  lost. The handler never writes the counter, and it leaves clear-on-match
  off.
- **Priority.** Level 13, written to IPRB bits 8–11. This is below VBlank-in
  (15) and VBlank-out (14), so the VBlank counts and the pacing are
  unaffected. It is above the SCU's other sources (SMPC 8, DMA 5–6, sprite
  end 2), so samples during those handlers fall where those handlers run.
  Samples during the VBlank handlers are taken when the handlers return, so
  they count against the code those handlers interrupted. (`cpu_frt_init`
  sets the FRT level to 15. The SDK's `cpu_frt_interrupt_priority_set`
  clears only bit 11, so it cannot lower that level, and the value is
  written directly.)
- **Vector.** `cpu_intc_ihr_set(CPU_INTC_INTERRUPT_FRT_OCI, sampler_isr)`
  (BIOS service `0x06000310`, vector `0x65` from VCRC). The BIOS writes the
  vector directly, as for Yaul's own `__frt_oci_handler`. The handler is
  therefore entered with the exception frame on the stack (the interrupted
  PC, then SR). The SCU's BIOS dispatch table and `scu_ihr_guard` are not
  involved.
- **Handler** (assembly in `saturn/port/sampler.c`, 58 instructions):
  - It saves r0–r3, does not multiply and calls nothing.
  - It raises its own mask to 15. `rte` restores the mask.
  - It masks the PC's top three bits and counts the sample in a 64-byte
    bucket of `0x06004000`–`0x060FFFFF`, or in the OTHER bucket. The buckets
    are saturating 16-bit words at Low WRAM `0x00220000`, reached through
    the cache-through address `0x20220000`.
  - It adds one to a 32-bit sample count in High WRAM
    (`_sampler_samples`).
  - It writes OCRA as FRC + 37 and clears OCFA.
  - It keeps the FRT byte latch (TEMP), so code interrupted between its FRCH
    and FRCL reads still reads the right counter value. It reads FRCL first,
    which returns the latch, and writes it back through OCRAH last.
- **Map.** `tools/saturn/sample_map.py` writes the function map
  (`sampler_map.inc`) from `sh2eb-elf-nm -n` of the image:
  - one entry per run of symbols with the same class and region id, in a
    fixed table of 512 entries (this image uses 444);
  - classes: 0 region (`rgn_<id>`), 1 interpreter (`exec_*`, `m68k_*`),
    2 bus and VDP (`md_*`), 3 video (`saturn_video_*`), 4 sound
    (`saturn_sound_*`, `ym_scsp_*`), 5 other code in the image.
- **Two-pass build** (inside the SDK container, `python3` 3.10):
  1. Link with a map of padding entries.
  2. `sample_map.py inc` from the first link's symbols.
  3. Delete `sampler.o` and link again.
  4. `sample_map.py check` against the second link's symbols. The build
     fails on a mismatch.

  The report reads the table through an empty `asm` so that LTO compiles the
  same code in both links. In the binary, the table bytes match
  `sampler_map.inc`.
- **Screen.** It replaces the profile block. The window table stays. It shows:
  - `SAMPLES <count> OTHER <bucket>`;
  - the six class totals as `R I B V S O` (region, interpreter, bus and
    VDP, video, sound, other);
  - the 16 regions with the most samples, in two columns;
  - then the usual `WRAM`/`INSNS`, `SOUND` and `CHK` lines.

  Each bucket counts for the function that holds its first byte. The final
  frame's sprites are hidden (VDP2 sprite priority 0) so that the right
  column can be read.

## Setup

- **Tree.** Branch `exp-0035-console-card` at `27964ea` plus this change.
- **Input.** `local/inputs/streets-of-rage-world.gen` (SHA-256
  `dd44f120…a95c0`).
- **Build.** Pinned Yaul 1.0.0 image.
- **Runs.** Stock Mednafen 1.32.1, quiet profile, muted, run with
  `tools/saturn/run_bench.sh`:
  - default mode: 90 s;
  - full mode: `MEDNAFEN_ARGS='-ss.dbg_cem full'`, 200 s.

  The logs show `CPU Cache Emulation Mode: Data only` (default) and `Full`.
  The sampler runs also passed `-autosave 1`, so that Mednafen saved an exit
  state from which the whole histogram was read on the host
  (`local/mdrt/exp35/t7/hist_from_state.py`). The host's class and region
  totals from those histograms equal the screens exactly.
- **Raw folders.** `local/mdrt/exp35/raw/t7-*`.

| Image | Build command | BIN SHA-256 | `.text` | High WRAM end |
| --- | --- | --- | ---: | --- |
| `SOR1-SAMP` | `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 BENCH_SAMPLE=1 saturn/port/build.sh` | `9b9f8b337a2df5b8cea625b94f06f06cb753a7edfd38b3c589381c1e750fa16d` | 743,984 | `0x060F7080` |
| reference (switch off) | `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 saturn/port/build.sh` | `54cef48323d6424fc5420815d81cbab2e942553cb2748ec0c81b04f0ee7a8284` | 743,072 | `0x060F6080` |
| `SOR1-SAMP` transfer | `TIMING=transfer` plus the `SOR1-SAMP` flags | `ef3cbb37ef0151bb575259aac9dc80c9fa3e188e19a9e967e264dc6271285f40` | 533,952 | `0x060C1EA0` |

- **Room.** `SOR1-SAMP` ends 3,968 bytes under the limit (`0x060F8000`).
- **Repeat build.** Building `SOR1-SAMP` again from the final tree gave
  the same BIN.
- **Switch off.** The reference was built twice: from `27964ea` before any
  change of this task, and from the final tree with `BENCH_SAMPLE` unset. The
  two BINs and ELFs are byte-identical.
- **Reference runs.** The reference image ran in both modes, because no
  current figure existed for an exact image built without the profile
  slots.

## Screens

Window columns: Step/F, Max, Conv/F, Video/F, Over, VB.

| Image, mode (raw) | 360 frames | 740 frames | 820 frames | 660 frames |
| --- | --- | --- | --- | --- |
| reference, default (`t7-base-default.ziWguc`) | 1369, 6364, 73, 2016, 7, 360 | 1490, 6090, 73, 1900, 25, 740 | 1513, 7196, 62, 1877, 27, 820 | 1665, 4034, 102, 1725, 10, 660 |
| reference, full (`t7-base-full.nbhYbi`) | 1819, 9595, 81, 1564, 9, 360 | 2220, 8469, 83, 1202, 120, 747 | 2254, 11528, 73, 1144, 110, 822 | 2626, 6169, 114, 757, 113, 659 |
| `SOR1-SAMP`, default (`t7-samp2-default.UfyPLV`) | 1368, 6364, 73, 2017, 7, 360 | 1489, 6106, 73, 1900, 30, 740 | 1511, 7147, 62, 1878, 26, 820 | 1726, 4186, 105, 1658, 24, 660 |
| `SOR1-SAMP`, full (`t7-samp2-full.0ulwMJ`) | 1840, 9503, 80, 1543, 12, 360 | 2240, 8405, 83, 1182, 122, 747 | 2262, 11501, 73, 1131, 109, 821 | 2785, 6619, 119, 603, 130, 660 |

The reference screens end with:

```
INSNS 29947588
CYCLES 330144588
WRAM 20D29C91 DONE
VDP2 MAPS 61F5428E
TILES BAD 0  VSEQ 81?29DC5
SOUND 5351 TRIES 1
REGION A0
CHECKS 258
ALL OK
```

In both reference runs, a sprite covers the fourth digit of `VSEQ`. Default
mode also shows `NOW CCE0`, `RQ 35E/35E` and `DQ 06/06`; full mode shows
`NOW 0420`, `RQ 35E/35E` and `DQ BE/BE`.

`SOR1-SAMP`, default mode:

```
SAMPLES 62473 OTHER 108
R12444 I3785 B1691 V1386 S0 O43059
R10   3030     R11    260
R18   1460     R3     240
R26   1395     R13    224
R19   1360     R23    170
R56    619     R32    166
R16    470     R22    130
R21    413     R34    127
R89    270     R7      95
WRAM 20D29C91 INSNS 29947588
SOUND 5351 TRIES 1
CHK 258 OK
```

`SOR1-SAMP`, full mode:

```
SAMPLES 61315 OTHER 87
R23296 I5038 B2579 V1651 S0 O28664
R10   5450     R89    491
R18   3230     R32    384
R19   2825     R11    357
R26   2431     R23    350
R56   1162     R22    287
R21    790     R34    282
R13    502     R3     256
R16    498     R7     128
WRAM 20D29C91 INSNS 29947588
SOUND 5351 TRIES 1
CHK 258 OK
```

The class totals and OTHER add up to SAMPLES in both modes:

- default: 12,444 + 3,785 + 1,691 + 1,386 + 0 + 43,059 + 108 = 62,473;
- full: 23,296 + 5,038 + 2,579 + 1,651 + 0 + 28,664 + 87 = 61,315.

The 32-bit count equals the bucket sum, so no bucket saturated.

`SOR1-SAMP` transfer, default mode only (`t7-samp-transfer-default.QxmIfZ`):

- Windows: 1286, 7310, 73, 2099, 9, 360 | 1450, 7228, 73, 1940, 19, 740 |
  1438, 6718, 62, 1952, 23, 820 | 1638, 4185, 105, 1746, 51, 660.
- `SAMPLES 62476 OTHER 116`; `R10193 I3216 B2833 V1404 S0 O44714`.
- Regions: R10 2607, R18 1268, R19 1232, R26 984, R56 506, R21 331, R16
  267, R89 241 | R11 199, R13 182, R34 140, R23 127, R32 123, R7 90, R68 86,
  R22 85.
- `WRAM 20D29C91 INSNS 29934401`, `SOUND 5351 TRIES 1`, `CHK 258 OK`. These
  are the transfer bench's expected values in `benches.md`.

## Results

### Correctness

Both modes end with `WRAM 20D29C91`, `INSNS 29947588` and `CHK 258 OK`. The
transfer variant ends with its own values. SAMPLES is between 55,000 and
70,000 in every run. The prediction is 660 × 3,507 ÷ 37 ≈ 62,556. In full
mode the count is 2% lower, because a sample is taken slightly late more
often. Confirmed (Saturn emulator).

### Cost

The flags of `SOR1-SAMP` include no profile slots. The applicable reference
is therefore the switch-off image above, not the 1,709 / 2,690 of the
profiled exact image.

| Combat Step/F | Reference | `SOR1-SAMP` | Change | Against the profiled exact image |
| --- | ---: | ---: | ---: | ---: |
| Default | 1665 | 1726 | +3.7% | 1709: +1.0% |
| Full | 2626 | 2785 | **+6.1%** | 2690: +3.5% |

- **Full mode exceeds the 5% limit.** Against the applicable reference, the
  full-mode combat Step/F is 6.1% higher.
- **Code placement accounts for about 1 point of that.** In the three
  windows without sampling, Step/F is +1.2%, +0.9% and +0.4% in full mode
  and within 0.2% in default mode. The handler shifts every region by 144
  bytes.
- **The rest is about 190 cycles a sample in full mode** (about 1.5 ticks
  for each of the 93 samples in a frame), against about 85 in default mode.

Two other handler variants were built and run during development (raw
`t7-samp-*` and `t7-samp3-*`):

| Variant | BIN | Combat Step/F, default | Combat Step/F, full |
| --- | --- | ---: | ---: |
| Histogram and count through cached Low WRAM | `c2093f49…a77a4e1ee` | 1739 (+4.4%) | 2828 (+7.7%) |
| **Final:** histogram cache-through, count in High WRAM | `9b9f8b33…381c1e750fa16d` | 1726 (+3.7%) | 2785 (+6.1%) |
| Final, with the handler run from its cache-through address | `6ae25828…c2a88f6c938c2c25fbf63aee58ffa4d` | not run | 2962 (+12.8%) |

- **Cached Low WRAM costs a line fill per sample.** A cached read of Low
  WRAM fills a whole line. HW-COST measures `RD LO SEQ` at 15.26 cycles per
  read in full mode. Going cache-through saved 43 ticks a frame.
- **Cache-through code is slower.** Fetching every handler instruction from
  the bus (`CODE HI CT`, 4.50 cycles per instruction) cost more than the
  cache lines the handler displaces.

### By class (share of samples)

| Class | Default | Full |
| --- | ---: | ---: |
| region | 19.9% | 38.0% |
| interpreter | 6.1% | 8.2% |
| bus and VDP | 2.7% | 4.2% |
| video | 2.2% | 2.7% |
| sound | 0.0% | 0.0% |
| other code | 68.9% | 46.7% |
| OTHER bucket | 0.17% | 0.14% |

- **Why "other code" is large.** Link-time optimization inlined the frame
  loop and the pacing wait into `_main`:
  - `_main` alone holds 48.5% of the default-mode samples, against 18.9% in
    full mode. The default mode waits about 1,550 ticks a frame for the
    display; the full mode's Video/F is 603.
  - The out-of-line translated-code helpers (`_aot_finish`,
    `_aot_refresh_window`, `_aot_movem_*`, `_aot_r*`/`_aot_w*` and others)
    are also "other": 13.1% (default) and 18.0% (full).
  - Sound has no samples because LTO inlined `saturn_sound_frame` and renamed
    its helpers (`_sound_write` is "other").
- **Unclassified symbols.** Other symbols outside the brief's prefixes
  include `_vdp_copy_tiles` (2.0% / 2.2%) and `___ashlsi3_r0` (variable
  shifts through libgcc, about 1%).

The classes follow the brief's name prefixes. The per-function lists come
from the exit-state histograms (`local/mdrt/exp35/t7/by_function.py`).

### Regions

Each region's 68000 blocks, from
`./invenv.sh python -m tools.saturn.sample_map regions build/saturn-sor1-bench.In8n1I/aot_gen.c`:

| Region | Blocks | 68000 entry range | Default | Full | Full ÷ default |
| --- | ---: | --- | ---: | ---: | ---: |
| R10 | 104 | `007EA8`–`010BB6` | 3030 | 5450 | 1.80 |
| R18 | 167 | `072950`–`073A62` | 1460 | 3230 | 2.21 |
| R19 | 82 | `0043AA`–`01955A` | 1360 | 2825 | 2.08 |
| R26 | 101 | `001802`–`0730B8` | 1395 | 2431 | 1.74 |
| R56 | 112 | `001C44`–`0120F4` | 619 | 1162 | 1.88 |
| R21 | 7 | `00B186`–`00B1DE` | 413 | 790 | 1.91 |
| R13 | 51 | `00813C`–`0083DE` | 224 | 502 | 2.24 |
| R16 | 3 | `003B98`–`003BAC` | 470 | 498 | 1.06 |
| R89 | 68 | `000436`–`017FC8` | 270 | 491 | 1.82 |
| R3 | 4 | `00807A`–`00808A` | 240 | 256 | 1.07 |

The two modes take almost the same number of samples (62,473 and 61,315),
so the ratio of counts is close to the ratio of time.

- **R10, R18, R19 and R26 lead in both modes.** They hold 46% of the region
  samples in default mode and 48% in full mode.
- **R13 and R18 differ most between the modes.** They take 2.2 times the time
  in full mode, and R18's share of the region samples rises from 11.7% to
  13.9%, the largest rise.
- **R16 and R3 barely change.** They take 1.06–1.07 times the time and fall
  from 3.8% to 2.1% and from 1.9% to 1.1% of the region samples. Both are
  loops of three or four blocks. Hypothesis: they fit in the cache, so full
  cache emulation adds little to them.
- **R10 is the largest region.** Its share of the region samples changes
  little (24.4% to 23.4%).

## Interpretation

Evidence: Saturn emulator (Mednafen 1.32.1), one run per image and mode.

- **The profiler works and does not change the emulation.** Work RAM digest,
  instruction count and all 258 checks match in both modes and in transfer
  timing. Every sample is counted, and the screen's totals equal the host's
  totals from the exit state. Confirmed (Saturn emulator).
- **Full cache emulation more than doubles the time in some regions and
  leaves small loops almost unchanged.** Confirmed for this image in
  Mednafen. That the console shows the same pattern is a Hypothesis, for the
  console card to test region by region.
- **The sampler costs 3.7% (default) and 6.1% (full) of combat Step/F.**
  Full mode is above the 5% target. The console may pay a cost closer to full
  mode's, which predicted the console within about 2%. Hypothesis.
- **The sampled image differs from the unsampled one.** It is slower, and
  its code sits 144 bytes later. Region shares from it describe the sampled
  image, which is close to the unsampled one but not the same.
