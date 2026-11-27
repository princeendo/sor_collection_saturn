# EXP-0043 — Native routines for the second game's sprite cluster

Native rewrite, step 1 ([design](../../../docs/superpowers/specs/2026-11-26-native-rewrite-design.md)),
2026-11-26. **Confirmed, Host** for the hook, the replay and whole-route
results on this route; **Hypothesis** for every Saturn cost figure.

## Question

Can hot 68000 routines of the second game be replaced by C written for the
SH-2, installed by entry address while everything else stays on the
interpreter, and be shown equal to the original on real calls and over a
whole route? How much 68000 work do they remove, and how large is their
SH-2 code?

## Setup

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0
  (clang-2100.3.34.2), Python 3.13.13. SH-2: `sh2eb-elf-gcc` 11.2.0 from the
  Saturn build's image `docker.io/ijacquez/yaul@sha256:68f7dc6f…285e9104`.
- **Base** commit `2b0ed71`; this change on top of it.
- **Inputs** (in `local/inputs/`, read only):
  - `streets-of-rage-2-usa.md`, 2,097,152 bytes, SHA-256
    `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`
  - `streets-of-rage-world.gen`, SHA-256
    `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`
  - `local/mdrt/sizing/sor2-pcs.txt` (EXP-0042's executed-address counts),
    SHA-256 `69c8ed69e14379da2ec2eeef816aa6da2b83e818ebc76c638d01f39d9e533758`
- **Route** EXP-0042's 9,300 frames, `ntsc-u`, cold start, exact timing.
  Boot `300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S 200:- 12:S 300:- 12:S`,
  then twelve copies of `200:R 20:RB 20:R 20:RB 20:R 20:RB 20:R 20:B 20:B
  20:RB 20:R 20:RB 20:B 20:RB 20:R 20:B 20:RB 20:B 20:RB 20:B 40:R`.

## What was built

- **Hook** (`src/mdrt/m68k.h`, `m68k.c`): `m68k_native_fn`,
  `m68k_native_entry_t` (`pc`, `fn`, and scratch masks `scratch_d`,
  `scratch_a` for the replay), `m68k_set_natives`, `m68k_native_at`
  (binary search). A BSR or JSR whose target is in the table calls the
  routine and continues after the call, charging the call's cycles, the
  routine's and an RTS (16); bus refreshes due inside that time are charged
  2 cycles each as if they fell on instruction starts. With no table the
  only cost is a NULL test in BSR and JSR. New `m68k_t` fields are at the
  end (`natives`, `native_count`, `native_calls_total`). Translated code does
  not consult the table.
- **Native routines** (`src/native/native.h`, `src/native/sor2/`):
  accessors that are one load or store on a big-endian target and assemble
  bytes on the host; direct work RAM access (`nat_ram_*`) and a host pointer
  for data in the cartridge (`nat_host`) for the hot paths, the bus for
  anything else. A routine whose input lies outside the memory it was
  written for stops the CPU (`nat_fault`) instead of guessing.

| Entry | File | What it does | Scratch |
| --- | --- | --- | --- |
| `$020D0E` | `sor2_020d0e.c` | sprite table entries for one object's animation frame | D0-D5, D7, A0-A3 |
| `$020DF4` | `sor2_020df4.c` | one animation tick (new animation, frame timer, next frame) | D0, D1, A1, A6 |
| `$021DD8` | `sor2_021dd8.c` | one fixed marker sprite for an object | D0-D3, A0, A3 |
| `$021E98` | `sor2_021e98.c` | an object's effect sprite and its countdown | D0-D4, D7, A3 |
| `$021F6A` | `sor2_021f6a.c` | draw order of the 14 large objects, sorted by depth | D0, D4-D6, A1-A5 |

Each routine returns the original's instruction time summed for the path
it took (constants per branch and per loop pass, no per-instruction
counting). Their files give inputs, outputs and the fields as far as the
code shows them; `sor2.h` lists the shared work RAM.

`$020BDC` (the per-frame object pass that calls all of these, 6.0% of
executed instructions) was **not** rewritten: it calls `$01101A`, whose
taken path (bit 0 of an object's +$32 set) never ran on this route and
calls into code that did not run either. A native `$020BDC` needs a way to
run such a path on the interpreter from C, which this task did not build.
The interpreter runs `$020BDC` and its calls reach the natives through the
hook.

- **Replay** (`tools/mdrt/replay.sh`, `replay_run.c`, `replay_capture.c`,
  `replay.h`): `ROM`, `ROUTE` and `CANDIDATES` from the environment (defaults
  unchanged: the first game, its combat route, `aot fault`). Candidate
  `native` calls the table's routine for the captured entry and performs
  the RTS; compared are work RAM, bus writes outside work RAM, PC, A7 and
  every register but the routine's scratch; SR and cycles are not compared,
  and the cycle estimate is reported against the reference's instruction
  cycles (its time less refresh delays). Candidate `mutant` is `native` built
  with `-DSOR2_MUTANT`, a copy of `$020D0E` that places every piece one line
  lower. `replay_capture --capture ADDR:EVERY:MAX:r` (`REPLAY_RANDOM=1`)
  spaces captures pseudo-randomly around EVERY: a fixed EVERY of 120 fell
  in step with the game's per-frame call order and captured the same
  object every fourth frame.
- **Whole route** (`tools/mdrt/native_parity.sh OUT_DIR`): builds
  `run_mdrt` plain and with `-DMDRT_NATIVE_SOR2`, plays the route plain, with
  the native build without `--natives` and with `--natives sor2`, and
  compares per-frame work RAM hashes (`run_mdrt --wram-hash`, three FNV-1a
  64 hashes per frame, see below) and the checkpoint pictures.
- `run_mdrt` also gained `native_calls` as the last `--frame-stats` column.
  Its summary line is unchanged unless `--natives` is given.
- **Listing** `python -m tools.m68k.listing ROM FIRST LAST [--counts FILE]`
  (from the untracked `dump.py` prototype; adds the cycle column).

## Commands

From the repository root, with `R` the second game's route as above:

```sh
./invenv.sh python -m pytest -q
# Replay, per routine (EVERY 60, 60, 16, 28, 2):
ROM=local/inputs/streets-of-rage-2-usa.md ROUTE="$R" REPLAY_RANDOM=1 REPLAY_MAX=5000 \
  REPLAY_EVERY=60 CANDIDATES="native mutant" tools/mdrt/replay.sh 20D0E OUT/20D0E
#   ... CANDIDATES=native for 20DF4 (60), 21DD8 (16), 21E98 (28), 21F6A (2)
tools/mdrt/native_parity.sh OUT/parity
# Load: -DMDRT_PROFILE builds of run_mdrt.c, plain and with
# -DMDRT_NATIVE_SOR2 src/native/sor2/*.c, each with --frame-stats, then
./invenv.sh python -m tools.mdrt.route_load STATS --window 600 --at 2401 --at 6001 --at 8401
# First game, at 2b0ed71 (a git archive in a scratch folder) and after:
tools/mdrt/route_parity.sh --combat OUT/before
tools/mdrt/route_parity.sh --combat OUT/after OUT/before/digests.txt
tools/mdrt/replay.sh 85A2 OUT/85a2
# SH-2: in the image above, for each src/native/sor2/*.c and src/mdrt/m68k.c
sh2eb-elf-gcc -std=c11 -Wall -Wextra -Werror -O2 -m2 -mb -specs=yaul.specs -Isrc/mdrt -c FILE
```

## Results

### Replay (Confirmed, Host)

Captures spread over the whole route (pseudo-random gaps). Two runs of each
gave the same output.

| Routine | Calls on route | Captured | Frames | In 2400-3600 | In 8400-9300 | Different | Cycle estimate exact |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: |
| `$020D0E` | 245,190 | 4,096 | 529-9298 | 611 | 452 | 0 | 4,096 |
| `$020DF4` | 243,810 | 4,075 | 1139-9299 | 614 | 455 | 0 | 4,075 |
| `$021DD8` | 65,016 | 4,037 | 1139-9299 | 594 | 454 | 0 | 4,037 |
| `$021E98` | 113,778 | 4,079 | 1139-9299 | 599 | 448 | 0 | 4,079 |
| `$021F6A` | 8,127 | 4,049 | 1139-9300 | 592 | 446 | 0 | 4,049 |

No capture was unsupported. The mutant `$020D0E` was reported different in
486 of 4,096 captures (work RAM, mask 4): the others draw no piece (most
calls are for hidden objects, 208,721 of 245,190 return at once). The first
attempt, before the cycle sums were checked, was 4 cycles high per piece
(a mis-summed constant); the replay's cycle report found it.

The first game's EXP-0036 replay (`replay.sh 85A2`) still gives `aot`
0 different, `fault` 21 of 21, and the same capture file (SHA-256
`4f172f21…4053022`).

### Whole route (Confirmed, Host, with the differences below)

`native_parity.sh`: the native build without `--natives` equals the plain
build in every frame (all three hashes) and every picture. With
`--natives sor2`, 675,921 native calls (every call to the five routines on
the route; 83 per gameplay frame), final instructions 84,604,861 against
102,791,254, final cycles 1,190,347,275 against 1,190,347,262 (13 more),
the same final VDP digest (`F52AC1BE`), and:

| Comparison | First differing frame | Frames differing |
| --- | ---: | ---: |
| Work RAM, whole | 500 | 8,801 |
| Work RAM, dead stack read as zero | 824 | 180 |
| Work RAM outside the stack area | 903 | 11 |
| Checkpoint pictures (264) | none | 0 |

Why, one step at a time:

1. **Dead stack.** From frame 500 the bytes that differ in most frames lie
   between `$FFFEC8` and A7 at the end of the frame: below the stack
   pointer, where interrupt frames landed at other depths (a native routine
   pushes no return address and cannot be interrupted). Writing the return
   address into the dead slot, as a test, changed nothing: the differences
   come from interrupt and callee frames. `$FFFEC8` is the lowest A7 the
   interpreter reached on the route (a throwaway trace probe, frame 1787).
   `--wram-hash`'s second hash reads `[STACK_FLOOR, A7)` as zero.
2. **Saved scratch registers.** 169 more frames differ only in the stack
   above A7. At frame 824 (A7 `$FFFFB4`, in the wait loop) the long at
   `$FFFFE0` is `$000233B2` plain and `$FFFFF500` native: a register copy
   saved by code higher up the stack, holding A2, which `$020D0E` leaves as
   scratch. So scratch values do reach memory through register saves; on
   this route nothing outside the stack ever came to differ because of one.
3. **Work in progress at the end of a frame.** The 11 frames that differ
   outside the stack (903, 1632, 1638-1640, 1642, 1643, 1786, 1793, 2102,
   2550) all end with the plain run outside its wait loop (`$001A4E`/`$001A52`):
   in a loop at `$003130`-`$003136` or `$0030FA`, or, in frames 2102 and
   2550, inside `$020D0E` itself (PC `$020DE4`, `$020DDA`) where the native
   run, which finishes the routine in one step, is already back at
   `$020CA0`. A frame ends at the first instruction boundary after a fixed
   cycle count, and the runs reach it at slightly different times, so a
   loop still running is caught at different iterations: at frame 903 the
   plain run's pointers are one byte further (A0 `$FFFFBCA5` against
   `$FFFFBCA4`) and work RAM at `$FFBCA4` differs. Each stretch lasts one to
   three frames and is equal again the frame after, and from frame 2551 to
   the end (6,750 frames) work RAM outside the stack is equal every frame.
4. **Frame ends and interrupt latency.** The native run's frames end −9 to
   +23 cycles from the plain run's (refreshes inside a native routine are
   approximated, and a native call is one step). Five frames (1649, 1656,
   2102, 2550, 8822) end inside `$020D0E` in the plain run; the native run
   ends after the whole routine, 425 to 2,747 cycles later. A native routine
   cannot be interrupted, so an interrupt due during it is taken up to the
   routine's length late (here up to about 5 scan lines). On this route
   that changed no picture and no lasting state.

