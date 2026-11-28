# EXP-0067 — Whole-game coverage and per-frame timing in Mednafen

2026-11-28, parent revision `a8c4e3d`. Colin will not run hardware again
until the image plays at full speed ("I refuse to test on hardware until
you are convinced the image will play at full speed"), so the speed plan's
gate moves to Mednafen 1.32.1 with full cache emulation. That model is
within about 2% of the console (EXP-0064's route, D-059). This experiment
builds the instruments for that gate and takes the first whole-game
measurement.

## Tools

- **Per-frame records (`BENCH_FRAMES=1`, second game).** Every frame's
  step, conversion and whole-frame FRT/128 ticks and its refreshes go to
  the RAM cartridge's upper 2 MiB, which the 2 MiB game image leaves free
  (262,142 frames). After the route a 16-byte header goes in front: `SFR1`,
  the frame count and the final work RAM digest (`saturn/port/main.c`).
  Mednafen's save state on exit (`-autosave 1`, `mcs/*.mca`, gzip) holds
  both work RAMs and the whole cartridge RAM, so the records come back
  with no size limit.
  `tools/saturn/frame_records.py summary` prints per-window speed (frames ÷
  refreshes), frames over budget, means and maxima, then the slowdown
  episodes: runs of frames that took more than one refresh, joined across
  gaps of under 30 frames, ranked by refreshes lost. `--partial` reads a
  run stopped before the route ended. The state stores the cartridge's
  words little-endian; the reader accepts either order.
- **Ranged sampling.** `BENCH_SAMPLE_FROM=N BENCH_SAMPLE_TO=M` sample frames
  N+1 to M instead of the last window. `tools/saturn/sample_profile.py`
  reads the histogram from the save state's Low WRAM and names it from the
  build's `sampler.nm`. It reports the whole 16,128-bucket histogram;
  the report screen shows only a few lines of it.
- **Whole-game routes.** `sor2_route_prep.py` writes a 32-bit window table,
  streams the host's work RAM trace through a pipe into
  `bench_check.py` (a 170,000-frame trace would be about 11 GB), takes
  `--every` (60 for these routes: 2,766 checks) and saves `host.digest`,
  the image's digest of the host's final work RAM, for comparison with
  the records' header.
- **`run_bench.sh NO_CAPTURE=1`.** The first whole-game runs filled the disk:
  each capture reached 12–13 GB, and the disk got down to 4.9 GB free. The
  captures were deleted, and long runs now record no video.

Unit tests: `tests/unit/test_frame_records.py`,
`tests/unit/test_sample_profile.py`, and a streaming case in
`tests/unit/test_bench_check.py`. pytest: 295 passed.

## The bot plays the whole game (Confirmed, Host)

EXP-0062's bot (`tools/mdrt/sor2_bot.py`, life held, seed 1) with
`--stages 8 --frames 250000` played all eight stages to the ending in
every style, with no fault in any forked try:

| Style | Frames | Stage 2 | 3 | 4 | 5 | 6 | 7 | 8 | End |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `brawl` | 165,960 | 21,180 | 34,920 | 54,840 | 79,860 | 107,520 | 122,640 | 145,140 | 165,960 |
| `air` | 174,180 | 23,820 | 36,360 | 56,820 | 81,060 | 108,960 | 125,040 | 151,440 | 174,180 |
| `grapple` | 171,180 | 18,660 | 31,620 | 63,240 | 86,280 | 112,320 | 127,980 | 147,660 | 171,180 |

(Frame at which the bot's progress log first shows each stage; `$FFFC42`
counts 0, 2, … 14, and 16 after the last boss.) The routes are kept as
`research/experiments/EXP-0068/route-all-{brawl,air,grapple}.txt`.

## Stage 1 in detail (Confirmed, Saturn emulator)

The merged image's `brawl` route (code `1640842` plus the tools above),
in Mednafen with full cache emulation, ended with work RAM `09530CF6`, as
on the console. Its records give the same window refreshes as the report.

| Frames | Refreshes | Speed | Over budget | Mean step + conv | Longest |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1–1,860 (boot) | 2,121 | 87.7% | 397 | 2,263 | 21,442 |
| 1,861–3,300 | 1,485 | 97.0% | 611 | 3,188 | 12,804 |
| 3,301–5,220 | 2,019 | 95.1% | 917 | 3,450 | 10,785 |
| 5,221–6,600 | 1,438 | 96.0% | 614 | 3,384 | 6,434 |
| 6,601–11,940 | 5,405 | 98.8% | 2,134 | 3,208 | 7,267 |
| 11,941–14,160 | 2,325 | 95.5% | 1,013 | 3,398 | 21,958 |
| 14,161–18,540 | 4,517 | 97.0% | 1,818 | 3,210 | 7,245 |
| 18,541–21,180 | 2,930 | 90.1% | 1,393 | 3,332 | 32,478 |

103 episodes lose 2,403 refreshes, 268 of them at boot (one 21,000-tick
frame at the logo). The rest are of three kinds:
- **Heavy game logic:** hundreds of frames at 5,000–6,700 step ticks
  (the boss stretch, frames 18,719–19,821, loses 255; 4,141–5,051 loses 118).
- **Conversion spikes** at section changes: 7,000–7,700 conversion ticks
  in one frame (frames 2,362 and 3,539).
- **Just over budget:** frames at 3,500–3,700 step + conversion that miss
  the VBlank and wait out a whole refresh (total about 7,000).

The boss stretch sampled (`BENCH_SAMPLE_FROM=18718 BENCH_SAMPLE_TO=19821`,
128,244 samples, 0.4% waiting for the display):

| Share | Family |
| ---: | --- |
| 19.7% | runtime glue: `md_run_to` (the inlined dispatch loop) 4.9, `flag_sync` 4.4, `m68k_aot_run` 4.3, `aot_native_call` 2.0, bus request, bulk budget, line catch-up |
| 18.2% | translated regions 10.7, their helpers 7.5 |
| 14.1% | native game logic (`sor2_*`; sprite build 3.0, `move_in_area` 1.1) |
| 11.1% | bus and VDP (`md_vdp_ctrl_write16` 4.6, with the DMA it starts) |
| 8.3% | interpreter |
| 8.2% | video conversion (`saturn_video_present` 7.7) |
| 6.1% | native sound driver and sound |
| 5.5% | `main` (the benchmark loop and what is inlined into it) |

`flag_sync` is EXP-0061's `$1FF6` model. While a voice plays, it walks the
sample one byte at a time with 64-bit time arithmetic, about 270 bytes a
frame. The frame's host counts (`host.stats`) show that heavy frames run
fewer counted 68000 instructions than normal ones (3,615 against 5,128):
they spend the time in natives and in the dispatch around them.

## The whole game (Confirmed, Saturn emulator)

Each whole-game route as a `BENCH_FRAMES=1` image (transfer timing,
natives, B1's 9,000/3,000 split, the default profile), run to the end
in Mednafen with full cache emulation. **Every run ended with the host's
final work RAM** (`brawl` `9D3173AD`, `air` `A26E02BF`, `grapple`
`168EDD63`, from `host.digest`), so the port plays the whole game
correctly in all three styles. The report screens were not captured (the
disk filled), so the 2,766 checks per route were not read. The final
digest is the stronger check.

Speed per stage (frames ÷ refreshes, mean step + conversion ticks):

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 96.2% (3,193) | 96.4% (3,197) | 96.4% (3,167) |
| Stage 2 | 42.9% (8,036) | 86.7% (3,853) | 45.3% (7,578) |
| Stage 3 | 29.8% (11,547) | 37.4% (9,318) | 24.8% (13,992) |
| Stage 4 | 76.2% (4,467) | 58.1% (5,866) | 18.0% (19,410) |
| Stage 5 | 30.4% (11,419) | 54.7% (6,012) | 60.1% (5,718) |
| Stage 6 | 41.8% (8,207) | 43.6% (7,977) | 60.7% (5,735) |
| Stage 7 | 51.0% (6,795) | 17.5% (20,064) | 84.0% (4,102) |
| Stage 8 + ending | 77.8% (4,377) | 38.2% (9,090) | 86.8% (3,928) |

The routes used 351,591, 434,436 and 422,779 refreshes for 165,960,
174,180 and 171,180 frames. The heaviest stretches run thousands of
frames at 20,000–33,000 step ticks (6–9 refreshes a frame).

**The cause is the interpreter (Confirmed, host counts joined by frame).**
In Stage 1 a frame runs about 20–40 interpreted instructions. In the slow
stretches of Stages 2–8 it runs 900–2,000 (`brawl` frame 54,358: 1,991
interpreted, 33,353 step ticks; `air` 159,443: 1,990, 32,289; `grapple`
88,247: 1,993, 32,365). That is about 15 ticks, or 2,000 SH-2 cycles, per
interpreted instruction with its dispatch. The translation profile was
trained on Stage 1 routes only (EXP-0052 to EXP-0060), so most of the
later stages' 68000 code is not translated. The clock is not involved:
the slow stretches start at different times in each route.

## What follows

1. **B2, a whole-game profile (EXP-0068):** the block entries of all three
   whole-game routes, so Stages 2–8 run translated code.
2. **B5, the interpreter's step:** about 2,000 cycles per instruction in
   these frames is far more than decoding and executing one instruction
   costs, so most of it is the step's entry and exit. Whatever the profile
   misses lands there.
3. Then the remaining Stage 1 costs above: the dispatch glue, `flag_sync`
   (cache each sample's duration instead of walking it), conversion spikes.

## Reproduction

```sh
e=local/mdrt/exp67
clang -std=c11 -Wall -Wextra -Werror -O2 -D_POSIX_C_SOURCE=200809L -Isrc/mdrt -DMDRT_NATIVE_SOR2 \
    tools/mdrt/bot_server.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c \
    src/mdrt/md_dac.c src/native/sor2/*.c -o "$e/bot_server"
for s in brawl air grapple; do
    ./invenv.sh python -m tools.mdrt.sor2_bot "$e/bot_server" local/inputs/streets-of-rage-2-usa.md \
        "$e/all-$s" --style "$s" --seed 1 --frames 250000 --stages 8
done
# ENDS: the stage starts above, e.g. brawl 21180,34920,54840,79860,107520,122640,145140,165960
./invenv.sh python -m tools.saturn.sor2_route_prep "$e/all-$s/route.txt" "$e/prep-all-$s" \
    --every 60 --ends "$ENDS"
GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer PORT_SSHOFF=1 \
    NATIVES=1 BENCH_ROUTE_INC="$e/prep-all-$s/route.inc" BENCH_CHECK_INC="$e/prep-all-$s/check.inc" \
    saturn/port/build.sh
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
    tools/saturn/run_bench.sh BUILD "$e/raw" "all-$s" 3600
./invenv.sh python -m tools.saturn.frame_records summary RUN/mcs/*.mca --ends "$ENDS"
```

The Stage 1 runs used EXP-0066's `local/exp66/prep-brawl`. For the sampled
image add `BENCH_SAMPLE=1 BENCH_SAMPLE_FROM=18718 BENCH_SAMPLE_TO=19821` and
read it with `tools/saturn/sample_profile.py RUN/mcs/*.mca BUILD/sampler.nm`.
Three Mednafen instances and the bot shared the 12-core Mac; emulated time
does not depend on that.

## Remaining uncertainty

- The 2,000 cycles per interpreted instruction is a division of whole-frame
  step time by the host's count. The interpreter's own cost was not
  sampled in a Stage 2–8 stretch.
- The report screens' checks were not read for the whole-game runs; the
  final work RAM matched instead.
- Per-frame records add four cartridge writes a frame. The Stage 1 window
  means are 3–13 ticks above the merged image's Mednafen report (EXP-0066),
  and the window refreshes match it to within one.
