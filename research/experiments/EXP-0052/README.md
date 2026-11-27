# EXP-0052 — System-wide pre-console speedups (video conversion, native AOT profile, VDP/bus fast paths, direct sound bus)

2026-11-27, after [EXP-0051](../EXP-0051/README.md), ahead of a physical Sega
Saturn console run. **Confirmed, Host** for unit tests, replay, and whole-route
exact/transfer/bulk parity; **Confirmed, Saturn emulator (Mednafen 1.32.1)**
for all route benchmarks; **Hypothesis** for real-Saturn wall-clock cost (to be
measured on hardware next, given [EXP-0035](../EXP-0035/README.md) observed
real hardware running roughly 1.6× slower than Mednafen's full-cache mode on the
first game).

## Plan Critique (after EXP-0051)

At the end of `EXP-0051` (53 native routines), non-idle interpreted 68000
instructions in SoR2 had already fallen from ~7,179/frame to 309/frame in the
busy Street window (2401–3000). Continuing to rewrite tiny 1–10 insn/frame
68000 handlers had sharp diminishing returns because most of the remaining
frame budget lived outside 68000 instruction count:

1. **Saturn VDP1/VDP2 conversion (`Conv/F` = 630 in Street, 454 in Alley):**
   - `saturn_video.c` was uploading up to ~195 single 8×8 VDP1 sprite commands
     per frame in Street instead of packing tall multi-cell sprites vertically;
   - `sync_window` checked raw byte ranges (`win_bytes = 0x0E00` from
     `NTWB=0xD000`), false-matching `SATB=0xD400` and `HSCB=0xD800` on almost
     every frame;
   - `update_hs` rebuilt the 224-line hscroll table whenever `reg[11]` was `0`
     even when scroll offsets hadn't changed;
   - `read_vram_word` assembled two `uint8_t` loads + shifts instead of a
     big-endian SH-2 16-bit load.
2. **Stale AOT profile (`saturn/port/sor2_aot_profile.txt`):**
   2,503 of the 6,000 translated instruction slots in the shared profile
   belonged to code now handled natively (1,857 in the sound driver
   `$040060–$04291A`, plus sprite/player/enemy blocks), evicting ~790 live AOT
   entries from the 6,000-instruction budget and driving up `STEP` fallbacks
   and peak frames (`6,266` max in Alley).
3. **Host/SH-2 VDP & Bus dispatch overhead (`VDPW` = 497, `VDPD` = 184/51):**
   - `nat_w16`/`nat_w32` ignored `cpu->bus.quick_write16`, forcing every native
     VDP VRAM write (`$00385C`, `$003162`, etc.) through full bus dispatch;
   - `md_bus.c` (`md_z80_area_write8`, `md_line_index_now`) and `saturn_sound.c`
     used runtime integer `/` and `%` on SH-2;
   - `md_vdp.c` (`vdp_copy_words`, `md_vdp_data_write_vram`, `vdp_sync_sat_range`)
     copied byte-by-byte and scanned the SAT range even on disjoint writes.
4. **Sound driver bus-callback overhead (`40000` = 356, `40004` = 43 ticks/f):**
   With the Z80 not modeled in SH-2 sound emulation, every YM2612 poll, Z80
   busreq/RAM read, and PSG write inside `src/native/sor2/sor2_snd*.c` still
   dispatched through `nat_r8`/`nat_w8`/`nat_w16` indirect bus function
   pointers (~250–400 indirect calls/frame).

## Brainstormed Options & Tier Selection

- **Tier 1 (Implemented & verified here in four isolated commits):**
  1. `7d511a9` — **Saturn video fast paths (`saturn/port/saturn_video.c`):**
     vertical 8×(8×v\_cells) VDP1 column strips with zero-memset stack struct,
     actual visible window dirty scan bounds (`win_scan_rows`/`win_scan_bytes`),
     uniform and 8-line-cell hscroll caches, and `sv_u16_alias_t` big-endian
     VRAM reads.
  2. `aa2ebb0` — **Native-aware AOT profile (`saturn/port/sor2_aot_profile_natives.txt`):**
     2,116 live blocks traced with `NATIVES=1` plus non-music fallbacks from
     the base profile; wired automatically into `saturn/port/build.sh`,
     `tools/mdrt/sor2_parity.sh`, and `tools/saturn/sor2_bench_check.sh` when
     `NATIVES=1`. All translatable live entries fit in the 6,000-insn budget.
  3. `345a123` — **Bus reciprocals, aligned VDP copy, and `quick_write16`:**
     exact `dmulu.l` reciprocals in `src/mdrt/md_bus.c` (`/ 42`, `/ 3420`),
     table/subtraction in `saturn/port/saturn_sound.c`, 32-bit aligned
     `vdp_u32_alias_t` stream copies, disjoint SAT sync exit, and
     `vdp_u16_alias_t` word VRAM writes in `src/mdrt/md_vdp.c`, plus
     `nat_w16`/`nat_w32` fast path via `cpu->bus.quick_write16` in
     `src/native/native.h`.
  4. `e1c3b8d` — **Direct `fast_md` sound device helpers (`src/native/sor2/sor2_snd*.[ch]`):**
     inlined YM2612 busy calculation (`dmulu.l` `/ 42` reciprocal), Z80 busreq
     and Z80 RAM access, and direct PSG write via `cpu->bus.fast_md`
     (cleared in `tools/mdrt/run_mdrt.c` when `--bus-log` or memory access
     tracing wraps bus callbacks). An earlier attempt that skipped `ym_busy_mclk`
     polls under non-exact timing shifted frame V-Int phase around frame 190
     (`WRAM 3CE1334A` -> `D42370F3`); using `fast_md` keeps 100% bit-exact
     cycles, sound writes, and WRAM check tables.
