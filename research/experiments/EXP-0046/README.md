# EXP-0046 — Native routines for the second game's `$00EDDC` cluster

Native rewrite, batch 3 ([design](../../../docs/superpowers/specs/2026-11-26-native-rewrite-design.md),
rules and tools as in [EXP-0043](../EXP-0043/README.md)), 2026-11-27.
**Confirmed, Host** for the replay and whole-route results on this route,
and for the poked replays of paths the route never took; **Hypothesis**
for every Saturn cost figure.

## Question

Can the next six hot routines of the second game (`$00EDDC`, `$00F342`,
`$00F234`, `$00EFA0`, `$010AF0`, `$007B20`; 11% of executed instructions
on EXP-0042's route) be replaced by C as in EXP-0043, including paths the
route never took, and how much interpreted work does that remove?

## Setup

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0
  (clang-2100.3.34.2), Python 3.13.13; line coverage with the same
  toolchain's `llvm-cov`. SH-2: `sh2eb-elf-gcc` 11.2.0 from
  `docker.io/ijacquez/yaul@sha256:68f7dc6f…285e9104`.
- **Base** commit `b95ed65` (five native routines, EXP-0043).
- **Inputs** as EXP-0043: `streets-of-rage-2-usa.md` (SHA-256
  `4a314edb…1369b1`), `local/mdrt/sizing/sor2-pcs.txt` (SHA-256
  `69c8ed69…9e533758`).
- **Route** EXP-0042's 9,300 frames (EXP-0043's Setup gives it in full).

## What was built

| Entry | File | What it does | Calls on route | Called from |
| --- | --- | --- | ---: | --- |
| `$00EDDC` | `sor2_00eddc.c` | apply a large object's velocity, kept inside the stage's walkable area | 54,187 | `$00DDF0` (the per-object pass over `$FFEF00`), `$00EFA0` |
| `$00F342` | `sor2_00f342.c` | an enemy picks the player it goes for, stricter rules | 16,826 | `$013DD0`, `$013FE2`, `$0165BE`, `$016722` |
| `$00F234` | `sor2_00f234.c` | an enemy picks the player it goes for | 14,519 | `$00E65A`, `$00F49A`, `$00F526`, `$00F5D0`, `$013DE8`, `$013E10`, `$0165F6` |
| `$00EFA0` | `sor2_00efa0.c` | one step of an enemy's eight-way walk, then `$00EDDC` | 12,436 | `$013EF2`, `$0166F0` |
| `$007B20` | `sor2_007b20.c` | a byte timer at `$FFFC4C` and the animation of small objects of type `$6C` | 7,336 | `$0076A8` (the gameplay frame) |

Call sites are the executed ones (`tools.m68k.ccr_use`). The native call
count on the whole route matches the entries counted at these addresses,
so every entry on the route was a BSR or JSR the hook catches.

- **`$00EDDC`.** X and Y are 16.16 at +$20/+$24, the velocity at
  +$40/+$44. A row of the table at `$00D890` (the list for stage
  `$FFFC42`, row `$FFFC44` * 8) gives the area: X between -$40 and $1000,
  two optional slanted edges (bit 0 and bit 1 of the row's +$C, X ranges at
  +$4/+$6 and +$8/+$A, two X per line of Y from the row's +$0; bit 2 makes
  the left edge a plain wall at +$4), Y above `$FFFC26` + $D8 when moving
  down and below the row's top when moving up. D5.B reports an X clamp,
  D3.B a slanted edge. With bit 5 of +$49 and an X clamp, the object at
  +$86 (held) is moved to the holder's X less an offset from `$005692` or
  `$00561A`. The row is read through one host pointer, checked once.
- **`$00F234` / `$00F342`.** The enemy keeps its target (+$D8) while a
  countdown (+$DC) is not negative and the target's state word is nonzero
  and below $32 (`$00F342` also: not $0A, $06, $08). Otherwise it takes
  the nearer player in play by |dX| + |dY| (`$00E610` and `$00E624` test
  `$FFEF00` and `$FFF000`; `$00F342` first needs bit 7 of the player's
  +$49), restarts the count at $1E, and returns carry clear with A0 the
  target, D0 the distance, D2/D3 |dX|/|dY| and D1 direction bits; with no
  player in play, carry set. Both are one C function with a flag
  (`sor2_nearest_player`, in `sor2_00f234.c`); `$00E610`/`$00E624` are
  inlined, their return addresses and the saved D4-D7/A1 written below A7
  as the original leaves them.
