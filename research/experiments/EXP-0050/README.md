# EXP-0050 — Where the second game's step goes with 24 native entries

Native rewrite, 2026-11-27, after [EXP-0049](../EXP-0049/README.md).
**Confirmed, Saturn emulator** for the tick figures (one run), **Confirmed,
Host** for the instruction counts.

## Question

With the music driver native, the busy windows still need 1,070–1,330
ticks a frame less. Which code holds the remaining time: the 68000 code
still translated, the native routines themselves, or the VDP path?

## Setup

- Main at `0e1098d` plus this experiment's profile addition. Saturn image
  `SOR2-T2S-NAT24D-NPROF`: `tools/saturn/sor2_bench_image.sh NAME
  TIMING=transfer PORT_SSHOFF=1 NATIVES=1 MDRT_PROFILE=1`, Mednafen 1.32.1,
  muted, unthrottled, full cache mode, 4 MiB RAM cartridge. `CHK 900 OK`.
- Profile addition (`src/mdrt/mdrt_profile.h`, the two native call sites in
  `m68k.c` and `m68k_aot.h`, the benchmark screen): slot `NATIV` is the time
  inside native routines called from 68000 code (interpreter hook and
  translated direct call), and the screen lists the twelve entries with the
  most time. A native routine's time includes the 68000 code it calls
  (`m68k_call`) and any native routine that code reaches, which is then
  counted again under its own entry. FRT/128 ticks, so a call's time is
  quantised to 128 SH-2 cycles.
- Host: a `-DMDRT_TRACE_HOOK -DMDRT_NATIVE_SOR2` build of `run_mdrt.c`
  with a scratch copy of `m68k.c` that also reports instructions run under
  `m68k_call`, counting executed addresses per window;
  `tools.m68k.hot_routines` with the wait loop skipped.

## Results

### Profile, frames 8401–9000 (alley), ticks per frame

| Slot | Ticks | Calls |
| --- | ---: | ---: |
| FRAME | 4,351 | 1 |
| RUN | 4,318 | 6 |
| AOT (translated code, with what it calls) | 3,372 | 38 |
| STEP (interpreter, with what it calls) | 660 | 32 |
| IDLE | 69 | 27 |
| VDPW (VDP port writes and DMA they start) | 765 | 81 |
| SOUND / SNDW | 154 / 38 | 1 / 31 |
| NATIV (native routines, with what they call) | 1,820 | 30 |

The same image without the per-native timing takes 4,221 (EXP-0049): the
addition costs about 130 ticks a frame here.

Native entries by time (ticks per frame): `$00DD8A` 798, `$040000` 356,
`$020BDC` 267, `$00B558` 117, `$00EFA0` 42, `$040004` 42, `$00F342` 33,
`$00F234` 33, `$010F0C` 31, `$0007C8` 30, `$004B18` 30, `$0019CC` 18.

- `$00DD8A` (the loop over the six objects at `$FFF100`) is itself short;
  its 798 ticks are the object handlers it runs as 68000 code through
  `nat_call`, and the native routines those reach.
- The sprite pass `$020BDC`, which stands for about half of the game's
  instructions, costs 267 ticks.
- The music driver costs 398 (EXP-0049 estimated about 340 from step
  differences).
- Outside native routines and VDP writes, translated and interpreted code
  takes roughly 3,372 + 660 − 1,820 − 765 ≈ 1,450 ticks (VDP writes made
  inside native routines are in both subtracted terms, so this is a low
  estimate by at most the 30–60 ticks of `$0007C8`/`$000800`).

### 68000 instructions still run (host, non-idle, per frame)

1,247 in the street (2401–3000) and 1,184 in the alley (8401–9000), over
about 50 routines, none above 18%. Largest, alley (street), instructions a
frame:

| Entry | Alley | Street | Note |
| --- | ---: | ---: | --- |
| `$00B4CC` (to `$00D88E`) | 210 | 186 | 286 distinct instructions; two calls a frame |
| `$010AF0` | 97 | 95 | 28 distinct; one call a frame; left out of EXP-0046 for want of `m68k_call` |
| `$003BE0` | 96 | 151 | 72 distinct |
| `$011BA2` (to `$016956`) | 92 | 111 | 210–249 distinct; reached through `$00DD8A` |
| `$00046A`–`$0007C6` (interrupt and main loop) | 76 | 90 | |
| `$00552C` | 70 | 69 | about 3,000 calls in 600 frames |
| `$00385C` | 56 | 39 | |
| `$0052B4` | 56 | 37 | |
| `$003CCA` | 50 | — | |
| `$00085E`–`$000B30` | 39 | 40 | |
| `$00E508` | 33 | 32 | 9 distinct |
| `$003162` | 27 | 27 | |
| `$00191C` | 26 | 26 | |
| `$00F496`, `$00541A`, `$00DE6A`, `$00DF6E`, `$00F5B2`, `$00F06A`, `$00F520` | 14–21 each | 17–40 each | object helpers, most reached through `$00DD8A` |

## What this shows

- **Confirmed:** the native routines are no longer where the time is,
  except `$00DD8A`, whose time is the 68000 object handlers under it. The
  remaining translated 68000 code costs about 2,200 ticks a frame in the
  alley (about 1,450 outside native routines and about 750 under
  `$00DD8A`) for about 1,180 instructions: roughly 1.9 ticks an
  instruction, higher than the 0.9 measured for the music driver, because
  it includes dispatch, calls into and out of native routines and cold
  code.
- **Confirmed:** VDP port writes cost 765 ticks a frame, 18% of the step.
- **Hypothesis:** the routines in the table above the interrupt handler
  and the object helpers, about 700 instructions a frame, are worth
  roughly 700–1,300 ticks as native code. Not measured.

## Batch 4: native gameplay routines from the table above (2026-11-27)

**Confirmed, Host** for the replay, whole-route and load results;
**Hypothesis** for any Saturn cost. Base: main at `92d9600` (24 entries).
Inputs, route and tools as [EXP-0045](../EXP-0045/README.md) and
[EXP-0049](../EXP-0049/README.md) (tightened replay and whole-route rules).

### Routines

