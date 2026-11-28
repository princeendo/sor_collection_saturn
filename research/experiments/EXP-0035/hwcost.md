# `HW-COST`: SH-2 cost microbenchmarks (EXP-0035)

This section belongs in the EXP-0035 record. It covers the standalone
`HW-COST` image, which measures what the master SH-2 pays to fetch code,
read and write data, and store to the B-bus. The same BIN ran in Mednafen
1.32.1 in its default cache mode, in Mednafen with full cache emulation
(`-ss.dbg_cem full`), and in Emir 0.4.0. The console column comes from
the same BIN on the console (2026-11-28, see "Console").

The port runs 1.4–1.7 times slower on the console than Mednafen's default
timing predicts ([EXP-0034](../EXP-0034/README.md)).
[EXP-0039](../EXP-0039/README.md) read how both emulators time the cache.
This image measures the costs themselves.

## Image

- Source: `saturn/hwcost/` (`main.c` holds setup, the row table and the
  two screens; `rows.c` holds the measured loops, the timing harness and
  the text formatting). Host tests: `tests/c/test_hwcost_format.c`, run by
  `tests/unit/test_mdrt_c_suite.py`.
- Product ID `T-99901G` (Yaul's default), title `SATURN HW COST EXP-0035`.
  There is no cartridge or other input data. The image builds from the
  repository alone.
- At boot the image runs every row once, with interrupts masked
  throughout, before the text screen is set up.
- Screen 1/2 shows SH-2 cycles per unit with two decimals. Screen 2/2 shows
  a state line, then each row's total FRT ticks, its empty-loop ticks and
  its largest chunk in ticks. Any pad 1 button switches screens. They also
  switch by themselves every 300 VBlanks (about 5 s).

### Hardware state during the rows

`main.c` sets this state up before the first row. Interrupts stay masked
from the first row to the last, so nothing changes it while the rows run.
It applies to every row; the B-bus rows (`WR VDP2`, `WR VDP1`, `WR SND`)
depend on states 1–3, and every WRAM row on state 4.

1. **Sound CPU off.** `smpc_smc_sndoff_call()` sends `SNDOFF`. The SDK
   waits for the SMPC to clear SF before writing the command, and again
   afterwards, so the call returns only once the SMPC has finished it. The
   sound CPU stays off after the rows, because sound RAM then holds the
   `WR SND` garbage.
2. **VDP1 idle.** `vdp1_env_stop()` (SDK) writes 0 to TVMR, FBCR and PTMR,
   so there is no plot trigger. It also writes ENDR, which ends any plot
   in progress. Two VBlanks then pass (below) before the rows start.
   Afterwards `vdp1_env_default_set()` gives VDP1 back the SDK's default
   environment.
3. **VDP2 display off.** `user_init` calls `vdp2_tvmd_display_clear()`.
   That only clears TVMD.DISP in the SDK's shadow registers (checked in the
   disassembly). `main` then calls `vdp2_sync(); vdp2_sync_wait();` twice,
   which commits the shadow registers, TVMD included, to VDP2 at a VBlank.
   The display is switched back on only after the rows, when the text
   screen is set up. The rows write VDP2 VRAM bank B0 at `0x25E40000`,
   before the text screen exists.
4. **Slave SH-2 off.** `smpc_smc_sshoff_call()` sends `SSHOFF`, which
   completes the same way as `SNDOFF`. The slave is never restarted. Adding
   it changed many Mednafen rows by up to 20%, while Emir's non-`HOT` rows
   did not change (see "Earlier builds"). So in Mednafen the slave was not
   idle before.

The state line reads TVMD (`TV`) and VDP1's EDSR (`ED`) once before the
first row and once after the last, then shows OREG31 after `SNDOFF` (`SN`)
and after `SSHOFF` (`SS`), all in hex:
`TV before after ED before after SN oreg31 SS oreg31`. All three emulators
show `TV 0000 0000 ED 0000 0000 SN 07 SS 03`. DISP (bit 15) reads
0 before and after the rows. EDSR's plot-end flags (CEF, BEF) are 0
before and after, so no plot completed while the rows ran. Whether TVMD
can be read back on the console is not established, so the console's
TVMD value is a check on the readback, not proof of the state.

