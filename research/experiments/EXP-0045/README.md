# EXP-0045 — Native object pass and small hot routines; 68000 calls from native code

Native rewrite, step 2 ([design](../../../docs/superpowers/specs/2026-11-26-native-rewrite-design.md),
after [EXP-0043](../EXP-0043/README.md)), 2026-11-26/27. **Confirmed, Host** for
the runtime helpers, the replay and whole-route results on this route;
**Hypothesis** for every Saturn cost figure.

## Question

Can a native routine run 68000 code it does not cover (a callee that is not
native, or a path of its own that never ran) on the interpreter, so that
`$020BDC`, the per-frame object pass, and the next hot routines can be
rewritten? How much more 68000 work does that remove?

## Setup

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13.
  SH-2: `sh2eb-elf-gcc` 11.2.0 in `docker.io/ijacquez/yaul@sha256:68f7dc6f…285e9104`.
- **Base** commit `b95ed65`; this change on top of it.
- **Inputs** and **route**: as EXP-0043 (the second game's USA cartridge,
  SHA-256 `4a314edb…1369b1`; EXP-0042's 9,300-frame route; EXP-0042's
  executed-address counts `sor2-pcs.txt`).

## What was built

### Runtime (`src/mdrt/m68k.h`, `m68k.c`, `src/native/native.h`)

- **`m68k_call(cpu, entry)`** (`nat_call` in native code): pushes the
  sentinel return address `M68K_CALL_SENTINEL` = `$00FFFFFF` (odd: no
  68000 code returns there), interprets from `entry` until the code returns
  to the sentinel with A7 back at its value before the push, puts PC back
  and returns the 68000 cycles the subroutine took, its RTS included,
  without refresh delays. Registers, SR and memory are as the 68000 code
  left them. A BSR or JSR inside it to a native routine goes through the
  hook as anywhere else.
- **`m68k_resume(cpu, pc, ret_sp)`** (`nat_resume`): the same for the rest
  of a native routine whose own data is on the stack: the routine sets A7
  and the stack below its return address slot as the original has them at
  `pc`; the sentinel goes into that slot (`ret_sp - 4`). `m68k_call` is
  `m68k_resume` after a push.
- **Time.** The subroutine's instructions run with bus time moving on from
  the native routine's present (`cycles + io_cycles`); afterwards the CPU's
  time is set back, refresh is off inside (the containing native call
  charges it over its whole time, as before), and the hook charges the
  native call once. The interpreted instructions count in `instructions`.
- **Interrupts.** None is taken inside the call, as for the rest of a native
  routine; a request raised by bus code stays pending and is served after
  the native call.
- **Faults.** A callee that has not returned after `M68K_CALL_MAX_INSNS`
  (1,000,000) instructions, executes STOP, or reaches the sentinel with A7
  elsewhere leaves the CPU faulted (`fault_pc` where it stopped,
  `fault_opcode` 0); native routines return at once on `cpu->faulted`.
- **`nat_jsr(cpu, entry)`**: a JSR through a table or register: the native
  routine there as C when there is one, else `m68k_call`.
- **`nat_spend(cpu, cycles)`**: a native routine that touches a device (the
  VDP, the pad ports) passes the instruction time the original has spent
  since its last access, so the device sees each access when the original
  makes it, and returns the rest. The hook now measures the refresh window
  from the call's start. Without this, the text writer's 15 VDP writes per
  call met each other in the FIFO and the native run's frames ended
  2,848 cycles later in all (picture equal).
- New `m68k_t` fields: none. With no table, behaviour and timing are
  unchanged (first game below; the second game's plain run reproduces
  EXP-0042's totals).
- Unit tests `tests/c/test_native.c`: a native routine that calls a 68000
  subroutine and gets its registers, SR and cycles back (the sentinel left
  in the dead stack); a callee that reaches a native routine through the
  hook; refresh charged once; a callee that never returns (fault after the
  bound), one that returns with A7 elsewhere, one that executes STOP;
  `nat_spend`; `nat_resume` with a word of the routine's own on the stack;
  `nat_jsr` to a native target. Synthetic code bytes only.

### Replay (`tools/mdrt/replay.sh`, `replay_run.c`, `replay.h`)

- The native candidate runs as the hook runs it: the capture's return
  address is taken off first, the table is installed (so 68000 code run by
  `m68k_call` reaches natives), and time passed with `nat_spend` counts in
  its cycles.
- **Dead stack.** Work RAM from the lowest A7 the reference reached up to
  its A7 at return is not compared for native candidates: there the
  reference's own calls left return addresses that a native routine calling
  C functions does not push, and `m68k_call` leaves the sentinel where the
  original left a return address. The count of captures where it differed
  is printed. Below that range the candidate's writes are still compared.
- **Device reads.** For native candidates a read outside ROM and work RAM is
  logged and answered with a value made from its address and its place in
  the sequence, the same for reference and candidate; the reads' addresses
  and sizes must match in order (mask 16). Before, such a capture was
  unsupported; the pad routines and 10 captures of `$00DD8A` read devices.
- **Candidate `forced`** (`-DSOR2_FORCE_INTERPRETER`, `SOR2_FORCE` in
  `sor2.h`): the routines that hand a path to the interpreter take that
  hand-off where it is equivalent (a branch target reached anyway), so the
  `m68k_call` and `m68k_resume` paths run on real captures. It found a
  4-cycle error in `$020BDC`'s hand-off (the last DBF's extra 4 counted
  twice).
