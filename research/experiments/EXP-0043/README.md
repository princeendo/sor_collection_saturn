# EXP-0043 — Native routines for the second game's sprite cluster

Native rewrite, step 1 ([design](../../../docs/superpowers/specs/2026-11-26-native-rewrite-design.md)),
2026-11-26, revised after review the same day (alignment, exact registers
and condition codes, a stricter whole-route rule). **Confirmed, Host** for
the hook, the replay and the whole-route results on this route;
**Hypothesis** for every Saturn cost figure.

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
  `m68k_native_entry_t { pc, fn }`, `m68k_set_natives`, `m68k_native_at`
  (binary search). A BSR or JSR whose target is in the table calls the
  routine and continues after the call, charging the call's cycles, the
  routine's and an RTS (16); bus refreshes due inside that time are charged
  2 cycles each as if they fell on instruction starts. With no table the
  only cost is a NULL test in BSR and JSR. New `m68k_t` fields are at the
  end (`natives`, `native_count`, `native_calls_total`). Translated code does
  not consult the table.
- **Interrupts.** A native call is one step: no interrupt is taken inside
  it, so one that falls due there is taken late, up to the routine's whole
  time, and interrupts raised and dropped again inside it (several
  horizontal interrupts during a long routine) fold into one acknowledge or
  are lost. This route has the horizontal interrupt disabled throughout:
  VDP register 0 is `$00` for the first 17 instructions after reset and
  `$04` for the other 102,791,236 instruction starts (a throwaway trace
  probe), both with IE1 clear, as EXP-0042 found. **Native routines while
  line interrupts are enabled are not handled.**
- **Native routines** (`src/native/native.h`, `src/native/sor2/`). The only
  memory primitives are a 16-bit load and store (one instruction each on a
  big-endian target, bytes on the host); a long is two of them, because a
  68000 long is only word-aligned and the SH-2 faults on a 32-bit access at
  an address that is 2 mod 4 (an object's +$12, a frame's +2). Words are
  assumed at even addresses only, where the original makes a word or long
  access at that address (it would have faulted on an odd one). Hot paths
  use direct work RAM access (`nat_ram_*`) and a host pointer for cartridge
  data (`nat_host`, checked per piece); the bus serves anything else. A
  routine whose input lies outside the memory it was written for stops the
  CPU (`nat_fault`) instead of guessing. With `NAT_CHECK_ALIGN` (the replay
  and whole-route builds) every primitive checks its pointer's alignment
  and traps on a miss.
- **Every routine leaves D0-D7, A0-A6 and the condition codes exactly as
  the original does on every path**, and returns the original's
  instruction time summed for the path it took (constants per branch and
  per loop pass). Their files say which registers change on which path;
  `sor2.h` lists the shared work RAM.

| Entry | File | What it does |
| --- | --- | --- |
| `$020D0E` | `sor2_020d0e.c` | sprite table entries for one object's animation frame |
| `$020DF4` | `sor2_020df4.c` | one animation tick (new animation, frame timer, next frame) |
| `$021DD8` | `sor2_021dd8.c` | one fixed marker sprite for an object |
| `$021E98` | `sor2_021e98.c` | an object's effect sprite and its countdown |
| `$021F6A` | `sor2_021f6a.c` | draw order of the 14 large objects, sorted by depth |

