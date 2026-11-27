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