`native_parity.sh` exits 0 under its stated rule: identical pictures,
identical work RAM outside the stack at the last frame, and every differing
frame outside the stack ending with the plain run out of its wait loop. It
lists each such frame with both PCs.

### Load (Confirmed, Host)

Non-idle interpreted 68000 instructions per frame (`insns - idle_insns`,
`-DMDRT_PROFILE`, `--frame-stats`). Native routines count as the one BSR or
JSR that calls them.

| Window | Plain mean | median | 95th | max | Native mean | median | 95th | max | Native calls per frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2401-3000 | 7,179 | 7,118 | 8,674 | 11,303 | 4,233 | 4,161 | 5,666 | 8,619 | 82.9 (max 83) |
| 6001-6600 | 4,605 | 4,414 | 5,756 | 7,417 | 3,098 | 2,892 | 4,256 | 5,795 | 83.0 (83) |
| 8401-9000 | 7,131 | 7,255 | 8,478 | 11,373 | 4,131 | 4,059 | 5,413 | 8,461 | 82.9 (83) |

The plain means equal EXP-0042's. The five routines remove 41%, 33% and
42% of the interpreted instructions in the three windows; the busiest
600-frame window falls from a mean of 7,673 (frames 8694-9293) to 4,317
(8633-9232). The design's 43% estimate for the whole cluster included
`$020BDC` and its loop.