An earlier attempt waited for a frame boundary by polling TVSTAT for
VBlank-out after the display commit. It hung in Mednafen, consistent with
Yaul's own `vdp2_tvmd_vblank_in_next_wait`, which skips that wait when DISP
is clear. The VBlank-interrupt-driven sync replaced it.

## Measurement rules

- The FRT runs at clock/8: one tick is 8 SH-2 cycles.
- Each row runs in chunks. Before a chunk the counter is set to 0 and
  `FTCSR.OVF` and `CCLRA` are cleared. A chunk that reads more than 60,000
  ticks, or that sets `OVF`, makes the row show `OVF`. The largest chunk
  in any run of the current build was 16,400 ticks (`CODE LO`, Mednafen
  full).
- When the empty version takes as long as the row or longer, the row shows
  `NEG` instead of a figure.
- Compare configurations on the same BIN only. Earlier builds moved some
  Mednafen figures by up to about 10% when only code and data addresses
  shifted (see "Earlier builds").
- Before each row the cache is set to four-way with both replacements
  enabled (`cpu_cache_way_mode_set(CPU_CACHE_MODE_4_WAY)`), then the row's
  own setting is applied and the cache purged. The row's empty version runs
  first. The cache is purged again, then the row runs. Afterwards the
  normal setting is restored and the cache purged.
- The `HOT` rows (`CODE HOT`, `RD HI HOT`, `RD LO HOT`, `WR32 HI HOT`,
  `WR32 LO HOT`) make one untimed chunk's worth of calls after each purge,
  for the empty version and for the row. Their timed chunks therefore see
  the block (or loop line) already in the cache and measure hits only.
- Result = (row ticks − empty ticks) × 8 ÷ units, rounded to 0.01.
- The empty version makes the same calls with the same loop control but
  does no measured work: the same `dt`/`bf` (and `add` of the pointer) loop
  for data rows, the `dt`/`bf` loop for `CODE HOT`, an immediate return for
  `CAL LOOP`, and the run's own closing `rts` for the code runs.
- Every hand-written loop is assembly, starts on a 16-byte line and has its
  loop label at its entry.

## Rows

| Label | What runs | Chunks | Unit (count) |
| --- | --- | --- | --- |
| `CAL LOOP` | `1: dt r5; bf 1b`, 25,000 iterations per chunk | 4 | iteration (100,000) |
| `CODE HOT` | `1: add #1,r0` ×4; `dt r5; bf 1b` (12 bytes inside one 16-byte line), 4,096 iterations, after one untimed warm-up pass | 1 | `add` (16,384) |
| `CODE HI` | 16,384 `add #1,r0` straight, then `rts; nop`, in High WRAM (32 KiB `.bss` buffer), one pass per chunk | 8 | instruction (131,072) |
| `CODE HI CT` | The same run called through its `0x20000000` address | 1 | instruction (16,384) |
| `CODE LO` | The run copied to Low WRAM `0x00220000` | 8 | instruction (131,072) |
| `CODE LO CT` | Low WRAM run through `0x20220000` | 1 | instruction (16,384) |
| `RD HI SEQ` | `mov.l @(disp,r4),rN` ×16 per 64 bytes, 16 KiB per chunk over a 64 KiB High WRAM buffer | 4 | read (16,384) |
| `RD HI HOT` | The same loads over the first 1 KiB, 16 times per chunk, after one untimed warm-up chunk | 4 | read (16,384) |
| `RD LO SEQ`, `RD LO HOT` | As above at Low WRAM `0x00230000` | 4 | read (16,384) |
| `RD HI CT`, `RD LO CT` | `SEQ` through the cache-through addresses | 4 | read (16,384) |
| `WR32 HI SEQ`, `WR32 HI HOT`, `WR32 LO SEQ`, `WR32 LO HOT` | `mov.l r0,@(disp,r4)` ×16 per 64 bytes, shaped as the reads (`HOT` with the warm-up chunk) | 4 | store (16,384) |
| `WR8 HI SEQ`, `WR8 LO SEQ` | `mov.b r0,@(disp,r4)` ×16 per 16 bytes, 4 KiB per chunk over 64 KiB | 16 | store (65,536) |
| `WR VDP2` | `mov.w r0,@(disp,r4)` ×16 per 32 bytes, 8 KiB per chunk, VDP2 VRAM `0x25E40000`; display off (state 3) | 4 | store (16,384) |
| `WR VDP1` | As `WR VDP2` at VDP1 VRAM `0x25C40000`; VDP1 stopped, PTMR 0 (state 2) | 4 | store (16,384) |
| `WR SND` | As `WR VDP2` at sound RAM `0x25A10000`; sound CPU off (state 1) | 4 | store (16,384) |
| `MIX NORM` | A second 32 KiB High WRAM run whose every 16th instruction is `mov.l @(disp,r4),r1`, stepping through a 64-byte block; normal cache | 8 | instruction (131,072) |
| `MIX OD` | The same with data replacement disabled (`cpu_cache_repl_disable(CPU_CACHE_TYPE_D)`) | 8 | instruction (131,072) |
| `MIX ID` | The same with instruction replacement disabled (`CPU_CACHE_TYPE_I`) | 8 | instruction (131,072) |

