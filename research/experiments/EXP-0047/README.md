# EXP-0047 — Native routines called from translated code (host)

Native rewrite ([design](../../../docs/superpowers/specs/2026-11-26-native-rewrite-design.md)),
2026-11-27. **Confirmed, Host** for everything below; nothing was run on
a Saturn or an emulator.

## Question

The interpreter calls a native routine in place of a `BSR`/`JSR` to a
listed entry ([EXP-0043](../EXP-0043/README.md)); translated code ignored
the table, so a Saturn build (translated code, interpreter as fallback)
could not use the natives. Can the translator emit direct calls that
behave exactly as the interpreter's hook, and does the second game,
translated for the first time, match the interpreter over its route, with
and without natives?

## Setup

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0
  (clang-2100.3.34.2), Python 3.13.13.
- **Base** commit `a24e69f`; this change is `462d1e1` on top of it.
- **Inputs** (in `local/inputs/`, read only):
  - `streets-of-rage-2-usa.md`, SHA-256
    `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`
  - `streets-of-rage-world.gen` (first-game regression), SHA-256
    `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`
  - `local/mdrt/sizing/sor2-pcs.txt` (EXP-0042's executed-address counts),
    SHA-256 `69c8ed69…9d533758`, for the coverage figures only.
- **Route** EXP-0042's 9,300 frames, `ntsc-u`, cold start (EXP-0043's
  Setup). Timings exact, transfer and bulk as stated.

## What was built

- **Translator profile** `saturn/port/sor2_aot_profile.txt` (SHA-256
  `02e0c2d9…ec94de0841`): 2,647 block entries with their instruction
  counts, from `tools/m68k/profile_entries.py` on the instruction trace of
  a `-DMDRT_TRACE_HOOK` `run_mdrt` over the whole route, piped through a
  FIFO (nothing stored), skipping the wait loop `$001A4E`/`$001A52`. The
  counted runs add up to 49,429,395 instructions, the route's 102,791,254
  less the wait loop. `profile_entries` now reads traces line by line
  (`-` is standard input) and takes `--skip ADDR` in place of the first
  game's default skips.
- **`tools/mdrt/sor2_parity.sh OUT_DIR [REFERENCE]`** in the manner of
  `route_parity.sh`: translates with the profile (`AOT_MAX_INSNS`, default
  6000), builds the interpreter runner and the translated runner
  (`-DMDRT_IRQ_LOST`; transfer builds link the static test points of the
  same profile), plays the route with each and requires equal digests of
  the summary line, the per-frame CPU trace, the per-frame work RAM (hashed
  through a FIFO as written, 610 MB unstored) and the 264 checkpoint
  pictures, with `lateness_max` and `held` left out as in
  `route_parity.sh`. `NATIVES=1` builds both runners with
  `src/native/sor2/*.c` (`-DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN`), plays
  both with `--natives sor2` and translates with `--natives`; in exact
  timing it then runs `native_parity.sh` with the translated runner as
  candidate.
- **`aot_recomp --natives FILE`** (lines `ADDR SYMBOL`). A `BSR`, or a
  `JSR` to an absolute or PC-relative address, whose static target is
  listed becomes `AOT_NATIVE_CALL(SYMBOL, CALL_CYCLES, RUN_INDEX, NEXT_PC)`
  and `exit_pc = NEXT_PC`; the file declares
  `uint32_t SYMBOL(m68k_t *cpu);`. The call still ends its block (a
  `BSR`/`JSR` is a test point in transfer timing), so the code after it
  is a block of its own reached by a constant `goto`. No block starts at
  a listed entry. `JSR (An)` and table jumps stay ordinary calls.
  **Without `--natives` the output is byte-identical** to the base for
  both games in all three timings (checked with `cmp`).
