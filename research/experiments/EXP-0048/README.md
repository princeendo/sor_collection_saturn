# EXP-0048 — The second game's frame cost on the Saturn (Mednafen)

PORT-003 sizing, native rewrite, 2026-11-27. **Confirmed, Saturn emulator
(Mednafen 1.32.1)** for every timing below; nothing was run on a console.

## Question

EXP-0042 and EXP-0044 projected what a frame of the second game costs on
the Saturn from the first game's rate of 0.87–1.05 ticks per 68000
instruction. What does it cost when the port runs the second game, with
and without the five native routines, over the same route windows?

## Setup

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13,
  Docker 29.9.3; Yaul 1.0.0 in the pinned image of `saturn/port/build.sh`.
- **Base** commit `9ccf8f8`.
- **Inputs** (`local/inputs/`, read only):
  - `streets-of-rage-2-usa.md`, 2,097,152 bytes, SHA-256
    `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`
  - `streets-of-rage-world.gen` (first-game byte identity), SHA-256
    `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`
  - `saturn/port/sor2_aot_profile.txt`, SHA-256 `02e0c2d9…ec94de0841`
  - natives: `src/native/sor2/` at `9ccf8f8`, five routines (`$020D0E`,
    `$020DF4`, `$021DD8`, `$021E98`, `$021F6A`).
- **Emulator** stock Mednafen 1.32.1, quiet profile, `FAST=1` (sound off,
  unthrottled), `-ss.cart extram4` (log: `Cart: 4MiB Extended RAM`),
  default cache mode (log: `Data only`) and `-ss.dbg_cem full` (log:
  `CPU Cache Emulation Mode: Full`).
- **Route** EXP-0042's 9,300-frame route cut at frame 9,000 (boot and menus
  1,860 frames, eleven 620-frame blocks, the first 320 frames of a twelfth).

## What was built

- `GAME=sor2 saturn/port/build.sh` (default stays `sor1`): the second
  game's hash check and default path, `sor2_aot_profile.txt`, program
  `saturn-sor2[-bench]`. `NATIVES=1` (sor2 only) writes the list with
  `tools/m68k/native_list.py` from `sor2_natives.c`, translates with
  `--natives`, copies `src/native/native.h` and every
  `src/native/sor2/*.[ch]` into the build (the Makefile compiles
  `$(wildcard native/sor2/*.c)`, so new routines need no script change),
  and `main.c` installs the table with `m68k_set_natives` after
  `m68k_set_aot`. `GAME=sor2` refuses `BENCH_HEAVY`, `BENCH_DUMP`,
  `BENCH_CARD` and `BENCH_CCR_MATRIX` (its 9,000 per-frame records do not
  fit their space).
- **Cartridge in the RAM cartridge.** `main.c` (`PORT_GAME_SOR2`) calls
  libyaul's `dram_cart_init` (word 1 to `257EFFFEh`, A-bus setting
  `23301FF0h`, refresh `13h`, ID byte at `24FFFFFFh`: SEGA ST-TECH #47,
  `docs/references.md`), halts **cyan** unless the ID is `5Ch` (4 MiB),
  reads `ROM.BIN` in 512 KiB parts through Low WRAM `0x00280000` and copies
  each to `0x22400000` (cache-through), purges the cache, and runs the game
  from the cached view `0x02400000`. The header checksum check (magenta)
  passes on the cartridge copy.
- **Route benchmark** (`PORT_BENCH=1 GAME=sor2`): the route as a table,
  six windows ending at 2400, 3000, 6000, 6600, 8400, 9000, in
  `BENCH_HEAVY`'s compact rows (now `BENCH_SIX_ROWS`), title
  `SOR2 [NAT] ROUTE BENCHMARK`; the final frame's sprites are hidden on the
  report so no figure is covered.
- **Work RAM checks**: `tools/saturn/sor2_bench_check.sh` builds the host's
  translated runner as `sor2_parity.sh` does (transfer timing, test points,
  with `NATIVES=1` the routines and `--natives sor2`), plays the cut route
  with `--wram-trace` and writes `saturn/port/bench_check_sor2_transfer.inc`
  and `bench_check_sor2_transfer_natives.inc`, 900 checks each:

  | Table | Host run | Trace SHA-256 | Final WRAM (FNV-1a) | Table SHA-256 |
  | --- | --- | --- | --- | --- |
  | plain | 99,422,804 insns, 1,151,945,360 cycles, `vdp=DD9983A8` | `86bde318…8d46dd3c` | `293725C3` | `b38a53ff…0591b07f` |
  | natives | 82,298,913 insns, 1,151,945,360 cycles, 651,021 native calls | `08344f0a…c28853fd` | `6D9DCD9E` | `27bf1f7c…71ad3f58` |