`CODE HOT` departs from the plan's "16-byte loop": 16,384 is a power of
two and a 16-byte loop holds at most six `add`s, so the loop holds four
`add`s and its control in 12 bytes of one line.

### Calibration loop

The `hwcost_cal` routine as linked (`saturn-hwcost.dis`):

```text
06004080 <_hwcost_cal>:
 6004080:	45 10       	dt	r5
 6004082:	8b fd       	bf	6004080 <_hwcost_cal>
 6004084:	00 0b       	rts
 6004086:	00 09       	nop
```

`CAL LOOP` should read 4.00 if `dt` takes 1 cycle and a taken `bf` 3,
with the loop's line in the cache. Both emulators' instruction tables give
those figures ([EXP-0039](../EXP-0039/README.md) cites Ymir's `BT` taken
= 3), and all three runs read 4.00. The console reads 4.00 too
(**Confirmed, Console**).

## Build and run

From the worktree or repository root, with Docker running:

```sh
./saturn/hwcost/build.sh
```

The script prints its build folder. The figures below came from
`build/saturn-hwcost.bomeEz`.

| File | SHA-256 |
| --- | --- |
| `saturn-hwcost.iso` | `9b02a79fcda548300edbfd39380c53ccf0db507e7906f1293f53b73bde89a628` |
| `saturn-hwcost.cue` (cooked) | `41ef5b1e9a4ee91f6e65442cf28c0621f9c9ad3de5df78c5bde576b2a08e401b` |
| `satiator/saturn-hwcost.bin` (MODE1/2352) | `3b77bac17268dc1c81852d5ddc85d24de85ab76720138e1f07a9d2eb01ed2572` |
| `satiator/saturn-hwcost.cue` | `230b1f7e32619857ee4f0b5307a9f06508831f68c1a6831f5bb8189de2449fee` |
| `mpr-17933.bin` (BIOS, both emulators) | `96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f` |

Tools: Yaul 1.0.0, GCC 11.2.0 `sh2eb-elf` and xorriso 1.5.4 from the pinned
image `docker.io/ijacquez/yaul@sha256:68f7dc6f…9e9104`; Mednafen 1.32.1
(Homebrew, `/opt/homebrew/bin/mednafen`); Emir 0.4.0
(`ymir_libretro.dylib` SHA-256 `7ca07722…abeda644`, as in
[EXP-0015](../EXP-0015/README.md)); ffmpeg 9.0.1; Apple clang 21.0.0;
macOS 26.7.3 (25G342).

Mednafen, default mode (log: `CPU Cache Emulation Mode: Data only`):