- **Tier 2 (Reserve options if hardware test needs extra headroom):**
  1. Skip `sync_dirty_tiles` on non-pattern VRAM tables (`SATB`, `NTAB`, `NTBB`,
     `NTWB`, `HSCB`).
  2. Uncached Low WRAM (`0x20200000`) reads for one-shot VRAM/AOT copies to
     avoid unified-cache eviction.
  3. Slave SH-2 offload (`cpu_dual_notif_send`) for sound conversion or video
     conversion using idle sleep to avoid bus contention.
  4. Native strided VRAM column copy for `$003BE0`.
  5. Translating or natively handling remaining interpreter-fallback ops
     (`ABCD`, `SBCD`, `ORI`/`ANDI CCR`/`SR`).

## Mednafen Route Progression (Confirmed, Saturn emulator)

All images built with `GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1
TIMING=transfer PORT_SSHOFF=1 NATIVES=1` and run under Mednafen 1.32.1 with
`-ss.cart extram4`, muted (`-sound.volume 0`). Budget: `3,507` FRT `/128`
ticks/frame (`59.7275` Hz NTSC). All runs verified `INSNS 57501790`, `CYCLES
1151944191`, `WRAM 3CE1334A DONE`, `VDP2 MAPS 9C7EB20B`, `TILES BAD 0`, `VSEQ
811C9DC5`, `SOUND 5351 TRIES 1`, `CHECKS 900 ALL OK`.

### Builds

| Tag | Commit | `.text` | High WRAM end | `.bin` SHA-256 (prefix) |
| --- | --- | ---: | --- | --- |
| `SOR2-T2S-NAT53` (Baseline) | `EXP-0051` | 629,072 | `0x060DD6F0` | `8e6a99c6` |
| `SOR2-EXP52-VID` (Step 1) | `7d511a9` | 629,744 | `0x060DD6F0` | `20780755` |
| `SOR2-EXP52-PROF1` (Step 2) | `aa2ebb0` | 628,704 | `0x060DC6F0` | `57a1a9ca` |
| `SOR2-EXP52-VDP` (Step 3) | `345a123` | 633,184 | `0x060DDEF0` | `1da15f7e` |
| `SOR2-EXP52-SND` (Step 4) | `e1c3b8d` | 636,848 | `0x060DE6F0` | `7e486b4e` |

### Full SH-2 cache (`-ss.dbg_cem full`): `Step/F` / `MAX` / `Conv/F` / `VB`

| Window (frames) | `EXP-0051` Base | Step 1 (`VID`) | Step 2 (`PROF1`) | Step 3 (`VDP`) | Step 4 (`SND`) |
| --- | --- | --- | --- | --- | --- |
| Boot & menus (2,400) | 2233 / 22198 / 137 / 2660 | 2233 / 22243 / 80 / 2660 | 2204 / 21606 / 79 / 2651 | 2189 / 21410 / 79 / 2651 | **2117 / 21555 / 80 / 2649** |
| Crowded street (600) | 2804 / 5969 / 630 / 628 | 2801 / 6043 / 296 / 603 | 2800 / 5896 / 294 / 602 | 2753 / 5768 / 290 / 601 | **2610 / 5592 / 298 / 600** |
| Stage (3,000) | 2405 / 7613 / 276 / 2992 | 2400 / 7718 / 121 / 2995 | 2411 / 7549 / 120 / 2997 | 2395 / 7395 / 120 / 2998 | **2244 / 6846 / 125 / 3000** |
| Quieter fight (600) | 2150 / 4020 / 139 / 600 | 2146 / 3962 / 74 / 600 | 2158 / 3987 / 74 / 600 | 2141 / 3996 / 74 / 600 | **2007 / 3294 / 74 / 600** |
| Stage (1,800) | 2489 / 7560 / 323 / 1806 | 2485 / 7699 / 164 / 1800 | 2489 / 7447 / 164 / 1800 | 2452 / 7296 / 164 / 1800 | **2320 / 7050 / 165 / 1800** |
| Alley (600) | 2748 / 6266 / 454 / 599 | 2740 / 6343 / 196 / 599 | 2735 / 4927 / 195 / 600 | 2678 / 4910 / 196 / 600 | **2528 / 3958 / 200 / 600** |

