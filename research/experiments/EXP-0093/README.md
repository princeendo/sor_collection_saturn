# EXP-0093 — Resolving the `+$CE` jump tables; the second group runner

2026-12-01, on `991f352` (EXP-0092). After EXP-0092 the group runner
`$00DD8A` still handed the rest of its frame to 68000 code at handlers
with an indirect jump, above all `$019CE8` (the sway fight) and `$01AD20`
(frames from 130,000). The other group runner, `$010AF0` (objects at
`$FFF700`), still handed off at every non-native handler.

**Result: the indirect jumps are one idiom, a jump through a table of
self-relative words indexed by the object's `+$CE`. The checker now takes
such tables (`--table`), a resolver finds and sizes them by their bytes,
and 25 more of `$00DD8A`'s handlers are proven unable to wait (253 of
268). All 21 real handlers of `$010AF0` are clean too, and it now runs
them inside. Replays exact, parity everywhere. On `air`: part-way
hand-offs of `$00DD8A` in the sway fight 77 → 0 and from frame 130,000
225 → 0; hitches in play 14.1 → 12.3 → 11.7 a minute; mean frame 2,615 →
2,591 ticks.**

## The tables (Confirmed, host)

Every unresolved jump in these handlers is the same 14 bytes:
`MOVE.W $CE(A2),D4; ADD.W D4,D4; LEA 6(PC,D4.W),A1; ADDA.W (A1),A1;
JMP (A1)` (`382A 00CE D844 43FB 4006 D2D1 4ED1`), with the table right
after the jump. Its words are offsets from their own addresses. A table
ends where the code it serves begins, at or before the nearest forward
target, so taking words up to that target covers every real entry. Any
extra words are code read as offsets, and only add targets. Sizes found:
3 to 17 entries over 20 tables (`$019D18` 10, `$01AD6C` 12, `$01B2EE` 12,
`$01B6C2` 12, …). An index past a table would jump into code in the
original too.

`frame_wait_reach.py` gains `--table JUMP:BASE:COUNT` and
`self_relative_table` (unit test with a synthetic table). Resolving tables
on `$00DD8A`'s 40 unproven entries makes 25 clean, among them `$019CE8`
and `$01AD20`. Still unproven: `$00E692`/`$00E7E0` (EXP-0092's test),
three that reach `$001A5E`, six with another indirect form (`$012672`,
`$013276`, `$013328`, `$0133D4`, `$013618`, `$013DF8`), three with
undecodable odd addresses.

`$010AF0`'s tables (`$010ADA` + D0.W for D0.W of `$78` or more): 29
addresses, 21 clean. The 8 others come from two sets whose "tables" are
code (590 and 20288), not handlers.

## Changes

- `tools/m68k/frame_wait_reach.py`: `--table`, `self_relative_table`.
- `src/native/sor2/sor2_00dd8a.c`: `WAITLESS` 228 → 253 entries.
- `src/native/sor2/sor2_010af0.c`: `WAITLESS` (21) and the hand-off only
  for handlers not on it.

## Checks (Confirmed, host)

`check-dd8a.sh` and `check-af0.sh`: 256 natural captures each from Stage 1,
the sway fight (frame 95,000) and frame 130,000, native and forced, every
capture equal with cycles exact. `$00DD8A` part-way hand-offs 0 / 0 / 0
(were 0 / 77 / 225); `$010AF0` 0 / 0 / 0. Parity `PARITY OK` exact
(`NATIVE PARITY OK`, 36 excused), bulk, transfer, three whole-game routes.
pytest 323.

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, `air`, checks every 60 frames from a host prep
of the same tree (`measure.sh`):

| Image | BIN | Work RAM | Refreshes | Mean step + conv | Repeated in play | Hitches a minute |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| EXP-0092 | `3a0ff7ea…` | `96DE5DCE` | 175,275 | 2,615 | 681 | 14.1 |
| `+$CE` tables | `17a0b639…` | `96DE5DCE` | 175,192 | 2,605 | 595 | 12.3 |
| + `$010AF0` | `6297e2c8…` | `100CB2FD` | 175,167 | 2,591 | 568 | 11.7 |

The last run's work RAM differs in its final state, and so does the host
prep's: the stage areas begin on the same frames in all three runs, so they
compare by area. The sway fight (`0004/0008`): 3,241 → 3,202 → 3,189 ticks
a frame, 395 → 326 → 320 lost refreshes (`areas-*.txt` in `local/exp93`).

## Reproduction

```sh
e=research/experiments/EXP-0093
R=local/inputs/streets-of-rage-2-usa.md
./invenv.sh python -m tools.m68k.frame_wait_reach $R 19CE8 1AD20 --table 19D16:19D18:10 \
  --table 1AD6A:1AD6C:12 --table 1B2EC:1B2EE:12 --table 1B6C0:1B6C2:12
$e/check-dd8a.sh; $e/check-af0.sh
$e/measure.sh tables    # tree before the $010AF0 change
$e/measure.sh runners   # this commit
```