```sh
FRAME_TIMES="12 18" tools/saturn/run_bench.sh \
  build/saturn-hwcost.bomeEz local/mdrt/exp35/raw hwcost-mdf-default 30
```

Mednafen, full cache emulation (the script stops unless the log shows
`CPU Cache Emulation Mode: Full`):

```sh
FRAME_TIMES="12 18" saturn/hwcost/run_cemfull.sh \
  build/saturn-hwcost.bomeEz local/mdrt/exp35/raw hwcost-mdf-full 30
```

`saturn/hwcost/run_cemfull.sh` is `tools/saturn/run_bench.sh` with the one
added option and the log check; the shared script takes no extra options.
Both use the quiet profile with `-sound 1 -sound.volume 0`, North American
region. The frame at 12 s shows screen 1/2, and the frame at 18 s shows
screen 2/2.

Emir, with the EXP-0015 frontend and its settings (North America, SH-2
cache enabled, 100% SH-2 clock, no cartridge, unthreaded VDP1, VDP2 and
SCSP), the same BIOS menu input, then six 150-frame spans:

```sh
tool=local/mdrt/exp35/raw/hwcost-emir-tool
mkdir -p "$tool"
clang -std=c11 -Wall -Wextra -Werror -O2 \
  -I local/retroarch/genesis/core-src/libretro/libretro-common/include \
  research/experiments/EXP-0015/step_emir.c "$core_dir/ymir_libretro.dylib" \
  "-Wl,-rpath,$core_dir" -o "$tool/step_emir"
run=$(mktemp -d "$PWD/local/mdrt/exp35/raw/hwcost-emir.XXXXXX")
ln -s "$PWD/local/mednafen/saturn/firmware/mpr-17933.bin" "$run/mpr-17933.bin"
"$tool/step_emir" "$PWD/build/saturn-hwcost.bomeEz/satiator/saturn-hwcost.cue" "$run" \
  420:- 2:R 15:- 2:A 95:- 2:A 100:- 2:L 30:- 2:A 180:- 2:S 900:- \
  150:- 150:- 150:- 150:- 150:- 150:-
```

`core_dir` is the absolute folder of the verified dylib. Frames 1752, 2202
and 2352 show screen 2/2; 1902, 2052, 2502 and 2652 show screen 1/2.

Each configuration ran twice. Both runs gave byte-identical screens
(Mednafen PNG captures, Emir PPMs). Every screen 1 figure was checked
against the screen 2 ticks by recomputing it.

## Results

SH-2 cycles per unit. Evidence tier **Saturn emulator** for the three
emulator columns and **Console** for the last: **Confirmed** for this BIN
and these settings. All four show the state line `TV 0000 0000 ED 0000
0000 SN 07 SS 03`.

| Row | Mednafen default | Mednafen full | Emir | Console |
| --- | ---: | ---: | ---: | ---: |
| `CAL LOOP` | 4.00 | 4.00 | 4.00 | 4.00 |
| `CODE HOT` | 1.00 | 1.00 | 1.00 | 1.00 |
| `CODE HI` | 1.00 | 1.88 | 1.00 | 1.93 |
| `CODE HI CT` | 1.00 | 4.50 | 1.00 | 4.60 |
| `CODE LO` | 1.00 | 8.00 | 1.00 | 8.01 |
| `CODE LO CT` | 1.00 | 8.00 | 1.00 | 8.27 |
| `RD HI SEQ` | 3.00 | 3.01 | 1.25 | 3.29 |
| `RD HI HOT` | 1.50 | 1.50 | 1.00 | 1.50 |
| `RD LO SEQ` | 15.25 | 15.26 | 1.75 | 15.71 |
| `RD LO HOT` | 1.50 | 1.50 | 1.00 | 1.50 |
| `RD HI CT` | 8.00 | 8.00 | 2.00 | 8.16 |
| `RD LO CT` | 15.00 | 15.00 | 4.00 | 15.46 |
| `WR32 HI SEQ` | 3.75 | 3.75 | 2.00 | 3.81 |
| `WR32 HI HOT` | 3.75 | 3.75 | 2.00 | 3.80 |
| `WR32 LO SEQ` | 13.69 | 13.69 | 4.00 | 14.33 |
| `WR32 LO HOT` | 13.66 | 13.66 | 4.00 | 14.29 |
| `WR8 HI SEQ` | 3.75 | 3.75 | 2.00 | 3.80 |
| `WR8 LO SEQ` | 6.69 | 6.69 | 2.00 | 7.01 |
| `WR VDP2` | 4.69 | 4.69 | 2.00 | 5.15 |
| `WR VDP1` | 10.68 | 10.68 | 2.00 | 10.81 |
| `WR SND` | 18.68 | 18.68 | 2.00 | 18.72 |
| `MIX NORM` | 1.06 | 1.94 | 1.00 | 1.95 |
| `MIX OD` | 1.50 | 2.38 | 1.06 | 2.40 |
| `MIX ID` | 1.06 | 4.56 | 1.00 | 4.67 |