### SH-2 size (Hypothesis for cost)

Compiled alone at `-O2` with the Saturn build's compiler and specs:

| File | `.text` bytes |
| --- | ---: |
| `sor2_020d0e.c` | 1,296 |
| `sor2_020df4.c` | 916 |
| `sor2_021dd8.c` | 336 |
| `sor2_021e98.c` | 688 |
| `sor2_021f6a.c` | 356 |
| `sor2_natives.c` (table) | 64 |
| `m68k.c` | 28,804 (28,196 at the base: +608 for the hook) |

`$020D0E`'s per-piece loop (counted by hand in the disassembly) runs 102
SH-2 instructions for a drawn piece of a scrolling, unmirrored object and
56 for one culled at the first test (37 when the object does not scroll).
The original runs 43 68000 instructions for the same piece; at
EXP-0042's 111-134 SH-2 cycles per translated 68000 instruction that is
about 4,800-5,800 cycles. Instruction counts are not cycles: wait states,
the cache and branch costs are not measured. The first build, with every
access through the general accessors, was 3,664 bytes for `$020D0E`.

### First game (Confirmed, Host)

`route_parity.sh --combat` printed the same digests at the base and after
(interpreter and translated code, cpu `2924ca8a…3c0daf`, wram
`7cfb73de…3c2d6b`, ppm `d61814f5…b9e7d3`): `PARITY OK`, `cmp` identical.