| Entry | File | What it does | Calls on route |
| --- | --- | --- | ---: |
| `$010AF0` | `sor2_010af0.c` | the six objects at `$FFF700` (`$80` apart): handler through a table (`nat_jsr`), then `$010F0C` as C | 7,427 |
| `$003BE0` | `sor2_003be0.c` | write a 32-cell plane column to the VDP (increment `$80`, wrap at the plane's bottom) | 1,870 |
| `$003CCA` | `sor2_003cca.c` | write a 44-cell plane row to the VDP from three map blocks | 336 |
| `$00385C` | `sor2_00385c.c` | scroll the camera up/left after player 1, draw the new row/column (`$003CCA`, `$003BE0` as C) | 7,466 |
| `$0052B4` | `sor2_0052b4.c` | find a large object at `$FFEF00` that A2 can grab, link the two (`$0053EA` as C) | 3,169 |
| `$00E508` | `sor2_00e508.c` | count the objects in use at `$FFF100` | 8,009 |
| `$00F06A` | `sor2_00f06a.c` | every eighth frame an enemy faces its target | 16,433 |
| `$00F496` | `sor2_00f496.c` | direction 0-7 to the target (`$00F234` as C, under its MOVEM frame) | 4,485 |
| `$00F520` | `sor2_00f520.c` | step direction toward the target from the table at `$00F5A2` | 3,886 |
| `$00F5B2` | `sor2_00f5b2.c` | keep a slot-dependent distance from the target | 2,981 |

The VDP writers make every control and data port write through the bus,
in order, after `nat_spend` of the original's time before it; they save
the SR word where `MOVE SR,-(A7)` puts it, and leave SR as on entry (they
restore it). Routines that save registers (`MOVEM`, `$010AF0`'s counter,
`$003162`'s A0) write them where the original does.

Hand-overs and paths that never ran (none of the hand-overs ran on the
route):

| Routine | Path | How | Proof |
| --- | --- | --- | --- |
| `$010AF0` | `(+$0C & $FFFE) * 2` below `$78` (`$010B24`), or tables outside the cartridge/work RAM | at entry `nat_decline`; met later (a handler changed a later object) `nat_resume` from `$010AF8` | pokes `F70C=0010 F700=0000`, `F88C=0010 F880=0000`, `F98C=0000 F980=0000`, `F70C=0010`, 500 each: native handed back 500, forced (resumes at `$010AF8` on the last object, and on the poked object) ran 68000 code in 500; 0 different |
| `$003BE0`, `$003CCA` | reads outside the cartridge/work RAM, an odd word, user mode | `nat_decline` (all checked before the first write) | not reached by a replay |
| `$00385C` | player 1's `+$82` negative; player 2's `+$82` not negative | `nat_decline` | pokes `EF82=8000`, `F082=0000`: 500 handed back each, 0 different |
| `$0052B4` | `BSET #0` at `$005324` (A2's facing bit clear) | written as C | poke `a2+0F=00`: 7 captures take it; a mutant there differs in those 7 |
| `$00F496`, `$00F520`, `$00F5B2` | no player in play (carry from `$00F234`) | written as C | pokes `a2+DC=0000 EF00=0000` and a second player (`F000=0002 F020=0100 F024=0080`) |

### Replay (Confirmed, Host)

`CANDIDATES=native` (and `forced` for `$010AF0`), `REPLAY_RANDOM=1`,
`REPLAY_MAX=5000`; every register, SR, work RAM outside return address
slots, the bus write/read sequence and cycles compared.

| Entry | EVERY | Captured | Frames | In 2400-3600 | In 8400-9300 | Unsupported | Different | Cycle mismatches | Pokes (captures, all 0 different) |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | --- |
| `$010AF0` | 3 | 2,461 (+ forced 2,461) | 1839-9299 | 398 | 312 | 0 | 0 | 0 | 4 lines x 500, native and forced |
| `$003BE0` | 1 | 1,870 (all) | 2003-8871 | 564 | 356 | 0 | 0 | 0 | `FC48=0000`, `00F8`, `0107`, `FC46=0150`: 4 x 1,870 |
| `$003CCA` | 1 | 336 (all) | 7357-8718 | 0 | 178 | 0 | 0 | 0 | `FC46=0000`, `FF60`, `FF58`, `FF08`, `FC48=0003`: 5 x 336 |
| `$00385C` | 3 | 2,473 | 1811-9300 | 399 | 309 | 0 | 0 | 0 | 2 x 500 (handed back) |
| `$0052B4` | 1 | 3,169 (all) | 1837-9240 | 391 | 356 | 0 | 0 | 0 | `a2+0F=00`, `a2+0E=0000`: 2 x 3,169 |
| `$00E508` | 3 | 2,646 | 1960-9298 | 395 | 300 | 0 | 0 | 0 | |
| `$00F06A` | 6 | 2,773 | 1990-9300 | 817 | 577 | 0 | 0 | 0 | |
| `$00F496` | 2 | 2,237 | 1987-9235 | 705 | 534 | 0 | 0 | 0 | 2 x 1,000 |
| `$00F520` | 1 | 3,886 (all) | 2017-9300 | 1,158 | 810 | 0 | 0 | 0 | 2 x 991 |
| `$00F5B2` | 1 | 2,981 (all) | 2750-9300 | 869 | 640 | 0 | 0 | 0 | 2 x 757 |

`$003BE0` and `$003CCA` run fewer than 2,000 times on the route; every
call was replayed, and the pokes move the column and row across both
splits. `$003CCA` never runs in frames 2400-3600.

### Whole route (Confirmed, Host)

- `native_parity.sh`: `NATIVE PARITY OK`; plain 1,190,347,262 cycles,
  native 1,190,347,269 (main 268); 36 excused frames and 5 settling frames,
  the same list as main's; pictures equal. 188,347 native calls.
- `NATIVES=1 sor2_parity.sh`: `PARITY OK` in exact (and its `NATIVE
  PARITY OK`), transfer and bulk timing.
- `./invenv.sh python -m pytest -q`: 274 passed.
- Each routine's commit passed all three before it was made.

### Load (Confirmed, Host)

Non-idle interpreted instructions per frame (mean / max), `-DMDRT_PROFILE`
runner with every `src/native/sor2/*.c`, `--frame-stats`, `route_load
--window 600`:

| Window | Main (24 entries) | Batch 4 (34 entries) | Change |
| --- | --- | --- | --- |
| 2401-3000 | 1,249.6 / 1,835 | 822.4 / 1,516 | −427 (−34%) |
| 6001-6600 | 781.0 / 902 | 580.6 / 736 | −200 (−26%) |
| 8401-9000 | 1,186.6 / 1,918 | 759.9 / 1,514 | −427 (−36%) |

Main's figures reproduce EXP-0049's stage D (1,250 / 781 / 1,187).

### SH-2 size (Hypothesis for cost)

`.text` bytes, each file alone, `sh2eb-elf-gcc` 11.2.0 from the pinned
image, `-std=c11 -Wall -Wextra -Werror -O2 -m2 -mb`: `sor2_010af0.c`
2,452; `sor2_003be0.c` 2,424; `sor2_003cca.c` 2,220; `sor2_00385c.c`
4,556; `sor2_0052b4.c` 2,388; `sor2_00e508.c` 280; `sor2_00f06a.c` 620;
`sor2_00f496.c` 1,372; `sor2_00f520.c` 1,616; `sor2_00f5b2.c` 1,836.

### Skipped, left out, not reached

- **`$00552C`, `$00541A` (items 3 and 11): skipped.** Their hot paths are
  6 and 4 instructions (a flag test and RTS), but their other paths, which
  ran on the route (7 and 66 times), end in `ADDQ.W #4,A7; RTS`: they drop
  their caller's return address and return to the caller's caller. A
  native routine can hand such a path back only through the interpreter's
  hook; called from translated code, a hand-back runs through `m68k_call`,
  which stops with a fault when the return address is dropped (EXP-0045,
  task 7). Making them native needs a runtime change (`src/mdrt`), outside
  this task.
- **`$003162` (item 8): written, proved by replay, left out.** It is the
  background plane's scroll (the route's only section handler, `$003218`,
  then a column through `$003BE0` and a row through a BRA into `$003CCA`;
  other handlers handed back at entry). Replay: 2,473 captures and five
  poked cases (the never-ran `D4 = 0` row path, forced columns, another
  stage handed back), 0 different, cycles exact; `native_parity.sh` OK,
  transfer and bulk OK. **But `sor2_parity.sh` in exact timing failed**:
  the interpreter and translated runs differ in one frame's end time
  (frame 8531, 2 cycles; work RAM, pictures and totals equal). Traced
  (scratch builds printing every native call): the two runs part in frame
  8530 at the route's one hand-back of `$00DD8A` (`$FFFC4D` set): the
  interpreter makes the real 68000 call, translated code runs it through
  `m68k_call` with refresh off inside, and the refresh phase then differs
  (`$00E508` inside it starts 56 cycles apart), before `$003162` runs in
  that frame. **Hypothesis** (not traced without `$003162`): with the other
  natives the phases agree again by the frame's end; with `$003162` native
  (four native calls in a row in the translated block at `$00769A`-`$0076A8`)
  they agree only one frame later. The routine's own result is exact; the
  difference starts at the runtime's hand-back under translated code. Left
  out, as the brief requires for a failing check; not committed.
- **`$00DE6A`, `$00DF6E` (item 10): not reached.** `$00DE6A` alone is
  mostly calls into 68000 code (`$00E21A`, `$00DF6E` twice, the section
  script at `$00DE94`); without `$00DF6E` (162 distinct instructions, many
  spawn paths) it would turn three translated calls into `m68k_call` runs.
  Not done in this batch.

Run folders, captures and binaries were in a scratch directory and are
deleted.

## Saturn timing with batch 4 (2026-11-27, Confirmed, Saturn emulator)

Main at `afe6459` (34 native entries). On main after the merge:
`NATIVES=1 tools/mdrt/sor2_parity.sh` `PARITY OK` in exact (with `NATIVE
PARITY OK`), transfer and bulk timing; pytest 274 passed. Image
`SOR2-T2S-NAT34` (and `-PROF`), built and run as EXP-0049's images. BIN
SHA-256 `1e5bf1f4…a600252f`, `.text` 582,544, High WRAM end `0x060D16F0`,
work RAM `D6F41BDC`, 60,561,937 instructions, `CHECKS 900`, `ALL OK`.

Full cache mode, step + conversion ticks per frame (a frame is 3,507),
VBlanks per 600 frames:

| Window | 24 entries (EXP-0049) | 34 entries | Change in step | Share and speed |
| --- | ---: | ---: | ---: | --- |
| 2401–3000 | 4149 + 689, 853 | 3756 + 685, 785 | −393 | 127%, 76.4% |
| 6001–6600 | 2765 + 131, 600 | 2723 + 133, 600 | −42 | 81%, 100% |
| 8401–9000 | 4082 + 494, 808 | 3728 + 496, 748 | −354 | 120%, 80.2% |

Profile, 8401–9000 (calls per frame): FRAME 3932, RUN 3901, AOT 3008 (34),
IDLE 69, STEP 622 (30), IRQ 8, VDPW 733 (84), SOUND 155, SNDW 38, NATIV
2081 (30). Native entries by time: `$00DD8A` 678, `$020BDC` 267, `$00385C`
187, `$00B558` 119, `$003BE0` 102, `$010AF0` 73, `$00EFA0` 41, `$00F342`
33, `$004B18` 30, `$0007C8` 30, `$00F496` 20, `$0019CC` 18. The two sound
entries are missing from this list only because the per-entry table held
32 entries and they are the 33rd and 34th; raised afterwards.

The ten routines took about 427 68000 instructions a frame out of the busy
windows (host) and 354–393 ticks out of the step: about 0.9 tick an
instruction, as for the music driver, and less than the 1.9 that the
remaining code averaged in the profile above, because part of that cost
(calls in and out, the handlers under `$00DD8A`) stays. `$00385C` (camera
scroll) costs 187 ticks as native code, most of it the plane column and
row it writes to the VDP. The busy windows still need 934 and 717 ticks a
frame less. One run of each image; final screens in
`local/mdrt/exp48/SOR2-T2S-NAT34*` (not tracked).

## Hand-back from translated code as a real call; `$003162` added (2026-11-27, Confirmed, Host)

Batch 4 left three routines out for one runtime reason: a native routine
called directly from translated code that hands itself back
(`nat_decline`) ran its 68000 code inside the call through `m68k_call`,
with bus refresh off, where the interpreter's hook makes a real call. That
shifted the refresh phase between the two runs in exact timing (`$003162`'s
failure above) and faulted on routines that drop their return address
(`$00552C`, `$00541A`).

Commit `b010f69`: `aot_native_call`
now lets the routine hand back as the hook does, and `AOT_NATIVE_CALL`
then pushes the return address and leaves the block for the routine's
entry, where no block starts, so the interpreter runs the 68000 routine as
ordinary code. The interpreter-against-translated harness
(`tests/unit/test_aot_natives.py`) gained a routine that hands back every
fourth call; it failed before the change in all three timing modes and
passes after. `native_direct_pc` is gone (the hand-back is counted where
it happens).

With that, `$003162` (the background plane's scroll, written in batch 4)
is committed unchanged: replay 2,473 captures, 0 different, cycles exact
(rerun on main); `NATIVES=1 tools/mdrt/sor2_parity.sh` `PARITY OK` in exact
(with `NATIVE PARITY OK`), transfer and bulk; pytest 277 passed. This
confirms the batch's hypothesis about the frame-8531 difference: it was
the runtime's hand-back, not the routine. 35 native entries. Not yet
timed on the Saturn build.

### Saturn timing with 35 entries (2026-11-27, Confirmed, Saturn emulator)

Main at `532bad9`. Image `SOR2-T2S-NAT35` (and `-PROF`), as before; work
RAM `D6F41BDC`, 60,356,364 instructions, `CHECKS 900`, `ALL OK`. Full cache
mode, step + conversion ticks per frame, VBlanks per 600 frames:

| Window | 34 entries | 35 entries | Share and speed |
| --- | ---: | ---: | --- |
| 2401–3000 | 3756 + 685, 785 | 3717 + 689, 780 | 126%, 76.9% |
| 6001–6600 | 2723 + 133, 600 | 2698 + 133, 600 | 81%, 100% |
| 8401–9000 | 3728 + 496, 748 | 3623 + 494, 730 | 117%, 82.2% |

Profile, 8401–9000 (calls per frame): FRAME 3840, RUN 3808, AOT 2932 (33),
IDLE 68, STEP 612 (29), IRQ 8, VDPW 712 (84), SOUND 157, SNDW 35, NATIV
2136 (30). Native entries by time (the table now holds 64, so the sound
entries show): `$00DD8A` 687, `$040000` 358, `$020BDC` 266, `$003162` 173,
`$00385C` 172, `$00B558` 117, `$010AF0` 74, `$040004` 43, `$00EFA0` 41,
`$00F342` 33, `$004B18` 30, `$0007C8` 30.

The two plane-scroll routines (`$003162`, `$00385C`) cost 345 ticks a
frame as native code: their time is the rows and columns they write
through the emulated VDP port, not their own instructions. VDP port
writes are 712 ticks a frame in all. The busy windows still need 899 and
610 ticks a frame less.