No row showed `OVF` or `NEG`. `CODE HOT` is below `CODE HI` only in
Mednafen full; in the other two configurations both read 1.00, because
neither charges for instruction fetch.

Screen 2/2 (FRT ticks: row, empty, largest chunk):

| Row | Mednafen default | Mednafen full | Emir | Console |
| --- | --- | --- | --- | --- |
| `CAL LOOP` | 50020 / 20 / 12505 | 50023 / 23 / 12508 | 50014 / 16 / 12504 | 50025 / 25 / 12510 |
| `CODE HOT` | 4101 / 2053 / 4101 | 4103 / 2055 / 4103 | 4100 / 2052 / 4100 | 4105 / 2057 / 4105 |
| `CODE HI` | 16424 / 40 / 2053 | 30797 / 44 / 3851 | 16418 / 32 / 2053 | 31677 / 45 / 3961 |
| `CODE HI CT` | 2053 / 5 / 2053 | 9224 / 9 / 9224 | 2052 / 5 / 2052 | 9422 / 10 / 9422 |
| `CODE LO` | 16424 / 40 / 2053 | 131195 / 49 / 16400 | 16418 / 33 / 2053 | 131251 / 53 / 16407 |
| `CODE LO CT` | 2053 / 4 / 2053 | 16394 / 9 / 16394 | 2052 / 4 / 2052 | 16943 / 11 / 16943 |
| `RD HI SEQ` | 6806 / 659 / 1702 | 6820 / 660 / 1708 | 3216 / 655 / 804 | 7413 / 665 / 1856 |
| `RD HI HOT` | 3800 / 727 / 950 | 3802 / 731 / 952 | 2770 / 723 / 693 | 3804 / 733 / 954 |
| `RD LO SEQ` | 31894 / 659 / 7974 | 31909 / 663 / 7980 | 4240 / 655 / 1060 | 32831 / 665 / 8212 |
| `RD LO HOT` | 3800 / 724 / 950 | 3799 / 730 / 952 | 2770 / 723 / 693 | 3804 / 733 / 954 |
| `RD HI CT` | 17040 / 660 / 4260 | 17049 / 663 / 4266 | 4750 / 656 / 1188 | 17374 / 665 / 4349 |
| `RD LO CT` | 31376 / 660 / 7844 | 31385 / 663 / 7850 | 8848 / 655 / 2212 | 32317 / 665 / 8084 |
| `WR32 HI SEQ` | 8336 / 660 / 2084 | 8345 / 664 / 2090 | 4752 / 655 / 1188 | 8459 / 666 / 2120 |
| `WR32 HI HOT` | 8404 / 728 / 2101 | 8411 / 731 / 2105 | 4819 / 723 / 1205 | 8510 / 733 / 2130 |
| `WR32 LO SEQ` | 28687 / 660 / 7172 | 28694 / 663 / 7178 | 8848 / 655 / 2212 | 30011 / 665 / 7509 |
| `WR32 LO HOT` | 28700 / 728 / 7175 | 28707 / 727 / 7179 | 8913 / 724 / 2229 | 30008 / 732 / 7507 |
| `WR8 HI SEQ` | 33360 / 2640 / 2085 | 33365 / 2644 / 2090 | 19006 / 2623 / 1188 | 33812 / 2646 / 2120 |
| `WR8 LO SEQ` | 57424 / 2640 / 3589 | 57429 / 2628 / 3594 | 19006 / 2621 / 1188 | 60054 / 2645 / 3761 |
| `WR VDP2` | 10260 / 660 / 2565 | 10262 / 663 / 2570 | 4752 / 656 / 1188 | 11205 / 666 / 2807 |
| `WR VDP1` | 22542 / 660 / 5636 | 22544 / 664 / 5638 | 4752 / 655 / 1188 | 22814 / 666 / 5706 |
| `WR SND` | 38918 / 660 / 9730 | 38921 / 663 / 9734 | 4752 / 655 / 1188 | 39002 / 666 / 9755 |
| `MIX NORM` | 17452 / 40 / 2185 | 31823 / 44 / 3982 | 16419 / 39 / 2053 | 31928 / 46 / 3996 |
| `MIX OD` | 24616 / 36 / 3077 | 38991 / 43 / 4874 | 17442 / 33 / 2181 | 39405 / 46 / 4926 |
| `MIX ID` | 17464 / 52 / 2186 | 74896 / 142 / 9365 | 16421 / 35 / 2053 | 76730 / 164 / 9593 |