In full-cache mode, Step 4 brings **every gameplay segment to 100% frame pacing**
(exact `600 / 3000 / 600 / 1800 / 600` V-Blanks, zero overrun frames in Street),
cutting total Street frame cost (`Step + Conv`) from `3,434` ticks (`97.9%` of
`3,507`) down to `2,908` (`82.9%`), and Alley from `3,202` (`91.3%`) to `2,728`
(`77.8%`).

### Default SH-2 cache: `Step/F` / `MAX` / `Conv/F` / `VB`

| Window (frames) | `EXP-0051` Base | Step 1 (`VID`) | Step 2 (`PROF1`) | Step 3 (`VDP`) | Step 4 (`SND`) |
| --- | --- | --- | --- | --- | --- |
| Boot & menus (2,400) | 1857 / 20824 / 134 / 2652 | 1857 / 20824 / 74 / 2652 | 1832 / 20746 / 74 / 2646 | 1811 / 20744 / 74 / 2645 | **1761 / 20740 / 74 / 2645** |
| Crowded street (600) | 2102 / 4611 / 614 / 600 | 2102 / 4612 / 289 / 600 | 2097 / 4475 / 289 / 600 | 2042 / 4433 / 288 / 600 | **1940 / 4306 / 290 / 600** |
| Stage (3,000) | 1805 / 5957 / 275 / 3000 | 1805 / 5956 / 119 / 3000 | 1806 / 5798 / 119 / 3000 | 1788 / 5773 / 119 / 3000 | **1679 / 5366 / 120 / 3000** |
| Quieter fight (600) | 1622 / 3137 / 132 / 600 | 1623 / 3138 / 66 / 600 | 1623 / 3147 / 66 / 600 | 1605 / 3148 / 66 / 600 | **1508 / 2575 / 66 / 600** |
| Stage (1,800) | 1870 / 5894 / 318 / 1800 | 1870 / 5894 / 159 / 1800 | 1866 / 5673 / 159 / 1800 | 1828 / 5635 / 159 / 1800 | **1734 / 5479 / 161 / 1800** |
| Alley (600) | 2061 / 4777 / 442 / 600 | 2061 / 4780 / 195 / 599 | 2051 / 3928 / 196 / 600 | 1989 / 3881 / 199 / 600 | **1883 / 3082 / 201 / 600** |

### Alley Profiler Breakdown (`MDRT_PROFILE=1`, full cache, ticks/frame)

| Slot | `NAT53-PROF` (Base) | `PROF1P` (Step 2) | `VDPP` (Step 3) | `SNDP` (Step 4) |
| --- | ---: | ---: | ---: | ---: |
| `FRAME` | 2971 | 2923 | 2801 | **2635** |
| `AOT` | 2342 | 2297 | 2177 | **2006** |
| `STEP` (calls/f) | 392 (19) | 389 (18) | 387 (18) | **386 (18)** |
| `VDPW` (calls/f) | 497 (82) | 481 (82) | 309 (27) | **310 (27)** |
| `VDPD` (ticks/calls) | 184 / 51 | 169 / 51 | 30 / 5 | **30 / 5** |
| `DMA` (ticks/calls) | 204 / 2 | 203 / 2 | 193 / 2 | **194 / 2** |
| `NATIV` (total) | 1772 | 1726 | 1614 | **1442** |
| `40000` (music) | 356 | 345 | 378 | **224** |
| `40004` (SFX) | 43 | 43 | 45 | **29** |

## Host Verification (Confirmed, Host)

- `./invenv.sh python -m pytest -q`: 278 passed (covers `tests/c/test_md_vdp.c`
  and `tests/c/test_md_bus.c` added in Step 3).
- `ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES="native forced"
  REPLAY_EVERY=30 REPLAY_MAX=64 tools/mdrt/replay.sh 40000`: 64/64 exact
  (`mean abs error 0.00, max error 0, unsupported 0 different 0`).
- `NATIVES=1 tools/mdrt/sor2_parity.sh`: `PARITY OK` in `exact` (including
  `native_parity.sh`: `NATIVE PARITY OK`, `cycles: plain 1190347262, native
  1190347269`, `sound writes: plain zram_w=8636 ym_w=193470 psg_w=48384, native
  zram_w=8636 ym_w=193470 psg_w=48384`), `transfer` (`58614689 insns,
  1190346073 cycles`), and `bulk` (`58614738 insns, 1190346068 cycles`).
- `NATIVES=1 tools/saturn/sor2_bench_check.sh`: byte-identical `final WRAM
  3CE1334A` (`57501790 insns, 1151944191 cycles`, `git diff --exit-code
  saturn/port/bench_check_sor2_transfer_natives.inc` exited 0).
- Step 1 SoR1 visual/parity check (`route_parity.sh --combat` exact & transfer:
  `PARITY OK`; Mednafen full-cache `BENCH_VERIFY=1` SoR1: `2580 FRAMES`, `WRAM
  20D29C91 DONE`, `TILES BAD 0`, `CHECKS 258 ALL OK`).
