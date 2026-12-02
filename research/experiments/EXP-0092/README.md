# EXP-0092 — Natives that run their 68000 handlers inside: a frame wait check

2026-12-01, on `3a885bd` (EXP-0091). The worst fight's translated code
included hand-backs from two natives: the player's frame `$00B4CC` and the
group runner `$00DD8A`. Each handed the rest of its work to 68000 code at
the call to a state handler that was not native, because 68000 code run
inside a native call cannot wait for a frame (EXP-0059, EXP-0060). That was
a guess about every handler. This experiment proves which handlers can
never wait and runs those inside.

**Result: a static checker (`tools/m68k/frame_wait_reach.py`) follows
every path from a handler and reports any frame wait, indirect jump, jump
table or unknown instruction. All 22 player handlers are clean, and 228 of
the group runner's 268 table entries. The player native now runs every
handler inside and also handles the section edge flag (bit 0) and the
buttons-off byte, which it used to hand back. The group runner runs clean
handlers inside, and the two hit handlers whenever their own test says they
will not hit-stop. The game run is identical (work RAM `96DE5DCE`, same
stage areas). Hitches in play on `air`: 20.6 → 15.6 → 14.1 a minute; mean
frame 2,695 → 2,615 ticks; the worst fight from 3,390 to 3,241 ticks a frame
(583 → 395 lost refreshes).**

## The checker (Confirmed, host)

`frame_wait_reach.py ROM ENTRY... [--prune PC]` decodes with the
translator's decoder and follows branch and call targets and fall-through,
into natives' 68000 code too (they can hand back). It reports a path to
`$001A18` or `$001A5E`; an indirect JMP/JSR (`(An)`, `d16(An)`,
`d8(An,Xn)`: the decoder lists only a JSR's return point among its
targets, found by the unit test); a PC-relative jump table (scanned like the
translator, listed for checking by hand); an undecoded instruction. MOVE
to or from SR and ORI/ANDI/EORI #imm,SR (interrupt masking around the sound
driver's request entry, left to the interpreter by the translator) are
stepped over. Six synthetic unit tests (`tests/unit/test_frame_wait_reach.py`).

## The player `$00B4CC` (Confirmed, host)

- **Handlers:** the four characters' state tables (sets 0–6 from
  `$00ACC0`, 17 states each) give 21 handlers besides the prompt `$00B558`;
  the native's list had the 12 of EXP-0051's route. All 22 are clean. One
  indirect jump on their paths, `JSR (A0)` at `$0049FA` (object types `$8C`
  to `$94` through five word offsets at `$004A0E`), was resolved by hand and
  its five targets checked clean. The hand-off at `$00B516` is gone.
- **Flags bit 0** (`$00D704`): a left wall at record `+$04` (bit 2), else a
  sloped left edge between `+$04` and `+$06`, mirroring bit 1's right edge.
  It was handed back at entry for every section that has it (stage word
  `$04` section `$08`, the sway fight, among about a dozen).
- **Buttons off** (`$FFFCC9` set): `CLR.W D7`; handed back at entry before.

Replays (`check.sh`), native and forced candidates, every capture equal
with cycles exact: 256 natural captures from Stage 1 (entry hand-backs 54 →
10) and from the sway fight at frame 95,000 (79 → 0); 64 each with
`$FFFCC9` set, and with it and button bit 7; 32 each with stage and section
poked to flags `$0001`, `$0003` and `$0005` and the player's X at `$0000`,
`$0040`, `$0100`, `$0180`, so the wall and slope clamp.

## The group runner `$00DD8A` (Confirmed, host)