- `replay.sh` and `native_parity.sh` compile every file in
  `src/native/sor2/`.

### Routines (`src/native/sor2/`)

| Entry | File | What it does | Calls on route |
| --- | --- | --- | ---: |
| `$020BDC` | `sor2_020bdc.c` | per-frame object pass: animation ticks, effect sprites, depth sort, sprites in draw order, markers | 9,094 |
| `$001AFC`, `$001AF2` | `sor2_001afc.c` | write a zero-terminated string to the VDP (font base `$FFFC12`); `$001AF2` sets the VDP address first | 175 BSR, 752 JSR (+7,427 by JMP from `$00B558`) |
| `$00B558` | `sor2_00b558.c` | the second player's blinking "PRESS 2UP START" prompt; JMPs to `$001AFC` | 7,427 |
| `$004B18` | `sor2_004b18.c` | look for one of the six objects at `$FFF700` that the object in A2 touches | 29,344 |
| `$0053EA` | `sor2_0053ea.c` | do two objects (A2, A3) overlap in depth? (C set) | 19,045 |
| `$00DD8A` | `sor2_00dd8a.c` | run the six objects at `$FFF100`: handler from a table (JSR (A0)), counters, `$00EDDC` | 7,336 |
| `$010F0C` | `sor2_010f0c.c` | move an object by its speed (16.16 position, push, offset) | 44,562 |
| `$0019DC`, `$0019CC` | `sor2_0019dc.c` | read a three-button pad (TH low/high), store held and newly pressed buttons; `$0019CC` reads both | 9,138 BSR to each (+9,138 fall-through to `$0019DC`) |
| `$000800`, `$0007C8` | `sor2_000800.c` | one player's button timers (a hold counter up to `$3C`); `$0007C8` runs it for both | 8,067 BSR (+8,067 fall-through), 8,075 |

Why the extra entries: `$001AFC` is reached 7,427 times by a JMP from
`$00B558` (not hooked), and `$0019DC` and `$000800` are each entered a
second time by falling through from their callers; making the caller native
covers those. `$0053EA` is `$004B18`'s callee and is called by four other
routines. The listed shares (6.0%, 1.5%, 2.7%, 1.7%, 1.2%, 0.8%, 0.8% of
executed instructions) are the design's; they count loop-head executions
(128,206 for `$001AFC`).

Paths left to the interpreter (each detected where the 68000 code would go
its own way, with registers, SR and the stack as the original has them):

| Routine | Path | Runs on the route | How |
| --- | --- | ---: | --- |
| `$020BDC` | `$01101A` with bit 0 of +$32 set (and everything it calls) | 0 | `nat_call($01101A)` |
| `$020BDC` | a large object whose +$1F is positive (draws a small object after it) | 0 | rest of the pass from `$020CA6` |
| `$00B558` | `$FFFC6D` nonzero, or bit 7 of D7 set | 0 | whole routine from its entry |
| `$004B18` | A2 at or above `$FFF700`; a depth overlap | 0 | whole routine; rest from `$004B54` |
| `$00DD8A` | `$FFFC4D` set | 1 | whole routine |
| `$00DD8A` | +$50 nonzero; +$80 above +$A8 | 0 | rest from `$00DDC6` / `$00DDDA` (`m68k_resume`, D0 saved on the stack) |
| `$00DD8A` | `$00DE6A`, `$00EDDC`, the handlers | all | `nat_call` / `nat_jsr` (no handler is native) |
| `$0019DC` | the two reads equal (sets `$FFFC6D`) | 0 | rest from `$001A0C` |
| `$000800` | new press of bit 6; nonzero second timer byte; +$AE nonzero at a press; +$58 at `$3C` on release; bits 5-6 of 1(A1) while held | 0, 0, 1, 36, 0 | rest from `$00080C`, `$000814`, `$000840`, `$00085E`, `$00087C` |
| `$0007C8` | `$00089E` | all | `nat_call` |

Every routine leaves D0-D7, A0-A6 and the condition codes as the original
does on every path it covers (its file says which change), and returns the
original's cycles. Natives calling natives call the C function (BSR 18 and
RTS 16 added). Where a routine's frame holds data (`$020BDC` saves `$FFFC3F`
and `$FFFC5E`; `$00DD8A` saves its loop counter), the native routine writes
it where the original does, below its return address slot, and 68000
callees run at the original's stack depth.

Not explained: what `$FFFC6C` is for (written by the pass, read by no code
that ran); the meaning of several object fields (named by use in the files);
what `$01101A`'s taken path and the never-ran paths do.

