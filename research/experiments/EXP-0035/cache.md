# EXP-0035 — Cache settings (`SOR1-CACHE`)

PORT-001, 2026-11-26. This section belongs in the EXP-0035 record. The route
benchmark runs under each of four settings of the master SH-2's cache
control register (CCR). The aim is to separate the cost of fetching code
from the cost of code and data evicting each other in the one 4 KiB cache.
Each image ran in Mednafen twice, in its default cache mode and with
`-ss.dbg_cem full`.

## The settings

| n | Setting | SDK calls (as in `saturn/hwcost/rows.c`) | CCR bits |
| --- | --- | --- | --- |
| 0 | Normal: four-way, 4 KiB for code and data | `cpu_cache_way_mode_set(CPU_CACHE_MODE_4_WAY)` | CE |
| 1 | Data replacement disabled: a data miss does not fill a line, so the cache keeps code only | the same, then `cpu_cache_repl_disable(CPU_CACHE_TYPE_D)` | CE, OD (0x04) |
| 2 | Instruction replacement disabled: an instruction miss does not fill a line, so the cache keeps data only | the same, then `cpu_cache_repl_disable(CPU_CACHE_TYPE_I)` | CE, ID (0x02) |
| 3 | Two-way mode: ways 0 and 1 become 2 KiB of RAM, ways 2 and 3 stay cache (half the cache) | `cpu_cache_way_mode_set(CPU_CACHE_MODE_2_WAY)` | CE, TW (0x08) |

Each change is followed by `cpu_cache_purge()`.

**Sources, and the label.** The SH7604 hardware manual's cache section was
not read. One fetch of a PDF that might be the manual returned
LZW-compressed pages that could not be rendered or extracted here (see
[references](../../../docs/references.md)). So the settings' meaning rests
on two sources, and is **Supported**, not Confirmed:

- The SDK header in the pinned Yaul 1.0.0 image,
  `/opt/tool-chains/sh2eb-elf/sh2eb-elf/include/yaul/scu/bus/cpu/cpu/cache.h`
  (image `sha256:68f7dc6f…9e9104`):
  - `CPU_CACHE_TYPE_I = 0x02` and `CPU_CACHE_TYPE_D = 0x04`.
    `cpu_cache_repl_disable` is documented as: when an instruction or data
    is fetched, "cache data is not written to the cache even if there is a
    cache miss".
  - `CPU_CACHE_MODE_2_WAY = 0x08` is documented as "Two-way set associate
    and 2KiB RAM", and "In the two-way mode, ways `0` and `1` are RAM".
  - `cpu_cache_purge` initialises "all valid bits and LRU bits of all ways".
