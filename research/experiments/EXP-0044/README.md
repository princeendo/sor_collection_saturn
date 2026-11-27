# EXP-0044 — What the native routines cost on the SH-2

Native rewrite, step 2 ([design](../../../docs/superpowers/specs/2026-11-26-native-rewrite-design.md)),
2026-11-26. **Confirmed, Emulator** (Mednafen 1.32.1) for the cycle counts
of the calls measured; **Hypothesis** for the projection to whole frames.

## Question

[EXP-0043](../EXP-0043/README.md) replaced five hot routines of the second
game with native C and showed on the host that they do what the 68000 code
does. How much SH-2 time do they take in the Saturn emulator, against the
project's translated 68000 code for the same calls? Is the native direction
several times cheaper?

## Setup

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13.
- **Base** commit `7fb6598` (EXP-0043 with exact registers and flags);
  `src/native` and the interpreter hook unchanged.
- **SDK** Yaul 1.0.0, `docker.io/ijacquez/yaul@sha256:68f7dc6f…285e9104`
  (`sh2eb-elf-gcc` 11.2.0, `-O2`).
- **Emulator** Mednafen 1.32.1 (Homebrew, binary SHA-256
  `bd425e50…6d73e`), the quiet profile, North American Saturn,
  `tools/saturn/run_bench.sh` with `FAST=1` (sound off, unthrottled).
  Default cache mode (the log says `CPU Cache Emulation Mode: Data only`)
  and `MEDNAFEN_ARGS='-ss.dbg_cem full'` (`CPU Cache Emulation Mode: Full`).
- **Inputs** (in `local/inputs/`, read only): `streets-of-rage-2-usa.md`,
  2,097,152 bytes, SHA-256
  `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`.
- **Route** EXP-0042's 9,300 frames, `ntsc-u`, cold start, exact timing
  (as in EXP-0043).

## What was built