## Commands

From the repository root (worktree), with `R` the route as in EXP-0043 and
`local/inputs` a link to the main checkout's inputs:

```sh
./invenv.sh python -m pytest -q
ROM=local/inputs/streets-of-rage-2-usa.md ROUTE="$R" REPLAY_RANDOM=1 REPLAY_MAX=5000 \
  REPLAY_EVERY=4 CANDIDATES="native forced" tools/mdrt/replay.sh 20BDC OUT/20bdc
#   EVERY and candidates per routine: 1AFC 50, 1AF2 1, B558 3 (+forced), 4B18 12
#   (+forced), 53EA 8, DD8A 3 (+forced), 10F0C 16, 19DC 4, 19CC 2, 800 6 (+forced),
#   7C8 3 (+forced); EXP-0043's five again (20D0E 60 with mutant, 20DF4 60,
#   21DD8 16, 21E98 28, 21F6A 2)
tools/mdrt/native_parity.sh OUT/parity
# Load: -DMDRT_PROFILE builds of run_mdrt.c: plain; the five EXP-0043 routines
# (their files and a five-entry table); all of src/native/sor2/*.c; each with
# --frame-stats, then per window the mean, median, 95th percentile and max of
# insns - idle_insns, and route_load --window 600 --at 2401 --at 6001 --at 8401
tools/mdrt/route_parity.sh --combat OUT/before     # at b95ed65, before any change
tools/mdrt/route_parity.sh --combat OUT/after OUT/before/digests.txt
# SH-2, in the image above, for each src/native/sor2/*.c and src/mdrt/m68k.c:
sh2eb-elf-gcc -std=c11 -Wall -Wextra -Werror -O2 -m2 -mb -specs=yaul.specs -Isrc/mdrt -c FILE
```

## Results

### Replay (Confirmed, Host)

Every register, PC, SR, work RAM outside the reference's dead stack, bus
writes and device reads compared; `NAT_CHECK_ALIGN` on.

| Routine | Entries on route | Captured | Frames | In 2400-3600 | In 8400-9300 | Unsupported | Different | Cycles exact | Forced |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `$020BDC` | 9,094 | 2,286 | 160-9297 | 312 | 221 | 0 | 0 | 2,286 | 0 different |
| `$001AFC` | 128,206 (loop heads) | 2,541 | 938-9299 | 364 | 295 | 0 | 0 | 2,541 | |
| `$001AF2` | 752 | 752 | 906-1413 | 0 | 0 | 0 | 0 | 752 | |
| `$00B558` | 7,427 | 2,461 | 1839-9299 | 398 | 312 | 0 | 0 | 2,461 | 0 different |
| `$004B18` | 29,344 | 2,465 | 1961-9297 | 398 | 301 | 0 | 0 | 2,465 | 0 different |
| `$0053EA` | 19,045 | 2,383 | 1960-9300 | 516 | 876 | 0 | 0 | 2,383 | |
| `$00DD8A` | 7,336 | 2,429 | 1961-9299 | 396 | 314 | 0 | 0 | 2,429 | 0 different |
| `$010F0C` | 44,562 | 2,763 | 1839-9297 | 445 | 322 | 0 | 0 | 2,763 | |
| `$0019DC` | 18,276 | 4,570 | 157-9299 | 603 | 450 | 0 | 0 | 4,570 | |
| `$0019CC` | 9,138 | 4,556 | 157-9298 | 595 | 447 | 0 | 0 | 4,556 | |
| `$000800` | 16,134 | 2,723 | 464-9299 | 403 | 304 | 0 | 0 | 2,723 | 0 different |
| `$0007C8` | 8,075 | 2,667 | 464-9299 | 390 | 296 | 0 | 0 | 2,667 | 0 different |

`$001AF2` runs only on frames 906-1413 (title and menus). `$00DD8A` had 10
unsupported captures (device reads) before device reads were served; with
them, none. In `$000800`'s replay 9 captures took a hand-off (counted by
the dead stack, which then holds the sentinel). EXP-0043's five routines, replayed again with the
new candidate: the same captures and results (0 different, every cycle
count exact; mutant `$020D0E` 587 of 4,096 different).

### Whole route (Confirmed, Host)

`native_parity.sh`: `NATIVE PARITY OK`.

