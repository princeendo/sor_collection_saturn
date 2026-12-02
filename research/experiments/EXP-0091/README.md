# EXP-0091 — One scale for progress, line-level profiles, and a settle that was not slow

2026-12-01, on `de46d04` (EXP-0090). Two needs: a single measure that shows
whether the speed work is getting closer, and a finer profile of the worst
area left (stage word `$0004`, section `$0008`, the sway fight).

**Result: on the whole-game `air` route, hitches in play (a refresh with no
new frame, or a frame never shown; boot and load stalls apart) went from
381 a minute before step-ahead pacing to 30.6 after it and 20.6 now. One
fight holds 58% of what is left. A line-level profile pointed at the bulk
delay settle (`m68k_bulk_settle`, 3.9%); a 32-bit version left the game
identical and the route no faster, so the attribution was wrong (inlined
code) and the change was reverted. What the fight does have is translated
code: about 23% of its time with the helpers it calls, eight regions a third
of that, several inside natives that hand work back.**

## The scale (Confirmed, Saturn emulator)

`scoreboard.py` reads each run's frame records and counts, outside the boot
(first 514 frames) and frames whose step alone is over two refreshes (loads
the original also stalls in), the refreshes that showed no new frame and the
frames never shown, per minute of the route (174,180 frames at 59.92 Hz):

| `air` run | Repeated | Skipped | Stall | Hitches a minute |
| --- | ---: | ---: | ---: | ---: |
| EXP-0087 control (pacing 1) | 8,242 | 10,236 | 436 | 381.4 |
| EXP-0087 step-ahead | 1,481 | 0 | 411 | 30.6 |
| EXP-0088 two handlers | 1,002 | 0 | 415 | 20.7 |
| EXP-0088 all three | 1,013 | 0 | 424 | 20.9 |
| EXP-0090 (sound guard) | 1,000 | 0 | 423 | 20.6 |

By stage area (EXP-0090 run, `local/exp88/stages-new.txt`): `0004/0008`
583 of the 1,000 (50.5 per 1,000 frames, mean step + conversion 3,390, 4,930
of its 11,548 frames over the refresh); then `0004/000A` 57, `0004/000E` 56,
`0002/0004` 55, `0002/000C` 44, `0004/0002` 43; the top six areas hold 84%.

## Line-level profile (Confirmed, Saturn emulator)

`DEBUG_INFO=1` (`saturn/port/build.sh`, `Makefile`) builds the ELF with
`-g`; the BIN is unchanged (`055974c8…` with and without). `line_profile.py`
credits each 64-byte sampler bucket to the source line and innermost
inlined function at its middle (`sh2eb-elf-addr2line`). The sway fight,
frames 95,000–105,000 (`sample.sh sway 95000 105000 2600`): sprite
conversion (`build_vdp1_sprites`) 5.7%, `m68k_bulk_settle` 3.9%,
`m68k_aot_run` 3.0%, `sync_planes` 2.7%, the sprite builder native 2.3%,
`upload_tiles` 2.1%, `vdp_copy_words` 2.1%.

**Caveat (Confirmed):** under LTO, `m68k_bulk_settle` has no symbol of
its own: it is inlined at every block exit and native call. A bucket's
middle can fall in a small inlined helper while the bucket's time is its
caller's. Function totals from `sample_profile.py` (real symbols) stay the
reliable view; the line view is a pointer to read the code at.

## The settle (Confirmed, host and Saturn emulator; reverted)

`M68K_BULK_PERIOD` is 128; the settle's elapsed time, shift and remainder
were 64-bit. A 32-bit path for spans under 2^31 (64-bit fallback) gave
identical results: `PARITY OK` in exact (`NATIVE PARITY OK`, 36 excused),
bulk and transfer; the whole-route host run's 2,903 work RAM checks
byte-identical, final `96DE5DCE`; pytest 316. On `air` (BIN `81a79bde…`):
mean step 2,460 → 2,463 ticks, hitches 20.6 → 21.2 a minute, every large
area within ±10 ticks. No gain: reverted.

## Translated code in the fight (Confirmed, Saturn emulator)

From `sample_profile.py` on the same run: regions 11.7%, translated-code
helpers 11.1%, interpreter 6.6%, bus and VDP 13.3%, video 12.0%. The top
regions and their 68000 code (image's `aot_gen.c`, `sample_map regions`):

| Share | Region | 68000 | Note |
| ---: | --- | --- | --- |
| 1.83% | `rgn_6` | `$00D6C8–$00D88C` | inside the player native `$00B4CC`'s code |
| 1.27% | `rgn_22` | `$00766A–$00774C` | the per-frame loop (calls `$003162` at `$0076A4`) |
| 0.98% | `rgn_3` | `$010AF6–$010B50` | inside `$010AF0` (group run, `$FFF700`) |
| 0.98% | `rgn_12` | `$0009EC–$000B30` | |
| 0.85% | `rgn_2` | `$00DDA4–$00DDFE` | inside `$00DD8A` (group run) |
| 0.68% | `rgn_5` | `$000670–$0007C2` | interrupt code |
| 0.65% | `rgn_18` | `$00B4F8–$00B51E` | inside `$00B4CC` |
| 0.48% | `rgn_19` | `$00053C–$00065E` | interrupt code |

Next: natives for these, starting with the hand-backs inside existing
natives.

## Reproduction

```sh
e=research/experiments/EXP-0091
S() { ls $1/mcs/*.mca; }
./invenv.sh python $e/scoreboard.py "now=$(S local/exp90/raw/guard64.*)"
$e/sample.sh sway 95000 105000 2600
./invenv.sh python $e/line_profile.py local/exp91/raw/sway.*/mcs/*.mca BUILD/build/saturn-sor2-bench.elf
$e/measure.sh bulk32   # with the reverted 32-bit settle applied
```