- **`AOT_NATIVE_CALL`** and `aot_native_call` (`src/mdrt/m68k_aot.h`).
  Charges what `native_call` in `m68k.c` charges: the call's cycles, the
  routine's, 16 for the RTS, and in exact timing 2 for each refresh due in
  that time (the same loop, on the same fields). Around the call the CPU
  is made current as the interpreter has it inside the `JSR`: PC after the
  call, `cycles` at the call's start, `instructions` before it (the
  block's count plus the run's earlier instructions, which a run adds
  only at its end), `refresh_at` (exact) or the bulk delay settled to the
  call's start (relaxed timing), `aot_insn_index` 0; afterwards the block
  takes its time, count and deadline back. So a native that runs 68000
  code on the interpreter (`m68k_call`, added in parallel by another
  task) sees the interpreter's state. Delay a relaxed-mode routine
  settles itself stays in `cycles`, as `aot_bulk_settle` leaves it. A
  fault, an interrupt request or anything else `aot_io_break` reports
  ends the block before the next instruction (exact, bulk) or at the test
  point after the call (transfer); after a fault the call counts no time
  and no instruction, as in the interpreter. `native_calls_total` counts
  translated calls too. In transfer timing the call clears
  `between_test_points`, as `exec_one` does after a `JSR`.
- **`tools/m68k/native_list.py TABLE.c`** writes the list from a runtime
  table such as `src/native/sor2/sor2_natives.c`, so the direct calls and
  the hook use one source; a unit test checks every table entry is listed
  and declared in `sor2.h`.
- `native_parity.sh` takes `AOT_C` (a translator output made with
  `--natives`) to build its native runner with translated code.
- `aot_recomp --counts FILE [--idle ADDR]...` prints the share of executed
  instructions at translated addresses. One comment in `m68k.h` updated;
  `m68k.c` unchanged.

## Commands

From the worktree root (`local/inputs` linked to the main checkout's,
`COUNTS` pointing at a copy of `sor2-pcs.txt`):

```sh
# Profile: trace build, the trace piped through a FIFO into
MDRT_TRACE_FILE=FIFO MDRT_TRACE_FIRST=0 MDRT_TRACE_LAST=99999 \
  TRACE_RUN_MDRT --no-ppm ntsc-u local/inputs/streets-of-rage-2-usa.md RUN $ROUTE &
./invenv.sh python -m tools.m68k.profile_entries local/inputs/streets-of-rage-2-usa.md - \
  --skip 001A4E --skip 001A52 --output PROFILE < FIFO
# Parity, each run twice (the second against the first's digests):
tools/mdrt/sor2_parity.sh OUT/p-exact
TIMING=transfer tools/mdrt/sor2_parity.sh OUT/p-transfer
TIMING=bulk tools/mdrt/sor2_parity.sh OUT/p-bulk
NATIVES=1 tools/mdrt/sor2_parity.sh OUT/n-exact          # also runs native_parity.sh
NATIVES=1 TIMING=transfer tools/mdrt/sor2_parity.sh OUT/n-transfer
NATIVES=1 TIMING=bulk tools/mdrt/sor2_parity.sh OUT/n-bulk
# Load: -DMDRT_PROFILE builds of the translated runner, with and without
# natives, exact and transfer, --frame-stats, means over the windows.
# First game, at a24e69f (git archive) and after:
tools/mdrt/route_parity.sh --combat OUT/before ; ... --heavy OUT/before-heavy
tools/mdrt/route_parity.sh --combat OUT/after OUT/before/digests.txt
tools/mdrt/route_parity.sh --heavy OUT/after-heavy OUT/before-heavy/digests.txt
./invenv.sh python -m pytest -q
```

## Results

### Translation (Confirmed, Host)