- Plain: `9300 frames, 102791254 insns, 1190347262 cycles`, `vdp=F52AC1BE`
  (EXP-0042's pre-hook totals).
- Native: 76,681,542 instructions, 1,190,347,263 cycles, the same final VDP
  digest; 128,108 calls through the hook.
- Pictures equal on all 9,300 frames.
- Work RAM differs in 24 frames: 19 excused (the plain run outside its wait
  loop) and 5 settling frames (below). None has a differing picture.

| Frames | Plain PC | Native PC | Equal again at |
| --- | --- | --- | ---: |
| 156 | `$040190` (sound driver) | `$04018E` | 157 |
| 485-486 | `$0030FC`/`$003132` | `$0030FA`/`$003130` | 488 |
| 904 | `$003130` | `$003132` | 906 |
| 1410 | `$0030FC` | `$0030FC` | 1413 |
| 1626 | `$0030FC` | `$0030FA` | 1629 |
| 1643-1646, 1649 (+1650 settling) | `$003130/2`; `$020D92` | `$003130/2`; `$001A20` | 1651 |
| 1654-1656 (+1657 settling) | `$003130/2`; `$020D9A` | `$003130/2`; `$001A20` | 1658 |
| 1786 | `$0030FA` | `$0030FA` | 1788 |
| 1796 | `$00070E` | `$00070E` | 1797 |
| 2102 (+2103 settling) | `$020DE4` | `$001A20` | 2104 |
| 2550 (+2551 settling) | `$020DDA` | `$001A20` | 2552 |
| 8822 (+8823 settling) | `$020D92` | `$001A20` | 8824 |

**Rule change: one settling frame.** `native_parity.sh` gained
`SETTLE_FRAMES` (default 1): a stretch may stay unequal for that many
frames in which both runs are in the wait loop, with the picture equal;
each is listed. The five frames that use it follow a frame the plain run
ended inside the object pass (`$020D92`... in `$020D0E`, called by
`$020BDC`): its vertical interrupt is taken inside the pass, and the
handler's frame counter increment (`ADDQ.B #1,$FFFC11` at `$000790`) lands
before the pass tests bit 0 of `$FFFC11`; the native pass is one step, so
it tests the counter first and the interrupt is taken after it. The runs
then take the two marker orders, and only the backward one clears
`$FFFC6C`. In each settling frame the only difference outside the dead
stack is `$FFFC6C` (a byte-by-byte comparison of work RAM traces of both
runs, all five frames); the next pass sets it again and the runs are equal
from the next frame. This is the interrupt latency of an atomic native
routine (EXP-0043), now for a routine of about 25,700 cycles, a fifth of a
frame. Without the rule the check fails on these five frames.

### Load (Confirmed, Host)

Non-idle interpreted 68000 instructions per frame (`insns - idle_insns`).
68000 code run through `m68k_call` counts as interpreted. "Calls" are calls
through the hook (and `nat_jsr`); native routines called as C functions do
not count.

| Window | Plain mean / median / 95th / max | EXP-0043 (5 routines) | This change (all) | Calls per frame |
| --- | --- | --- | --- | --- |
| 2401-3000 | 7,179 / 7,118 / 8,674 / 11,303 | 4,233 / 4,161 / 5,666 / 8,619 | 3,164 / 3,100 / 4,557 / 7,595 | 17.2 (max 21) |
| 6001-6600 | 4,605 / 4,414 / 5,756 / 7,417 | 3,098 / 2,892 / 4,256 / 5,795 | 2,134 / 1,932 / 3,287 / 4,844 | 15.6 (16) |
| 8401-9000 | 7,131 / 7,255 / 8,478 / 11,373 | 4,131 / 4,059 / 5,413 / 8,461 | 3,064 / 3,000 / 4,381 / 7,402 | 17.5 (22) |

Against EXP-0043: −25%, −31%, −26%; against plain: −56%, −54%, −57%. The
busiest 600-frame window is now the boot (frames 1-600, mean 4,057, max
14,001); the busiest gameplay window was 7,673 plain and 4,317 after
EXP-0043.

### SH-2 size (Hypothesis for cost)

`.text` bytes, each file compiled alone at `-O2`:

| File | Bytes |
| --- | ---: |
| `sor2_020bdc.c` | 1,408 |
| `sor2_001afc.c` (both entries) | 696 |
| `sor2_00b558.c` | 764 |
| `sor2_004b18.c` | 640 |
| `sor2_0053ea.c` | 796 |
| `sor2_00dd8a.c` | 2,204 |
| `sor2_010f0c.c` | 940 |
| `sor2_0019dc.c` (both entries) | 996 |
| `sor2_000800.c` (both entries) | 3,316 |
| `sor2_natives.c` (table, 17 entries) | 140 |
| EXP-0043's five | 1,624, 1,484, 792, 988, 636 (were 1,608, 1,476, 792, 988, 636) |
| `m68k.c` | 29,560 (28,804 after EXP-0043: +756 for `m68k_call`/`m68k_resume`) |

`sor2_000800.c` is large because every access goes through the general
accessors (`nat_r8`, `nat_w8`), whose bus fallback is inlined at each use;
`sor2_00dd8a.c` likewise. Only size was measured; no instruction counts or
timing.

### First game (Confirmed, Host)

`route_parity.sh --combat` at `b95ed65` before any change, and after the
last commit: identical `digests.txt` (`cmp`), `PARITY OK`; the same digests
as EXP-0043 (`interp cpu 2924ca8a…3c0daf`, `wram 7cfb73de…3c2d6b`,
`ppm d61814f5…b9e7d3`, summary `2580 frames, 29947588 insns, 330144588
cycles, vdp=0CC2B1CC`).

## What this shows and does not show

- **Confirmed (Host):** a native routine can run 68000 code it does not
  cover on the interpreter and get exact registers, SR, memory and cycles
  back; on this route this covers `$01101A` (every call) and `$00DD8A`'s
  callees and handlers, and the forced replay ran the hand-offs of
  `$020BDC`, `$00B558`, `$004B18`, `$00DD8A`, `$000800` and `$0007C8` on
  real captures with no difference.
- **Confirmed (Host):** the seven listed routines and five more are equal to
  the original on 2,000+ captured calls each (752 for `$001AF2`, all of
  them), and over the whole route every picture is equal and work RAM
  differs only in frames that end with work in progress and, five times,
  in `$FFFC6C` for one frame.
- **Not shown:** the paths left to the interpreter as native code (by
  design); whether the never-ran hand-off points are right beyond the
  forced replay's equivalent points (`$020CA6`, `$004B54`, `$00DDC6`,
  `$00DDDA`, `$001A0C`, `$00080C`, `$000814`, `$00087C` never ran on the
  route; 9 replayed captures of `$000800` took a hand-off, from `$000840`
  or `$00085E`, which were not told apart).
