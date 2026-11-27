# EXP-0041 — Chaos build and stack watermark

Host track H6, 2026-11-26. Saturn emulator runs only.

## Question

On the console, the port once went wrong at random: the BIOS does not save
MACH/MACL around the SCU interrupts it dispatches, and Yaul's handlers
multiply ([EXP-0034](../EXP-0034/README.md), D-038). Mednafen's timing never
showed it. Separately, a stack overflow once corrupted work RAM
([EXP-0030](../EXP-0030/README.md), D-034).

1. Would the route benchmark's work RAM checks (`BENCH_CHECK=1`, 258 checks)
   catch a MACH/MACL fault if one happened?
2. Does the port stay exact when interrupts arrive at varying phases?
3. How deep does the master SH-2 stack go?

## Hypotheses and predictions

- **H1.** With the MACH/MACL guard in place, an FRT interrupt at a varying
  period through the whole route does not change the emulation. Prediction:
  `WRAM 20D29C91` and all 258 checks OK.
- **H2.** With the guard's restore replaced by junk values, some interrupted
  multiply gets a wrong result and the checks see it. Prediction: a `BAD`
  result with a first bad frame.
- **H3.** The stack stays well under the 8 KiB between `0x06002000` and
  `0x06004000`.

## Changes

### `BENCH_CHAOS={1|2}`, emulator runs only

`build.sh` passes it to the `Makefile` (`-DBENCH_CHAOS=n`). It implies
`BENCH_SAMPLE=1`. `main.c` stops the build with an `#error` when:
- the value is not 1 or 2;
- `PORT_BENCH` or `BENCH_CHECK` is missing (the checks are what it tests);
- `BENCH_SAMPLE` is missing.

Through `BENCH_SAMPLE`, it also cannot combine with `MDRT_PROFILE`,
`BENCH_DUMP`, `BENCH_CCR` or `BENCH_CCR_MATRIX`. The report's `STACK` line
ends with `CHAOS <n>`, so a chaos image cannot pass for a card image.

**Jitter (both values).** The sampler's FRT output compare A interrupt
(level 13, `sampler.c`) starts when the route starts, not at the last
window, and stops at its end. It keeps recording samples; its report then
covers the whole route. The handler is unchanged apart from the period:
- a 16-bit Galois LFSR (taps `0xB400`, maximal period 65,535, seed
  `0xACE1`) steps once per interrupt;
- the period is its low six bits, less 8 when above 55, plus 5: 5 to 60
  FRT/128 ticks (values 53 to 60 are twice as likely as the rest);
- the next compare is the counter plus that period, as before. The handler
  still only reads the counter.

The state and the period are two 16-bit words after `_sampler_waiting`. The
period is stored and read back later, when all four saved registers are in
use. So the handler still uses and saves only r0–r3, and does not multiply.

**Forced fault (`BENCH_CHAOS=2`).** Each `scu_wrap_<n>` saves MACH/MACL as
before. After the BIOS-dispatched handler returns, it writes `0xDEADBEEF`
to MACH and `0x0BADF00D` to MACL instead of restoring them. This is the
fault of EXP-0034, forced on every SCU interrupt.

### Stack watermark, every `PORT_BENCH` build

**What lies between `0x06002000` and `0x06004000`.**
- Yaul's linker script (`yaul.x` in the pinned image) declares the master
  stack as 8 KiB below `0x06004000`. `__master_stack_end` is
  `0x06002000`. Its slave stack region is `0x06000C00`–`0x06002000`.
- The `Makefile` sets the master stack to `0x06004000` and the slave stack
  to `0x06001E00`. `crt0` loads r15 from `__master_stack`. The slave's stack
  grows down from `0x06001E00`, below the bound.
- The image's sections all start at `0x06004000` or above (`readelf -l` in
  each build log). Yaul's `cpu_dual_executor_get` uses the same bounds to
  tell the master's stack from the slave's.
- The BIOS loads the IP to `0x06002000` at boot. It is dead once the first
  program runs.

Nothing else lives there, so `0x06002000` is the lower bound.

**Method.**
- First thing in `main`, `bench_stack_fill` reads r15 and sets every word
  from `0x06002000` up to 256 bytes below r15 to `0x5A5A5A5A`. (Since
  commit `68cf943` the fill starts at `0x06003000`, `BENCH_STACK_LOW`, to
  stay off the initial program area; the figures here used `0x06002000`.)
- After the route, before the report, `bench_stack_used` finds the lowest
  byte that is no longer `0x5A`. It reports `0x06004000` less that address.