Raw evidence (untracked), all under `local/mdrt/exp35/raw/`:
`hwcost-mdf-default.g0lkI0` and `.q83C0u`, `hwcost-mdf-full.3Bqzys` and
`.xkvwOl`, `hwcost-emir.6MmEkm` and `.2F3AHm`.

### Earlier builds

- **First build.** It ran `CAL LOOP` as one 50,000-tick chunk
  (`hwcost-mdf-default.O0L91J`, `hwcost-mdf-full.EVrSDW`). That left too
  little margin below 60,000 if the console runs the loop slower, so the
  row was split into four chunks.
- **Second build** (BIN `6fc2b485…22caaf`; runs `hwcost-mdf-default.IdRhS1`
  and `.XE5qps`, `hwcost-mdf-full.r8qgET` and `.GT3oOI`, `hwcost-emir.KwxUmK`
  and `.QX1TLF`). It only called `vdp2_tvmd_display_clear()`, which never
  reached VDP2 before the rows, and it did not stop VDP1.
- **Third build** (BIN `6e408d21…5de2`; runs `hwcost-mdf-default.FSFvEm` and
  `.qUSIWG`, `hwcost-mdf-full.xDxKiC` and `.16N7LG`). It waited for a frame
  by polling TVSTAT after the display commit, and stayed on a black screen
  in both Mednafen modes.
- **Fourth build** (BIN `0d08e8e4…c5c708`; runs `hwcost-mdf-default.AlDTH8`
  and `.45N0Wq`, `hwcost-mdf-full.oqGCTL` and `.hoTqMY`, `hwcost-emir.uaqOKR`
  and `.8SFgdN`). It had the VDP1, VDP2 and sound state, but no `SSHOFF` and
  no warm-up for the `HOT` rows.
  - Without `SSHOFF`, many Mednafen rows were slower. In default mode:
    `RD HI CT` 8.54, `RD LO CT` 16.03, `WR32 HI SEQ` 3.96, `WR VDP2` 5.09.
    In full mode, by up to 20%: `CODE HI` 2.05, `CODE HI CT` 5.18,
    `CODE LO CT` 8.86, `WR32 LO SEQ` 15.81, `WR8 LO SEQ` 8.37.
  - Full mode was up to 17% above default on data rows. With the slave stopped,
    the two modes now agree to 0.01 on every data row. That gap was
    therefore the slave's bus traffic, which Mednafen's full mode
    interleaves before every master bus access (EXP-0039) (**Supported**).
  - Emir's non-`HOT` figures are identical in all builds.

