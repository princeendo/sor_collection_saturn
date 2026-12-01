# EXP-0088 — Natives for the slowest stretches of the whole-game route

2026-12-01, on `d83105f` (step-ahead pacing default, EXP-0087). After
EXP-0087, 1,892 refreshes are lost on the whole-game `air` route. They are
concentrated: five 2,000-frame stretches hold 54% (boot 305; frames
102,000–106,000 490; 54,000–56,000 127; 132,000–134,000 106;
110,000–112,000 102), and in the 102,000–106,000 stretch the average step
alone (3,492 ticks) is over the 3,507-tick refresh. This experiment finds
what runs there and makes it native.

**Result: three changes to existing natives. Two background line-scroll
handlers of `$003162` (`$0032D6` and `$003354`) are now native, and the
object pass `$020BDC` draws linked sprites itself instead of handing the
whole pass back. On the same path, the two handlers cut the 102,000–106,000
stretch's step from 3,492 to 3,139 ticks a frame and its lost refreshes
from 490 to 178. The object pass change alters the game's path in transfer
timing (below), so it is compared per stage area: the worst area (stage
word `$0004`, section `$0008`) falls from 104 lost refreshes per 1,000
frames to 52, and the next worst (`$0004`/`$000A`) from 23.6 to 5.1. Over
the route: 1,892 → 1,437 lost, 272 of them at boot.**

## Where the time goes (Confirmed, Saturn emulator)

Four `air` images, each sampling one stretch (`BENCH_SAMPLE_FROM/TO`,
`local/exp88/sample.sh`), Mednafen 1.32.1 full cache, `FAST=1`:

| Stretch | Hottest translated code | Share |
| --- | --- | ---: |
| 102,000–106,000 | `rgn_10` = `$003390–$0033CE` (handler `$003354`), `rgn_39` = `$003424` (same) | 5.6%, 1.3% |
| 54,000–56,000 | `rgn_9` = `$0032F4–$00330C` (handler `$0032D6`) | 5.1% |
| 132,000–134,000 | `rgn_25`, `rgn_44`, `rgn_52` = `$020C24–$020D08` (object pass), `aot_native_call` | 2.8%, 2.0%, 0.8%, 4.0% |
| 110,000–112,000 | no single region over 2% | |

Everywhere, `saturn_video_present` is 9–12% and the sprite builder native
3–4%. Region names come from `sample_map regions` of the image's
`aot_gen.c`.

The handler table at `$003178` sends stage word `$02` sections `$0A` and
`$0C` to `$0032D6`, and stage `$04` section `$08` (also `$0E`/`$10` and
`$10`/`$04`) to `$003354`. The object pass declined at entry whenever an
object in the draw order had a positive `+$1F` (a linked small object to
draw after it), a path EXP-0045 never saw on its routes, so the whole pass
and every routine it calls ran as translated code with native calls.

The host's interpreter-only trace build (`-DMDRT_TRACE_HOOK` without AOT)
does not follow the route: by frame 102,001 it was in another stage. Its
counts were discarded. The translated host's interpreted-step histogram
(`MDRT_STEP_HIST`) shows about 2.5 interpreted instructions a frame outside
the frame wait in these stretches, so the interpreter is not the cost.

## Changes

- `src/native/sor2/sor2_003162.c`:
  - `wave2_handler` (`$0032D6`): background Y = camera Y; D1 = camera X,
    D3 = D1 >> 1; 80 line pairs (table `$2198` + D5 plus D3, then D1) down
    from `$FFEBB0`, `ADDQ.B #2,$FFFC73`, then 22 × 8 (D3, D1) pairs.
  - `sway_handler` (`$003354`): with camera X = `$FE40`, a 32-bit
    accumulator at `$FFFC74` steps 256 line words from `$FFE7B0`, then 10
    column pairs either side of `$FFEBD8`, and the phase word `$FFFC72`
    ping-pongs by `$200`; otherwise flat line scroll. Registers, flags and
    cycles as the original on each path.
- `src/native/sor2/sor2_020bdc.c`: step 4 follows the `+$1F` chain
  (`EXT.W`, `LSL.W #5`, `$FFFA00` + offset, the sprite builder, repeat),
  and the entry decline (`never_ran_path`) is gone. `SOR2_FORCE` keeps the
  68000 fallback.

## Checks (Confirmed, host)

- Replay of `$003162` (`local/exp88/replay.sh`), 64 captures from frames
  2,006–2,471 of `air` for each of 15 pokes forcing the paths (both new
  handlers; sway with each direction bit, rising and falling, and the carry
  and borrow turns; stage `$0E` and `$10` entries): every capture runs the
  native (none handed back), equal in registers, SR, work RAM, bus writes
  and cycles (sway: 14,286–14,420 68000 cycles a call). A deliberately
  wrong line value is caught (exit 1).
- Replay of `$020BDC` (`local/exp88/replay-pass.sh`), candidates `native`
  and `forced`: one link (`EF1F=01`), a chain (`EF1F=01 FA3F=02
  F01F=03`), the medium objects (`F71F=05 F79F=05`), and 64 natural
  captures from frames 132,007–132,472: all equal, cycles exact, none handed
  back.