`--max-insns 6000` with the profile: 1,772 blocks, 6,000 instructions
(5,816 distinct addresses, every one executed on the route), 80
self-loops. They cover **49,187,069 of the 49,429,395 executed
instructions outside the wait loop (99.51%)**; 8,000 or more covers
99.54–99.55%. With `--natives` the same 1,772 blocks; against the
executed counts of a run with natives (a trace with natives installed,
84,604,860 instructions) they cover 31,014,486 of 31,256,358 outside the
wait loop (99.23%). 240 translated instructions run only without natives
(the routines' bodies, profile entries); 14 call sites become direct
calls. The translator met nothing in this cartridge it could not handle:
the first game's kernels did not match and no fix was needed.

### Second game, translated against interpreted (Confirmed, Host)

Equal digests (`PARITY OK`), and the same digests on a second run:

| Timing | Natives | Summary (both runs) | CPU / work RAM digest (translated = interpreted) |
| --- | --- | --- | --- |
| exact | no | 102,791,254 insns, 1,190,347,262 cycles, `vdp=F52AC1BE` | `15fe642a…` / `b4817dab…` |
| transfer | no | 102,735,684 insns, 1,190,347,274 cycles, irq_lost 0 | `bb11c1d6…` / `e54a15e9…` |
| bulk | no | 102,735,546 insns, 1,190,347,275 cycles | `caa41afe…` / `1c7c2466…` |
| exact | yes | 84,604,861 insns, 1,190,347,275 cycles, 675,921 native calls | `7e432fb7…` / `3013d1e0…` |
| transfer | yes | 84,562,674 insns, 1,190,347,274 cycles, 675,921 native calls, irq_lost 0 | `b3f2cc2b…` / `f6a3eecb…` |
| bulk | yes | 84,562,530 insns, 1,190,347,275 cycles, 675,921 native calls | `accce08a…` / `ca46dcd8…` |

The plain exact run reproduces EXP-0042's pre-hook totals and the native
exact run EXP-0043's totals. Pictures are the same in all twelve runs
(`46ffdcb9…`). `held` (translated 5,686 and 5,685) is not compared, as in
`route_parity.sh`.

**Transfer lateness: a project limit exceeded.** EXP-0035 sets a limit of
100 cycles on `lateness_max` in transfer timing. With the five natives the
interpreter's `lateness_max` is **106**, so this run **fails that limit**
(the plain interpreter gives 88). `sor2_parity.sh` leaves `lateness_max`
out of its comparison because the figure is complete only in the
interpreter build (translated code hides the instruction boundaries inside
it); that is a reason not to compare the two builds, not a reason to let
the interpreter's figure pass. The translated runs' figures (82 plain, 88
with natives) are incomplete and say nothing about the limit. With the 22
natives of the later table the interpreter's figure is 88 again (see the
fix section below).