- Interrupt frames count, since they use the same stack. Stack use before
  `main` (crt0, `user_init`) is not seen. A deepest byte that happens to
  hold `0x5A` would make the figure a few bytes low.

**Report line.** `  STACK <bytes>`, and `  CHAOS <n>` after it in chaos
builds. It takes the fourth line of the screen, which was blank: between
`FRT /128 TICKS (BUDGET 3507/FRAME)` and the column header. No other line
moves. The cache matrix report puts it in its own blank fourth line.

## Setup

- Tree: `6606a3b` plus this change.
- SDK: Yaul 1.0.0 image `ijacquez/yaul@sha256:68f7dc6f…9e8104`.
- Mednafen 1.32.1, quiet profile, default cache mode, region NA,
  `FAST=1` (sound off, unthrottled; 90 emulated seconds).
- ROM: `local/inputs/streets-of-rage-world.gen` (SHA-256 `dd44f120…a95c0`).
- Route: the 2,580-frame combat route, paced, checks every 10 frames.

## Commands

```sh
PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 BENCH_CHAOS=1 saturn/port/build.sh
PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 BENCH_CHAOS=2 saturn/port/build.sh
PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 saturn/port/build.sh
PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 MDRT_PROFILE=1 saturn/port/build.sh
PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 BENCH_SAMPLE=1 saturn/port/build.sh
FAST=1 tools/saturn/run_bench.sh BUILD_DIR local/mdrt/exp35/raw LABEL 90
```

## Images

| Label | Switches beyond the route's | BIN SHA-256 | `.text` | High WRAM end |
| --- | --- | --- | ---: | --- |
| `h6-chaos1-{a,b,c}` | `BENCH_CHAOS=1` | `4f69f97d…6136fe0` | 744,288 | `0x060F7080` |
| `h6-chaos2-a` | `BENCH_CHAOS=2` | `f4b94659…0cd8b5e` | 744,416 | `0x060F7080` |
| `h6-exact` | none | `8829f651…036e77a` | 743,200 | `0x060F6080` |
| `h6-prof` | `MDRT_PROFILE=1` | `25373379…7c68ccc8` | 743,808 | `0x060F6000` |
| `h6-samp` | `BENCH_SAMPLE=1` | `f2908ad7…930f2bd2` | 744,272 | `0x060F7080` |

Build logs and final screens: `local/mdrt/exp35/raw/h6-*` (untracked). The
build folders were deleted once these figures were recorded.

## Results

All five images booted and ran the whole route (2,580 frames).

### `BENCH_CHAOS=1`, three runs

The three final screens are byte-identical (`report.png` SHA-256
`595e8fae…`). Each shows:

```
SOR1 ROUTE BENCHMARK  2580 FRAMES
FRT /128 TICKS (BUDGET 3507/FRAME)
STACK 1396  CHAOS 1
FRAMES  STEP/F   MAX  CONV/F VIDEO/F OVER  VB
 360    1427  6619      77    1951    97  360
 740    1551  6338      76    1834   222  740
 820    1575  7475      65    1809   226  820
 660    1737  4224     106    1648   203  660
SAMPLES 254021 OTHER 290 WAIT 65535
R42153 I16938 B19176 V5633 S2312
A26305 M11570 L5655 O885
WRAM 20D29C91 INSNS 29947588
SOUND 5351 TRIES 1
CHK 258 OK
```

(The 14 region rows are left out here; they are in the images.)

- **Exact, all three:** `WRAM 20D29C91`, `INSNS 29947588`, 258 checks OK.
- About 254,000 interrupts over the route, about 98 per frame. The WAIT
  bucket saturated at 65,535; so did nothing else.
- Step/F rose by 3–4% over the exact bench (combat 1,737 against 1,666),
  the sampler's known cost at a similar average period.

### `BENCH_CHAOS=2`

```
SOR1 ROUTE BENCHMARK  2580 FRAMES
FRT /128 TICKS (BUDGET 3507/FRAME)
STACK 1388  CHAOS 2
FRAMES  STEP/F   MAX  CONV/F VIDEO/F OVER  VB
 360    1429  6626      76    1949   102  360
 740    1537  6340      76    1848   217  740
 820    1497  7371      65    1888   241  820
 660    1638  4064     106    1746   189  660
SAMPLES 253977 OTHER 267 WAIT 65535
R40391 I16122 B19061 V5649 S2359
A24710 M11582 L5662 O900
WRAM 20D29C91 INSNS 30206601
SOUND 5351 TRIES 1
CHK BAD 24 FIRST 1230
```

