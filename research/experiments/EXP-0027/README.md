# EXP-0027 — Absolute frame pacing with bounded catch-up

PORT-001, 2026-11-25. Confirmed on the Saturn emulator. Source, SDK, host,
NA BIOS, cold reset, route and timing fields are as in
[EXP-0025](../EXP-0025/README.md) and [EXP-0026](../EXP-0026/README.md).
Mednafen 1.32.1, quiet profile, `-sound.volume 0`. One refresh is 3,507
FRT/128 ticks.

## Where the last refreshes went

After EXP-0026 every route window ran at 98.2–100.0%. A window's speed is its
frame count divided by the refreshes it used, so each missing tenth of a
percent is a burst frame that took more than one refresh. The final 2,580-frame
dump (`EXP-0026/raw/final2580b.PZz3AY`) has about 40 such frames. A
profiled 1,920-frame build (`MDRT_PROFILE=1`, build
`build/saturn-sor1-bench.UW89xX`, raw `prof.UKFp4V`) joined with host
`run_mdrt --frame-stats` counts and host instruction traces of each burst
frame shows these causes:

| Frames | Cause | Cost |
| --- | --- | --- |
| 1, 56, 64, 289, 464, 632, 1304 | 64 KiB VRAM fill (`vdpw` slot), while the 68000 polls DMA busy at `0x7FE4` | 3,894–7,936 ticks in the fill |
| 289, 1304 | Sound driver initialisation: about 400 YM2612 register writes through `0x731FA` | about 6,000 ticks |
| 1325–1327, 1317, 307 | Bit-stream decoder at `0x8394`, copy loop at `0x8622` | 0.42 ticks per instruction (normal 0.24) |
| 307, 379, 1317, 1325 | 7,000–10,000 VDP data port writes in active display | 4,000–6,000 ticks |
| 80, 324, 380, 469, 1358 | Video conversion of a scene change | 4,100–8,400 ticks |
| 1974, 2352, 2554 | `step + conv` just over one refresh | 3,600–3,900 ticks |

The guest VRAM copy is in Low WRAM. A fill that changes nothing costs about
3,900 ticks to read 64 KiB, and one that changes most tiles costs about 7,900.

The pacing code also lost time. It re-based its schedule after each wait.
When a frame was predicted in time but its conversion ran past the VBlank,
the wait lasted a second refresh, and that refresh was lost. Frames 1974,
2352 and 2554 each recorded 7,015 ticks for 3,600–3,900 ticks of work. A late
frame could also catch up by only one refresh. A three-refresh burst
therefore lost two refreshes, even though the average frame used less than
half a refresh.

## Hypothesis

If pacing keeps an absolute schedule and lets late frames run back to back
for up to six refreshes, the bursts are repaid within each window. The game
then keeps full speed, and only the display drops frames.

## Change

`saturn/port/main.c`: on the in-time path, `pace_present` now advances `due`
by one after the wait. Previously it re-based `due` from the current VBlank
count. Both the in-time and late paths call `pace_limit_debt`, which allows
a debt of up to `PACE_MAX_DEBT = 6` refreshes (100 ms). Before, the late path
allowed one refresh. The emulation, conversion and drop rules are unchanged.

## Method

```sh
raw=research/experiments/EXP-0027/raw
PORT_BENCH=1 BENCH_DUMP=1 BENCH_PACED=1 BENCH_COMBAT=1 ./saturn/port/build.sh
tools/saturn/run_bench.sh build/saturn-sor1-bench.a2loxe "$raw" debt 110
./invenv.sh python -m tools.saturn.bench_dump summary "$raw"/debt.*/sav/*.bkr
./saturn/port/build.sh
FRAME_TIMES="20 32 44" tools/saturn/run_bench.sh build/saturn-sor1.XU8wtx "$raw" playable 50
./invenv.sh pytest -q
```

Combat benchmark ISO SHA-256
`fa1f52f94cf4f07875d6f329a96aa80ef9e36d84e3ae1cdbf478a1c2139b5b49`, BIN
`5125e2d8e9527bc7d982df857953eb619eb17483eb60f70c32dd553a5fe98d85` (High
WRAM end `0x060F1EF0`). Playable ISO
`298e57a69722f4df7463fbfabf384b58db43551a6fbb8e3eaf13cde05c6a3cf7`, BIN
`b8c2a9315dd2f1aacf38411f2782a9c005140c9d1818f6fb8b03d8e2b36432fa` (High
WRAM end `0x060EDF00`).

## Result