`$020BDC` (the per-frame object pass that calls all of these, 6.0% of
executed instructions) was **not** rewritten: it calls `$01101A`, whose
taken path (bit 0 of an object's +$32 set) never ran on this route and
calls into code that did not run either. A native `$020BDC` needs a way to
run such a path on the interpreter from C, which this task did not build.
The interpreter runs `$020BDC` and its calls reach the natives through the
hook.

- **Condition-code check** `python -m tools.m68k.ccr_use ROM --counts FILE
  [--returns-of ROUTINE]... ENTRY...`: for each executed call site of the
  entries, follows every path from the instruction after the call (into
  callees that are not native, across static branches, and with
  `--returns-of` past the calling routine's RTS to its callers) and reports
  whether a flag is read before it is written.
- **Replay** (`tools/mdrt/replay.sh`, `replay_run.c`, `replay_capture.c`,
  `replay.h`): `ROM`, `ROUTE` and `CANDIDATES` from the environment (defaults
  unchanged: the first game, its combat route, `aot fault`). Candidate
  `native` calls the table's routine for the captured entry and performs
  the RTS; compared are work RAM, bus writes outside work RAM, every
  register, PC and SR; only the cycle count is not compared, and it is
  reported against the reference's instruction cycles (its time less
  refresh delays). Candidate `mutant` is `native` built with
  `-DSOR2_MUTANT`, a copy of `$020D0E` that places every piece one line
  lower. Both are built with `NAT_CHECK_ALIGN`.
  `replay_capture --capture ADDR:EVERY:MAX:r` (`REPLAY_RANDOM=1`) spaces
  captures pseudo-randomly around EVERY: a fixed EVERY of 120 fell in step
  with the game's per-frame call order and captured the same object every
  fourth frame.
- **Whole route** (`tools/mdrt/native_parity.sh OUT_DIR`): builds `run_mdrt`
  plain and with `-DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN`, plays the route
  with each (`--natives sor2` for the second), and compares every frame
  with `run_mdrt --frame-hash` (per frame: PC, A7, a hash of work RAM with
  the dead stack read as zero, a hash of the picture rendered then) and
  `--no-ppm`. Rule below. The wait-loop PCs, the stack floor and the
  plain run's pre-hook totals are named parameters at the top of the
  script, marked as belonging to this game and route.
- `run_mdrt` also gained `native_calls` as the last `--frame-stats` column.
  Its summary line is unchanged unless `--natives` is given.
- **Listing** `python -m tools.m68k.listing ROM FIRST LAST [--counts FILE]`
  (from the untracked `dump.py` prototype; adds the cycle column).

## Commands

From the repository root, with `R` the second game's route as above:

```sh
./invenv.sh python -m pytest -q
./invenv.sh python -m tools.m68k.ccr_use local/inputs/streets-of-rage-2-usa.md \
  --counts local/mdrt/sizing/sor2-pcs.txt 020D0E 020DF4 021DD8 021E98 021F6A
#   ... and again with --returns-of 020BDC --returns-of 001A18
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

### Condition codes after the calls (Host)

Executed call sites only (13; their counts add up to every call to the five
entries on the route).

| Routine | Call sites | Verdict, following into callees | With `--returns-of 020BDC 001A18` |
| --- | --- | --- | --- |
| `$020D0E` | `$020C08`, `$020C9C`, `$020CCA` | not proven: `$020BDC` returns with all flags unwritten | reads X |
| `$020D0E` | `$022F6E` | proven | proven |
| `$020DF4` | `$020C04`, `$020C4C`, `$020C60`, `$020C7A` | not proven, as above | reads X |
| `$021DD8` | `$020CE6`, `$020CFC` | not proven, as above | reads X |
| `$021E98` | `$020C24`, `$020C38` | not proven, as above | reads X |
| `$021F6A` | `$020C86` | not proven, as above | reads X |

`$020BDC` ends with a loop of `$021DD8` calls, so its RTS hands the caller
whatever a native routine left. Followed into `$020BDC`'s caller
(`$001A18`) and its 46 executed callers, a path reaches `MOVE SR,-(A7)` at
`$040192` with X still unwritten: a save of SR on the stack (the code just
before it ends with `MOVE (A7)+,SR`, the matching restore; where this save
is restored was not traced). A saved SR can come back, so that counts as a
read. So
the routines set the CCR as the original leaves it (computed from the
last instructions that write each flag on each path: a CMPI, BTST/BSET,
TST, MOVE, SUBQ or ADDQ; X from the last add, subtract or shift), and the
replay compares SR.

### Replay (Confirmed, Host)

Captures spread over the whole route (pseudo-random gaps). Two runs gave
the same output.

| Routine | Calls on route | Captured | Frames | In 2400-3600 | In 8400-9300 | Different | Cycle estimate exact |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: |
| `$020D0E` | 245,190 | 4,096 | 529-9298 | 611 | 452 | 0 | 4,096 |
| `$020DF4` | 243,810 | 4,075 | 1139-9299 | 614 | 455 | 0 | 4,075 |
| `$021DD8` | 65,016 | 4,037 | 1139-9299 | 594 | 454 | 0 | 4,037 |
| `$021E98` | 113,778 | 4,079 | 1139-9299 | 599 | 448 | 0 | 4,079 |
| `$021F6A` | 8,127 | 4,049 | 1139-9300 | 592 | 446 | 0 | 4,049 |

Compared: every register, PC, SR, work RAM and bus writes. No capture was
unsupported and no alignment check fired. The mutant `$020D0E` was reported
different in 587 of 4,096 captures (registers and work RAM): the others
place no piece (208,721 of 245,190 calls are for hidden objects and return
at once). An earlier `$020D0E` was 4 cycles high per piece (a mis-summed
constant); the replay's cycle report found it.

The first game's EXP-0036 replay (`replay.sh 85A2`) still gives `aot`
0 different, `fault` 21 of 21, and the same capture file (SHA-256
`4f172f21…4053022`).

### Whole route (Confirmed, Host)

Rule (`native_parity.sh`): every frame, all of work RAM except the dead
stack (from the floor `$FFFEC8` up to, not including, that run's A7 at the
frame's end; the live stack is compared) and the picture rendered at the
frame's end must be equal. A differing frame is excused only when the
plain run was outside its wait loop (`$001A4E`/`$001A52`) at that frame's
end and the runs are equal again, work RAM and picture, at the next frame
where both are in the wait loop. The plain run must reproduce EXP-0042's
pre-hook totals. `$FFFEC8` is the lowest A7 the interpreter reached on the
route (a throwaway trace probe, frame 1787).

Result, `NATIVE PARITY OK`:

- Plain: `9300 frames, 102791254 insns, 1190347262 cycles`, `vdp=F52AC1BE`,
  the pre-hook totals.
- Native: 675,921 native calls (every call to the five routines; 83 per
  gameplay frame), 84,604,861 instructions, 1,190,347,275 cycles, the same
  final VDP digest.
- Pictures equal on all 9,300 frames.
- Work RAM differs in 15 frames, all excused, none with a differing
  picture:

| Frames | Plain PC at the end | Native PC | Equal again at |
| --- | --- | --- | ---: |
| 903 | `$003132` | `$003130` | 906 |
| 1632 | `$003132` | `$003130` | 1633 |
| 1638-1640, 1642, 1643 | `$003130`/`$003132` | `$003132`/`$003130` | 1650 (one stretch, 1638-1649) |
| 1649 | `$020D92` (in `$020D0E`) | `$020CA0` | 1650 |
| 1656 | `$020D9A` (in `$020D0E`) | `$020CA0` | 1657 |
| 1786 | `$0030FA` | `$0030FA` | 1788 |
| 1790, 1793 | `$00070E`, `$0030FA` | same | 1794 |
| 2102 | `$020DE4` (in `$020D0E`) | `$020CA0` | 2103 |
| 2550 | `$020DDA` (in `$020D0E`) | `$020CA0` | 2551 |
| 8822 | `$020D92` (in `$020D0E`) | `$020CA0` | 8823 |

These frames end with work in progress (a loop at `$003130`-`$003136` or
`$0030FA`, code at `$00070E`, or `$020D0E` itself). A frame
ends at the first instruction boundary after a fixed cycle count; the runs
reach it a few cycles apart (−9 to +23 cycles; refreshes inside a native
routine are approximated) so a running loop is caught at different
iterations, and a native routine finishes in one step where the plain run
is still inside it (its return address on the live stack, its loop
registers). At frame 903 the plain run's pointers are one byte further (A0
`$FFFFBCA5` against `$FFFFBCA4`).

The first version, with scratch registers, differed in 169 more frames
above A7: register copies saved by outer code held a scratch A2 of
`$020D0E`. With exact registers those copies match.

In the five frames that end inside `$020D0E`, the native run reaches the
frame's end 425 to 2,747 cycles later (after the whole routine): the
interrupt latency of an atomic routine.

### Load (Confirmed, Host)

Non-idle interpreted 68000 instructions per frame (`insns - idle_insns`,
`-DMDRT_PROFILE`, `--frame-stats`). Native routines count as the one BSR or
JSR that calls them. Unchanged by the revision.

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

| File | `.text` bytes | First version |
| --- | ---: | ---: |
| `sor2_020d0e.c` | 1,608 | 1,296 |
| `sor2_020df4.c` | 1,476 | 916 |
| `sor2_021dd8.c` | 792 | 336 |
| `sor2_021e98.c` | 988 | 688 |
| `sor2_021f6a.c` | 636 | 356 |
| `sor2_natives.c` (table) | 44 | 64 |
| `m68k.c` | 28,804 (28,196 at the base: +608 for the hook) | |

The growth is the exact registers and condition codes; the generic long
read is now an out-of-line function (`nat_r32`) in `$020D0E`'s file.

`$020D0E`'s per-piece loop, counted by hand in the disassembly: 168 SH-2
instructions for a drawn piece of a scrolling, unmirrored object, 114 for
one culled at the first test (90 when the object does not scroll); the
first version, with scratch registers and one memory check per call, took
102 and 56. The extra work is the per-piece memory check (18), keeping
D0-D2, D4, D5 and D7 as the 68000 leaves them (several spilled to the
stack) and the extra loop bookkeeping. The original runs 43 68000
instructions for a drawn piece; at EXP-0042's 111-134 SH-2 cycles per
translated 68000 instruction that is about 4,800-5,800 cycles.
Instruction counts are not cycles: wait states, the cache and branch costs
are not measured. On the SH-2 a 16-bit test of bit 15 compiled to a
library call (`__ashiftrt_r4_12/14`), so the condition codes are computed
only at the routine's exits.

### First game (Confirmed, Host)

`route_parity.sh --combat` at `2b0ed71` and after this change printed the
same `digests.txt` (`cmp` identical, `PARITY OK`):

```text
interp summary mdrt ntsc-u, 2580 frames, 29947588 insns, 330144588 cycles, 2115513 DMA B, zram_r=7452 zram_w=31752 ym_w=25466 psg_w=760, vdp=0CC2B1CC, timing=exact, faulted=0
interp cpu 2924ca8a2783ca6beb2829435f074c590fb7900b372618fbb95e0ca5923c0daf
interp wram 7cfb73de8fccaad4e55d4bdd2bc9936529deb1a9a9fa503df08ab349ab3c2d6b
interp ppm d61814f56f281afaec15490c751d98af90772018650185c32294ab4791b9e7d3
aot summary mdrt ntsc-u, 2580 frames, 29947588 insns, 330144588 cycles, 2115513 DMA B, zram_r=7452 zram_w=31752 ym_w=25466 psg_w=760, vdp=0CC2B1CC, timing=exact, faulted=0
aot cpu 2924ca8a2783ca6beb2829435f074c590fb7900b372618fbb95e0ca5923c0daf
aot wram 7cfb73de8fccaad4e55d4bdd2bc9936529deb1a9a9fa503df08ab349ab3c2d6b
aot ppm d61814f56f281afaec15490c751d98af90772018650185c32294ab4791b9e7d3
```

## What this shows and does not show

- **Confirmed (Host):** the hook replaces the five routines on every call
  on this route, and each routine ends 4,000+ captured calls exactly as the
  interpreter does in work RAM, bus writes, every register and SR, with the
  interpreter's own cycle count, and without a misaligned access.
- **Confirmed (Host):** over 9,300 frames every picture is the same, and
  work RAM (all but the dead stack) is the same at every frame that does
  not end with work in progress; the 15 that do are equal again at the next
  frame both runs spend in the wait loop.
- **Confirmed (Host):** the routines' callers may observe their condition
  codes (`ccr_use`), so the routines set them; the replay checks them.
- **Unknown:** later stages, two players, and paths this route does not
  take: `$020D0E`'s exit at $50 sprites never ran (the count never reached
  it), `$021E98` appends without that check and so could push the count
  past it; `$020DF4` read the animation table at `$020EAC` only for the sets
  used here. Calls through a register or a table were not searched for.
- **Not handled:** native routines while line interrupts are enabled
  (interrupts raised inside a native call can be lost, not only delayed).
- **Hypothesis:** the SH-2 cost. Only code size and an instruction count
  were measured; Mednafen timing is the next step of the design.
- Not explained: what the marker sprite of `$021DD8` shows, and the purpose
  of several object fields (named by use in `sor2.h`).

Run folders, captures and binaries were in the system temp directory and
are deleted.