**All 675,921 native calls are made by translated code**: the translated
runner with natives, played without the interpreter's table installed,
gives the same totals and 675,921 calls (counted by the translated
calls alone). So no call on the route reached the hook through an
interpreted `BSR`/`JSR`, and none went through `JSR (An)` (which would
have run the routine's 68000 body and changed the totals).

### Against the plain interpreter (Confirmed, Host)

`native_parity.sh` with the translated runner with natives as candidate:
`NATIVE PARITY OK`, pictures equal on all 9,300 frames, work RAM
different in the **same 15 excused frames as EXP-0043** (903, 1632,
1638–1640, 1642, 1643, 1649, 1656, 1786, 1790, 1793, 2102, 2550, 8822),
each equal again at the same frame as there.

### Load (Confirmed, Host)

`-DMDRT_PROFILE`, translated runner, per frame (means over each window):
instructions run by translated code (`aot_insns`), stepped on the
interpreter (`step_insns`), skipped as idle, and native calls.

| Window | Timing | Natives | All insns | Translated | Stepped | Idle | Native calls |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| 2401–3000 | exact | no | 10,962.3 | 7,107.2 | 72.0 | 3,783.1 | 0 |
| | exact | yes | 8,013.8 | 4,160.7 | 72.0 | 3,781.1 | 82.86 |
| | transfer | no | 10,955.7 | 7,118.6 | 61.4 | 3,775.7 | 0 |
| | transfer | yes | 8,009.2 | 4,172.1 | 61.4 | 3,775.7 | 82.86 |
| 6001–6600 | exact | no | 10,950.2 | 4,556.1 | 49.0 | 6,345.1 | 0 |
| | exact | yes | 9,441.6 | 3,048.9 | 49.0 | 6,343.8 | 83.00 |
| | transfer | no | 10,944.2 | 4,566.2 | 39.4 | 6,338.6 | 0 |
| | transfer | yes | 9,436.9 | 3,058.9 | 39.4 | 6,338.6 | 83.00 |
| 8401–9000 | exact | no | 10,956.1 | 7,060.1 | 70.6 | 3,825.4 | 0 |
| | exact | yes | 7,954.1 | 4,060.2 | 70.5 | 3,823.3 | 82.86 |
| | transfer | no | 10,949.8 | 7,071.2 | 60.2 | 3,818.4 | 0 |
| | transfer | yes | 7,949.9 | 4,071.4 | 60.1 | 3,818.4 | 82.86 |

A native call counts as the one translated `BSR`/`JSR`. Whole route,
exact: 48,955,720 translated and 496,874 stepped without natives;
30,782,892 and 496,686 with. The stepped instructions (40–72 a frame)
are what the interpreter runs at run ends, after interrupts and for
instructions the translator leaves to it; natives do not change them.

### First game (Confirmed, Host)

`route_parity.sh --combat` and `--heavy` at `a24e69f` and after this
change: `PARITY OK`, digests files identical (`cmp`), and the generated C
identical (`cmp`; combat SHA-256 `4fdfeaa5…f3ce50b808421307`). Combat
digests are EXP-0043's (`2924ca8a…`, `7cfb73de…`, `d61814f5…`); heavy:
5,400 frames, 62,150,762 insns, 691,121,539 cycles, `vdp=E214B8D3`, cpu
`8e470834…`, wram `7318f9ea…`, ppm `419fbb07…`.

### Unit tests (Confirmed, Host)

`./invenv.sh python -m pytest -q`: 264 passed. New
`tests/unit/test_aot_natives.py` on synthetic code: the list generator
(synthetic table and the real `sor2_natives.c`); the generated calls
(BSR.W, `JSR d16(PC)` and `JSR abs.L` with 18, 18 and 20 cycles, no block
at a native entry, the empty list giving the plain output, `JSR (An)` left
alone, the CLI); and, in exact, bulk and transfer timing, the interpreter
with the hook against translated code with direct calls in lockstep over
85 run lengths (and 8 bulk carries in relaxed timing): equal cycles,
instructions, PC, SR, refresh deadline or settled delay after every run,
equal registers and work RAM at the end, and every native call seeing
the same time, instruction count, deadline, settled delay, PC and
registers, including a native that steps a 68000 subroutine on the
interpreter from inside the call. Removing the flush of the time, the
refresh loop or the settle at the call's start each makes that test fail.

## What this shows and does not show

- **Confirmed (Host):** the second game's route runs translated with the
  interpreter as fallback, equal to the interpreter alone in every
  compared digest, in exact, transfer and bulk timing, with and without
  the five natives; with natives, translated code makes every native call
  directly, and the result against the plain interpreter is the same as
  the interpreter's with the hook (15 excused frames).
- **Confirmed (Host):** the generated code for code without natives is
  unchanged, and the first game's routes give the same digests.
- **Not shown:** anything on the SH-2. No Saturn build of the second game
  exists yet; the cost of a direct call (the flush is about a dozen
  loads and stores of CPU fields around the call, several of them 64-bit) was not measured.
- **Limit exceeded (Host):** with the five natives, transfer timing's
  `lateness_max` in the interpreter is 106, over EXP-0035's limit of 100.
  Parity says nothing about it, because the figure is not compared. With
  the 22 natives it is 88, within the limit (fix section below).
- **Not handled here, fixed below:** a `JSR (An)` or table jump to a
  native entry from translated code ran the routine's 68000 body (the
  interpreter's hook would call the native). With the five natives nothing
  on this route did it; with 22 about 7,400 calls did.
- **Not tested on the route:** natives that run 68000 code
  (`m68k_call`, in a parallel task); only the synthetic test covers that
  shape, with a stand-in that steps the interpreter.
- The profile includes entries inside the native routines (they are hot
  without natives); with natives about 240 translated instructions are
  dead weight. A profile from a run with natives would avoid that.

Build folders, traces, run folders and binaries were in `build/` and are
deleted.

## 2026-11-27 fix: indirect calls, bus time and faults (review)

**Confirmed, Host.** Base `5ee0f8c` (`main`, 22 native entries); the fix
is `587a550` and `b6fc4c3`. Host, inputs and route as in Setup.

### What was wrong

Measured on `main` with the 22 entries, `NATIVES=1
tools/mdrt/sor2_parity.sh` printed `MISMATCH: interpreter and translated
code differ`: interpreter 74,089,433 instructions and 179,237 native
calls, translated 75,135,323 and 171,810 (exact); transfer 74,059,900
against 75,102,242. The final VDP digest was equal. Three defects:

1. **Indirect calls.** About 7,400 calls reach a native entry by a `JSR`
   whose target is known only at run time (`JSR (An)`, `d16(An)`,
   `d8(An,Xn)`, `d8(PC,Xn)`). Translated code pushed the return address
   and ran the routine's 68000 body; the interpreter's hook, which looks
   up every `JSR` target, called the native.
2. **Bus time moved by a native.** With (1) fixed the native call counts
   matched but the runs did not (exact: translated 74,394,943
   instructions and 1,190,347,259 cycles against 74,089,433 and
   1,190,347,266; in bulk and transfer the translated cycle total was
   314,722,959,872). A probe with the indirect fix turned off diverged at
   the same frame, 156: at the second call of `$0019CC` (pad reads) the
   translated CPU already had A7 4 higher, 101 fewer cycles and 11 more
   instructions. `aot_native_call` read the refresh window after the
   routine had moved `io_cycles` forward (`nat_spend`, wait states,
   halts), never charged `io_cycles` and never cleared it, so the time
   was lost and left for the next bus access. The interpreter's
   `exec_one` charges `io_cycles` with the hook's time and clears it. The
   five natives of the first record do not use `nat_spend`; the pad
   reads and the text drawing do.
3. **PC after a fault.** After a native reported a fault, translated code
   left PC after the call; the interpreter leaves it where the routine
   stopped (inside a 68000 subroutine it ran, for example).

### The fix

- `aot_recomp --natives`: a `JSR` through a register or table (no static
  target) becomes a test of its run-time target against a perfect hash of
  the listed entries, generated from the list: for the 22 entries
  `AOT_NAT_SLOT(t) = ((t >> 2) ^ (t >> 5)) & 127`, a 128-slot table of
  `{pc, fn}` (empty slots hold `$FFFFFFFF`, which no 24-bit target
  equals). A hit makes the same `AOT_NATIVE_CALL` as a static call; a
  miss pushes and jumps as before. The non-native path costs a mask, two
  shifts, an XOR, a mask, one load of the slot's address and a compare and
  branch. Static targets keep their compile-time decision (no test).
  `native_slot_hash` tries one shift, then two shifts XORed, at growing
  table sizes, then a multiplicative hash. The second game's translation
  (6,000 instructions) has 10 such `JSR` sites. The table is emitted only
  when a site exists.
- `aot_native_call` does what `exec_one` does around the hook: `io_cycles`
  and `io_halt_cycles` start at 0, the refresh window starts at the call's
  start and ends after the routine's time and its bus time, and
  `io_cycles` is charged with the routine's time and cleared.
- After a fault, `AOT_NATIVE_FAULT_EXIT` leaves the block at once with PC
  as the routine left it, counting the run's earlier instructions and not
  the call.
- **Without `--natives` the generated C is byte-identical** to `5ee0f8c`
  for both cartridges in all three timings (`cmp`; SHA-256 prefixes,
  second game exact/bulk/transfer `baeaf79b`/`3fb286a1`/`1a5b6dce`, first
  game `4fdfeaa5`/`57a1892e`/`84e8dda1`).
- Tests (`tests/unit/test_aot_natives.py`, synthetic bytes, lockstep
  against the interpreter's hook after every run of 85 run lengths, in
  exact, bulk and transfer timing): indirect calls of all four forms to
  native entries and to an ordinary routine, with a native that moves the
  bus time, ends the run (`run_break`), raises an interrupt request
  (taken at level 4) and leaves `between_test_points` set; and a native
  that faults inside a 68000 subroutine, called by `BSR` and by `JSR (An)`
  as the third instruction of a run. Removing the after-call exit, the
  `aot_insn_index` reset, the `between_test_points` clear, the fault exit,
  the run's instruction count in it, the `io_cycles` charge or the
  indirect test each makes a test fail (checked one at a time). The
  harnesses now align work RAM (translated code runs only on word-aligned
  work RAM; the new harness's arrays happened to be misaligned, so
  translated code silently did not run) and count the instructions and
  native calls translated code makes itself, which must be non-zero.

### Commands

As in Commands above (`sor2_parity.sh` with and without `NATIVES=1` in
each timing, `route_parity.sh --combat`/`--heavy` against `5ee0f8c`'s
digests from a `git archive` copy, `pytest`), plus `native_parity.sh`
alone for the interpreter with the hook, the translated runner with
natives played without `--natives sor2`, and `-DMDRT_PROFILE` translated
runners built from the parity runs' `aot_gen.c` with `--frame-stats`.

### Results

Second game, 22 natives, translated against interpreted, `PARITY OK` in
every timing:

| Timing | Natives | Summary (both builds) | CPU / work RAM digest |
| --- | --- | --- | --- |
| exact | 22 | 74,089,433 insns, 1,190,347,266 cycles, 179,237 native calls | `7b7f6ac5…` / `2a8899ef…` |
| transfer | 22 | 74,059,900 insns, 1,190,347,273 cycles, 179,237 calls, irq_lost 0 | `e2ec5cd5…` / `d6e1841f…` |
| bulk | 22 | 74,059,764 insns, 1,190,347,275 cycles, 179,237 calls | `f9400fa5…` / `9dac2133…` |
| exact | no | 102,791,254 insns, 1,190,347,262 cycles | `15fe642a…` / `b4817dab…` |
| transfer | no | 102,735,684 insns, 1,190,347,274 cycles | `bb11c1d6…` / `e54a15e9…` |
| bulk | no | 102,735,546 insns, 1,190,347,275 cycles | `caa41afe…` / `1c7c2466…` |

Pictures `46ffdcb9…` in all. The runs without natives give the digests of
the first record. Against the plain interpreter (`native_parity.sh`, the
translated runner with natives as candidate): `NATIVE PARITY OK`, 0
pictures differ, 19 frames excused under that script's rule (156,
485–486, 904, 1410, 1626, 1643–1649, 1654–1656, 1786, 1796, 2102, 2550,
8822), 5 settling frames: the same frames as `native_parity.sh` gives for
the interpreter with the hook and the same 22 natives (run for this
check).

