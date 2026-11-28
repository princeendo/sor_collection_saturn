# EXP-0063 — Native/plain divergence on the bot routes: the bus refresh inside native routines

2026-11-28, parent revision `2717eb3`. Follows
[EXP-0062](../EXP-0062/README.md): with player 1's life held, the `air`
and `brawl` routes diverged for good between the plain interpreter and the
native run (`native_parity.sh`, exact timing) at frames 4,119 and 5,967,
though every native call checked there replayed exactly.

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0
  (clang-2100.3.34.2), Python 3.13.13 (`./invenv.sh`)
- **Input** `streets-of-rage-2-usa.md`, SHA-256 `4a314edb…b1369b1`; routes
  [`route-air.txt`](../EXP-0062/route-air.txt) (SHA-256 `6ed00265…`, 23,820
  frames) and [`route-brawl.txt`](../EXP-0062/route-brawl.txt) (`64a399f8…`,
  21,180 frames), USA, cold start, frames 1-based, `--hold-life` in both runs

## Result

**Confirmed, Host.** The divergence is timing, not a wrong native result.
The game's main loop sometimes finishes a frame's work within a few dozen
cycles of the vertical interrupt; if the native run is later by more than
that margin, the interrupt finds the work unfinished, the frame lags in one
run and not the other, and the runs never meet again. The native run was
late because of how native routines charge the Mega Drive bus refresh (2
cycles at the first instruction start at or after each deadline, the next
deadline 128 cycles after that start, as Genesis Plus GX does):

1. **A real mismatch, fixed.** A native routine charged the refreshes due
   inside it only after it returned, so the time its device accesses saw
   left out every refresh due so far in the call (up to about 2 cycles per
   128). Time-dependent reads inside natives therefore came early: the
   sound driver's YM2612 busy polls spun more often (air frame 4,118: the
   driver's call 226 cycles longer than the original's), VDP FIFO waits
   and the Z80's `$1FF6` timeline shifted.
2. **By design, the residual.** A native routine does not know the
   original's instruction starts, so it charges each refresh at its
   deadline. On the original, the measured mean lateness of a refresh after
   its deadline is 5.0 cycles (2.85 million refreshes, frames 1–6,000 of
   `brawl`, waits excluded), so a native routine takes about 4% more
   refreshes and its polls and FIFO writes still land a few cycles off.
   Native runs end frames 50–70 cycles late on average on the bot routes,
   up to 180 in a heavy frame. Exact parity with the refresh on would need
   every native routine to count time one instruction at a time.