- `NATIVES=1 tools/mdrt/sor2_parity.sh`: `PARITY OK` in exact, bulk and
  transfer timing, exact also `NATIVE PARITY OK` with 36 excused frames
  (as in EXP-0076); `PARITY OK` over the three whole-game routes
  (`HOLD_LIFE=1`, transfer). pytest 316 passed.

## The object pass changes the route's path (Confirmed, host and Saturn emulator)

In transfer timing an interrupt due during a native call is taken after it.
The object pass runs about 31,000 68000 cycles in one call, so a vertical
interrupt that the translated pass took part way is now taken after it, and
the game's frames go differently from frame 20,760 (first differing work
RAM check, `air`). The host with the new natives
(`local/exp88/prep-air`) ends with work RAM `96DE5DCE`, as the Saturn run
does; the two handlers alone keep `A26E02BF`. The route passes the same
stage areas in the same order on both paths, but spends different times in
them (the sway area 5,286 frames before, 11,548 after;
`local/exp88/stages-{old,new}.txt`, from `--wram-trace`). Bench images
built from here on should use `local/exp88/prep-air` for their checks.

## Runs (Confirmed, Saturn emulator)

Mednafen 1.32.1 full cache, 4 MiB cartridge, `FAST=1`, slave stopped,
step-ahead pacing, `BENCH_FRAMES=1` (`local/exp88/measure.sh`):

| Image | BIN | Refreshes | Lost | Mean step | Work RAM |
| --- | --- | ---: | ---: | ---: | --- |
| EXP-0087 step-ahead | `1f2d8c8d…` | 176,066 | 1,892 | 2,509 | `A26E02BF` |
| + two handlers | `dc4ee61d…` | 175,593 | 1,417 | 2,482 | `A26E02BF` |
| + object pass | `ba2e62b7…` | 175,613 | 1,437 | 2,461 | `96DE5DCE` |

Same path (first two rows), by stretch:

| Frames | Step before → after | Lost before → after |
| --- | ---: | ---: |
| 54,000–56,000 | 3,221 → 2,931 | 127 → 50 |
| 102,000–106,000 | 3,492 → 3,139 | 490 → 178 |
| 110,000–112,000 | 3,012 → 3,014 | 102 → 99 |
| 132,000–134,000 | 3,132 → 3,121 | 106 → 103 |

Per stage area (stage word / section), frames, mean step and lost
refreshes per 1,000 frames, the heaviest areas:

| Area | EXP-0087 | + handlers | + object pass (new path) |
| --- | --- | --- | --- |
| `0000/0000` (boot) | 514, 3,512, 527 | 514, 3,515, 529 | 514, 3,516, 529 |
| `0002/000A` | 5,553, 2,761, 6.3 | 5,553, 2,484, 2.5 | 4,473, 2,455, 3.6 |
| `0002/000C` | 8,192, 2,836, 20.5 | 8,192, 2,570, 7.7 | 9,856, 2,686, 5.7 |
| `0004/0008` (sway) | 5,286, 3,387, 103.9 | 5,286, 3,062, 37.8 | 11,548, 3,022, 52.0 |
| `0004/000A` | 14,448, 2,623, 23.6 | 14,448, 2,626, 23.2 | 11,797, 2,372, 5.1 |
| `0004/000E` | 12,086, 2,828, 11.8 | 12,086, 2,821, 11.3 | 8,367, 2,664, 6.7 |
| `0004/0010` | 18,830, 2,565, 3.8 | 18,830, 2,573, 3.9 | 24,949, 2,436, 1.7 |

## Remaining

- The sway area is still the worst: mean step about 3,020 ticks, and about
  half its frames' conversion goes to 256 changed line-scroll words a
  frame (`saturn_video_present` 9.7% of its samples, `vdp_start_dma`
  3.8%). Next: what the line-scroll conversion and its DMA cost per frame.
- Natives that run long in transfer timing move interrupts and so change
  the bot routes' paths; per-area rates compare such runs.
- Boot (the first 514 frames, 272 lost) is a transition the original also
  stalls in.

## Reproduction

```sh
e=research/experiments/EXP-0088   # scripts write to local/exp88
$e/sample.sh                      # sampled images for the four stretches
./invenv.sh python -m tools.saturn.sample_profile RUN/mcs/*.mca BUILD/sampler.nm
$e/replay.sh; $e/replay-pass.sh; $e/parity.sh
$e/measure.sh nat-air             # tree with the two handlers only
$e/measure.sh nat3-air            # tree with all three changes
./invenv.sh python $e/compare.py nat-air nat3-air
./invenv.sh python -m tools.saturn.sor2_route_prep research/experiments/EXP-0068/route-all-air.txt \
  local/exp88/prep-air --ends 23820,36360,56820,81060,108960,125040,151440,174180
```

Stage areas: a host built like `sor2_route_prep.py`'s, run with
`--wram-trace` into a reader that prints each frame where `$FFFC42` or
`$FFFC44` changes (`local/exp88/stages-{old,new}.txt`; old = this commit's
parent's two native files). Run states:
`local/exp88/raw/{nat-air,nat3-air,s102000,s54000,s132000,s110000}.*`.