- `tools/saturn/sor2_bench_image.sh NAME [VAR=VALUE…]` builds one image
  (`GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1` plus the switches)
  and runs it in both cache modes at once with `-ss.cart extram4`.
- Sound path unchanged (see below). Video converter unchanged.

## Commands

```sh
# local/inputs and local/mdrt are the worktree's; UV_PROJECT_ENVIRONMENT
# pointed at the main checkout's .venv.
tools/saturn/sor2_bench_check.sh build/chk-plain
NATIVES=1 tools/saturn/sor2_bench_check.sh build/chk-nat
RUN_SECONDS=400 tools/saturn/sor2_bench_image.sh SOR2-T2S          TIMING=transfer PORT_SSHOFF=1
RUN_SECONDS=400 tools/saturn/sor2_bench_image.sh SOR2-T2S-NAT      TIMING=transfer PORT_SSHOFF=1 NATIVES=1
RUN_SECONDS=400 tools/saturn/sor2_bench_image.sh SOR2-T2S-PROF     TIMING=transfer PORT_SSHOFF=1 MDRT_PROFILE=1
RUN_SECONDS=400 tools/saturn/sor2_bench_image.sh SOR2-T2S-NAT-PROF TIMING=transfer PORT_SSHOFF=1 NATIVES=1 MDRT_PROFILE=1
```

The four ran at once (eight emulators); each captured 369–424 emulated
seconds, more than the route's 270 or so, and every screen is the
complete report.

## Images

| Image | BIN SHA-256 | `.text` | High WRAM end |
| --- | --- | ---: | --- |
| `SOR2-T2S` | `13a21f6a01da4580bf0bea7a9d441ff67ba76be3f1bae924623eff7b152d9246` | 481,680 | `0x060B7EF0` |
| `SOR2-T2S-NAT` | `eb347a5b1a0e6f893a6126df5a9e72d1913318a43dac3e6d5e580bceb242e0ad` | 491,520 | `0x060BA6F0` |
| `SOR2-T2S-PROF` | `6d83ed2ed345a6599c953f35f87a64a8202f33bddb368f40b2e78a85febda11b` | 482,880 | `0x060B86F0` |
| `SOR2-T2S-NAT-PROF` | `58537d3d11439792c083e3720d373a405a0cdd70935b880ad46d4dbce2d3c266` | 492,704 | `0x060BAEF0` |

All fit High WRAM (limit `0x060F8000`) with `--max-insns 6000` (1,772
blocks, 6,000 instructions, as on the host).

Every one of the eight screens shows `9000 FRAMES`, `CHECKS 900` / `ALL OK`
(or `CHK 900 OK`), `SOUND 5351 TRIES 1`, `TILES BAD 0`, and the host's
totals: plain `INSNS 99422804`, `CYCLES 1151945360`, `WRAM 293725C3`;
natives `INSNS 82298913`, `WRAM 6D9DCD9E`. `VDP2 MAPS 9C7EB20B` and
`VSEQ 811C9DC5` are the same with and without natives. STACK 1168–1204.
Screens: `local/mdrt/exp48/SOR2-T2S{,-NAT}{,-PROF}-{default,full}.png`.

## Results

Rows: Step/F, Max, Conv/F, VB (FRT/128 ticks; VB = VBlanks the window
used), from the screens.

| Window (frames) | T2S default | T2S full | T2S-NAT default | T2S-NAT full |
| --- | --- | --- | --- | --- |
| 1–2400 (2400) | 3137, 21358, 139, 2968 | 4031, 23093, 147, 3321 | 2774, 21359, 138, 2845 | 3574, 23096, 147, 3108 |
| **2401–3000** (600) | 5482, 9799, 682, 1080 | 7527, 13458, 697, 1433 | 4570, 9030, 682, 924 | 6362, 12466, 699, 1234 |
| 3001–6000 (3000) | 4212, 11549, 292, 3976 | 5793, 15818, 303, 5336 | 3481, 10925, 286, 3405 | 4880, 14883, 304, 4557 |
| **6001–6600** (600) | 3664, 6542, 133, 673 | 5015, 8949, 143, 906 | 3055, 5903, 123, 596 | 4286, 8162, 144, 781 |
| 6601–8400 (1800) | 4375, 11454, 340, 2492 | 5990, 15770, 352, 3327 | 3625, 10849, 335, 2155 | 5060, 14854, 353, 2850 |
| **8401–9000** (600) | 5401, 9487, 490, 1032 | 7423, 12954, 504, 1381 | 4498, 8685, 490, 878 | 6279, 11957, 505, 1186 |