## What this shows and does not show

- **Confirmed (Host):** the hook replaces the five routines on every call
  on this route, and each routine ends 4,000+ captured calls exactly as the
  interpreter does in work RAM, bus writes and non-scratch registers, with
  the interpreter's own cycle count.
- **Confirmed (Host):** over 9,300 frames the game state outside the stack
  and every checkpoint picture are the same, except frames that end with
  work in progress, which re-converge within three frames.
- **Supported:** the scratch lists are safe. Scratch values reach saved
  register copies on the stack; on this route nothing showed an effect
  beyond them. A scan of the cartridge for BSR/JSR (absolute and
  PC-relative) to each entry found only the call sites in `$020BDC` and,
  for `$020D0E`, `$022F6E`, and their counts add up to every call on the
  route; reading the code after each, none reads a scratch register before
  writing it. Calls through a register or a table were not searched.
- **Unknown:** later stages, two players, and paths this route does not
  take: `$020D0E`'s exit at $50 sprites never ran (the count never reached
  it), `$021E98` appends without that check, and so could push the count
  past it; `$020DF4` read the animation table at `$020EAC` only for the
  sets used here.
- **Consequence to carry forward:** a native routine is one step for
  interrupts. Long ones (`$021F6A` takes 4,115 cycles on average) delay an
  interrupt by up to their length.
- **Hypothesis:** the SH-2 cost. Only code size and an instruction count
  were measured; Mednafen timing is the next step of the design.
- Not explained: what the marker sprite of `$021DD8` shows, and the purpose
  of several object fields (named by use in `sor2.h`).

Run folders, captures and binaries were in the system temp directory and
are deleted.