- **The checks failed:** 24 of 258 bad, the first at frame 1230 (in the
  Stage 1 window, which starts at frame 1101).
- The instruction count changed: 30,206,601 against 29,947,588. The
  emulated game took another path.
- **The final work RAM digest still matched the reference (`20D29C91`).**
  The game's state came back into line before the route ended. Judged by
  the final work RAM digest alone, the run would have passed; the
  instruction count and the checks show the divergence.

### No `BENCH_CHAOS`

```
SOR1 ROUTE BENCHMARK  2580 FRAMES
FRT /128 TICKS (BUDGET 3507/FRAME)
STACK 1320
FRAMES  STEP/F   MAX  CONV/F VIDEO/F OVER  VB
 360    1370  6364      73    2016    44  360
 740    1490  6083      73    1900   136  740
 820    1514  7168      62    1876   124  820
 660    1666  4034     102    1724    85  660

INSNS 29947588
CYCLES 330144588
WRAM 20D29C91 DONE
VDP2 MAPS 61F5428E
TILES BAD 0  VSEQ 81…9DC5 (partly under a sprite)
SOUND 5351 TRIES 1
NOW ED40
RQ 35E/35E
DQ 2F/2F
REGION A0
CHECKS 258
ALL OK
```

- **Exact**, as before this change.
- Step/F 1,370 / 1,490 / 1,514 / 1,666, as in cache.md's switch-off run
  (1,372 / 1,492 / 1,514 / 1,666). The watermark costs nothing in the route.

### Profiled and sampler benches

- **`MDRT_PROFILE=1`:** the usual profile screen, with `STACK 1372` in the
  fourth line. `WRAM 20D29C91 INSNS 29947588`, `SOUND 5351 TRIES 1`,
  `CHK 258 OK`. Combat Step/F 1,710; FRAME 1,642, RUN 1,629, AOT 1,497 per
  combat frame.
- **`BENCH_SAMPLE=1`:** the usual sampler screen, with `STACK 1404`.
  `SAMPLES 62466 OTHER 125 WAIT 27248`, `WRAM 20D29C91 INSNS 29947588`,
  `SOUND 5351 TRIES 1`, `CHK 258 OK`. Combat Step/F 1,726, as in samp.md.

### Stack depth

| Image | `STACK` (bytes) |
| --- | ---: |
| exact | 1,320 |
| profiled | 1,372 |
| chaos 2 | 1,388 |
| chaos 1 | 1,396 |
| sampler | 1,404 |

The sampler's interrupt adds its 24-byte frame (exception frame and four
registers) on top of whatever it interrupts. That accounts for part of the
rise from the exact image.

## Interpretation

- **H1 Confirmed** (Saturn emulator, this image and seed). With the guard,
  about 254,000 interrupts at varying phases left the emulation exact.
  Mednafen is deterministic: the three runs were identical, so they show
  one interrupt schedule three times, not three schedules. Other schedules
  need other seeds.
- **H2 Confirmed** (Saturn emulator). Without the restore, the checks caught
  the fault: first bad frame 1230. So the checks would have caught
  EXP-0034's fault where it touched work RAM. The final work RAM digest
  alone would not have: it matched.
  - Whether the fault needs the jitter to show in Mednafen is **Unknown**.
    A forced fault without jitter was not built.
  - Why the work RAM came back into line is a **Hypothesis**: the wrong
    values sat in state the game later rewrote.
- **H3 Confirmed** (Saturn emulator). The deepest use in `main` and the
  interrupts was 1,404 bytes, 17% of the 8 KiB master stack. The console's
  interrupt timing differs from Mednafen's; nesting there could go deeper.
- **EXP-0030's account is in doubt (Hypothesis).** EXP-0030 put a 2 KiB
  buffer (128 × 16 bytes) on the master stack and blamed a stack overflow
  for the corrupted work RAM. With today's depth that buffer would reach
  about 3.4 KiB, well inside 8 KiB, and the master stack has started at
  `0x06004000` since EXP-0010. Below `0x06002000` lie only the gap above
  the slave's stack and the slave's stack, not the emulated work RAM. So
  the 2,048-byte buffer alone could not have overflowed into it. A write past
  the buffer's own end, or a deeper call path then, would fit better. Not
  tested.

## Remaining questions

- Does the fault show in Mednafen without jitter?
- Do other LFSR seeds give the same exact result under `BENCH_CHAOS=1`?
- What is the stack's depth on the console, and before `main`?
- What corrupted work RAM in EXP-0030, if not a stack overflow?
