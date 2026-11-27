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


## Batch 5: native gameplay routines (2026-11-27)

**Confirmed, Host** for the replay, whole-route and load results;
**Hypothesis** for any Saturn cost. Base: main at `532bad9` (35 entries),
with the translated-code hand-back of `b010f69`. Inputs, route and tools as
batch 4. 49 native entries after this batch.

### Routines

| Entry | File | What it does | Calls on route |
| --- | --- | --- | ---: |
| `$00552C` | `sor2_00552c.c` | held or holding (`+$49` bits 4, 5): start the throw, else return | 24,759 |
| `$00541A` | `sor2_00541a.c` | hit (`+$49` bit 2): start the reaction, else return | 27,684 |
| `$00191C` | `sor2_00191c.c` | vertical blank: palette DMA to colour RAM when `$FFFC4B` is set, Z80 bus held | 9,138 |
| `$00DE6A` | `sor2_00de6a.c` | the section's object scripts: `$00E21A`, `$00DF6E` twice, `$00E508`, all as C | 7,337 |
| `$00DF6E` | `sor2_00df6e.c` | one enemy script: delay, section search, player count, triggers 1 and 2 | 14,674 |
| `$00E21A` | `sor2_00e21a.c` | the placement script while it waits for the camera | 7,337 |
| `$001DAE` | `sor2_001dae.c` | both players' enemy life bars (`$001DCC` as C, twice) | 7,336 |
| `$001DCC` | `sor2_001dcc.c` | one player's enemy life bar: links, bar time | 14,672 |
| `$0077D4` | `sor2_0077d4.c` | a player's shown life when it equals the life | 14,854 |
| `$0019AE` | `sor2_0019ae.c` | vertical blank: Z80 bus request, pads (`$0019CC` as C), release | 9,138 |
| `$001B3C` | `sor2_001b3c.c` | score redraw flag test | 14,857 |
| `$008188` | `sor2_008188.c` | the `$FFFA40` sound timer when idle | 7,336 |
| `$00E610`, `$00E624` | `sor2_00e610.c` | player 1 / 2 in play (carry clear) | 4,486 / 3,318 |

`$00DD8A` now calls `$00DE6A` as C (it used `nat_call`), with A7 at the
original's depth.

Hand-overs (paths left to the 68000 code):

| Routine | Path | How | Proof |
| --- | --- | --- | --- |
| `$00552C`, `$00541A` | the taken paths, which drop the caller's return address (7 + 7 and 66 on the route) | `nat_decline` at entry | the replay cannot compare them (the reference never returns to its return address: unsupported, 1 and 10 captures); the whole-route runs take all 80 and pass |
| `$00191C` | PAL wait (`$001932`, never on NTSC) | `nat_tail` from `$001932` | the replay's device reads set the version bit in 1,155 of 3,027 captures: 0 different |
| `$00DE6A` | a new section (`$FFFCCE`; 2 on the route): its header's commands can call `$00F6D0`, which calls the frame end `$001A18` and waits for the vertical blank | `nat_decline` at entry | poke `FCCE=0063`: 672 compared, all handed back, 0 different (1,757 unsupported in the reference too) |
| `$00DE6A` | no object in use (`$00DF02`, 27) | `nat_tail` | poke `F100..F600=0000`: 2,429 |
| `$00DF6E` | a record fires (`$00E05C`), trigger 0 (`$00DFEE`, 3); never ran: `$00DFB4`, `$00DFDA`, `$00E018`, `$00E050` | `nat_tail` from there | route 111; pokes `F000=0002` (366, reaches `$00DFB4` and `$00E018`), `EF00=0040 F000=0010` (238), `EF00=0000`, `FCD0=FFFF`, `FC6A=0000`, `FC3C=0000`. `$00DFDA` and `$00E050` need script records the route's stages do not have: not reached |
| `$00E21A` | a record on screen (`$00E246`, 4) | `nat_tail` | poke `FC22=FC00`: 477 |
| `$001DAE`, `$001DCC`, `$0077D4` | drawing or clearing a bar on the VDP | `nat_decline` at entry (`$001DAE` tests both players first) | pokes below |
| `$001B3C`, `$008188` | VDP digits; timer running or `$FFFC4A` set | `nat_decline` at entry | pokes `a2+99=01`; `FA40=0005`, `FC4A=01` |