- **Not shown:** device behaviour in the replay: the pad reads were
  answered with synthetic values (only their order, addresses and sizes
  are checked there); the whole route, with the real ports, is equal.
- **Not handled:** interrupts inside a native call (now up to ~25,700
  cycles for `$020BDC`); line interrupts are off on this route.
  `m68k_call` in the relaxed timing modes was not tested.
- **Hypothesis:** the SH-2 cost; sizes only.

Run folders, captures and binaries were in a scratch directory and are
deleted.

## Rules in force for the results above

The replay and whole-route results above (2026-11-26/27) were obtained
under the rules of that time, which a review of main at `5ee0f8c` found too
loose:

- **Replay, native candidates:** work RAM from the reference's lowest A7 up
  to its exit A7 was not compared (only counted); device reads were
  answered with values made from address and position only (every capture
  saw the same pad buttons) and logged apart from the writes (order between
  a read and a write not checked); the native's cycles were copied into the
  result before comparing, so "cycles exact" was reported but could not
  fail a capture.
- **Whole route:** a settling frame (`SETTLE_FRAMES=1`) accepted any work
  RAM difference while both runs were in the wait loop; "only `$FFFC6C`"
  was checked by hand, not by the script.
- **Runtime:** `m68k_call`/`m68k_resume` set the CPU's time back after the
  68000 code ran (each call from a native routine started at the same bus
  time), relaxed timing and translated code inside the call were not
  handled.

## Task 7: tightened rules, results again (2026-11-27)

**Confirmed, Host** for everything in this section; **Hypothesis** for the
Saturn cost.

### What changed

- **Replay** (`tools/mdrt/replay_run.c`, `replay.h`):
  - work RAM is compared everywhere except the 4-byte slots below the
    reference's exit A7 where its BSR or JSR pushed a return address, and
    its entry slot (the reference marks them as it runs); a native routine
    calling natives as C pushes none, and `m68k_call` puts its sentinel
    where the original put one. Saved registers and other data the
    original leaves below A7 are compared;
  - device reads and bus writes are one sequence, compared in order (a read
    before the write that selects the pad half fails);
  - read values are made from the capture number, the address and the
    read's place, so captures see different pad buttons; in one capture of
    four the first eight reads are equal, which makes the pad routine's two
    reads equal and takes its `$001A0C` ending;
  - the native routine's time (68000 code it ran, its return value, time
    passed to the bus) must equal the reference's less its refresh delays
    on every capture, else the capture fails (mask 8);
  - a routine may hand itself back at entry (below); the replay then does
    what the hook does (the call made as the 68000 makes it, on the
    interpreter) and compares that;
  - printed per run: captures where a return address slot differed (not a
    failure), captures that ran 68000 code through `m68k_call`, captures
    handed back at entry, unsupported captures with where the reference
    stopped, and the first differing work RAM bytes.
- **Whole route** (`native_parity.sh`, `run_mdrt.c --hash-skip`): the
  runner writes a second work RAM hash leaving out one byte
  (`SETTLE_SKIP=FC6C`); a settling frame must have that hash equal, the
  picture equal, and the plain run's last frame in the open stretch must
  have ended inside `SETTLE_PCS` (`$020BDC`-`$021FFF`). Both runs' cycle
  totals are printed. Checked: `SETTLE_SKIP=0000` or `SETTLE_PCS="000000
  000100"` makes the five settling frames fail.