Confirmed. The run (raw `debt.yBPwuB`) ended at 29,947,588 instructions and
330,144,588 cycles. It matched the reference WRAM `20D29C91` and VDP2
`61F5428E`, with 0 tile-store mismatches. The emulation is unchanged: only the
Saturn-side wait policy changed.

| Window | EXP-0026 final | EXP-0027 | Unrounded | Frames shown (before → after) |
| --- | ---: | ---: | ---: | ---: |
| boot 1–360 | 99.4% | **100.2%** | 100.202% | 351 → 348 |
| title 361–1100 | 99.7% | **100.0%** | 99.996% | 729 → 727 |
| stage1 1101–1920 | 99.9% | **100.0%** | 99.997% | 808 → 807 |
| load 1304–1357 | 98.2% | **100.0%** | 99.995% | 47 → 46 |
| busy 1693–1808 | 100.0% | **100.0%** | 99.998% | 115 → 115 |
| combat 1921–2580 | 99.5% | **100.0%** | 99.998% | 658 → 656 |

The 0.002–0.005% left in each paced window is less than 0.2 ticks per frame.
That is consistent with the true refresh period being slightly longer than
the 3,507-tick constant, not with a lost refresh: one lost refresh in the
54-frame load window would show as 98.2%. Boot reads above 100% because it
repays debt from frames before its first measured frame. `pytest` passed
98 tests. In muted Mednafen, the playable image showed clean opening cityscape
and narration captures at 20, 32 and 44 s (raw `playable.73Qmo5`).

## Counting refreshes by VBlank

The tick-based speed divides each window's FRT total by 3,507. On-time frames
in the `debt` run measured 3,507 ticks 2,179 times, 3,508 ticks 258 times and
3,506 ticks 18 times. That is a mean of about 3,507.09 ticks, so a perfectly
paced window reads about 99.997%. To measure the refreshes exactly,
non-profiled `BENCH_DUMP=1` builds now write `SBD4` dumps. Each frame record
ends with the number of VBlank-in interrupts since the previous frame ended.
`bench_dump summary` reports a window's speed as frames divided by the sum of
those counts, and also prints the tick estimate. Profiled builds keep `SBD3`,
because nine fields for 1,920 frames do not fit in backup RAM.

```sh
PORT_BENCH=1 BENCH_DUMP=1 BENCH_PACED=1 BENCH_COMBAT=1 ./saturn/port/build.sh
tools/saturn/run_bench.sh build/saturn-sor1-bench.Qb1LiN "$raw" vblank 110
./invenv.sh python -m tools.saturn.bench_dump summary "$raw"/vblank.*/sav/*.bkr
```

ISO SHA-256 `e76be38e9ec1ab64dd4cdcd9e2a52fc029feb44bffc810a7beb93fa3a3f2312b`,
BIN `30c97eaae3112a773f4704c8edbdc0222a3925a751579a8af79c3c094e1a88ff`
(High WRAM end `0x060F36F0`). The run (raw `vblank.FHgIq9`) matched the
reference totals, with 0 tile-store mismatches:

| Window | Frames / VBlanks | Speed | Tick estimate | Shown |
| --- | ---: | ---: | ---: | ---: |
| boot | 360 / 360 | **100%** | 100.206% | 348 |
| title | 740 / 740 | **100%** | 99.999% | 727 |
| stage1 | 820 / 820 | **100%** | 100.001% | 808 |
| load | 54 / 54 | **100%** | 99.999% | 47 |
| busy | 116 / 116 | **100%** | 100.001% | 115 |
| combat | 660 / 660 | **100%** | 100.001% | 656 |

Every window used exactly one refresh per frame. The tick estimates fall
on both sides of 100%, so the residue in the `debt` run was the constant's
rounding, not lost time. Boot's tick estimate is high because its first
frame starts during the VBlank interval before the route. 99 tests pass.

## Known-fill tiles

Hypothesis: a 64 KiB VRAM fill is slow because it reads every Low WRAM tile
before it writes. Remembering which tiles hold a single byte would let a fill
skip those tiles or overwrite them without reading.

`md_vdp_t` gains `mixed_tiles` (a 2,048-bit map) and `fill_byte` (one byte per
tile). Every site that marks a tile dirty because its bytes changed now calls
`vdp_tile_changed`, which also marks the tile mixed. A fill does one of these
for each tile:

- It skips a 1 KiB block when all 32 tiles in it are known to hold the fill
  byte.
- It overwrites a tile known to hold a different byte without comparing.
- It compares an unknown tile as before.

Sprite-table tiles now take the whole-tile path, followed by
`vdp_sync_sat_range`. Before, they took the per-byte path. Reset zeroes VRAM,
so every tile starts known as `0x00`.