The handler tables (`$00DDF0` + 2 × set; sets with at least two plausible
entries) hold 268 addresses: 228 clean, 5 reach the hit-stop's wait
`$001A5E`, the rest jump indirectly (mostly through tables indexed by an
object's `+$CE`, as in `$019CE8` and `$01AD20`). The clean ones are a
sorted table in the native (`WAITLESS`). The two common hit handlers wait
behind one test each: `$00E692` calls the wait at `$00E6A2` when bit 2 of
`+$DE` is set; `$00E7E0` at `$00E816` when `+$0C` is `$32` or that bit is
set. With those two calls pruned both are clean, and so is everything past
the tests (`$00E6A8`, `$00E81C`), so the native hands off only when the
test is true (`may_wait`).

Replays (`check-dd8a.sh`), native and forced, all equal with cycles exact:
part-way hand-offs in Stage 1 65 → 0, in the sway fight 94 → 77, and at
frame 130,000 unchanged (225 of 256: `$01AD20`, set `$16` and `$36`, with
its `+$CE` table). The sway fight's 24 unsupported captures are the same for
the reference (a hit-stop that waits cannot return in a replay).

Parity after each change: `PARITY OK` exact (`NATIVE PARITY OK`, 36
excused), bulk, transfer, and the three whole-game routes; pytest 322.

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, `air`, checks every 60 frames from a host prep
of the same tree (`measure.sh`): both host preps end with `96DE5DCE` and the
same 29 stage areas as EXP-0088's new path, so the runs compare frame for
frame.

| Image | BIN | Refreshes | Mean step + conv | Repeated in play | Hitches a minute |
| --- | --- | ---: | ---: | ---: | ---: |
| EXP-0090 | `055974c8…` | 175,601 | 2,692 | 1,000 | 20.6 |
| player | `5558197c…` | 175,355 | 2,641 | 754 | 15.6 |
| + group runner | `3a0ff7ea…` | 175,275 | 2,615 | 681 | 14.1 |

By stage area (mean step + conversion, lost refreshes, per 1,000 frames;
`areas.py`, full table in `local/exp92/areas.txt`):

| Area | EXP-0090 | + player | + group runner |
| --- | --- | --- | --- |
| `0004/0008` (sway fight) | 3,390, 583, 50.5 | 3,257, 413, 35.8 | 3,241, 395, 34.2 |
| `0002/0004` | 2,677, 55, 8.8 | 2,634, 44, 7.0 | 2,618, 34, 5.4 |
| `0004/000E` | 3,032, 56, 6.7 | 2,984, 36, 4.3 | 2,947, 30, 3.6 |
| `0004/000A` | 2,533, 57, 4.8 | 2,497, 50, 4.2 | 2,473, 35, 3.0 |
| `0002/000C` | 2,966, 44, 4.5 | 2,930, 35, 3.6 | 2,900, 30, 3.0 |

Every area of 3,000 frames or more is 35–150 ticks a frame cheaper.

## Remaining

- The sway fight still averages 3,241 ticks a frame and holds 58% of what
  is left. Its group runner still hands off when an object runs `$019CE8`
  (an indirect jump through a `+$CE` table) or hit-stops.
- Handlers jumping through `+$CE` tables (`$019CE8`, `$01AD20` and others)
  could run inside with a check at the call that `+$CE` is in a range whose
  targets are clean, if nothing before the jump changes `+$CE`.
- The player native still hands off on its rarer branches (`$00D7A4`,
  `$00D7DA`, `$00D81E`, `$00D87C`).

## Reproduction

```sh
e=research/experiments/EXP-0092
R=local/inputs/streets-of-rage-2-usa.md
./invenv.sh python -m tools.m68k.frame_wait_reach $R B558 BB62 BBA0 BC80 BD06 C25E C2B6 C468 C58E C9B4 CA26 CC48 \
  C0F2 C5E6 C750 C77C C86C C900 CDB2 CF68 D132 D356 4A98 4AAE 4AC4 4ADA 4AFC
./invenv.sh python -m tools.m68k.frame_wait_reach $R E692 E7E0 --prune E6A2 --prune E816
$e/check.sh; $e/check-dd8a.sh
$e/measure.sh player   # tree with the player change only
$e/measure.sh group    # this commit
S() { ls $1/mcs/*.mca; }
./invenv.sh python research/experiments/EXP-0091/scoreboard.py "now=$(S local/exp92/raw/group.*)"
./invenv.sh python $e/areas.py local/exp92/stages-group.txt "now=$(S local/exp92/raw/group.*)"
```

The group runner's handler list: every long at `$00DDF0 + 2 * set` for even
sets below `$1000` that points at a table of two or more plausible code
addresses; each address checked with `frame_wait_reach.py`.