- Mednafen 1.32.1's source, as read in
  [EXP-0039](../EXP-0039/README.md#4-ccr-id-od-and-tw).
  - `SetCCR()` makes OD and ID force the way index to −1 on a data or
    instruction miss, so the read goes to the bus without a fill.
  - TW limits replacement to ways 2 and 3.

The two sources agree with the design's description of the three settings.

**A further source detail.** Mednafen classes PC-relative loads as
instruction accesses for this purpose. `MOV.W @(disp,PC),Rn` and
`MOV.L @(disp,PC),Rn` read through `MemRead16_I` / `MemRead32_I`
(`WB_READ16_I`, `WB_READ32_I` in
[`src/ss/sh7095_ops.inc`](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095_ops.inc)).
In `src/ss/sh7095.inc`, those reads pass `IsInstr = -1`, and the miss path
picks the replacement mask with `CCRC_Replace_OR[(bool)IsInstr]`. Index 1
is the ID mask. So under setting 2, Mednafen also stops literal-pool loads
from filling lines, in both of its modes. This rests on source reading
(**Supported**). How the SH7604 itself classes these loads is **Unknown**.

## Expectations before running

These were formed from EXP-0039 and from the `MIX` rows of
[hwcost.md](hwcost.md) before any image ran. They were written into this
record after the runs.

- **Mednafen default mode.** Instruction fetches never use the cache and
  cost one cycle each (EXP-0039 §1), so only data reads are affected.
  - Setting 1: every data read misses and goes to the bus (`MIX OD` 1.50
    against `MIX NORM` 1.06). Expected much slower, about +30% to +60%.
  - Setting 2: expected no change within run noise (about 1%), because ID
    has no effect when fetches bypass the cache (`MIX ID` equals
    `MIX NORM`).
  - Setting 3: half the lines for data. Expected a few percent slower.
- **Mednafen full mode.** Fetches go through the cache; a miss fills a line.
  - Setting 1: code gets the whole cache, but every data read goes to the
    bus. Expected slower. It would be faster only if data were evicting a
    lot of code.
  - Setting 2: every instruction pair is a bus read (`MIX ID` 4.56 against
    `MIX NORM` 1.94). Expected much slower, about 1.5 to 2.5 times.
  - Setting 3: fewer lines for both. Expected 5% to 20% slower.

## Builds

Tree: branch `exp-0035-console-card` at `c1234cb` plus this change. Yaul
1.0.0 image `sha256:68f7dc6f…9e9104`. Input `local/inputs/streets-of-rage-world.gen`
(SHA-256 `dd44f120…a95c0`). Every command is `<flags> saturn/port/build.sh`.
The common flags are `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1`
(no `MDRT_PROFILE`, no `BENCH_SAMPLE`).

| Image | Added flags | BIN SHA-256 | High WRAM end |
| --- | --- | --- | --- |
| reference, before this change (`c1234cb`) | (none) | `54cef48323d6424fc5420815d81cbab2e942553cb2748ec0c81b04f0ee7a8284` | `0x060F6080` |
| switches off, after this change | (none) | `5b879d63b14b7d4deca1871b8b710d5ca02b10142918917374f65aea5c296c03` | `0x060F6080` |
| `BENCH_CCR=0` | `BENCH_CCR=0` | `5787671c24114bc8af970a39e3384f9caae8e77628003f7938934ec4e63ee770` | `0x060F6080` |
| `BENCH_CCR=1` | `BENCH_CCR=1` | `ffe9f25f3db6e1775e3b9d423cb85565bc5cf68f489b5510bdb7069e92928339` | `0x060F6080` |
| `BENCH_CCR=2` | `BENCH_CCR=2` | `fcdbbf228abe2c4597e3e81718a796b21d50f4abf832606c2066b6fb964b2065` | `0x060F6080` |
| `BENCH_CCR=3` | `BENCH_CCR=3` | `263d7923abf82aba601cebf6df1ebaa14fb74d94340a082fb31b7139429194e9` | `0x060F6080` |
| **matrix (`SOR1-CACHE`)** | `BENCH_CCR_MATRIX=1` | `08681db6deedda01a1c22ded399fa2b197dd578fe846c8b92acea0438f32d6df` | `0x060F5D00` |

### Switch off

With neither switch set, the image is **not** byte-identical to the
reference built before this change. The reason is the split of `bench_run`
into `bench_route`, which runs the route into a `bench_result_t`, and
`bench_report`. The compiler still inlines both into `main`, but the
result struct changes the stack layout and register allocation. `main`
shrinks by 52 bytes (0x2678 to 0x2644); every other symbol keeps its size.
Two checks were made instead:

- **The switch code is inert.** The switch blocks were stripped from
  `main.c`, `saturn_video.c` and `saturn_video.h` with
  `unifdef -UBENCH_CCR -UBENCH_CCR_MATRIX`, and the image was rebuilt. Its
  BIN is `5b879d63…6c03`, byte-identical to the switch-off build of the full
  tree. So with the switches unset, only the split changes the image.
- **Behaviour is unchanged.** In Mednafen default mode, both images end with
  `INSNS 29947588`, `CYCLES 330144588`, `WRAM 20D29C91 DONE`,
  `VDP2 MAPS 61F5428E`, `TILES BAD 0`, the same `VSEQ`, `SOUND 5351 TRIES 1`
  and `CHECKS 258 ALL OK`.
  - Step/F: reference 1369 / 1490 / 1513 / 1665, after the change
    1372 / 1492 / 1514 / 1666 (at most +0.2%).
  - The Over column differs between the two runs (7 / 25 / 27 / 10 against
    31 / 95 / 83 / 56). Over counts frames whose step plus display wait
    passed 3,507 ticks, and the wait depends on where each frame falls
    against the VBlank. The `BENCH_CCR=0` run of the same tree shows
    63 / 132 / 143 / 113, and benches.md's exact image 58 / 118 / 94 / 57.
    So the reference run's low figures are the outlier.

### Profiled and sampler benches after the split

- `MDRT_PROFILE=1` (the exact image of benches.md):
  `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 MDRT_PROFILE=1 BENCH_CHECK=1`,
  BIN `fe52c6dc5bd4827c9bb7ce771edf2d47096b43b3fc6522e19fbe98fab0bce4b7`,
  High WRAM end `0x060F6000`.
  - In Mednafen default mode (`t8-prof-default.TOQJeI`) it shows the same
    screen as before: `WRAM 20D29C91 INSNS 29947588`, `SOUND 5351 TRIES 1`,
    `CHK 258 OK`.
  - Step/F 1444 / 1562 / 1573 / 1711, against 1444 / 1561 / 1573 / 1709
    (+0.0%, +0.1%, +0.0%, +0.1%). Combat AOT 1497 against 1495.
- `BENCH_SAMPLE=1` with the same flags in place of `MDRT_PROFILE=1`: BIN
  `3c2aa14e81eaeebf5e57768b6c916aec19259acff161175feb532133f99fd510`, High
  WRAM end `0x060F7080`, "Sampler map matches the second link".
  - In Mednafen default mode (`t8-samp-default.JGk1FU`) it shows the
    sampler's screen with `WRAM 20D29C91 INSNS 29947588` and `CHK 258 OK`.

## What the images do

- **`BENCH_CCR=n`** (0–3). In `bench_run`, after everything the image does
  once at boot (disc read, sound start, video setup):
  1. `bench_ccr_set(n)` applies the setting with interrupts masked, then
     purges the cache.
  2. The route runs.
  3. `bench_ccr_set(0)` restores the normal setting and purges.
  4. The report is drawn. Its title line ends `CCR <n>`.
  - The setting applies on the master only. Interrupt handlers run under it.
- **`BENCH_CCR_MATRIX=1`.** The route runs four times, settings 0 to 3.
  Before passes 1–3, `bench_matrix_reset` does the following:
  1. It pauses the per-VBlank INTBACK and waits two VBlanks.
  2. It restarts the sound CPU with `saturn_sound_start` (SNDOFF, SCSP
     init, SNDON), then resumes the INTBACK.
  3. It repeats main's set-up: `md_system_init`, `md_system_set_timing`,
     `m68k_set_aot`, `saturn_sound_connect`.
  4. It calls the new `saturn_video_reset`. That function clears the three
     tile stores and the conversion state (previous registers, dirty maps,
     NBG3 and display flags, the sprite command count) as
     `saturn_video_init` leaves them, and turns the display off.
  - The report hides the last frame's sprites, as the sampler's report does.
    It gives one line per setting, `C<n> <boot> <title> <stage1> <combat>
    <digest> OK|BAD<frame>`, then one line per setting with the
    instruction count, checks done and sound-CPU start tries.
- The two switches are mutually exclusive. Neither combines with
  `BENCH_SAMPLE`, `MDRT_PROFILE` or `BENCH_DUMP`, and both need
  `PORT_BENCH` (`#error`). `build.sh` refuses any `BENCH_CCR` other than
  0–3.

## Runs

Stock Mednafen 1.32.1, quiet profile, muted, North American region:
`tools/saturn/run_bench.sh BUILD local/mdrt/exp35/raw LABEL 90` (default
mode) and `MEDNAFEN_ARGS='-ss.dbg_cem full' tools/saturn/run_bench.sh BUILD
local/mdrt/exp35/raw LABEL 200` (full mode). The matrix image ran 300 s in
default mode and 900 s in full mode. Every full-mode `mednafen.log` shows
`CPU Cache Emulation Mode: Full`, and every default-mode log shows
`Data only`. Figures are Step/F in FRT/128 ticks for the windows boot (360
frames), title (740), stage1 (820) and combat (660), read from each run's
`report.png`.

Every run, in both modes, ends with `WRAM 20D29C91`, `INSNS 29947588` and
all 258 checks OK. The single images also show `CYCLES 330144588`, the same
VDP2 map digest, `TILES BAD 0` and `SOUND 5351 TRIES 1`. Every matrix pass
shows `SND 1`. **The cache setting changed no digest.**

### Matrix (`t8-matrix-default.jvCTcB`, `t8-matrix-full.BcterZ`)

| Setting | Default: boot / title / stage1 / combat | Full: boot / title / stage1 / combat |
| --- | --- | --- |
| C0 | 1370 / 1492 / 1511 / 1667 | 1833 / 2230 / 2256 / 2627 |
| C1 | 2301 / 2443 / 2491 / 2651 | 2798 / 3193 / 3247 / 3674 |
| C2 | 1776 / 1950 / 1953 / 2097 | 6851 / 7543 / 7559 / 8152 |
| C3 | 1446 / 1589 / 1609 / 1766 | 2233 / 2681 / 2673 / 2998 |

All four lines end `20D29C91 OK`, and every pass shows `INSNS 29947588 CHK 258`.

### Single images (`t8-ccr<n>-default.*`, `t8-ccr<n>-full.*`)

| Setting | Run (default, full) | Default: boot / title / stage1 / combat | Full: boot / title / stage1 / combat |
| --- | --- | --- | --- |
| 0 | `cmErCO`, `8A47g3` | 1369 / 1490 / 1513 / 1665 | 1826 / 2228 / 2259 / 2631 |
| 1 | `EJvI83`, `vnWo6A` | 2292 / 2433 / 2480 / 2639 | 2771 / 3176 / 3228 / 3657 |
| 2 | `AzPK9A`, `Gy8KRx` | 1774 / 1949 / 1953 / 2095 | 6847 / 7536 / 7552 / 8145 |
| 3 | `qEwHFn`, `49LF9v` | 1433 / 1571 / 1596 / 1745 | 2149 / 2648 / 2643 / 2991 |

### Change from setting 0, per window

Matrix (each pass against pass C0 of the same run):

| Setting | Default: boot / title / stage1 / combat | Full: boot / title / stage1 / combat |
| --- | --- | --- |
| C1 | +68.0% / +63.7% / +64.9% / +59.0% | +52.6% / +43.2% / +43.9% / +39.9% |
| C2 | +29.6% / +30.7% / +29.3% / +25.8% | +273.8% / +238.3% / +235.1% / +210.3% |
| C3 | +5.5% / +6.5% / +6.5% / +5.9% | +21.8% / +20.2% / +18.5% / +14.1% |

Single images (each against `BENCH_CCR=0` in the same mode):

| Setting | Default: boot / title / stage1 / combat | Full: boot / title / stage1 / combat |
| --- | --- | --- |
| 1 | +67.4% / +63.3% / +63.9% / +58.5% | +51.8% / +42.5% / +42.9% / +39.0% |
| 2 | +29.6% / +30.8% / +29.1% / +25.8% | +275.0% / +238.2% / +234.3% / +209.6% |
| 3 | +4.7% / +5.4% / +5.5% / +4.8% | +17.7% / +18.9% / +17.0% / +13.7% |

The matrix and the single images agree within 1.0% for settings 0–2 in both
modes. Setting 3 reads 0.8–1.2% higher in the matrix in default mode and
0.2–3.9% higher in full mode (boot 2233 against 2149). The matrix image's
code sits at different addresses from the single images' (its High WRAM end
is lower), and half the cache is more sensitive to how hot code and data
fall on cache sets. Placement as the cause is a **Hypothesis**.

