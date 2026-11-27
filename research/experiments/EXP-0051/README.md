# EXP-0051 — Batch 6: the player's and the enemies' handlers as native code

Native rewrite, 2026-11-27, after [EXP-0050](../EXP-0050/README.md).
**Confirmed, Host** for the structure, replay, whole-route and load
results; **Hypothesis** for any Saturn cost (not timed on the Saturn
build). Base: main at `85ae92e` (49 native entries); 53 after this batch.
Inputs, route and tools as EXP-0050's batches 4 and 5.

## Setup

- Fresh counts of executed addresses with the natives in place: a
  `-DMDRT_TRACE_HOOK -DMDRT_NATIVE_SOR2` build of `tools/mdrt/run_mdrt.c`
  with every `src/native/sor2/*.c`, run with `--natives sor2`, and a
  scratch copy of `src/mdrt/m68k.c` in which `exec_one` calls
  `mdrt_trace_insn` for every instruction (also those `m68k_call` runs
  for a native routine; not committed). The `PC` column counted per
  address for the whole route and for frames 2401–3000, 6001–6600 and
  8401–9000; `tools.m68k.hot_routines` and `tools.m68k.listing` on them.
- A scratch copy of `run_mdrt.c` that also prints D3, D6 and A7 per
  traced instruction, run without natives, to follow one capture.

## Structure found

**The player's handler** (`$00B4CC`) is a subroutine the main loop calls
twice a frame (`$007676`, `$00768A`) with A2 = the player (`$FFEF00`, then
`$FFF000`), A1 the other player and D7.W its buttons. It has three parts:

1. a prologue (21 instructions on the route): pause and no-button cases
   (never on the route), the `+$50` count-down, then a two-level table
   dispatch — the set `+$0C & $FE` indexes word offsets at `$00B4C4`, the
   state `+$00 & $FE` word offsets below that — and `JSR (A0)` to the
   state handler;
2. the state handler: on the route twelve of them, `$00B558` (the second
   player's blinking start prompt, already native) for the second player
   on every frame, and for the first player mostly `$00BD06` (stand and
   walk; 4,556 of 7,336 calls) with `$00C468`, `$00CA26`, `$00C25E`,
   `$00CC48`, `$00C58E`, `$00C2B6`, `$00C9B4`, `$00BBA0`, `$00BB62` and
   `$00BC80` (30–1,204 calls each);
3. then `$001B3C` (score redraw test) and `BRA $00D6C8`: the area limits,
   about 65 instructions — X clamped between the camera + `$10` and
   + `$130` and a sloped edge from the stage's section record (the table
   at `$00D890`), the held object pulled along, Y limited, and
   `$004B18` twice. Prologue and area limits were 160–178 of the 186–210
   instructions a frame; the handlers 25–38.

**The enemy handlers** under `$00DD8A` (its two-level table at `$00DDF0`,
`JSR (A0)` through `nat_jsr`) are, on the route, almost entirely two
handlers of the same plan: `$013DAA` (10,561 calls) and `$0165B2` (5,893
calls), an enemy walking toward or around its target. Each calls `$00541A`
and `$00552C`, picks a target (`$00F342`), faces it (`$00F06A`), then a
substate `+$CE` selects code through word offsets (`JMP (A1)`, at `$013DFA`
and `$0165D8`) that sets a direction (`$00F496`, `$00F520`, `$00F5B2`),
checks whether the target is attacking nearby, walks one step (`$00EFA0`)
and counts the walk counter `+$D0` down (below zero: decide anew,
`$013FE2` / `$016722`). Every routine they call was already native; the
68000 code was the glue between them (93–111 instructions a frame in the
busy windows). The rest of the `$011BA2`–`$016956` range ran fewer than
2 instructions a frame.

## Routines

| Entry | File | What it does | Calls on route |
| --- | --- | --- | ---: |
| `$00B4CC` | `sor2_00b4cc.c` | prologue, dispatch to the state handler (`nat_jsr`: native ones as C), `$001B3C` as C, the area limits with `$004B18` as C | 14,672 |
| `$00BD06` | `sor2_00bd06.c` | the player's stand and walk state: hit and held checks, timers, the jump test `$00ADB0` written in, speed from `$00C0EA`, walking right with `$0052B4` as C | 4,647 |
| `$013DAA` | `sor2_013daa.c` | enemy walk handler: substates 0–6 and 8 as C, all helpers as C | 10,561 |
| `$0165B2` | `sor2_0165b2.c` | the second kind's walk handler: substates 0–4, 6, 8, 9 as C | 5,893 |