`tests/c/test_md_vdp.c` checks the change. It runs 1,500 random fills, port
writes and DMA copies against a byte model. After each operation it checks
VRAM, that every changed tile is dirty, and the sprite table cache. A mutant
without the sprite-table resync fails the test. The original code marks a
tile dirty when only a fill's first word differs. That is harmless, and the
test allows it.

| Frame | Before (step ticks) | After |
| ---: | ---: | ---: |
| 1 | 4,665 | 997 |
| 56 | 5,890 | 2,223 |
| 64 | 6,146 | 2,475 |
| 289 | 11,065 | 7,434 |
| 464 | 8,690 | 5,617 |
| 632 | 5,037 | 1,428 |
| 1304 | 7,907 | 4,552 |

Frames 1, 56, 64 and 632 now fit in one refresh. Frame 464 still rewrites
most of its tiles. Displayed frames rose to boot 352/360, title 729/740,
stage1 809/820 and load 48/54. Combat stayed at 656/660. Each window still
used exactly one VBlank per frame (raw `fill2.ZcIS1Y`, build
`build/saturn-sor1-bench.PXlxZz`, ISO SHA-256 `edf397ae300f77dc142c60397bf6d0d807d370f7d129b32adfd097caaac5266b`, BIN `3757c2049772dcf5c67b2770afaf0ad0c327919708e1147ba2fc819959814da7`). Host parity passed on both routes. The
lockstep `BENCH_VERIFY=1` run (raw `verify.Sil1ec`) matched the reference,
with 0 tile-store mismatches and frame digest `283C8AA5`, so the video output
is identical on every frame.

## Native YM2612 register writes at their call sites

Hypothesis: the sound driver's register writes are slow because each call
leaves its translated region twice. The JSR target and the RTS are in
another region, and each memory-mapped access goes through the generic bus
helpers. Running each call natively where it is made should remove that
cost.

Profiling found the cost here. Frame 289 spends about 6,000 ticks in the
routines at `0x731FA`–`0x732D2`, about 1 tick per instruction against the
usual 0.24. The four combat overruns (1974, 2352, 2494 and 2554) call them
90–180 times more than their neighbours do.

`tools/m68k/aot_kernels.py` now recognises a `JSR d16(PC)` to one of five
entries:

| Entry | Name | What it does |
| --- | --- | --- |
| `0x73298` | BUS | Requests the Z80 bus and waits for the grant and the YM2612 |
| `0x73206` | R1 | Part I register and data write |
| `0x731FA` | R2 | Part I or II, chosen by bit 2 of `1(A3)` |
| `0x73286` | BUS+R1 | BUS, R1, then releases the bus |
| `0x7326E` | CHK+R2 | Unless bit 0 of `(A3)`: BUS, R2, then releases the bus |

The driver bytes must match SHA-256
`f45634a900dbbd6bf9ba4e2688065e9aa16c26aefbdbc581b8adfdff871ea0f5`.
`aot_recomp` starts a block at each such call site. The kernel
(`tools/m68k/kernels/ym_driver.h.inc`) first checks that nothing can stop
it partway, before any side effect:

- at least 3,000 cycles remain in the slice;
- interrupts are taken only between runs, and no break is pending;
- the stack and `A3` point into work RAM;
- the Z80 retry flag at `0xA01FFD` is clear.

It then runs every instruction in order, as the translated code would:

- the refresh delay at the start of the instruction;
- the Z80 bus wait, which is also when the access happens;
- the instruction's cost;
- its flags, using the same helpers;
- the work RAM stack writes, YM busy time, and Z80 RAM and YM write
  counters.

Execution then continues at the return address in the same region. The
kernel returns its counters by value. A first version passed `&cyc`, which
spilled the region's counters to memory and added 18 KiB, so the image
overflowed High WRAM. The final image is 6 KiB larger (High WRAM end
`0x060F56F0`).

On the 2,580-frame host route the kernel ran 14,174 times. Host parity
passed on both routes: CPU, work RAM and picture digests were identical to
the interpreter. The Saturn run (raw `ym.Me02u0`, build
`build/saturn-sor1-bench.fxpaHH`, ISO SHA-256 `937ef2ea6c31e8bed9fb5483ea368ec437cf0cfb634dcb9342026d51548f30d2`, BIN `4a4ec827b5b827088bbc58746c10f454678797dc510d9e6a1095abb128ab48f1`)
matched the reference totals, with 0 tile mismatches.