Not every native call is made by translated code now: the translated
runner played without the interpreter's table gives 76,252,423
instructions, so some calls still reach the hook from interpreted code
(68000 code run by a native through `m68k_call`, and call sites outside
the translation). That is the design: the hook serves them.

First game: `route_parity.sh --combat` and `--heavy` give `PARITY OK`
and digests files identical to `5ee0f8c`'s (combat `2924ca8a…`,
`7cfb73de…`, `d61814f5…`; heavy `8e470834…`, `7318f9ea…`, `419fbb07…`).
`./invenv.sh python -m pytest -q`: 274 passed. Ruff: the E501 lines in
the natives code of `aot_recomp.py`, in `test_aot_natives.py` and in
`native_list.py` are fixed and none is added (repository count 46 → 41).

**Load with the 22 natives** (`-DMDRT_PROFILE` translated runner,
`--frame-stats`, means per frame; translated instructions include those a
native runs on the interpreter through `m68k_call` during a translated
call):

| Window | Timing | All insns | Translated | Stepped | Idle | Native calls |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 2401–3000 | exact | 6,291.1 | 2,467.3 | 45.5 | 3,778.3 | 30.05 |
| | transfer | 6,289.2 | 2,478.3 | 35.3 | 3,775.6 | 30.05 |
| 6001–6600 | exact | 8,326.5 | 1,941.9 | 41.8 | 6,342.8 | 18.53 |
| | transfer | 8,322.7 | 1,951.4 | 32.7 | 6,338.6 | 18.53 |
| 8401–9000 | exact | 6,313.6 | 2,445.6 | 46.9 | 3,821.0 | 28.86 |
| | transfer | 6,311.6 | 2,456.2 | 37.0 | 3,818.4 | 28.86 |