`$00B4CC` calls `$00BD06` and `$00B558` as C through `nat_jsr`; `$00DD8A`
calls `$013DAA` and `$0165B2` the same way. No existing routine changed.

A detail the listing hides: `$00D78A`/`$00D7B6` are `MOVEM.W`, not
`MOVEM.L` (bit 6 of the opcode clear): two words saved, restored
sign-extended. The first version saved longs; the replay found it (D3's
upper word, 16 cycles).

### Hand-overs

Paths left to the 68000 code. "Entry": `nat_decline` before anything
changes. "Resume": the rest runs as 68000 code (`nat_resume`) from the
branch whose way leaves the native code, with registers, condition codes
and stack as the original has them there (the branch itself runs again).

| Routine | Path | How | On the route | Proof |
| --- | --- | --- | ---: | --- |
| `$00B4CC` | `$FFFCC9` set; `+$82` ≥ 0 with button 7; state 0; a handler not among the twelve; `$00B558` that would hand back; the section record's flag bit 0 | entry | 0 | pokes `FCC9=01`, `d7=0080`, `a2+00=0000`, `FC6D=01`, `FC42=0000 FC44=000C` |
| `$00B4CC` | flag bit 0 set by the handler; `$004B18` C set (twice); facing differs while holding; Y speed negative | resume at `$00D6C8`, `$00D7A4`, `$00D87C`, `$00D7DA`, `$00D81E` | 0 | pokes (touching object at `$FFF700`; `a2+49|=20` with a pushed X and `+$86`; `a2+44=FFFF`), forced |
| `$00BD06` | `$00541A`/`$00552C` taken (they drop the handler's return address) | entry | 27 | route |
| `$00BD06` | D7 & `$3030` above `$3000`; `+$59` (sound); button 5; `+$48` bit 4 with button 4 or set 6; button 4 (attack); `$00ADB0` starting a jump; buttons 10, 9, 8 | resume at `$00BD34`, `$00BD8E`, `$00BDB4`, `$00BE12`, `$00BEAE`, `$00BF4A`, `$00C03C`, `$00C086`, `$00C0B8`, `$00C0D2` | 68 (`$00BD8E` 32, `$00BF4A` 36) | sixteen pokes, forced |
| `$013DAA` | set 8 with `+$32` bit 0; `$00541A`/`$00552C` taken | entry | 10 | pokes `a2+49|=04`, `a2+49|=10`, `a2+0C=0008 a2+32|=01` |
| `$013DAA` | D0.W below `$18` (`$013DE4`); no target; substates 7, 9, 10 and others; `+$32` bit 0 in the check; deciding anew; counters below zero | resume at `$013DE0`, `$013E14`, the substate target, `$013EDC`, `$013EEA`, `$013EFE`, `$013F06`, `$013F0E`, `$013E6A` | 592 | `a2+CE` = 0–10, `a2+D0=0000`, no players, attacking target with and without `+$32` bit 0, forced |
| `$0165B2` | `$00541A`/`$00552C` taken | entry | 11 | pokes `a2+49|=04`, `a2+49|=20` |
| `$0165B2` | no target; substates 5, 7 and others; deciding anew; counters below zero | resume at `$0165FA`, the substate target, `$0166D0`, `$0166E8`, `$0166FC`, `$016664` | 197 | `a2+CE` = 0–10, `a2+D0=0000`, no players, attacking target, forced |

Paths that never ran and that no poke reached: none of the entry checks or
resume points above; the 68000 code behind them (for example the pause at
`$00B4E0`, the left edge at `$00D704`, walking left `$00C088`) runs as the
original, unchanged. The player's eleven 68000 handlers other than
`$00BD06` still run as 68000 code under `nat_jsr`, as they ran under
`$00B4CC`'s `JSR (A0)` before; a handler not seen on the route is handed
back with all of `$00B4CC`.

### Replay (Confirmed, Host)

`CANDIDATES="native forced"`, `REPLAY_RANDOM=1`, `REPLAY_MAX=5000`; every
register, SR, work RAM outside return address slots, the bus write/read
sequence and cycles compared. 0 different and every compared capture's
cycles exact in every run, pokes included (500 captures each).

| Entry | EVERY | Captured | Frames | In 2400-3600 | In 8400-9300 | Unsupported | Pokes |
| --- | ---: | ---: | --- | ---: | ---: | ---: | --- |
| `$00B4CC` | 6 | 2,472 | 1961-9300 | 400 | 293 | 0 | 10 lines |
| `$00BD06` | 1 | 4,647 (all) | 1837-9276 | 540 | 543 | 0 | 16 lines |
| `$013DAA` | 4 | 2,657 | 1988-9298 | 919 | 523 | 0 | 20 lines |
| `$0165B2` | 2 | 2,945 | 2474-9300 | 683 | 682 | 0 | 18 lines |

`$00B4CC` was replayed again on the final tree (with `$00BD06` native): the
same result.

### Whole route (Confirmed, Host)

- `native_parity.sh`: `NATIVE PARITY OK`; plain 1,190,347,262 cycles,
  native 1,190,347,269 (main 1,190,347,267); 35 excused frames and 5
  settling frames (1650, 1657, 2103, 2551, 8823), the same list as main's.
  182,258 native calls (main 293,111: the helpers the new routines call as
  C are no longer counted as calls), 1,328 `native_declines` (main 1,371;
  see Load).
- `NATIVES=1 sor2_parity.sh`: `PARITY OK` in exact (and its `NATIVE PARITY
  OK`), transfer and bulk timing.
- `./invenv.sh python -m pytest -q`: 278 passed.
- Each routine's commit passed all three before it was made.

### Load (Confirmed, Host)

Non-idle interpreted instructions per frame (mean / max), `-DMDRT_PROFILE`
runner with every `src/native/sor2/*.c`, `--frame-stats`, `route_load
--window 600`:

| Window | Main (49 entries) | Batch 6 (53 entries) | Change |
| --- | --- | --- | --- |
| 2401-3000 | 597.3 / 1,320 | 308.9 / 1,042 | −288 (−48%) |
| 6001-6600 | 423.2 / 578 | 197.3 / 388 | −226 (−53%) |
| 8401-9000 | 536.7 / 1,205 | 234.9 / 1,033 | −302 (−56%) |

After `$00B4CC` alone: 436.2 / 259.2 / 358.5. Left of the two areas
(fresh count, per frame in the three windows): the player's 68000
handlers 9.2 / 2.0 / 4.3, the enemy handlers 1.7 / 0.6 / 1.2.

Hand-backs on the route: the run summary's `native_declines` counts only
the interpreter's hook and translated code's direct call; it fell from
1,371 to 1,328 because `$001B3C`'s 43 hand-backs from `$00B4CC` now
happen inside `$00B4CC`'s C call. Counted from the traced run, the route
has 94 entry hand-backs inside native calls (`$001B3C` 46 from all its
callers, `$00BD06` 27, `$013DAA` 10, `$0165B2` 11) and 857 resumes
(`$00BD06` 68, `$013DAA` 592, `$0165B2` 197).

### SH-2 size (Hypothesis for cost)

`.text` bytes, each file alone, `sh2eb-elf-gcc` 11.2.0 from the pinned
image, `-std=c11 -Wall -Wextra -Werror -O2 -m2 -mb -specs=yaul.specs`:
`sor2_00b4cc.c` 6,668; `sor2_00bd06.c` 3,776; `sor2_013daa.c` 4,900;
`sor2_0165b2.c` 4,588.

### Skipped, not reached

- The player's other handlers (`$00CA26` 4.3, `$00C2B6` 3.0, `$00C468`
  1.4 instructions a frame in 2401–3000, less elsewhere): not worth a
  routine each.