### The three gameplay windows, full cache mode

Share = (Step/F + Conv/F) / 3,507; speed = frames / VB.

| Window | Natives | Step/F | Conv/F | Share of 3,507 | VB / frames | Speed |
| --- | --- | ---: | ---: | ---: | --- | ---: |
| 2401–3000 | no | 7,527 | 697 | 234.5% | 1433 / 600 | 41.9% |
| 2401–3000 | yes | 6,362 | 699 | 201.3% | 1234 / 600 | 48.6% |
| 6001–6600 | no | 5,015 | 143 | 147.1% | 906 / 600 | 66.2% |
| 6001–6600 | yes | 4,286 | 144 | 126.3% | 781 / 600 | 76.8% |
| 8401–9000 | no | 7,423 | 504 | 226.0% | 1381 / 600 | 43.4% |
| 8401–9000 | yes | 6,279 | 505 | 193.4% | 1186 / 600 | 50.6% |

### Default cache mode (reference; 27–38% below the console on step time, EXP-0035)

| Window | Natives | Step/F + Conv/F | Share | VB / frames | Speed |
| --- | --- | ---: | ---: | --- | ---: |
| 2401–3000 | no | 5482 + 682 | 175.8% | 1080 / 600 | 55.6% |
| 2401–3000 | yes | 4570 + 682 | 149.8% | 924 / 600 | 64.9% |
| 6001–6600 | no | 3664 + 133 | 108.3% | 673 / 600 | 89.2% |
| 6001–6600 | yes | 3055 + 123 | 90.6% | 596 / 600 | about 100% |
| 8401–9000 | no | 5401 + 490 | 168.0% | 1032 / 600 | 58.1% |
| 8401–9000 | yes | 4498 + 490 | 142.2% | 878 / 600 | 68.3% |

The natives cut step time by 15.5%, 14.5% and 15.4% in full mode (16.6%,
16.6%, 16.7% default), where they cut the host's non-idle instructions by
41%, 33% and 42% (EXP-0047).

### Ticks per non-idle 68000 instruction

Non-idle instructions per frame are EXP-0047's transfer-timing
translated + stepped means: plain 7,180.0 / 4,605.6 / 7,131.4; natives
4,233.5 / 3,098.3 / 4,131.5 (a native call counts as one instruction; its
work is in the step time).

| Window | Plain, full | Plain, default | Natives, full | Natives, default |
| --- | ---: | ---: | ---: | ---: |
| 2401–3000 | 1.05 | 0.76 | 1.50 | 1.08 |
| 6001–6600 | 1.09 | 0.80 | 1.38 | 0.99 |
| 8401–9000 | 1.04 | 0.76 | 1.52 | 1.09 |

**Measured, Mednafen full mode:** the plain second game costs 1.04–1.09
ticks per non-idle instruction (133–139 SH-2 cycles), the top of EXP-0042's
0.87–1.05 from the first game. So EXP-0042's step-only projection
(182–219%, 119–142%, 181–218%) holds for step time (215%, 143%, 212%), but
the second game's video conversion is far heavier than the 150 ticks it
assumed in 2401–3000 (697) and 8401–9000 (504).

**Against EXP-0044's two readings** (with natives, share of a frame):
the optimistic reading (115–145%, 84–111%, 113–142%) is well short of the
measurement; the review note's reading (150–190%, 103–132%, 150–184%) is
close for step time alone (181%, 122%, 179%) and is exceeded once the
measured conversion is counted (201%, 126%, 193%). The code that remains
around the natives costs more per instruction than the average, as the
review note suspected.

### Profile slots (8401–9000, ticks per frame; calls per frame in brackets)

| Slot | T2S default | T2S full | NAT default | NAT full |
| --- | ---: | ---: | ---: | ---: |
| FRAME (1) | 5521 | 7704 | 4603 | 6583 |
| RUN (6) | 5501 | 7672 | 4583 | 6549 |
| AOT (92) | 4591 | 6319 | 3678 | 5188 |
| IDLE (54) | 80 | 123 | 80 | 124 |
| STEP (60) | 574 | 842 | 570 | 840 |
| IRQ (1) | 5 | 8 | 5 | 8 |
| VDPW (78) | 603 | 760 | 602 | 744 |
| SOUND (1) | 138 | 155 | 138 | 154 |
| SNDW (31) | 29 | 47 | 29 | 47 |