`HOT` rows before (fourth build: no warm-up, slave running) and after
(current):

| Row | Mednafen default | Mednafen full | Emir |
| --- | --- | --- | --- |
| `CODE HOT` | 1.00 → 1.00 | 1.00 → 1.00 | 1.00 → 1.00 |
| `RD HI HOT` | 1.52 → 1.50 | 1.53 → 1.50 | 1.00 → 1.00 |
| `RD LO HOT` | 1.71 → 1.50 | 1.72 → 1.50 | 1.01 → 1.00 |
| `WR32 HI HOT` | 3.95 → 3.75 | 4.24 → 3.75 | 2.00 → 2.00 |
| `WR32 LO HOT` | 14.08 → 13.66 | 15.56 → 13.66 | 4.00 → 4.00 |

Both changes arrived in the same build, so the two causes cannot be
separated row by row.
- The read rows' change matches the review's analysis of the earlier
  builds' raw ticks: the warm chunks of `RD LO HOT` already gave 1.50, so
  its 1.71 was the first pass filling 64 Low WRAM lines.
- The store rows' change matches the drop in the `SEQ` store rows, which
  have no warm-up. It is therefore mostly the slave.

## Interpretation

Evidence labels follow the [research protocol](../../../docs/research_protocol.md).
Statements about what the emulators do are **Confirmed** at the **Saturn
emulator** tier for this BIN. Statements about why are **Supported** by
the source reading in EXP-0039 unless marked otherwise. The console's figures
are in "Console" below.

- **`CAL LOOP`, `CODE HOT`.** All three agree: 4 cycles per `dt`/`bf`
  iteration and 1 cycle per cached `add`. The harness and its overhead
  subtraction behave the same in all three.
- **Code fetch (`CODE HI`, `CODE HI CT`, `CODE LO`, `CODE LO CT`).** This
  is the largest disagreement. Mednafen default and Emir charge nothing for
  fetch: 1.00 everywhere, matching EXP-0039 (Mednafen fetches from host
  memory; Ymir never charges fetch time). Mednafen full charges exactly:
  - 7 extra cycles per 16-byte High WRAM line (1.88 = 1 + 7/8);
  - 7 per 32-bit cache-through High WRAM fetch (4.50 = 1 + 7/2);
  - 56 per Low WRAM line (8.00);
  - 14 per 32-bit cache-through Low WRAM fetch (8.00).

  These are EXP-0039's 7-cycle High WRAM burst, 56-cycle Low WRAM fill and
  7/14-cycle uncached reads. Which of these the console matches is the main
  question for the hardware column.
- **Data reads.** Mednafen's two modes now agree to within 0.01, as
  expected: the data cache is modelled in both.
  - A read that hits costs 1.50 cycles in Mednafen in both High and Low
    WRAM (`RD HI HOT`, `RD LO HOT`), against 1.00 in Emir. The extra half
    cycle was not traced (**Hypothesis**: contention between the load's
    memory access and the instruction fetch).
  - A missed line costs about 6 extra cycles in High WRAM (`RD HI SEQ`
    3.00) and 55 in Low WRAM (15.25) in Mednafen. Emir charges one 2- or
    4-cycle access instead of a fill (1.25 and 1.75).
  - A cache-through read costs 8 and 15 cycles in Mednafen, and 2 and 4 in
    Emir.
- **Data writes.** Mednafen charges 3.75 cycles per 32-bit or byte High
  WRAM store, about 13.7 per 32-bit Low WRAM store and 6.69 per Low WRAM
  byte. Emir charges a flat 2 (High WRAM, all sizes; Low WRAM bytes) or 4
  (Low WRAM 32-bit). `HOT` and `SEQ` stores cost the same in every
  configuration, consistent with a write-through cache that never allocates
  on a store.
- **B-bus stores.** With the display off, VDP1 stopped and the sound and
  slave CPUs off, Mednafen charges per 16-bit store, in back-to-back runs:
  - 4.69 cycles for VDP2 VRAM;
  - 10.68 for VDP1 VRAM;
  - 18.68 for sound RAM.

  These come from its per-region write-recovery waits. Emir charges 2 for
  all three.