- The enemies' decide-anew code (`$013FE2`, `$016722`, about 0.5 a frame)
  and their other states: left as 68000 code.
- **Concern, not observed:** a 68000 handler that `$00B4CC` runs through
  `nat_jsr` and that drops its own return address on a path the route
  never took would fault under `m68k_call`, where the original returns to
  `$00B4CC`'s caller. On the route every handler returned to `$00B518`
  (14,672 of 14,672); the handlers not seen are handed back at entry.

Run folders, captures and binaries were in a scratch directory and are
deleted.

## Commands

From the worktree root, with `R` the route of `native_parity.sh` and
`local/inputs` a link to the main checkout's inputs (bash: `$R` must
split into words):

```sh
ROM=local/inputs/streets-of-rage-2-usa.md ROUTE="$R" REPLAY_RANDOM=1 REPLAY_MAX=5000 \
  REPLAY_EVERY=6 CANDIDATES="native forced" tools/mdrt/replay.sh B4CC OUT/b4cc
#   ... BD06 (EVERY 1), 13DAA (4), 165B2 (2); pokes with REPLAY_POKE and REPLAY_MAX=500
tools/mdrt/native_parity.sh OUT/np
COUNTS=.../sor2-pcs.txt NATIVES=1 TIMING=exact tools/mdrt/sor2_parity.sh OUT/ex
#   ... TIMING=transfer, TIMING=bulk
./invenv.sh python -m pytest -q
# Load: -DMDRT_PROFILE run_mdrt with src/native/sor2/*.c, --natives sor2 --frame-stats,
./invenv.sh python -m tools.mdrt.route_load STATS --window 600 --at 2401 --at 6001 --at 8401
# Counts: -DMDRT_TRACE_HOOK -DMDRT_NATIVE_SOR2 run_mdrt with a scratch m68k.c that traces
#   every instruction, MDRT_TRACE_FILE=/dev/stdout MDRT_TRACE_FIRST=0 MDRT_TRACE_LAST=99999
# SH-2 (docker --platform linux/amd64, PATH=/opt/tool-chains/sh2eb-elf/bin:$PATH):
sh2eb-elf-gcc -std=c11 -Wall -Wextra -Werror -O2 -m2 -mb -specs=yaul.specs -Isrc/mdrt -c FILE
```