- **`$00EFA0`.** Direction +$D2 & 7 selects signs from a table at
  `$00EF90`; the speed (+$D6) in 16.16 is added to the velocities; the
  animation request +$0E keeps its facing bit and gets D3.W (walking the
  way it faces) or 2 (backwards). It calls `$00EDDC`'s C function directly
  and clears +$D0 when X was clamped or the position did not change.
- **`$007B20`.** While `$FFFC4C` is nonzero, `$FFFC4E` takes a value from
  `$007B44` and the timer counts down, and the 13 small objects at
  `$FFFA60` of type $6C request animation 2; afterwards `$FFFC4E` is
  cleared and those that showed their last frame request animation 0.
  What the timer and the type stand for is not established.
- **Not done: `$010AF0`.** It walks the six objects at `$FFF700` and, for
  each whose state word is nonzero (2,325 of 44,562 passes), calls its
  handler through a table (`JSR (A0)`), then `$010F0C`, in the middle of
  the loop. A native version needs to run those handlers (68000 code, not
  in tail position) from C: `m68k_call`, which another agent is adding,
  is not in this tree. `$010F0C` itself is a 13-instruction leaf (apply
  both velocities, as the end of `$00EDDC` without the clamps) and a
  candidate.
- **Replay pokes** (`tools/mdrt/replay_run.c`, `REPLAY_POKE`): changes
  applied to every capture's work RAM before the reference and the
  candidate run it, `[aN+]HEX=VALUE` or `|=VALUE`, size from the value's
  digits. Unit test in `tests/c/test_replay.c`. This is how the paths the
  route never took were checked: the interpreter runs the changed capture
  as the reference, so a poked replay is a replay, not a guess.
- `replay.sh` and `native_parity.sh` build every `src/native/sor2/*.c`
  (the C test suite already did).

The routines' paths that did not run on the route: `$00EDDC` with bit 0 of
the row's flags (no first-stage row has it) and the held object;
`$00F234`/`$00F342` with the second player in play, or no player, or a
kept target in an excluded state; `$00EFA0` with an unchanged position;
`$007B20` with any type $6C object. Each was taken by pokes below.

## Commands

From the repository root, with `R` the route:

```sh
./invenv.sh python -m pytest -q
# Replay, per routine (EVERY 13, 4, 3, 3, 2):
ROM=local/inputs/streets-of-rage-2-usa.md ROUTE="$R" REPLAY_RANDOM=1 REPLAY_MAX=5000 \
  REPLAY_EVERY=13 CANDIDATES=native tools/mdrt/replay.sh EDDC OUT/eddc
# Poked replays: the same with REPLAY_MAX=2000, REPLAY_POKE="<one line below>"
# and EVERY 26 (EDDC), 6 (F234, EFA0), 7 (F342), 4 (7B20).
tools/mdrt/native_parity.sh OUT/parity
# Load: as EXP-0043 (-DMDRT_PROFILE run_mdrt, --frame-stats), plain, at b95ed65
# (a git archive) and after, then
./invenv.sh python -m tools.mdrt.route_load STATS --window 600 --at 2401 --at 6001 --at 8401
# Coverage: replay_run.c, m68k.c and src/native/sor2/*.c built with
# -O0 -fprofile-instr-generate -fcoverage-mapping, run on the base and poked
# captures, then xcrun llvm-profdata merge / llvm-cov show.
# SH-2: as EXP-0043.
```