Profiled builds are about 6% slower on step time than unprofiled ones
(7,862 against 7,423 in full mode, 8401–9000). The natives' time is inside
AOT (translated code calls them). STEP, 60 interpreter runs a frame for
the 60 or so instructions the host counts as stepped, is about 840 ticks in
full mode, 11–13% of the frame: about 14 ticks (1,800 cycles) per stepped
instruction. Why a stepped instruction costs so much here was not
examined.

## With all 22 native entries (2026-11-27): slower, because `m68k_call` interprets

After EXP-0045 and EXP-0046 were merged (22 entries, main at `294f8ca`) the
check table was regenerated (`NATIVES=1 tools/saturn/sor2_bench_check.sh`)
and two images built and run as above: `SOR2-T2S-NAT22` and
`SOR2-T2S-NAT22-PROF` (`TIMING=transfer PORT_SSHOFF=1 NATIVES=1`, the
second with `MDRT_PROFILE=1`). Both end with `CHECKS 900`, `ALL OK`, work
RAM `57D0A1E6` and 73,293,188 instructions, as the host run. Full cache
mode, step + conversion ticks per frame:

| Window | Five natives | 22 entries | Share, speed with 22 |
| --- | ---: | ---: | --- |
| 2401–3000 | 6362 + 699 | 8888 + 696 | 273%, 36% (1,665 VBlanks) |
| 6001–6600 | 4286 + 144 | 6597 + 143 | 192%, 51% (1,176) |
| 8401–9000 | 6279 + 505 | 8741 + 503 | 264%, 37% (1,606) |

Profile slots, 8401–9000, full mode (calls per frame): FRAME 9196, RUN
9163, AOT 7435 (115), IDLE 222 (83), STEP 1009 (86), IRQ 8, VDPW 795 (77),
SOUND 156, SNDW 46.

Step time rose by about 40% although the host counts 1,650 fewer
interpreted instructions per frame. **Supported, not yet proved:** the
native object pass (`$020BDC`) and `$00DD8A` reach every object handler
through `m68k_call`, which steps the interpreter (720–800 SH-2 cycles per
68000 instruction in EXP-0044) for code that ran as translated blocks
before. The time shows up in the AOT slot because translated code calls
the natives. `m68k_call` is being changed to run translated code; these
figures say nothing about what 22 native entries cost once it does.

After the translator fixes of EXP-0047 (calls through a register, bus time
charged; main at `c647215`) the table was regenerated and the two images
rebuilt as `SOR2-T2S-NAT22B` and `-PROF`: `CHECKS 900`, `ALL OK`, work RAM
`098CAE5B`, 72,290,864 instructions. Full mode, step + conversion:
8042 + 698, 5717 + 143 and 7853 + 504 for the three windows (249%, 167%
and 238% of a frame). Slots, 8401–9000: FRAME 8009, AOT 6957 (46 calls),
IDLE 80 (31), STEP 690 (36), VDPW 744 (81), SOUND 156. Still slower than
with five natives; the AOT slot holds the natives and what `m68k_call`
interprets inside them.

## 22 entries after the `m68k_call` fix, with a same-revision control (2026-11-27)

`m68k_call` now runs translated code (EXP-0045's review fixes, main at
`1459a1f`). Two images from that revision, `TIMING=transfer PORT_SSHOFF=1
NATIVES=1`, each with its own check table and each ending `CHECKS 900`,
`ALL OK`:

- `SOR2-T2S-NAT22C` (and `-PROF`): all 22 entries. BIN SHA-256
  `0f56cfe2…ad7b62e5`, `.text` 523,392, High WRAM end `0x060C2850`, work
  RAM `2846AD1A`, 70,300,554 instructions.
- `SOR2-T2S-CTL5`: a `git archive` of the same revision with
  `sor2_natives.c` cut to the first five entries (`$020D0E`, `$020DF4`,
  `$021DD8`, `$021E98`, `$021F6A`); everything else identical. BIN
  `0e9f4194…84f440`, work RAM `6D9DCD9E`, 82,298,913 instructions (as the
  original five-entry image).

Full cache mode, step + conversion ticks per frame, VBlanks per 600 frames:

| Window | Five entries (control) | 22 entries | Change in step | Share and speed with 22 |
| --- | ---: | ---: | ---: | --- |
| 2401–3000 | 6408 + 699, 1,242 | 5013 + 698, 1,003 | −21.8% | 163%, 59.8% |
| 6001–6600 | 4310 + 143, 785 | 3586 + 142, 664 | −16.8% | 106%, 90.4% |
| 8401–9000 | 6298 + 505, 1,189 | 4958 + 504, 959 | −21.3% | 156%, 62.6% |

Against the plain image (7527, 5015, 7423) the 22 entries cut step time by
33%, 28% and 33%. Profile slots with 22 entries, 8401–9000, full mode
(calls per frame): FRAME 5090, RUN 5056, AOT 4033 (46), IDLE 77 (31), STEP
712 (36), IRQ 8, VDPW 758 (81), SOUND 154, SNDW 46.

**Confirmed, Saturn emulator:** the earlier 22-entry slowdown was
`m68k_call` interpreting; with it fixed the 22 entries are the fastest
configuration measured. The busy windows still need 2,204 and 1,955 ticks
per frame less to reach one refresh per frame. The
[phase audit](phase-audit.md) (another session's measurement on the
five-entry image) puts the guest music driver at about 1,190 ticks and the
Stage 1 gameplay update at about 3,270 in the street; neither was
re-timed on the 22-entry image.

### The audit's spans on the 22-entry image

The [phase audit](phase-audit.md)'s timers were applied to a `git archive`
of main at `db40044` (its patch places the translator hunk by line number,
which no longer fits; the seven lines were moved to follow
`body.append(f"blk_{block.entry_pc:06x}:")` in `build_regions`) and the
image built and run as the others (`SOR2-T2S-NAT22-PHASE`,
`CHK 900 BAD 0`, work RAM `2846AD1A`). Full cache mode, ticks per frame
over 600 frames; the audit's five-entry figures in brackets:

| Window | Step | Gameplay update `$007666`–`$0076B0` | Music driver `$040000`–`$0007A0` | Conversion | VBlanks |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2401–3000 | 4985 (6413) | 2047 (3273) | 1203 (1192) | 696 | 998 |
| 6001–6600 | 3562 (4305) | 822 (1362) | 1136 (1124) | 141 | 661 |
| 8401–9000 | 4934 (6320) | 1974 (3156) | 1238 (1228) | 503 | 955 |

The sprite pass and the six-object group could not be timed this way:
their start marks sit on entries that are native now (no translated
block). The 17 added entries took 1,180–1,230 ticks out of the busy
windows' gameplay update. The music driver is untouched and is now the
largest single span, about a third of a frame in every window. In the
street the step is 2,047 gameplay + 1,203 music + about 1,735 of
everything else (sprite pass, VBlank handler and VDP work, waiting).
**Confirmed, Saturn emulator**, one run; the timers add 18–43 ticks to the
step according to the audit.

## What did and did not work

- **Sound:** the port's sound path runs unchanged (the sound CPU started,
  `TRIES 1`; register and DAC queues drained); its cost is in the step
  time (SOUND and SNDW, about 200 ticks a frame in full mode). The DAC
  player decodes the first game's Z80 sample table, which the second game
  does not share, so its drums are not expected to play; nothing was
  listened to (`FAST=1` runs have no sound).
- **Window plane:** the converter draws it: the HUD (score, health bars,
  timer, `PRESS 2UP START`) shows correctly on the last frame of a short
  first run of `SOR2-T2S` (91 emulated seconds, Stage 1 fighting). Not
  compared with a reference.
- **Memory:** the cartridge copy, the cache-through copy and the cached
  reads worked in Mednafen; checksum and all 900 work RAM checks pass.

## What is measured and what is not

- **Measured (Mednafen 1.32.1):** everything in the tables, both cache
  modes, with work RAM identical to the host every ten frames.
- **Not measured:** the console (EXP-0035 found it about 2% slower than
  full mode on step time and 13–35% slower on conversion); RAM cartridge
  access time on real hardware (Mednafen's model of CS0 DRAM wait states is
  not checked against a console, and the game reads its cartridge there on
  every ROM access); sound and video fidelity.
- One route, one player, Stage 1 only.

## Byte identity of the first game

Default playable build (`saturn/port/build.sh`, no switches) from `9ccf8f8`
and after the change: BIN
`5404aaaace8eb54b273c6f6881089c8e16e174d0d76cb077db470ee92cb5987d`, CUE
`4a097f6ecad0436974cd558389416d87c17457a3e6967ed18efe5b3e303d6712` both
times (High WRAM end `0x060F5890`).

`./invenv.sh python -m pytest -q`: 264 passed. Build folders, traces and
run folders are deleted.