### Finding: 68000 code that writes the VDP inside a native call from translated code

`$001DCC` and `$0077D4` were first written with their drawing paths
continued as 68000 code (`nat_tail`). Replay, `native_parity.sh` and the
transfer and bulk runs passed, but `sor2_parity.sh` in exact timing failed:
the interpreter and translated runs differ in frame end time (frame 2187:
10 cycles, one more pass of the wait loop; work RAM, pictures and totals
equal). Each routine alone gave it; with the drawing handed back at entry
instead (a real call), both runs agree. The routines are called from the
translated block at `$00767A`-`$0076AC`, where batch 4's `$003162`
difference also was. **Hypothesis** (not traced): VDP accesses made by
68000 code under `m68k_resume` inside a native call made by translated code
are timed differently from the same code under the interpreter's hook. The
paths that continue as 68000 code in this batch (`$00DF6E`, `$00E21A`,
`$00DE6A`'s `$00DF02`) do not touch the VDP. Not changed (`src/mdrt` is
outside this task).

### Replay (Confirmed, Host)

`CANDIDATES=native` (DD8A also `forced`), `REPLAY_RANDOM=1`,
`REPLAY_MAX=5000`; 0 different and every compared capture's cycles exact
in every run, pokes included.

| Entry | EVERY | Captured | Frames | In 2400-3600 | In 8400-9300 | Unsupported | Pokes |
| --- | ---: | ---: | --- | ---: | ---: | ---: | --- |
| `$00552C` | 8 | 3,105 | 1844-9298 | 705 | 570 | 1 | |
| `$00541A` | 8 | 3,473 | 1844-9300 | 807 | 578 | 10 | |
| `$00191C` | 3 | 3,027 | 158-9298 | 391 | 309 | 0 | |
| `$00DE6A` | 3 | 2,429 | 1960-9298 | 396 | 313 | 0 | 5 lines |
| `$00DF6E` | 6 | 2,476 | 1960-9298 | 399 | 294 | 0 | 9 lines |
| `$00E21A` | 3 | 2,430 | 1795-9299 | 395 | 314 | 0 | 4 lines |
| `$00DD8A` | 3 | 2,429 (+ forced) | 1961-9299 | 396 | 314 | 0 | |
| `$001DAE` | 3 | 2,429 | 1961-9299 | 396 | 314 | 0 | 4 lines |
| `$001DCC` | 6 | 2,472 | 1961-9300 | 400 | 293 | 0 | 5 lines |
| `$0077D4` | 6 | 2,500 | 1839-9299 | 397 | 293 | 0 | 2 lines |
| `$0019AE` | 3 | 3,027 | 158-9298 | 391 | 309 | 0 | |
| `$001B3C` | 6 | 2,501 | 1838-9300 | 398 | 294 | 0 | 1 line |
| `$008188` | 3 | 2,429 | 1961-9299 | 396 | 314 | 0 | 2 lines |
| `$00E610` | 2 | 2,237 | 1984-9284 | 1,228 | 254 | 0 | 3 lines |
| `$00E624` | 1 | 3,318 (all) | 1984-9299 | 1,666 | 401 | 0 | 2 lines |

### Whole route (Confirmed, Host)