## Saturn timing with batch 6 (2026-11-27, Confirmed, Saturn emulator)

Main at `7b3d03d` (53 native entries). On main after the merge:
`NATIVES=1 tools/mdrt/sor2_parity.sh` `PARITY OK` in exact (with `NATIVE
PARITY OK`), transfer and bulk timing; pytest 278 passed. Image
`SOR2-T2S-NAT53` (and `-PROF`), built and run as EXP-0050's images
(`TIMING=transfer PORT_SSHOFF=1 NATIVES=1`, Mednafen 1.32.1, muted,
unthrottled, 4 MiB RAM cartridge). BIN SHA-256 `8e6a99c6…a6b3a96c`, `.text`
629,072, High WRAM end `0x060DD6F0`, work RAM `3CE1334A`, 57,501,790
instructions, `CHECKS 900`, `ALL OK`.

Full cache mode, step + conversion ticks per frame (a frame is 3,507),
VBlanks per 600 frames:

| Window | 49 entries (EXP-0050, FIFO untimed) | 53 entries | Change in step | Share and speed |
| --- | ---: | ---: | ---: | --- |
| 2401–3000 | 3149 + 657, 677 | 2804 + 630, 628 | −345 | 98%, 95.5% |
| 6001–6600 | 2344 + 137, 600 | 2150 + 139, 600 | −194 | 65%, 100% |
| 8401–9000 | 3100 + 474, 637 | 2748 + 454, 599 | −352 | 91%, 100% |

Profile, 8401–9000 (calls per frame): FRAME 2971, RUN 2938, AOT 2342 (24),
IDLE 55, STEP 392 (19), IRQ 8, VDPW 497 (82), VDPD 184 (51), DMA 204 (2),
SOUND 154, SNDW 38, NATIV 1772 (18). Native entries by time: `$040000`
356, `$00DD8A` 342, `$020BDC` 265, `$00B4CC` 258, `$003162` 123, `$00385C`
121, `$00191C` 98, `$010AF0` 73, `$040004` 43, `$0007C8` 29, `$0019AE` 24,
`$001DAE` 11.

**Confirmed, Saturn emulator:** on this route all three windows now
average under one frame; the alley and the quieter fight run at full
speed, and the street reaches 95.5% (its average is under a frame but some
frames are over: 628 VBlanks for 600 frames). The four routines took
about 290–300 68000 instructions a frame out of the busy windows (host)
and about 350 ticks out of the step; the object loop's subtree fell from
627 to 342 ticks. The step maximum per window (5,969–7,613 ticks in single
frames) is not addressed. Not measured on the console, where EXP-0035
found the step about 2% and the conversion 13–35% slower than this mode;
one route, one player, Stage 1, three enemy types.