- **`tools/mdrt/natbench_capture.c`** (the route runner with the trace
  hook): `--stats FIRST LAST FILE` writes, per frame, the calls to the five
  native entries and the 68000 instructions run inside them (entry to
  return, the RTS included); `--frame F FILE` captures every such call of
  frame F as a `replay_state_t` (EXP-0036's format).
- **`tools/mdrt/natbench_pack.c`** replays every capture on the interpreter
  with the cartridge served through the bus callbacks, which records every
  cartridge address read (instruction fetches included), and writes the
  calls file `CALLS.BIN` (`saturn/natbench/natbench_format.h`): the
  cartridge pages read, the first call's 64 KiB of work RAM, per call its
  registers, its work RAM as runs of differences from the first, and the
  reference's instructions, instruction cycles, registers, SR and work RAM
  checksum (FNV-1a over 32-bit words) at the return. Before writing, it
  checks on the host that the interpreter and the native routines give the
  reference's work RAM, registers and SR with every cartridge byte outside
  those pages set to `$A5`.
- **`tools/mdrt/natbench.sh OUT_DIR [FIRST LAST]`** builds both, picks the
  frame in FIRST..LAST (default 2400..3000) whose calls run the most 68000
  instructions, captures it and packs it; `CHECK_AOT=1` also replays the
  captures on the translator's output (exact timing) with
  `tools/mdrt/replay_run.c`.
- **`saturn/natbench/`** (`build.sh CALLS.BIN`, `Makefile`, `main.c`): the
  Saturn program. It translates the cartridge with
  `natbench_aot_profile.txt` (the five entries) in transfer timing
  (`--timing transfer`, `-DMDRT_TIMING=2`, the port's best image's mode) and
  generates the transfer test points from the same profile. For every call
  and candidate it restores work RAM and registers (untimed), then times
  the call with the free-running timer at clock/8 (one tick = 8 SH-2
  cycles; a call over 65,535 ticks would show `OVF`; none did). Candidates:
  - **T** translated, entered as `replay_run.c`'s candidate `aot` enters it
    (a sentinel return address on the stack, `m68k_aot_run`, the
    interpreter for anything left: nothing was);
  - **N** native, the routine from `sor2_natives[]` called as the hook
    calls it, then the RTS;
  - **L** native without condition-code bookkeeping: the same sources
    compiled through `natbench_lean.h`, which turns `nat_set_ccr` into a
    no-op macro so the flag computations are dead code (build.sh writes one
    wrapper per source; `src/native` untouched). The cycle counts the
    routines return could not be compiled out without editing the sources,
    so L keeps them;
  - **I** interpreter, `m68k_step` until the return, as the reference ran
    (not the runtime's `m68k_run` loop).

  **Cold:** the cache invalidated (`cpu_cache_purge`) just before the run.
  **Warm:** the mean of the 16 runs after it, each restored first; the
  restore reads its sources through the cache-through mirror so that it
  leaves the cache as the previous run left it. Interrupts masked, sound
  CPU and slave SH-2 off, VDP1 stopped and display off while measuring
  (EXP-0035's state). The empty timed region (timer, call, dispatch: 8 ticks
  in default mode, 8.5 in full) is measured the same way and subtracted. **Self-check** after the
  cold run and the last warm run of every call: work RAM checksum, D0-D7,
  A0-A7, PC and SR (L: SR without the CCR) against the host interpreter, no
  access off the fast paths, and the native's returned 68000 cycles
  against the reference's. An untimed pass runs the native sources built
  with `NAT_CHECK_ALIGN` (`natbench_check.h`, which counts misses) on every
  call.

  Three screens, switched every 3 seconds: inputs and checks; SH-2 cycles
  summed over the calls, cold and warm; cycles per 68000 instruction and
  T/N.

### Deviations from the brief

- **All 83 calls of the frame, not at most 12.** The brief's limit came
  from storing 64 KiB of work RAM per call. Storing each call's work RAM as
  differences from the first call's (28,380 bytes for all 83) lets the
  whole frame fit, so the per-routine figures carry the frame's own mix
  (most `$020D0E` calls are for hidden objects and return at once).
- **No single cartridge window.** The calls read only eight 4 KiB pages,
  but from `$020D0E` to `$1EC31F`: the window `[$020000, $1ED000)` is
  1,888,256 bytes, larger than either work RAM. The code reads the
  cartridge through one pointer (`fast_rom`), so each page must sit at its
  own offset from one base. Mednafen does not mirror Low work RAM at
  `$00300000` (the first image stopped with that message); High work RAM
  answers at `$06000000-$07FFFFFF` (checked at boot, 1 and 2 MiB up). So
  `CALLS.BIN` goes to Low work RAM, each page is copied to `$06000000 +
  shift + (address - $020000)`, `fast_rom` is `$06000000 + shift -
  $020000`, and the program picks the first shift that lands every page in
  free High work RAM (above the program and 64 KiB of heap, below the last
  4 KiB). In the port the cartridge would sit in Low work RAM. The calls
  read the cartridge little except for the interpreter's instruction
  fetches.

## Commands

From the worktree root (with `local/inputs` and `local/mednafen` linked to
the main checkout's):

```sh
CHECK_AOT=1 tools/mdrt/natbench.sh build/natbench-host
saturn/natbench/build.sh build/natbench-host/CALLS.BIN
FAST=1 FRAME_TIMES="150 153 156" tools/saturn/run_bench.sh BUILD build/natbench-runs default 120
MEDNAFEN_ARGS='-ss.dbg_cem full' FAST=1 FRAME_TIMES="150 153 156" \
  tools/saturn/run_bench.sh BUILD build/natbench-runs cemfull 120
./invenv.sh python -m pytest -q
```

The two runs went in parallel; a second full-cache run made at the same
time gave the same three screens (identical PNGs).

## Results

### Host (Confirmed, Host)

Busiest frame in 2400-3000 by instructions inside the five routines:
**2797**, 83 calls, 3,489 instructions (window mean 82.9 calls, 2,947.1
instructions; the per-frame load of EXP-0043 fell by 2,946 in this window).

| Routine | Calls | 68000 instructions | 68000 cycles |
| --- | ---: | ---: | ---: |
| `$020D0E` | 30 | 2,342 | 24,370 |
| `$020DF4` | 30 | 273 | 3,756 |
| `$021DD8` | 8 | 73 | 824 |
| `$021E98` | 14 | 166 | 2,106 |
| `$021F6A` | 1 | 635 | 6,112 |
| all | 83 | 3,489 | 37,168 |

Pages read: `$020000` (8,958 bytes read), `$021000` (2,651), `$080000`
(56), `$0FA000` (4), `$161000` (85), `$166000` (94), `$1EA000` (12),
`$1EC000` (8). Host check with everything else at `$A5`: interpreter 0 and
native 0 different, native cycle counts exact on 83 of 83. Translator,
exact timing, five entries as the profile: 258 blocks, 835 instructions;
`replay_run aot` on the 83 captures: 0 different, 0 instructions left to
the interpreter. Captures SHA-256 `130f6612…46f6b8`; `CALLS.BIN` 142,720
bytes, SHA-256 `1d917022…6305347` (derived from the cartridge; not kept).

### Saturn (Confirmed, Emulator)

Image `saturn-natbench.iso` SHA-256 `4358c224…312c8a3d`. Both cache modes:
`T CHK OK`, `N CHK OK 68K CYC OK`, `L CHK OK 68K CYC OK`, `I CHK OK`,
alignment check 0 fails, 0 bus accesses off the fast paths, no overflow.

SH-2 cycles summed over the frame's calls (empty region subtracted):

| Routine | Cand. | Full cold | Full warm | Default cold | Default warm |
| --- | --- | ---: | ---: | ---: | ---: |
| `$020D0E` | T | 139,912 | 121,178 | 111,992 | 99,578 |
| | N | 32,144 | 18,853 | 23,680 | 18,275 |
| | L | 28,232 | 16,518 | 21,104 | 16,011 |
| | I | 1,774,448 | 1,756,016 | 1,402,696 | 1,382,289 |
| `$020DF4` | T | 50,000 | 28,710 | 31,872 | 21,400 |
| | N | 13,896 | 4,781 | 8,688 | 4,823 |
| | L | 11,608 | 3,651 | 7,344 | 3,701 |
| | I | 217,712 | 197,837 | 167,736 | 147,875 |
| `$021DD8` | T | 13,432 | 7,978 | 8,656 | 5,916 |
| | N | 3,920 | 1,404 | 2,544 | 1,362 |
| | L | 2,976 | 965 | 1,904 | 925 |
| | I | 58,416 | 52,476 | 45,376 | 40,564 |
| `$021E98` | T | 28,776 | 20,101 | 18,288 | 12,678 |
| | N | 8,328 | 3,260 | 5,408 | 3,148 |
| | L | 6,888 | 2,556 | 4,480 | 2,443 |
| | I | 130,512 | 119,694 | 102,624 | 93,009 |
| `$021F6A` | T | 15,508 | 14,870 | 14,080 | 13,516 |
| | N | 4,732 | 4,139 | 4,408 | 4,021 |
| | L | 3,428 | 2,899 | 3,144 | 2,810 |
| | I | 399,132 | 398,392 | 343,136 | 342,228 |
| **all** | T | 247,628 | 192,837 | 184,888 | 153,088 |
| | N | 63,020 | 32,437 | 44,729 | 31,629 |
| | L | 53,132 | 26,589 | 37,976 | 25,890 |
| | I | 2,580,220 | 2,524,415 | 2,061,568 | 2,005,965 |

SH-2 cycles per 68000 instruction covered, and the ratio translated /
native:

| Routine | Mode | T | N | L | I | T/N |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `$020D0E` | full cold / warm | 59.7 / 51.7 | 13.7 / 8.0 | 12.1 / 7.1 | 757.7 / 749.8 | 4.4 / 6.4 |
| `$020DF4` | full | 183.2 / 105.2 | 50.9 / 17.5 | 42.5 / 13.4 | 797.5 / 724.7 | 3.6 / 6.0 |
| `$021DD8` | full | 184.0 / 109.3 | 53.7 / 19.2 | 40.8 / 13.2 | 800.2 / 718.8 | 3.4 / 5.7 |
| `$021E98` | full | 173.3 / 121.1 | 50.2 / 19.6 | 41.5 / 15.4 | 786.2 / 721.0 | 3.5 / 6.2 |
| `$021F6A` | full | 24.4 / 23.4 | 7.5 / 6.5 | 5.4 / 4.6 | 628.6 / 627.4 | 3.3 / 3.6 |
| **all** | **full** | **71.0 / 55.3** | **18.1 / 9.3** | **15.2 / 7.6** | **739.5 / 723.5** | **3.9 / 5.9** |
| **all** | default | 53.0 / 43.9 | 12.8 / 9.1 | 10.9 / 7.4 | 590.9 / 574.9 | 4.1 / 4.8 |

Shortest call (call 75, `$021DD8`, 3 instructions: a hidden object),
warm SH-2 cycles: full T 750, N 147, L 87, I 2,250; default T 600, N 137,
L 90, I 1,509. Most of T's 750 is the entry through `m68k_aot_run` (mode
and pointer checks, block lookup, region call and exit), which this
measurement charges to every call. Taking 680 to 750 cycles per call as
that entry, the 83 calls' warm translated time without it is 130,600 to
136,400 cycles, 37 to 39 per instruction, and T/N warm 4.0 to 4.2. In the
port a translated caller pays this only when the call leaves its region.

An earlier image, identical but for six lines of text code (so the code
after it moved), gave in full mode T 245,860 / 191,039, N 63,252 / 33,235,
L 53,060 / 26,904 cycles (cold / warm), T/N 3.9 / 5.7: code placement moves
these figures by up to 2.5%.

Code size in the image (Yaul's build links with LTO, so helpers move
between functions): `sor2_020d0e_build_sprites` 1,368 bytes against 1,088
for the lean copy; the condition-code bookkeeping is a fifth of the sprite
builder's code and about 12% of its time (N against L).

### What the figures say

- The native routines cost **9.3 SH-2 cycles per 68000 instruction warm
  and 18.1 cold** in full cache mode, against **55.3 and 71.0** for the
  translated code: **5.9 times cheaper warm, 3.9 cold**; about 4 times warm
  if the translated code's per-call entry is set aside.
- Cache state matters more for the natives: their cold time is twice the
  warm, the translated code's 1.3 times. Short calls (`$020DF4`, `$021DD8`,
  `$021E98`, 9 to 12 instructions each) are dominated by fixed cost in both.
- Dropping the condition-code bookkeeping (L) saves 16% of the natives'
  time cold and 18% warm (63,020 → 53,132 and 32,437 → 26,589 cycles).
- The interpreter through `m68k_step` costs 720-800 cycles per
  instruction here, 6 times EXP-0042's whole-frame average; it is a
  per-instruction call with transfer timing's test-point search, not the
  runtime's run loop, and is shown only as a bound.

## Projection (Hypothesis)

With the five routines native, a gameplay frame costs: the instructions
still interpreted or translated, at EXP-0042's 0.87-1.05 ticks per 68000
instruction (one tick = 128 SH-2 cycles); plus the native calls; plus about
150 ticks of video conversion; against 3,507 ticks per frame. Native calls
per frame: low end, the instructions they replace (EXP-0043's drop:
2,946 / 1,507 / 3,000 per frame) at the warm 9.3 cycles each; high end, the
larger of those at the cold 18.1 cycles and this frame's whole cold time
(63,020 cycles, 492 ticks, the busiest frame of the first window, 83
calls).

| Window | Plain (EXP-0042) | Plain, the five at their measured translated cost | With the five native |
| --- | ---: | ---: | ---: |
| 2401-3000 (7,179 → 4,233 instr., natives 214-492 ticks) | 182-219% | 146-178% | **115-145%** |
| 6001-6600 (4,605 → 3,098, natives 109-492) | 119-142% | 100-121% | **84-111%** |
| 8401-9000 (7,131 → 4,131, natives 218-492) | 181-218% | 144-175% | **113-142%** |

The middle column replaces EXP-0042's average rate for the removed
instructions with what T cost here (55.3-71.0 cycles, 0.43-0.55 ticks):
these routines were already cheaper than the average translated
instruction, so the gain over a plain image is smaller than the first
column suggests. With the five routines native, the busy windows still
need 13-45% more than a frame; the one- or two-enemy window fits or nearly
fits. Full speed in the busy windows needs the rest of the frame
(4,131-4,233 instructions) at 0.68-0.76 ticks or less per instruction
(87-97 SH-2 cycles), or more of it native.

## Review notes (2026-11-26)

An independent review checked the timer arithmetic, the divisor, the
self-check, the compiler flags and all six screens against the tables, and
found the cycle counts sound. Its caveats:

- **The native figure leaves out the hook.** The table lookup
  (`m68k_native_at`, a binary search) and `native_call`'s bookkeeping
  happen outside the timed region. The reviewer's estimate, not measured,
  is 30–50 cycles per call: 8–12% of the warm native time, which would put
  the warm ratio at about 5.3–5.5.
- **Which ratio is the fair one.** Translated code does not consult the
  native table yet, so today a native routine runs only under an
  interpreted caller, where the translated code would pay its entry on
  every call: 5.9 warm and 3.9 cold is that comparison. The "about 4 times"
  figure describes a translated caller, which needs a translator change
  first.
- **The projection's inputs are weaker than its table suggests.** The
  0.87–1.05 ticks per instruction is the first game's whole-frame rate
  (EXP-0035), which EXP-0042 only applied to the second game as a
  hypothesis. These five routines cost 0.43–0.55 ticks per instruction
  translated, less than that average. If the plain column's total is
  right, the code that remains must cost about 1.18–1.40 ticks per
  instruction, and the last column becomes roughly 150–190%, 103–132% and
  150–184% instead of 115–145%, 84–111% and 113–142%. Which reading is
  right cannot be told without timing the second game itself on the
  Saturn; neither has been measured.
- **Cold figures.** The empty region is measured warm only, so each cold
  run is charged a few cache misses of the harness itself: perhaps 6–13%
  of the native cold time and 2–3% of the translated, so the cold ratio of
  3.9 is slightly understated.
- **Unverified.** That the translated candidate never falls back to an
  interpreter step on the Saturn (transfer timing) is shown on the host
  with exact timing only; there is no counter in the image.

## What this does not cover

- **Console hardware.** Mednafen only; EXP-0035 found the console about 2%
  slower than Mednafen for the port's route. An unaligned 32-bit access
  faults on a real SH-2; the alignment check (C level, every native memory
  primitive) found none on these calls, but the generated code was not
  checked at instruction level.
- **Memory placement.** The cartridge pages sat in High work RAM; the port
  keeps the cartridge in Low work RAM, whose costs EXP-0035 measured
  separately, and a 2 MiB cartridge does not fit there at all. Work RAM (64 KiB) was in High
  work RAM, as in the port.
- **The rest of the game.** One frame, 83 calls; the frame mix of other
  windows, stages and two players differs. The hook's own cost in the
  interpreter (a binary search per BSR/JSR) and `$020BDC`, which calls the
  five, were not measured.
- **Interrupts and the run loop.** Measured with interrupts masked, one
  call at a time; the translated candidate enters through `m68k_aot_run`
  on every call.
- **Cold** means a purged cache, which is colder than a call after a short
  stretch of other code.

## Evidence kept

`local/natbench/EXP-0044/` in the worktree that ran it: the three screens
of each mode (`default-15x.png`, `cemfull-15x.png`), both Mednafen logs,
`pack.txt`, `stats.txt`, the build log and the image's `SHA256SUMS`. Build
folders, captures and run folders are deleted.