- `native_parity.sh`: `NATIVE PARITY OK`; plain 1,190,347,262 cycles,
  native 1,190,347,267 (main 264); 35 excused frames and 5 settling frames
  (1650, 1657, 2103, 2551, 8823, as main). Excused: main's list less
  1790 (now 1791-1793), plus 1796: both runs end that frame at `$00070E`
  (a vertical-blank VRAM DMA), the work RAM difference is the stack
  (the interrupted instruction's return address), equal the next frame.
  The vertical-blank routines `$00191C`/`$0019AE` move the interrupt's
  phase by a few cycles; pictures equal. 293,111 native calls, 1,371
  hand-backs.
- `NATIVES=1 sor2_parity.sh`: `PARITY OK` in exact (and its `NATIVE PARITY
  OK`), transfer and bulk timing.
- `./invenv.sh python -m pytest -q`: 277 passed.
- Each commit passed all three before it was made.

### Load (Confirmed, Host)

Non-idle interpreted instructions per frame (mean / max), as batch 4:

| Window | Main (35 entries) | Batch 5 (49 entries) | Change |
| --- | --- | --- | --- |
| 2401-3000 | 795.1 / 1,492 | 597.3 / 1,320 | −198 (−25%) |
| 6001-6600 | 556.6 / 712 | 423.2 / 578 | −133 (−24%) |
| 8401-9000 | 708.2 / 1,317 | 536.7 / 1,205 | −172 (−24%) |

### SH-2 size (Hypothesis for cost)

`.text` bytes (all `.text` sections), each file alone, `sh2eb-elf-gcc`
11.2.0 from the pinned image, `-std=c11 -Wall -Wextra -Werror -O2 -m2 -mb
-specs=yaul.specs`: `sor2_00552c.c` 208; `sor2_00541a.c` 208;
`sor2_00191c.c` 1,024; `sor2_00de6a.c` 1,304; `sor2_00df6e.c` 2,372;
`sor2_00e21a.c` 852; `sor2_001dae.c` 248; `sor2_001dcc.c` 2,688;
`sor2_0077d4.c` 600; `sor2_0019ae.c` 272; `sor2_001b3c.c` 188;
`sor2_008188.c` 356; `sor2_00e610.c` 300; `sor2_00dd8a.c` (changed) 2,796.

### Skipped, not reached

- **`$001A18` (item 5): skipped.** It is the frame end: the sprite pass
  (native), the last sprite's link, then it enables interrupts and waits
  for the vertical blank (`TST.B $FC10; BNE` at `$001A4E`, the main loop's
  wait loop). A native routine cannot wait for an interrupt; the part
  before the wait is eight instructions around a native call.
- **`$00E526` (item 9): skipped.** One call on the route (`$00DD8A`'s
  `$FFFC4D` path).
- `$00DFDA`, `$00E050` in `$00DF6E` continue as 68000 code but no replay
  reached them (no such records on the route's stages).

Run folders, captures and binaries were in a scratch directory and are
deleted.

## Saturn timing with batch 5 (2026-11-27, Confirmed, Saturn emulator)

Main at `2d0f96c` (49 native entries). On main after the merge:
`NATIVES=1 tools/mdrt/sor2_parity.sh` `PARITY OK` in exact (with `NATIVE
PARITY OK`), transfer and bulk timing (293,111 native calls and 1,371
hand-backs on the route in both runs); pytest 277 passed. Image
`SOR2-T2S-NAT49` (and `-PROF`), as before; work RAM `D6F41BDC`, 59,124,131
instructions, `CHECKS 900`, `ALL OK`. Full cache mode, step + conversion
ticks per frame (a frame is 3,507), VBlanks per 600 frames:

| Window | 35 entries | 49 entries | Change in step | Share and speed |
| --- | ---: | ---: | ---: | --- |
| 2401–3000 | 3717 + 689, 780 | 3396 + 681, 724 | −321 | 116%, 82.9% |
| 6001–6600 | 2698 + 133, 600 | 2396 + 136, 600 | −302 | 72%, 100% |
| 8401–9000 | 3623 + 494, 730 | 3336 + 478, 678 | −287 | 109%, 88.5% |

Profile, 8401–9000 (calls per frame): FRAME 3584, RUN 3552, AOT 2949 (26),
IDLE 55, STEP 397 (20), IRQ 8, VDPW 745 (84), SOUND 158, SNDW 35, NATIV
2276 (46). Native entries by time: `$00DD8A` 623, `$040000` 343, `$020BDC`
265, `$00385C` 198, `$003162` 194, `$00191C` 132, `$00B558` 124, `$010AF0`
72, `$040004` 42, `$00EFA0` 41, `$00F342` 32, `$004B18` 31.

- Batch 5 took about 170–200 68000 instructions a frame out of the busy
  windows (host) and about 290–320 ticks out of the step.
- `$00191C` (the palette upload: a DMA of 64 words from `$FFEC00` to
  colour RAM when the palette changed, 26 instructions) costs 132 ticks as
  native code: the time is in the VDP writes and the DMA, about a tick
  (128 SH-2 cycles) per byte transferred, not in its instructions.
- What is left in the alley's 3,336-tick step: native routines 2,276
  (of which the object handlers under `$00DD8A` about 620, the music
  driver 385, the two plane scrolls 392, the sprite pass 265, the palette
  upload 132), translated and interpreted code outside them about 1,070, with
  VDP port writes (745) spread over both.
- The busy windows still need 570 and 307 ticks a frame less.

One run of each image; final screens in `local/mdrt/exp48/SOR2-T2S-NAT49*`
(not tracked).

## VDP port writes: what they cost and two experiments (2026-11-27)

### The split (Confirmed, Saturn emulator)

The profile build now times two parts of VDPW: data port writes (VDPD) and
control port writes that run a DMA (DMA). Image `SOR2-T2S-NAT49-VPROF`
(main at `8d1f57f` plus the split), frames 8401–9000, ticks per frame
(calls): VDPW 769 (84), of which VDPD 418 (52) and DMA 242 (2); the other
30 control writes take about 110. Host counts for the same window: 55 data
writes a frame, 47.5 of them during active display, 37 control writes, 941
DMA bytes.

A data port write during active display costs about 8 ticks, 1,000 SH-2
cycles: each goes through the exact model of the VDP's write FIFO
(`md_fifo_write_active` in `md_bus.c`: the next free access slot of the
line, and a halt of the 68000 when four entries are pending), with
divisions the SH-2 does in software. The plane rows and columns the scroll
routines write land there.

### Experiment: FIFO slot timing off in the relaxed timing modes (not adopted)

A scratch copy of main (`git archive`, not kept) with one change: in bulk
and transfer timing a data port write during active display only takes the
next FIFO entry, as it already does in VBlank or with the display off — no
slot timing, no halt. Its own check table (`sor2_bench_check.sh`), images
`SOR2-T2S-NAT49-NOFIFO` (and `-PROF`): `CHECKS 900`, `ALL OK`, work RAM
`3CE1334A` (the game's state differs from the FIFO-timed run's `D6F41BDC`,
as expected: the 68000 no longer stalls).

| Window | 49 entries | FIFO timing off | Change in step | Share and speed |
| --- | ---: | ---: | ---: | --- |
| 2401–3000 | 3396 + 681, 724 | 3190 + 655, 684 | −206 | 110%, 87.7% |
| 6001–6600 | 2396 + 136, 600 | 2369 + 136, 599 | −27 | 71%, 100% |
| 8401–9000 | 3336 + 478, 678 | 3129 + 470, 641 | −207 | 103%, 93.6% |

Profile, 8401–9000: VDPW 524, VDPD 172 (52), DMA 241 (2); `$00385C` 110
(was 198 without the split's overhead, 214 with), `$003162` 109 (194, 210).

**Confirmed, Saturn emulator:** the FIFO model costs about 205 ticks a
frame in the busy windows. Dropping it is a deviation from the Mega Drive:
the 68000 would not lose the time a full FIFO costs it, so the game's own
work would finish slightly earlier in a frame than on the original
hardware. The stored VRAM contents are the same writes in the same order.
It changes the transfer-mode reference for both games (their check tables
and the first game's transfer-mode digests would be regenerated). Not
adopted; a decision for the project owner. The host parity of the scratch
copy (interpreter against translated) was not run.

### Colour RAM DMA from work RAM moved directly (adopted, exact)

`vdp_run_dma_68k` moved VRAM DMA in runs already; a DMA to colour RAM (the
game's palette upload, 64 words a frame through `$00191C`, 132–137 ticks)
went word by word through the bus read callback. It now reads work RAM
directly, with the same result: `tests/c/test_md_vdp.c`
(`test_direct_cram_dma_matches_callback`: seven cases against the callback
path, and a wrong index mask is caught). `NATIVES=1
tools/mdrt/sor2_parity.sh` in transfer timing gives the same digests as
before the change; exact `PARITY OK` with `NATIVE PARITY OK`; pytest 277.
Not yet timed on the Saturn build.

### FIFO slot timing off in the relaxed modes: adopted (2026-11-27)

Decided by the project owner on 2026-11-27 ("Yes, drop it") after the
experiment above. `md_bus.c`: in bulk and transfer timing a data port
write only takes the next FIFO entry (`md_fifo_untimed`), and the direct
paths translated code uses for VRAM words, streams and pairs no longer
decline during active display. Exact timing is unchanged.

- Test: `tests/c/test_md_bus.c` (eight VRAM words at one instant in a
  visible line: the 68000 loses time in exact timing and none in bulk or
  transfer; the words are stored the same). It failed for bulk before the
  change.
- Host gates after the change: second game `NATIVES=1
  tools/mdrt/sor2_parity.sh` exact — the same digests as before the change,
  with `NATIVE PARITY OK` — and `PARITY OK` in transfer and bulk; plain
  transfer `PARITY OK`. First game `tools/mdrt/route_parity.sh`: `--heavy`
  exact and transfer, `--combat` transfer and bulk, all `PARITY OK`. pytest
  278 passed.
- Check tables: the first game's three relaxed-mode tables
  (`bench_check_transfer.inc`, `bench_check_bulk.inc`,
  `bench_check_heavy_transfer.inc`) regenerate byte-identical — its
  routes' work RAM does not depend on the FIFO model. The second game's two
  transfer tables changed and are regenerated.

Saturn, image `SOR2-T2S-NAT49B` (and `-PROF`), main with this change and
the direct colour RAM DMA; work RAM `3CE1334A` (as the scratch experiment),
59,294,932 instructions, `CHECKS 900`, `ALL OK`. Full cache mode, step +
conversion ticks per frame, VBlanks per 600 frames:

| Window | 49 entries, before | After | Change in step | Share and speed |
| --- | ---: | ---: | ---: | --- |
| 2401–3000 | 3396 + 681, 724 | 3149 + 657, 677 | −247 | 109%, 88.6% |
| 6001–6600 | 2396 + 136, 600 | 2344 + 137, 600 | −52 | 71%, 100% |
| 8401–9000 | 3336 + 478, 678 | 3100 + 474, 637 | −236 | 102%, 94.2% |

Profile, 8401–9000 (calls per frame): FRAME 3385, RUN 3354, AOT 2734 (26),
IDLE 57, STEP 404 (19), IRQ 8, VDPW 484 (82), VDPD 168 (51), DMA 204 (2),
SOUND 155, SNDW 36, NATIV 2057 (46). Native entries by time: `$00DD8A`
627, `$040000` 356, `$020BDC` 266, `$00385C` 110, `$003162` 108, `$00191C`
98, `$00B558` 90, `$010AF0` 72, `$040004` 43, `$00EFA0` 41, `$00F342` 33,
`$004B18` 30. The direct colour RAM DMA took the palette upload from about
134 to 98 ticks.

**Confirmed, Saturn emulator:** the busy windows now need 299 and 67 ticks
a frame less to reach one frame per refresh in Mednafen. Not measured on
the console, where EXP-0035 found the step about 2% and the conversion
13–35% slower than full cache mode.