Whole route, exact: 20,391,584 translated, 385,417 stepped.

**Transfer lateness with the 22 natives.** The interpreter's
`lateness_max` is **88**, within EXP-0035's limit of 100 (the five
natives gave 106, over it; see Results above). `lateness_max` counts from
the first instruction boundary at or after a run's target, where a bulk
run would stop, so a long native call that crosses the target counts in
neither mode's lateness. How far a run ends past its target, halts
included, measured with an instrumented copy of `m68k.c` (not kept): plain
interpreter bulk 13,692 and transfer 13,746 cycles at most; with the 22
natives 17,813 and 17,823. The translated build's `lateness_max` (82) is
incomplete and is not a measure of the limit.

### What this shows and does not show

- **Confirmed (Host):** with the 22 natives, translated code applies the
  hook to every call the interpreter does, direct or indirect, and the
  translated runs equal the interpreter's in every compared digest in
  exact, transfer and bulk timing; without `--natives` nothing changes.
- **Confirmed (Host):** the transfer lateness limit holds with the 22
  natives (88) and failed with the five (106).
- **Not shown:** the cost of the indirect test on the SH-2 (10 sites; not
  measured), anything on a Saturn or an emulator.
- The overshoot figures are maxima over the route, halts included; they
  do not isolate the native calls.

Build folders, run folders, traces and binaries were in `build/` and are
deleted.