Poke lines (`a2+` is the routine's object; others are work RAM offsets):

```text
$00EDDC
FC42=0000 FC44=000C
FC42=0000 FC44=000C a2+20=0020
FC42=0000 FC44=000C a2+20=0020 a2+44=FFFF0000
FC42=0008 FC44=0006
FC42=0008 FC44=0006 a2+20=0070
FC42=0008 FC44=0006 a2+20=0070 a2+44=FFFF0000
a2+49|=20 a2+20=FFB0 a2+86=FFFFF700
a2+49|=20 a2+20=1100 a2+86=FFFFEF00
FC42=0006 FC44=000A a2+20=0100 a2+44=FFFF0000
FC42=0000 FC44=000C a2+20=FF00
FC42=0000 FC44=000C a2+20=0020 a2+24=F8A0
FC42=0000 FC44=000C a2+20=0200 a2+24=08A0
FC42=002C FC44=0006 a2+20=0050 a2+44=FFFF0000
$00F234
a2+DC=0000 EF00=0000
a2+DC=0000 EF00=0040
a2+DC=0000 F000=0002 F020=0100 F024=0080
a2+DC=0000 F000=0002 F020=0100 F024=0080 EF20=7000
a2+DC=0000 EF00=0000 F000=0002 F020=0100 F024=00A0
a2+DC=0000 F000=0002 EF20=0100 EF24=0080 F020=0100 F024=0080
a2+DC=0000 F000=0040 F020=0100 F024=0080
a2+DC=0005 EF00=0000
a2+DC=0005 EF00=0032
a2+DC=0005 EF00=0031
a2+DC=0005 a2+D8=FFFFF000 F000=0002 F020=0100 F024=0080 F00E=0001
$00F342: the eleven $00F234 lines, those with a2+DC=0000 prefixed by
"a2+DC=0000 EF49|=80 F049|=80", and
a2+DC=0005 EF00=000A
a2+DC=0005 EF00=0006
a2+DC=0005 EF00=0008
a2+DC=0000 EF49=00
a2+DC=0000 EF49=00 F049=80 F000=0002 F020=0100 F024=0080
a2+DC=0000 EF49|=80 F049=00 F000=0002
a2+DC=0000 EF49|=80 F049=80 F000=0002 F020=0100 F024=0080 EF20=7000
a2+DC=0000 EF49=00 F049=80 F000=0000
$00EFA0
a2+D6=0000 a2+40=00000000 a2+44=00000000
a2+D6=0000 a2+40=00000000 a2+44=00000000 a2+D0=0005
$007B20
FC4C=05
FC4C=3F FA6C=006C FBEC=006C FB0C=006C
FA6C=006C FBEC=006C FBFE=01 FB0C=006C FB1E=00
FA6C=006C FA7E=01 FBEC=006C FBFE=00
FC4C=01 FBEC=006C FBEE=0003
FBEC=006C FBFE=01 FBEE=0001
```

`FC42=002C FC44=0006` points into code, not the area table: no row of
the table (stage words 0-$1E, sections 0-$3F) has bit 0 set with a left X
above -$40, so the branch that keeps Y below
the row's +$0 after a slanted left edge cannot be reached from the table;
the poke reaches it with whatever those bytes are.

## Results

### Replay (Confirmed, Host)

Captures spread over the whole route (pseudo-random gaps), at the final
commit:

| Routine | Calls on route | Captured | Frames | In 2400-3600 | In 8400-9300 | Different | Cycle estimate exact |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: |
| `$00EDDC` | 54,187 | 4,204 | 1960-9298 | 893 | 578 | 0 | 4,204 |
| `$00F342` | 16,826 | 4,206 | 1987-9300 | 1,280 | 871 | 0 | 4,206 |
| `$00F234` | 14,519 | 4,842 | 1988-9300 | 1,295 | 1,049 | 0 | 4,842 |
| `$00EFA0` | 12,436 | 4,138 | 1988-9298 | 1,419 | 805 | 0 | 4,138 |
| `$007B20` | 7,336 | 3,658 | 1960-9300 | 601 | 448 | 0 | 3,658 |

Compared: every register, PC, SR, all of work RAM (the stack below A7
included: the saved registers and return addresses the originals leave
there) and bus writes. No capture was unsupported; no alignment check
fired.

Poked replays, same comparison:

| Routine | Poke lines | Captures | Different | Cycle estimate exact |
| --- | ---: | ---: | ---: | ---: |
| `$00EDDC` | 13 | 26,000 | 0 | all |
| `$00F234` | 11 | 22,000 | 0 | all |
| `$00F342` | 19 | 38,000 | 0 | all |
| `$00EFA0` | 2 | 4,000 | 0 | all |
| `$007B20` | 6 | 11,082 | 0 | all |

With the plain and poked captures together, every line of the five files
ran except the `nat_fault` returns (llvm-cov: `$00EDDC` 97.4%
of lines, the rest the three fault returns; `sor2_00f234.c` all lines
across the two routines' runs). The poked replays found one defect: a
`BCC.W` in `$00F342` (`6400 001A`, a word displacement) costed as a short
branch, 4 cycles low on the path where player 1 is taken and player 2 is
out of play; fixed before these results.

### Whole route (Confirmed, Host)

`NATIVE PARITY OK` (rule as EXP-0043):

- Plain: `9300 frames, 102791254 insns, 1190347262 cycles`,
  `vdp=F52AC1BE`, the pre-hook totals.
- Native: 768,789 native calls (675,921 before; the new routines add
  92,868, every call to them on the route), 79,913,188 instructions,
  1,190,347,268 cycles, the same final VDP digest.
- Pictures equal on all 9,300 frames.
- Work RAM differs in 16 frames, all excused, none with a differing
  picture: EXP-0043's 15 and frame **1796** (plain and native both at
  `$00070E`, equal again at 1797). Like 1790, that frame ends with work in
  progress at `$00070E`, which the two runs, a few cycles apart, stop at
  different points; what `$00070E` does was not traced.

### Load (Confirmed, Host)

Non-idle interpreted 68000 instructions per frame (`insns - idle_insns`);
a native routine counts as the one BSR or JSR that calls it. Median: the
mean of the two middle frames.

| Window | Plain mean / median / 95th / max | Before (`b95ed65`) | After | Native calls per frame, after |
| --- | --- | --- | --- | --- |
| 2401-3000 | 7,179 / 7,120 / 8,674 / 11,303 | 4,233 / 4,162 / 5,666 / 8,619 | 3,289 / 3,188 / 4,661 / 7,541 | 101.7 (max 108) |
| 6001-6600 | 4,605 / 4,414 / 5,756 / 7,417 | 3,098 / 2,892 / 4,256 / 5,795 | 2,655 / 2,448 / 3,791 / 5,297 | 91.9 (93) |
| 8401-9000 | 7,131 / 7,256 / 8,478 / 11,373 | 4,131 / 4,060 / 5,413 / 8,461 | 3,255 / 3,078 / 4,568 / 7,403 | 99.8 (107) |

The five routines remove a further 22%, 14% and 21% of what EXP-0043 left
(means); against the plain run the native routines now remove 54%, 42% and
54%. The busiest 600-frame window from frame 2401 falls from 4,317
(8633-9232) to 3,360 (8693-9292); plain 7,673 (8694-9293).

### SH-2 size (Hypothesis for cost)

Compiled alone at `-O2` with the Saturn build's compiler and specs:

| File | `.text` bytes |
| --- | ---: |
| `sor2_00eddc.c` | 1,592 (3,176 with the generic accessor for each row read) |
| `sor2_00f234.c` (both variants) | 2,044 |
| `sor2_00f342.c` (a wrapper) | 12 |
| `sor2_00efa0.c` | 840 |
| `sor2_007b20.c` | 372 |
| `sor2_natives.c` (table, 10 entries) | 84 |

No SH-2 timing was measured.

## What this shows and does not show

- **Confirmed (Host):** the five routines end 3,600-4,800 captured calls
  each exactly as the interpreter does (registers, SR, work RAM with the
  stack below A7, bus writes, cycles), and 101,082 poked captures that
  take every path the code has; over 9,300 frames every picture is equal
  and work RAM is equal at every frame not ending with work in progress.
- **Confirmed (Host):** non-idle interpreted instructions per gameplay
  frame fall by about a fifth from EXP-0043's figures.
- **Poked paths:** they are proven equal on states made by changing
  captures, not on states the game produced. Rows of the area table for
  later stages, two players, and held objects were exercised this way
  only.
- **Not done:** `$010AF0` (needs `m68k_call`, see above). `$00E610` and
  `$00E624` are inlined in `$00F234`/`$00F342`, not installed as natives
  of their own (they are also called from elsewhere).
- **Interrupts:** as EXP-0043, a native call is atomic; `$00EFA0` with
  `$00EDDC` inside averages 992 cycles on the route.
- **Hypothesis:** the SH-2 cost; only code size was measured.
- Not explained: the meaning of `$FFFC4C`/`$FFFC4E`, type $6C, enemy
  states $0A/$06/$08, bit 7 of +$49, and what `$00070E` does at frame 1796.

Run folders, captures, coverage builds and binaries were in the scratch
directory and are deleted.

## Rules in force, and task 7 (2026-11-27)

The replay results above were obtained at `b95ed65`, before batch 2's
harness changes: all of work RAM was compared, but the native candidate
was called with the capture's return address still on the stack (A7 at
the routine's entry as the 68000 sees it), cycle counts were reported and
could not fail a capture, and device reads made a capture unsupported.
After the merge the replay and the hook call a native routine with A7
above the return address, and batch 2's dead-stack mask (lowest A7 to exit
A7 not compared) hid that `$00F234`/`$00F342` and `$00EFA0` then wrote
their saved registers and inner return addresses 4 bytes too high.

Under task 7's tightened rules ([EXP-0045](../EXP-0045/README.md#task-7-tightened-rules-results-again-2026-11-27):
only return address slots masked, reads and writes one sequence, cycle
mismatches fail) that offset showed in every capture and is fixed; the
five routines and the 51 poke lines are replayed again there: 0 different,
0 cycle mismatches. The out-of-range cases that called `nat_fault` (the
object or A7 outside work RAM, the area list or row outside the cartridge
and work RAM, no fast work RAM) now hand the routine back to the 68000
code before anything changes (`nat_decline`), so the original reads
whatever it would.