| Frame | Step before | Step after | Whole frame before | Whole frame after |
| ---: | ---: | ---: | ---: | ---: |
| 289 | 7,434 | 5,397 | 7,719 | 5,668 |
| 2352 | 3,009 | 2,432 | 7,015 | 3,507 |
| 2494 | 3,509 | 2,790 | 3,900 | 3,507 |
| 2554 | 3,206 | 2,626 | 7,015 | 3,507 |
| 2354 | 4,137 | 3,416 | 4,561 | 3,862 |
| 1974 | 2,322 | 2,197 | 7,015 | 7,016 |

Total 68000 step time fell 4.8% (3,909,633 to 3,721,610 ticks). No combat
frame's emulation now exceeds a refresh. Frames shown: boot 353/360, title
732/740, stage1 808/820, load 47/54, busy 115/116 and combat 658/660. Each
window still used one VBlank per frame. Frame 1974 now misses by about 7
ticks, with a 1,317-tick conversion.

## Where video conversion time goes

A temporary instrumented build timed the three conversion phases on the
1,920-frame route. It was not committed; raw `phase.*`. Over all shown
frames, nametables took 52,442 ticks, tiles 43,080 and sprites 30,023. The
largest conversions are nametable rewrites on the frame that turns the
display back on after a load:

| Frame | Conversion | Maps | Tiles | Sprites |
| ---: | ---: | ---: | ---: | ---: |
| 324 | 8,363 | 8,296 | 52 | 6 |
| 80 | 6,135 | 6,095 | 26 | 6 |
| 1358 | 5,714 | 5,693 | 6 | 6 |
| 468 | 5,180 | 5,075 | 87 | 10 |
| 380 | 4,155 | 3,853 | 289 | 6 |
| 664 | 2,655 | 2,634 | 7 | 5 |

A host register log shows that register 1 changes to `0x74` (display on) at
each of these frames, and the plane bases stay the same. While the display
is off, the port only collects dirty map chunks. Frame 324 also follows a
plane size change (register 16) at frame 292.

## Negative result: converting maps while the display is off

Hypothesis: while the display is off, convert dirty plane chunks in the time
each frame has left. The frame that turns the display on would then have
little left to convert. The change had these parts:

- A per-chunk loop with a time limit.
- A separate record of the plane-layout registers that the maps hold, so
  blank frames could adopt a new layout.
- A spare-time budget from pacing, left out of the conversion time used to
  predict lateness.
- A frame digest that counts maps and scroll tables only while they are
  shown.

The change was saved as `local/mdrt/exp27/ahead-of-time.patch` and not
committed.

Output was equivalent. The lockstep `BENCH_VERIFY=1` incremental build and
the `VIDEO_FULL_SYNC=1` build both gave frame digest `CC2C4631`, with 0 tile
mismatches. Raw `verify-inc.XOW7J6` and `verify-full.m6XomI`.

Speed did not improve. Raw `ahead.nDEYjL`, build
`build/saturn-sor1-bench.6dvPEU`. Every window still used one VBlank per
frame, but 30 frames were dropped against 29 in the `ym` run:

| Frame | Conversion before | After |
| ---: | ---: | ---: |
| 664 | 2,653 | 30 |
| 1358 | 5,710 | 691 |
| 324 | 8,357 | 9,386 |
| 80, 380, 468 | unchanged | unchanged |

During frames 310–323, the port spent about 1,100 ticks per frame on early
conversion, about 15,000 ticks in total. Frame 324 still had more left to
convert than the original whole conversion. The game rewrites the same
nametable areas several times while the screen is blank, so early work
converts states that are then overwritten. Frames 80, 380 and 468 turn the
display on with no idle blank frames before them. Frame 311 overran its
VBlank because its spare time was estimated from the previous frame's
conversion cost. That dropped frame 314, and frame 329 dropped as a knock-on.

The code was reverted. It helps only when the maps are written once and the
display turns on several idle frames later. The remaining conversion cost is
mostly throttled VDP2 writes during active display. Moving it off the master
SH-2 is still untried: [known unknowns](../../../docs/known_unknowns.md).

## Remaining uncertainty

- The burst frames are no faster. They now cost dropped displayed frames:
  2–3 per window, 1–2% of each window. The causes in the table above remain
  candidates for per-frame work, chiefly the VRAM fill (a per-tile
  known-fill summary would avoid the Low WRAM read) and the YM2612 write
  routine.
- A sustained overrun of more than six refreshes is still slow by its
  excess. No route window reaches the limit.
- The policy keeps game time locked to the display, as audio output will need
  once DAC playback reaches the SCSP. It has not been checked on physical
  hardware.