## Which form ships

**The matrix image ships.** Every pass reproduces `20D29C91` with its 258
checks OK in both Mednafen modes. BIN
`08681db6deedda01a1c22ded399fa2b197dd578fe846c8b92acea0438f32d6df`.
The four single images are kept in their build folders as a fallback.

## Interpretation

Evidence tier: **Saturn emulator** (Mednafen 1.32.1, the images above).
Every statement about the console is a **Hypothesis** until the card runs.

Reading rules from the design, with settings numbered 0–3:

- if setting 1 is faster than normal, data is evicting code;
- if setting 2 is not much slower than normal, the cache already does
  little for code;
- setting 3 shows how sensitive the workload is to cache size.

Against the expectations:

- **Setting 1 is slower than normal in both modes**, by +59% to +68%
  (default) and +39% to +53% (full).
  - The default-mode cost is the data reads going to the bus alone, since
    code never uses the cache in that mode. In combat that is about 974
    ticks per frame (single images).
  - In full mode the same setting costs about 1,026 ticks per frame in
    combat. If giving code the whole cache had saved much, the full-mode
    cost would be clearly smaller than the default-mode cost. It is not.
  - **Reading: in Mednafen's model, data evicting code costs little; the
    data hits are worth far more** (Supported). Prediction met.
- **Setting 2 is about three times as slow in full mode** (+210% to +275%),
  above the expected 1.5–2.5 times. **Reading: the cache does a great deal
  for code in Mednafen's full model** (Supported).
