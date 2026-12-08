# INV-004 — The lost-tick rule beyond Stage 1

**Date:** 2026-12-08. **Tier:** Host (the lag-free reference `run_mdrt`, no
Saturn emulator, no Docker). Contract: [agent_execution_plan.md, INV-004](../docs/agent_execution_plan.md#inv-004-test-the-lost-tick-rule-beyond-stage-1).

**Result: the rule fails. Confirmed (Host).** The rule is
`display_on && words >= 5,200` (`sor2_stage_dma_loses_tick`, D-107/D-110).
On the reference it predicts no tick that does not lag (0 false positives).
But it misses 13 lag ticks across 7 routes (13 false negatives). Every miss
is the same event: a **display-on stage graphics DMA of 5,184 words**. This
value is inside the 3,841–5,199 band that Stage 1 never reached. It happens
twice in a full game: once in Stage 7 (stage `$000C`, area `$0012`) and once
when Stage 8 starts (stage `$000E`, area `$0000`). All 13 DMAs of 5,184
words lag.

- No other lag cause turned up. Every lag tick on every route has a
  display-on stage DMA in that tick's VBlank. Display-off stage DMAs never
  lag, up to 6,144 words. No handler was skipped and the lag-free reference
  gave up 0 times.
- On these routes the closest non-lagging display-on DMA is **3,840 words**
  (136 DMAs, Stages 1–8 and the ending). The shortest lagging one is
  **5,184 words** (13 DMAs). Any threshold from 3,841 to 5,184 gives 0 false
  positives and 0 false negatives on all 30 routes. 5,185 or more misses the
  13.
- Stage 1 calibration: on `2p-ab-brawl`, the tool's lag ticks in ticks
  0–15,490 are 665 1766 1769 8989 8998 9001 11020 13411 13422 13425. These
  are the native run's 10 lost ticks on main, so the tool counts ticks the
  same way.

## Decision (2026-12-08)

Colin chose 5,184: `SOR2_LOST_TICK_WORDS` is now 5,184
(`src/sor2/game/sor2_game.h`, D-123). Checks after the change:

- The census tool, at its new `RULE_WORDS` of 5,184, on `2p-ab-brawl`
  ticks 0–141,300: 181 stage DMAs, 94 lag ticks, all predicted, and 0
  wrong (the 5,184-word DMAs at ticks 110,143 and 113,006 lag).
- `V6` (`tests/parity/sor2_native_run.sh`): see `research_log.md`,
  2026-12-08.

## Predicate for Colin to decide (applied: 5,184)

The rule, `SOR2_LOST_TICK_WORDS` and `src/` are unchanged.

- **Smallest change:** keep the predicate's form and set
  `SOR2_LOST_TICK_WORDS` to **5,184**. That is the shortest DMA seen to lag,
  the same method D-110 used to pick 5,200. The data allows any value from
  3,841 to 5,184.
  - `tests/parity/sor2_native_run.sh` failure cases stay valid: "over"
    (6,753) and "under" (3,840, which differs at 1639).
  - Its comments say the rule matched 13 lag ticks in Stage 1. Those
    comments would need updating.
- **Supported (Modelled), not tested here:** D-110 used `md_bus.c`'s rates
  to estimate the display-on DMA capacity at 4,932 down to 3,710 words over
  Stage 1's DMA starts. A 5,184-word DMA is above the top of that range, so
  its lag matches the model. 5,200 was only the shortest DMA seen in
  Stage 1, never a bound.
- **Alternative (not needed):** the sum of all handler DMA words (stage plus
  player, object and sprite tiles) also separates the cases. The largest sum
  without a lag is 4,776 (3,840 + 936); the smallest with a lag is 5,568
  (5,184 + 384). A single stage-DMA threshold already fits, so the extra
  term adds nothing. Neither candidate counts cycles.

## Method

The census tool is `tools/host_ref/mdrt/lost_tick_census.c`, added here. It
is the reference, `run_mdrt.c`, with the `MDRT_WHOLE_RUN` and
`MDRT_TRACE_HOOK` hooks, and it takes `run_mdrt`'s command line. The tool
uses the native run's comparison point: the frame wait after
`md_system_finish_logic`, where tick = frame − 1. Each tick that has a stage
DMA, a lag or a giveup gets one line with these fields:

- **lag:** `$FFFC10 == 0` at the comparison point. This is
  `sor2_native_run.c`'s `ref_lag`.
- **stage DMA:** the handler reached `$0006D4`. The word count comes from
  `$FFFC5A` as `$hhll`. The tool checks it against the length md_vdp starts.
  The check passed on every DMA (`bad_lengths 0`).
- **display flag:** bit 6 of `$FFFDF6`, the rule's input. VDP register 1 is
  also logged.
- **other DMAs:** the count and words of the other 68000-bus DMAs inside the
  handler (from `$00049A` until the interrupt mask drops below 6), and of
  DMAs outside it.
- **flags and context:** whether the handler skipped its work (`$FFFC4B`
  set), the lag-free giveups, and `$FFFC02`, `$FFFC42` and `$FFFC44`.

**Stability:** `duel` and `continue-gameover` were run twice. Both pairs of
outputs are byte-identical.

### Inputs and versions

- ROM: `streets-of-rage-2-usa.md`, SHA-256 `4a314edb…1369b1`, the M2.2a
  cartridge.
- Repository at `c59016a`. Reference sources: `tools/host_ref/mdrt/` at that
  commit.
- Apple clang 21.0.0 (clang-2100.3.34.2), macOS 26.7.3 (Darwin 25.6.0),
  awk 20200816.
- Route scripts:
  - `research/m2.2a-routes/*.txt`; their hashes equal the M2.2a record's.
  - `char0`–`char3` generated as in `tools/decomp/sor2_m22a.sh`; SHA-256
    `d6db599b…`, `248dde5e…`, `393401f6…`, `81e9d0c9…`.
  - `nohold` from `python -m tools.decomp.sor2_m22b nohold-script`; SHA-256
    `34891a97…`.
  - `join` = `tests/parity/scripts/sor2_p2_join.txt`.
- Life held (`--hold-life`) as in `sor2_m22a.sh`/`sor2_m22c.sh`: the five
  whole-game routes, `char0`–`char3`, and the hand routes named `1p-*` and
  `2p-*`. All other routes ran without it.

### Commands

```sh
m=tools/host_ref/mdrt
clang -std=c11 -Wall -Wextra -Werror -O2 -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -I$m \
    $m/lost_tick_census.c $m/m68k.c $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c \
    -o $S/lost_tick_census
# per route, at most 6 at once (xargs -P 6), nice -n 10:
LOST_TICK_OUT=$S/out/$NAME.tsv nice -n 10 $S/lost_tick_census --no-ppm [--hold-life] \
    --lag-free --timing exact --script $S/scripts/$NAME.txt ntsc-u $ROM $S/out/$NAME-run
# agreement at threshold T (fields: 2 lag, 3 stage DMA, 4 words, 5 $FFFDF6):
awk -v T=5200 'function disp(m) { return int((index("0123456789ABCDEF", substr(m, 3, 1)) - 1) / 4) % 2 }
    /^#/ { next } { r = ($3 == 1 && disp($5) && $4 >= T); l = $2; nl += l; nr += r;
    b += (l && r); fp += (r && !l); fn += (l && !r) } END { print nl, nr, b, fp, fn }' $S/out/$NAME.tsv
```

All 32 runs took 82 s of wall time, 6 at a time; the longest route took
53 s. The traces and run folders were deleted afterwards.

## Per-route agreement (threshold 5,200)

"Ticks" counts ticks 0–N. FP: the rule loses a tick the reference does not
lag. FN: the reference lags a tick the rule keeps.

### The 12 M2.2a routes

| Route | Life held | Ticks | Lag ticks | Rule ticks | Both | FP | FN |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `1p-brawl` | yes | 173,101 | 94 | 92 | 92 | 0 | 2 |
| `1p-air` | yes | 186,841 | 94 | 92 | 92 | 0 | 2 |
| `1p-grapple` | yes | 179,461 | 94 | 92 | 92 | 0 | 2 |
| `2p-ab-brawl` | yes | 141,301 | 94 | 92 | 92 | 0 | 2 |
| `2p-ms-air` | yes | 141,721 | 94 | 92 | 92 | 0 | 2 |
| `char0` | yes | 9,301 | 3 | 3 | 3 | 0 | 0 |
| `char1` | yes | 9,301 | 3 | 3 | 3 | 0 | 0 |
| `char2` | yes | 9,301 | 3 | 3 | 3 | 0 | 0 |
| `char3` | yes | 9,301 | 3 | 3 | 3 | 0 | 0 |
| `duel` | no | 5,165 | 4 | 4 | 4 | 0 | 0 |
| `continue-gameover` | no | 24,413 | 4 | 4 | 4 | 0 | 0 |
| `options` | no | 5,439 | 1 | 1 | 1 | 0 | 0 |

### The 14 wave 8–9 hand routes (`sor2_m22c.ROUTES`)

| Route | Life held | Ticks | Lag ticks | Rule ticks | Both | FP | FN |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `attract-idle` | no | 7,801 | 3 | 3 | 3 | 0 | 0 |
| `duel-stage-02` | no | 5,165 | 4 | 4 | 4 | 0 | 0 |
| `duel-stage-04` | no | 5,165 | 4 | 4 | 4 | 0 | 0 |
| `duel-stage-06` | no | 5,165 | 4 | 4 | 4 | 0 | 0 |
| `duel-stage-0c-p2-ko` | no | 7,601 | 4 | 4 | 4 | 0 | 0 |
| `duel-stage-0e` | no | 5,165 | 4 | 4 | 4 | 0 | 0 |
| `duel-p2-ko` | no | 7,565 | 4 | 4 | 4 | 0 | 0 |
| `duel-p2-ko-match` | no | 12,365 | 4 | 4 | 4 | 0 | 0 |
| `forward-special-max` | no | 3,089 | 3 | 3 | 3 | 0 | 0 |
| `forward-special-blaze` | no | 3,089 | 3 | 3 | 3 | 0 | 0 |
| `forward-special-skate` | no | 3,089 | 3 | 3 | 3 | 0 | 0 |
| `1p-kind2c-jump-hold` | yes | 194,061 | 85 | 84 | 84 | 0 | 1 |
| `1p-kind32-idle-vault` | yes | 193,361 | 93 | 91 | 91 | 0 | 2 |
| `2p-stage2-walk-out` | yes | 22,901 | 19 | 19 | 19 | 0 | 0 |

### Extra routes (not in either set)

| Route | Life held | Ticks | Lag ticks | Rule ticks | Both | FP | FN |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `join` | no | 3,151 | 3 | 3 | 3 | 0 | 0 |
| `nohold` | no | 45,301 | 10 | 10 | 10 | 0 | 0 |
| `duel-stage-08` | no | 5,165 | 2 | 2 | 2 | 0 | 0 |
| `duel-stage-0a` | no | 5,165 | 4 | 4 | 4 | 0 | 0 |

Totals over the 30 routes, by threshold:

| Threshold | FP | FN |
| ---: | ---: | ---: |
| 3,840 | 136 | 0 |
| 3,841 | 0 | 0 |
| 5,184 | 0 | 0 |
| 5,185 | 0 | 13 |
| 5,200 | 0 | 13 |

## Histogram: display-on stage DMA word counts

The table counts DMAs on all 30 routes. A DMA that several routes share is
counted once per route. Each `#` stands for about 5 DMAs. The 3,841–5,199
band is shown in bold.

| Words | DMAs | Lagged | Band | |
| ---: | ---: | ---: | --- | --- |
| 128 | 115 | 0 | at or below 3,840 | `#######################` |
| 224 | 94 | 0 | at or below 3,840 | `###################` |
| 432 | 54 | 0 | at or below 3,840 | `###########` |
| 448 | 96 | 0 | at or below 3,840 | `####################` |
| 592 | 9 | 0 | at or below 3,840 | `##` |
| 1,040 | 96 | 0 | at or below 3,840 | `####################` |
| 1,376 | 7 | 0 | at or below 3,840 | `##` |
| 1,664 | 30 | 0 | at or below 3,840 | `######` |
| 2,336 | 6 | 0 | at or below 3,840 | `##` |
| 3,840 | 136 | 0 | at or below 3,840 | `############################` |
| **5,184** | **13** | **13** | **3,841–5,199** | `###` |
| 5,200 | 36 | 36 | 5,200 or more | `########` |
| 5,696 | 95 | 95 | 5,200 or more | `###################` |
| 5,728 | 42 | 42 | 5,200 or more | `#########` |
| 5,952 | 135 | 135 | 5,200 or more | `###########################` |
| 6,080 | 27 | 27 | 5,200 or more | `######` |
| 6,144 | 168 | 168 | 5,200 or more | `##################################` |
| 6,592 | 56 | 56 | 5,200 or more | `############` |
| 6,720 | 62 | 62 | 5,200 or more | `#############` |
| 6,752 | 43 | 43 | 5,200 or more | `#########` |
| 6,768 | 42 | 42 | 5,200 or more | `#########` |
| 7,504 | 28 | 28 | 5,200 or more | `######` |

Display-off stage DMAs (none lagged): 400 ×29, 1,040 ×19, 1,664 ×19,
1,920 ×37, 2,240 ×37, 2,352 ×5, 2,736 ×5, 3,056 ×5, 3,136 ×5, 3,184 ×5,
3,424 ×5, 3,808 ×37, 5,824 ×31, 6,144 ×29.

The 3,840-word display-on DMAs that do not lag occur in Stages 1–8 (stages
`$0000`–`$000E`, several areas), in the ending (mode `$8020`, stage
`$0010`) and once in mode `$8008`.

## Every disagreement (threshold 5,200)

All 13 are false negatives with the same values:

- 5,184 words, `$FFFDF6 = $8164` (display on), VDP register 1 `$64` at
  `$0006D4`;
- no handler skip, 0 giveups, no DMA outside the handler in the tick;
- mode `$8014`.

Each route's first counterexample is the first row listed for it.

| Route | Tick | Stage | Area | Other handler DMAs (count, words) |
| --- | ---: | --- | --- | --- |
| `1p-brawl` | 137,315 | `$000C` (Stage 7) | `$0012` | 3, 1,088 |
| `1p-brawl` | 140,166 | `$000E` (Stage 8) | `$0000` | 2, 384 |
| `1p-air` | 148,886 | `$000C` | `$0012` | 2, 384 |
| `1p-air` | 152,910 | `$000E` | `$0000` | 2, 384 |
| `1p-grapple` | 143,800 | `$000C` | `$0012` | 2, 384 |
| `1p-grapple` | 146,972 | `$000E` | `$0000` | 2, 384 |
| `2p-ab-brawl` | 110,143 | `$000C` | `$0012` | 2, 384 |
| `2p-ab-brawl` | 113,006 | `$000E` | `$0000` | 2, 384 |
| `2p-ms-air` | 110,651 | `$000C` | `$0012` | 2, 384 |
| `2p-ms-air` | 114,060 | `$000E` | `$0000` | 2, 384 |
| `1p-kind2c-jump-hold` | 148,886 | `$000C` | `$0012` | 2, 384 |
| `1p-kind32-idle-vault` | 148,886 | `$000C` | `$0012` | 2, 384 |
| `1p-kind32-idle-vault` | 152,910 | `$000E` | `$0000` | 2, 384 |

- `1p-kind2c-jump-hold` leaves `1p-air`'s path at tick 149,100 in Stage 7,
  so it never reaches Stage 8's DMA.
- On `2p-ab-brawl`, Stage 8's 5,184-word DMA (tick 113,006) follows a
  5,952-word DMA at tick 113,003. Both lag.

## Consequences (not acted on)

- The native run (`tests/parity/sor2_native_run.sh`) covers only Stage 1
  today. With 5,200 words, an `M2.2c-host` full-campaign native run would
  report "the reference lags a tick the rule does not lose" at the first
  Stage 7 tick listed above (`2p-ab-brawl` tick 110,143). That mismatch
  would come from the threshold, not from the lifted combat or scroll code.
- The 2 lag ticks per full game on top of Stage 1's are only these
  5,184-word DMAs. Nothing else needs a new rule.