- **Runtime** (`src/mdrt/m68k.c`, `m68k.h`, `src/native/native.h`):
  - time only moves forward: `m68k_call`/`m68k_resume` fold the native
    routine's pending bus time into `cycles`, run the 68000 code from that
    present and leave the time where it ended. `nat_call`, `nat_tail`,
    `nat_resume` and `nat_jsr` take the routine's own unspent cycles
    (`&cycles`), pass them to the bus first and count nothing for the 68000
    code afterwards; `nat_spend` puts its time into `cycles` directly
    (translated code's direct call never folded `io_cycles`, so spent time
    was lost there and left behind for the next relaxed-timing settle,
    which then ran backwards);
  - a routine whose own RTS ran as 68000 code returns `NAT_RTS_RAN`
    (16 less, modulo 2^32) instead of setting the time back 16 cycles,
    which in a relaxed mode put the present behind the settled time;
  - relaxed timing: inside a call, instruction time the interpreter runs
    counts in `insn_cycles_total` and halted time does not, the delay is
    settled before each translated run as `m68k_run` does; unit tests in
    bulk and transfer timing (a callee that halts the CPU 100 cycles):
    `delay_cycles_total == 2 * floor(insn_cycles_total / 128)` and the
    second call sees a later time than the first;
  - translated code inside a call: with a translated runner installed the
    68000 code runs as `m68k_run` runs it (blocks where they exist, the
    interpreter elsewhere); unit test with a stand-in runner;
  - not returning: STOP, the return address dropped (A7 above its slot
    before the return), the sentinel reached with A7 elsewhere, or
    1,000,000 instructions stop the call with a fault at once (unwinding
    used to run on until the bound);
  - hand-back at entry (`nat_decline`, `native_decline_pc`): a routine
    that sees at its entry, before changing anything, that it would take a
    path it leaves to the 68000 code hands itself back; the interpreter's
    hook then makes the call as the 68000 does (push, branch), so that code
    runs with a real return address and interrupts. Called any other way
    (translated code's direct call, `nat_jsr`, a C call) it runs as 68000
    code from its entry through `m68k_call` as before.
    `run_mdrt` prints `native_declines`.
- **Routines:**
  - `$00DD8A` calls `$00EDDC` as C (was 68000 code through `nat_call`);
    hands back when `$FFFC4D` is set (as before, now a real call) or when
    an object with a handler would take one of the two never-ran paths
    (+$50 nonzero, +$80 above +$A8), checked for the six at entry;
  - `$020BDC` hands back when one of the eight large objects has bit 0 of
    +$32 set (`$01101A`'s taken path) or one of the fourteen in the draw
    order has a positive +$1F (`$020CA6`); nothing in the pass writes those
    bytes before it reads them, so the check at entry is exact. The paths
    from inside the pass stay for `SOR2_FORCE`;
  - `$00B558` and `$004B18` hand back (were `nat_call` of their entry);
  - `$00EDDC`, `$00EFA0`, `$00F234`/`$00F342` and `$007B20` hand back
    instead of faulting when their inputs are outside the memory they were
    written for (all before any change); `$00EFA0` calls `$00EDDC` at the
    original's stack depth so a hand-back there runs where the original's
    BSR would.

### What the tightened replay exposed

`$00F234`/`$00F342` and `$00EFA0` wrote their saved registers and the
return addresses of their inner calls 4 bytes above where the original
leaves them, in every capture (4,842, 4,206 and 4,138 differing; through
the handlers also 2,196 of `$00DD8A`'s). They were written (EXP-0046) for a
replay that called them with the return address still on the stack; after
the merge the replay and the hook call natives with A7 above it, and the
dead-stack mask hid the offset. Fixed (the original's A7 is the hook's A7
- 4). No other routine differed; every cycle count was exact already.

### Replay under the tightened rules (all 22 entries)

Commands as in EXP-0043/EXP-0045/EXP-0046 (the same EVERY values,
`REPLAY_MAX=5000`, `REPLAY_RANDOM=1`; forced and mutant where listed). The
captures are the same as before (same seed). "Slots" is the number of
captures where a masked return address slot differed (not a failure);
"68000 code" is captures that ran 68000 code through `m68k_call`; "back"
captures handed back at entry.

| Entry | Candidate | Captured | Frames | In 2400-3600 | In 8400-9300 | Unsupported | Different | Cycle mismatches | 68000 code | Back |
| --- | --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `$020D0E` | native | 4,096 | 529-9298 | 611 | 452 | 0 | 0 | 0 | 0 | 0 |
| `$020D0E` | forced | 4,096 | 529-9298 | 611 | 452 | 0 | 0 | 0 | 0 | 0 |
| `$020DF4` | native | 4,075 | 1139-9299 | 614 | 455 | 0 | 0 | 0 | 0 | 0 |
| `$021DD8` | native | 4,037 | 1139-9299 | 594 | 454 | 0 | 0 | 0 | 0 | 0 |
| `$021E98` | native | 4,079 | 1139-9299 | 599 | 448 | 0 | 0 | 0 | 0 | 0 |
| `$021F6A` | native | 4,049 | 1139-9300 | 592 | 446 | 0 | 0 | 0 | 0 | 0 |
| `$020BDC` | native | 2,286 | 160-9297 | 312 | 221 | 0 | 0 | 0 | 0 | 0 |
| `$020BDC` | forced | 2,286 | 160-9297 | 312 | 221 | 0 | 0 | 0 | 2,046 | 0 |
| `$001AFC` | native | 2,541 | 938-9299 | 364 | 295 | 0 | 0 | 0 | 0 | 0 |
| `$001AF2` | native | 752 | 906-1413 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `$00B558` | native | 2,461 | 1839-9299 | 398 | 312 | 0 | 0 | 0 | 0 | 0 |
| `$00B558` | forced | 2,461 | 1839-9299 | 398 | 312 | 0 | 0 | 0 | 0 | 2,461 |
| `$004B18` | native | 2,465 | 1961-9297 | 398 | 301 | 0 | 0 | 0 | 0 | 0 |
| `$004B18` | forced | 2,465 | 1961-9297 | 398 | 301 | 0 | 0 | 0 | 497 | 0 |
| `$0053EA` | native | 2,383 | 1960-9300 | 516 | 876 | 0 | 0 | 0 | 0 | 0 |
| `$00DD8A` | native | 2,429 | 1961-9299 | 396 | 314 | 0 | 0 | 0 | 2,429 | 0 |
| `$00DD8A` | forced | 2,429 | 1961-9299 | 396 | 314 | 0 | 0 | 0 | 2,429 | 0 |
| `$010F0C` | native | 2,763 | 1839-9297 | 445 | 322 | 0 | 0 | 0 | 0 | 0 |
| `$0019DC` | native | 4,570 | 157-9299 | 603 | 450 | 0 | 0 | 0 | 1,154 | 0 |
| `$0019DC` | forced | 4,570 | 157-9299 | 603 | 450 | 0 | 0 | 0 | 1,154 | 0 |
| `$0019CC` | native | 4,556 | 157-9298 | 595 | 447 | 0 | 0 | 0 | 1,162 | 0 |
| `$0019CC` | forced | 4,556 | 157-9298 | 595 | 447 | 0 | 0 | 0 | 1,162 | 0 |
| `$000800` | native | 2,723 | 464-9299 | 403 | 304 | 0 | 0 | 0 | 9 | 0 |
| `$000800` | forced | 2,723 | 464-9299 | 403 | 304 | 0 | 0 | 0 | 2,723 | 0 |
| `$0007C8` | native | 2,667 | 464-9299 | 390 | 296 | 0 | 0 | 0 | 2,667 | 0 |
| `$0007C8` | forced | 2,667 | 464-9299 | 390 | 296 | 0 | 0 | 0 | 2,667 | 0 |
| `$00EDDC` | native | 4,204 | 1960-9298 | 893 | 578 | 0 | 0 | 0 | 0 | 0 |
| `$00F342` | native | 4,206 | 1987-9300 | 1,280 | 871 | 0 | 0 | 0 | 0 | 0 |
| `$00F234` | native | 4,842 | 1988-9300 | 1,295 | 1,049 | 0 | 0 | 0 | 0 | 0 |
| `$00EFA0` | native | 4,138 | 1988-9298 | 1,419 | 805 | 0 | 0 | 0 | 0 | 0 |
| `$007B20` | native | 3,658 | 1960-9300 | 601 | 448 | 0 | 0 | 0 | 0 | 0 |
| `$020D0E` | mutant | 4,096 | 529-9298 | 611 | 452 | 0 | 587 (must differ) | 1 | 0 | 0 |

All runs: no alignment check fired. `$0019DC`/`$0019CC`: 1,154 and 1,162
captures took the `$001A0C` ending (equal reads), which never ran on the
route. `$000800`: 9 captures took a hand-off (from `$000840`/`$00085E`).

Poked replays (EXP-0046's 51 lines, the same EVERY and `REPLAY_MAX=2000`),
under the tightened rules: `$00EDDC` 13 lines 26,000 captures, `$00F234`
11 / 22,000, `$00F342` 19 / 38,000, `$00EFA0` 2 / 4,000, `$007B20`
6 / 11,082: 0 unsupported, 0 different, 0 cycle mismatches. Hand-back
pokes (`REPLAY_MAX=500`): `$020BDC` with `EF32|=01`, `F11F=05`, `F71F=01`
and `$00DD8A` with `F100=0002 F150=0001`, `F100=0002 F180=0010 F1A8=0000`:
500 captures each, 0 different; 260, 260, 260, 500 and 500 handed back
(the `$020BDC` captures where the pass runs).

### Whole route under the tightened rules

`tools/mdrt/native_parity.sh`: `NATIVE PARITY OK`.

- Plain: `9300 frames, 102791254 insns, 1190347262 cycles`, `vdp=F52AC1BE`.
- Native (interpreter): 71,995,897 instructions, 1,190,347,266 cycles, the
  same VDP digest, 179,236 native calls, 1 hand-back (`$00DD8A` with
  `$FFFC4D` set).
- Pictures equal on all frames; 19 excused frames (the same as before) and
  5 settling frames (1650, 1657, 2103, 2551, 8823), each differing in
  `$FFFC6C` only after a stretch the plain run ended inside `$020D0E`
  (`$020D92`, `$020D9A`, `$020DE4`, `$020DDA`, `$020D92`).
- **The 4 cycles** (plain 1,190,347,262, native 1,190,347,266): the CPU's
  time at a frame's end is the frame's target plus how far the instruction
  that crosses it runs over. Per frame (a `-DMDRT_PROFILE` build with
  `--frame-stats`, both runs), the native run's time at the end of a frame
  is between 14 cycles earlier and 13 later than the plain run's in every
  frame except the five where the plain run ended inside the object pass
  (native up to 13,485 later: it ends after the whole atomic pass), and
  equal in 799 frames; it does not accumulate. The runs drift a few
  cycles apart because a native call charges the bus refreshes due inside
  it as if each fell on an instruction start, where the 68000 takes each
  at the next instruction start after it is due, so the refresh phase, and
  with it the wait loop's phase, moves. The route's total is the last
  frame's end: both runs in the wait loop, 4 cycles apart. Not fixed (a
  native routine has no instruction starts to place the refreshes on).
- Translated code with natives (`AOT_C`, exact timing, translator output
  with `--natives`): `NATIVE PARITY OK`, 1,190,347,270 cycles, 15 excused
  frames and the same 5 settling frames (the same
  build at `294f8ca`, under its looser rule, gave 46 excused frames, 1,190,347,262 cycles; the
  translated path kept no `nat_spend` time then).

### Translated code inside `m68k_call` (B6)

Translated runner with natives and `-DMDRT_PROFILE` (`MDRT_ENABLE_AOT`,
`--natives`, the Saturn's profile), per frame, before (`294f8ca`, with a
throwaway probe counting the instructions `m68k_call` interpreted) and
after:

| Timing | Frames | Native calls | In `m68k_call`, interpreted before | after: interpreted / translated | Interpreter steps outside calls, before / after |
| --- | --- | ---: | ---: | --- | --- |
| transfer | 2401-3000 | 29.1 | 663 | 7 / 364 | 85 / 85 |
| transfer | 6001-6600 | 17.5 | 411 | 1 / 118 | 83 / 83 |
| transfer | 8401-9000 | 27.9 | 618 | 4 / 309 | 87 / 87 |
| exact | 2401-3000 | 29.1 | 663 | 7 / 364 | 94 / 96 |
| bulk | 2401-3000 | 29.1 | 663 | 7 / 364 | 94 / 96 |

Without natives the translated runner steps 61, 39 and 60 instructions per
frame in those windows. The 68000 code still interpreted inside calls is
what has no translated block (the sentinel return, code not in the
profile). Totals after: transfer 1,190,347,273 cycles (before 273), bulk
1,190,347,275 (before 261), exact 1,190,347,270 (before 262), same VDP
digest. A first version that set the time back 16 cycles after a routine's
own RTS ran as 68000 code, and left `nat_spend` time in `io_cycles`, ran
the relaxed modes' settle backwards (2^32 cycles in one frame); both fixed
as above.

### Callees run through `m68k_call` on the route, and hand-offs that never ran

Every call returned (no fault on the route). Entries run by `m68k_call`
over the 9,300 frames (interpreter run): `$013DAA` 10,561, `$00089E`
8,075, `$00DE6A` 7,335, `$0165B2` 5,893, `$00E63E` 2,269, `$00E964` 886,
`$00F03A` 794, `$00E7E0` 681, `$00E692` 600, `$00E908` 478, `$00EBB0` 440,
`$00EC54` 261, `$00085E` 36, `$00ED46` 29, `$013AB2` 10, `$01639C` 4,
`$000840` 1 (the eleven others than `$00089E`, `$00DE6A` and `$000800`'s
two are object handlers reached through `$00DD8A`'s table). These are
known to return on the states the route produced, not on all states.
Never on the route: `$01101A`'s taken path and `$020CA6` (now handed back
at entry), `$00DDC6` and `$00DDDA` (handed back at entry; reachable from
inside only if a handler changes a later object), `$004B54`, `$00080C`,
`$000814`, `$00087C`, `$001A0C` (reached in the replay, above). Not
handled: a handler or callee that waits for an interrupt or unwinds the
routine's frame still stops the CPU (at once now, not after the bound);
under translated code a hand-back at entry also runs through `m68k_call`,
since the translated direct call (`m68k_aot.h`) cannot make the 68000 call
in its place.

### Other checks

- `./invenv.sh python -m pytest -q`: 264 passed.
- First game `route_parity.sh --combat`: `PARITY OK`, `digests.txt`
  identical (`cmp`) to the run at `294f8ca` (summary `2580 frames,
  29947588 insns, 330144588 cycles, vdp=0CC2B1CC`).
- `tools/mdrt/sor2_parity.sh` (no natives): `PARITY OK` (interpreter and translated runs: `9300 frames, 102791254 insns,
  1190347262 cycles`, `vdp=F52AC1BE`).

Run folders, captures and binaries were in a scratch directory and are
deleted.