- **Setting 2 is +26% to +31% slower in default mode. This disproves the
  expectation of no change.** The likely cause is the source detail above:
  Mednafen classes PC-relative literal loads as instruction accesses, so ID
  stops them from filling lines even in default mode. The translated code
  loads its constants and addresses from literal pools. The `MIX` rows used
  register-indirect loads only, so they could not show this. The
  explanation is **Supported** by source reading and not tested on its own.
- **Setting 3 costs +5% to +7% in default mode and +14% to +22% in full
  mode.** That is at or above the top of the expected range. **Reading:
  moderate sensitivity to cache size**, larger once code competes for the
  lines (Supported).
- **Setting 0 in full mode** reads 2631 ticks per frame in combat. The
  console read 2,664 for `SOR1-BENCH3` (EXP-0034), a 1.3% difference. This
  agrees with full mode being the closer predictor.

**Hypothesis for the console.** If the console behaves like Mednafen's full
mode, combat will be about +40% under setting 1, about three times as slow
under setting 2, and about +14% to +20% under setting 3. These are Mednafen
figures, not console predictions with a known error. Setting 2 depends on
how the SH7604 classes PC-relative loads (**Unknown**). A console setting 1
faster than normal would contradict Mednafen's model.

## Unknown

- The SH7604 manual's wording for OD, ID and TW, with section numbers.
- Whether the SH7604 treats PC-relative loads as instruction or data
  accesses for ID and OD.
- Why setting 3 reads up to 3.9% higher in the matrix image than in the
  single image.