- **Interference (`MIX`).**
  - Mednafen default: code costs nothing, so `MIX NORM` (1.06) is the
    loads alone. `MIX ID` equals it: instruction replacement has no effect
    when fetches never use the cache, as EXP-0039 predicted. `MIX OD`
    (1.50) shows each load going to the bus, about 7 extra cycles per load.
  - Mednafen full: `MIX NORM` 1.94 is `CODE HI` (1.88) plus the loads.
    `MIX OD` (2.38) adds 7 cycles per uncached load. `MIX ID` (4.56)
    fetches every instruction from the bus: `CODE HI CT` (4.50) plus the
    loads.
  - Emir honours OD only as one 2-cycle access per load (1.06), and shows
    no effect of ID.

## Console (Confirmed, Console)

The BIN above (`3b77bac1…`, folder `HW-COST` on the Satiator, no
cartridge needed) ran on the console on 2026-11-28. The photos of both
screens are in `build/hardware-sor2-1640842/HW-COST/`. Every screen 1
figure was recomputed from the screen 2 ticks and matched. No row showed
`OVF` or `NEG`, and the state line matched the emulators'.

- **Mednafen with full cache emulation is the right model.** Every
  console row is within 0–10% of it, and most rows are 0–4% slower than
  it. Emir and Mednafen's default mode do not charge for code fetch, and
  Emir undercharges data access by up to 9×. Neither should be used to
  predict console timing.
- **Code fetch** matches Mednafen full to within 3% in Low WRAM: 8.01
  cycles per instruction from cold lines (56 cycles a 16-byte line) and
  8.27 through the cache-through address (about 14.5 a 32-bit fetch).
  The High WRAM line costs a little more than Mednafen's 7 cycles (1.93:
  about 7.4) and so does the cache-through fetch (4.60: about 7.2).
  Cached code costs 1.00, as in every emulator.
- **What this means for EXP-0066:** Low WRAM code that misses the cache
  costs about 4× High WRAM code that misses (8.01 against 1.93 a
  straight-line instruction). It costs nothing extra once its lines are in
  the cache. That is why the cold code runs at no measurable extra cost on
  the route (console/Mednafen 1.017–1.021, as before the split): it runs
  rarely, and Mednafen already charges the same fill.
- **A load that hits really costs 1.50 cycles** (`RD HI HOT`, `RD LO
  HOT`), as in Mednafen. Emir's 1.00 is wrong.
- **Misses and uncached reads** cost 3–9% more than in Mednafen: `RD HI
  SEQ` 3.29 (3.01), `RD LO SEQ` 15.71 (15.26), `RD HI CT` 8.16 (8.00),
  `RD LO CT` 15.46 (15.00).
- **Stores:** High WRAM 3.80–3.81 (3.75). Low WRAM 32-bit 14.29–14.33
  (13.66–13.69), about 5% more. Low WRAM bytes 7.01 (6.69).
- **B-bus stores:** VDP2 VRAM 5.15 against Mednafen's 4.69 (10% more,
  the largest gap). VDP1 VRAM 10.81 (10.68). Sound RAM 18.72 (18.68).
- **`MIX`:** 1.95, 2.40 and 4.67, within 2.5% of Mednafen full (1.94,
  2.38 and 4.56).

The console's whole frame on the route benchmark has been 1.7–2.1%
slower than Mednafen full's since EXP-0064. The small extra costs above
(misses, Low WRAM stores, VDP2 stores) are a **Likely** explanation; they
were not attributed per frame.

## Unknown

- Whether TVMD reads back on the console. It read `0000` before and after
  the rows, as in the emulators. That is consistent with the display
  being off but does not prove the register reads back.
- Why Mednafen charges 0.5 cycle more per load that hits.
- What the slave SH-2 runs before `SSHOFF` (BIOS or Yaul idle code), and
  whether a running slave costs the console's master as much as it cost
  Mednafen's.