Without the refresh (`NO_REFRESH=1`) the native routines are exact on both
routes: `brawl` passes with equal cycle totals (2,711,061,923); `air` ends
with equal totals except 37 cycles and equal picture and sound, and differs
only at frames 7,029–7,034, where the vertical interrupt falls inside the
object pass, which the plain run takes there and the native run after it
(native routines are one step; EXP-0045's settling case). In relaxed timing
(`transfer`, `bulk`: the Saturn's), the native and plain runs end both
routes with the same picture hash and sound counts.

## Method

1. Reproduce: `HOLD_LIFE=1 ROUTE="$(cat …/route-air.txt)"
   tools/mdrt/native_parity.sh OUT` (37 s). First difference: the sound
   writes of frame 4,119 (33 against 31).
2. `run_mdrt --bus-log F --bus-log-frames 4119 4119`, and the same with a
   scratch copy of `run_mdrt.c` that also logs VDP writes: the plain run
   makes one more Z80 bus hold at the start of frame 4,119, the one around
   the VBlank handler's DMA at `$00065E`, which runs only when the main loop
   has set `$FFFC10` before the interrupt.
3. Instruction traces (`-DMDRT_TRACE_HOOK`, `MDRT_TRACE_FILE`) of both runs:
   at the end of frame 4,118 the plain run is at `$001A3A`, after the object
   pass, and sets `$FC10` at `$001A40` before the interrupt (788 master
   clocks into the frame); the native run's object pass returns about 290
   cycles later, after the interrupt. A scratch script
   (`drift.py`: aligns the native run's instruction starts to the plain
   run's and sums the change in their time difference at each call site)
   puts 226 cycles of it in the sound driver's call (`JSR $40000` at
   `$000794`), the rest in many small steps of 2 cycles at native calls.
   The sound writes come earlier in the native run by up to 343 cycles at
   the end of that call: the refreshes inside it had not been charged.
4. `NO_REFRESH=1` on both routes (results above): the refresh is the only
   cause on `brawl`.
5. Change 1 (below), then traces again; the residual by call site and the
   lateness histogram from a scratch interpreter that records `cycles -
   refresh_at` at each refresh.

Ruled out on the way: the quick VDP write path (`NO_QUICK`, scratch: same
divergence), replay masking (replay runs have no devices: device reads are
synthetic, so time-dependent reads never differed there).

## Change

- `src/mdrt/m68k.h`: `m68k_native_refresh(cpu, ahead, at_end)` charges the
  refreshes due in a native routine's time: after a halt (DMA or FIFO wait)
  since the last call, the deadlines before its end fold into one delay, as
  at the interpreter's first instruction after a halt; then every deadline
  up to now + `ahead`. New fields `halts_total` (counted by
  `m68k_halt_until`) and `native_halts_seen`, appended to `m68k_t`.
- `src/native/native.h`: `nat_spend` charges the refreshes due up to the
  access first (exact timing only; compiled out with `MDRT_TIMING` other
  than exact, as on the Saturn).
- `src/mdrt/m68k.c`, `src/mdrt/m68k_aot.h`: the interpreter's hook and
  translated code's direct call charge the rest at the end through the same
  function (the end loop charged one delay per 128 cycles of a halt before;
  the interpreter charges one). 68000 code a native routine runs
  (`m68k_call`, `m68k_resume`) now has the refresh on, at its instruction
  starts as `m68k_run` has it, instead of off with the containing call
  charging it afterwards.
- `tools/mdrt/replay_run.c`: a native candidate's cycles are compared less
  the refresh delays it charged itself (`delay_cycles`), on every path.
- `tests/c/test_native.c`: `test_spend` (the spend now shows the refresh
  due at 50: 102, not 100) and `test_spend_after_halt` (three deadlines
  during a halt fold into one delay).
- Comments in `native_parity.sh` and `run_mdrt.c` (`--no-refresh`).

## Results after the change (Confirmed, Host)

`native_parity.sh`, exact, `HOLD_LIFE=1`:

| Route | First failure before → after | Final picture hash, native (plain) | Cycles, native − plain |
| --- | --- | --- | ---: |
| `air` | 4,119 → 20,596 | `3E901E61` → `F5AE609A` (`F5AE609A`) | −1,717 → +40 |
| `brawl` | 5,967 → 5,967 | `A5CB4B5E` (`45C0D550`) | −865 → −871 |

- `air`: 20,596–20,603 is the interrupt-inside-the-object-pass case (plain
  PC `$020D0E` at the frame end; work RAM equal from 20,598, picture from
  20,604; in the plain run Axel's legs show stale tiles for those frames,
  as at 7,029 without the refresh). From 22,757 a lag frame flips
  (the residual): work RAM differs to the end, the picture only in a few
  frames, and the final picture and sound counts are equal.
- `brawl`: frame 5,966 still ends 180 cycles late in the native run (sound
  driver +64, the column drawing of `$00385C` +76: polls and FIFO waits
  that land a few cycles off flip by a whole poll or slot), against a margin
  of 44 cycles (the plain run's `ORI #$0700,SR` at `$001A3C` is 478 master
  clocks into the frame).
- Native runs' frame-end lateness in frames 4,100–4,118 of `air`: median
  120 → 63 cycles, frame 4,118 291 → 18; frames 5,940–5,965 of `brawl`:
  median 92 → 68.

Gates:

- `./invenv.sh python -m pytest -q`: 278 passed.
- `NATIVES=1 tools/mdrt/sor2_parity.sh`: exact `PARITY OK` and `NATIVE
  PARITY OK` (36 excused frames, 5 settling; 35 before: frame 8,822 is new,
  equal again at 8,824); transfer and bulk `PARITY OK`. The plain totals
  are unchanged (`EXPECT_PLAIN`); the interpreted native run's total on the
  9,300-frame route is 1,190,347,271 cycles (plain 1,190,347,266; before
  1,190,347,265).
- `NATIVES=1 tools/saturn/sor2_bench_check.sh`: table unchanged (final
  work RAM `E464F3F1`): transfer timing has no refresh deadlines.
- `tools/mdrt/replay.sh` for all 54 native routines, `CANDIDATES="native
  forced"`, `REPLAY_RUN_OPTS=--hold-life`, 256 captures each from frame
  5,900 of `brawl` and 4,000 of `air`.
  All 108 runs (54 routines, two routes) pass for both candidates except
  `$00541A` on `brawl`: one capture (85, frame 5,915, entry A7 `$FFFFEE`)
  that the routine hands back at entry never returns to its caller in the
  candidate's interpreter run (mask 31). The parent revision's tools give
  the same result for that capture (**Observed**: a harness limit for this
  hand-back, not this change). Cycles exact in 26,681 of 26,682 native
  captures (`$001AF2` was not called after those frames, `$003CCA` not on
  `brawl`).

## Remaining uncertainty

- Exact native/plain parity in exact timing on long bot routes is not
  reachable this way; NO_REFRESH runs are the exactness check, and the
  refresh-on runs show how close the timing is. Making natives charge the
  refresh at the original's instruction starts would mean counting their
  time instruction by instruction (the sound driver alone has about 540
  places that add a group of instructions' cycles).
- Charging at the deadline plus the measured mean lateness (5 cycles)
  brought the `brawl` frames' lateness from about 50 to about 20 cycles in
  a trial but changed no first failure (polls and FIFO waits still flip);
  it is not in the change.
- The interrupt-inside-a-native case (frames 7,029 and 20,596 of `air`) is
  by design (`m68k.h`, native routines are one step); `native_parity.sh`'s
  settling rule allows one frame differing in `$FFFC6C` only, here the
  picture differs for 4–6 frames.

## Reproduction

```sh
for r in air brawl; do
    HOLD_LIFE=1 ROUTE="$(cat research/experiments/EXP-0062/route-$r.txt)" \
        tools/mdrt/native_parity.sh local/mdrt/exp63/np-$r
    NO_REFRESH=1 HOLD_LIFE=1 ROUTE="$(cat research/experiments/EXP-0062/route-$r.txt)" \
        tools/mdrt/native_parity.sh local/mdrt/exp63/nr-$r
done
```

Traces: build `run_mdrt.c` with `-DMDRT_TRACE_HOOK` (and the native flags
of `native_parity.sh`), run with `--bus-log /dev/null` (as the parity runs:
it also turns off the fast device path) and `MDRT_TRACE_FILE=F
MDRT_TRACE_FIRST=N MDRT_TRACE_LAST=M`.
