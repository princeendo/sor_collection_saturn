# EXP-0061 — Voices cut short: the Z80 driver's `$1FF6` flag

2026-11-28, parent revision `1f1037a`. Console play of `SOR2-PLAY`
([EXP-0058](../EXP-0058/README.md)) had voices and death cries cut short,
at random. **Confirmed, Source emulator and Host** for the cause and the
fix on the route below; **Unknown** on the Saturn (no image was run).

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0
  (clang-2100.3.34.2), Python 3.13.13 (`./invenv.sh`)
- **Reference** Genesis Plus GX v1.7.4 `2499cd3` (the pinned core in
  `local/retroarch/genesis/core-src`), a scratch copy patched with
  [`instrument.py`](instrument.py) and driven by `local/genesis/step_core`
- **Input** `streets-of-rage-2-usa.md`, SHA-256 `4a314edb…b1369b1`; the
  first game's World cartridge `dd44f120…a95c0` for the regression checks
- **Route** EXP-0057's [`route.txt`](../EXP-0057/route.txt), 14,160 frames
  of Stage 1 (SHA-256 `6aac3622…945abf`), USA, cold start, frames 1-based

## Hypothesis and prediction

From code reading: the Z80 driver keeps `$A01FF6` nonzero while a sample of
index 5 or more plays (all voices and cries are `$8A`+). The 68000 voice
request routine (`$0409AC`) sets `$FFA52D` (`$FFA514 + $19`) to `$80`; the
music's sample channel skips its drum request while that byte is set
(`sor2_snd_dac.c`); the driver's Z80 part clears it each VBlank when
`$A01FF6` reads zero (`sor2_snd.c`). mdrt never set `$A01FF6`, so the next
drum note cut the voice. Prediction: in the reference no drum (`$81`–`$85`)
is requested while `$1FF6` is set and `$FFA52D` stays `$80` for a voice's
length; in mdrt `$FFA52D` is cleared at the next VBlank and drums follow.

## The driver (Confirmed, Host: disassembly)

Z80 RAM from a frame-1200 reference state, `tools/z80/disasm.py`:

- `$0044`: on picking up a request (`$1FFF` ≥ `$81`) it writes 0 to
  `$1FF6`, then (`$005B`) the index (request − `$81`) when that is 5 or more.
- `$018B`–`$018F`: at the end of a sample it writes 0.
- A new request with bit 7 set is seen after each byte (`$017C`); `$80`
  stops the sample without touching `$1FF6`; a zero-length entry returns to
  the wait loop with `$1FF6` as set (index 4, `$85`, leaves it 0).

## Method

```sh
S=<scratch>                    # with a copy of the core in $S/gpgx
cp -R local/retroarch/genesis/core-src/{core,libretro,Makefile.libretro} $S/gpgx/
./invenv.sh python research/experiments/EXP-0061/instrument.py $S/gpgx
(cd $S/gpgx && make -f Makefile.libretro -j8)
research/experiments/EXP-0061/run.sh $S ref   # reference once, then mdrt and compare.py
research/experiments/EXP-0061/run.sh $S       # mdrt again after a change
./invenv.sh python research/experiments/EXP-0061/intervals.py $S/ref_snd.log $S/m_dac.log
```

`run.sh` plays the route in the instrumented reference (68000 writes to
`$1FF6`–`$1FFF`, 68000 reads of `$1FF6`, the Z80's writes to `$1FF6`,
`$1FF7`, `$1FFF` and every DAC write, with times) and in a plain mdrt
interpreter built from the working tree (`--bus-log`, `--dac-log`, and the
DAC model's `$1FF6` changes from a scratch copy of `src/mdrt` patched by
`instrument.py mdrt`). Both write per-frame work RAM through a FIFO to
[`wram_pick.py`](wram_pick.py) (`$FFA514`–`$FFA533` and a CRC of the rest
outside the sound driver). [`compare.py`](compare.py) aligns them. Two
reference runs gave the same log (SHA-256 `5b0096b0…f33a6d`, 1,738,794
lines). The logs are derived from the cartridge and were deleted.

The game's work RAM outside the sound driver is equal in both runs until
frame 5,238 (apart from frames 1,626–1,649, a scratch buffer at `$FFB379`),
then stays different. That happens at the same frame before this change
(the parent revision's runner) and is not about sound (**Observed**; cause
unknown); comparisons below stop there.

## Results before the change (Confirmed, Source emulator and Host)

| Frames 1–5,237 | Reference | mdrt `1f1037a` |
| --- | ---: | ---: |
| Drum requests | 114 | 144 |
| Voice requests | 45 | 45 |
| Drum requests while `$1FF6` ≠ 0 | 0 | — |
| Frames whose `$FFA52D` differs | — | first at 2,107 |

At frame 2,106 the reference picks up `$8A`, writes `$09` to `$1FF6` and
clears it at frame 2,126 (20.64 frames); every VBlank read in between
returns `$09` and `$FFA52D` stays `$80`. mdrt cleared `$FFA52D` at frame
2,107 and requested a drum at 2,690 where the reference held it back, the
first of 30 drum requests the reference does not make; over the whole route 115 of 147
voice plays were followed directly by a drum play (45 of 91 in the
reference, where those drums come after the voice ends).

Two timing effects the DAC model left out (**Observed**, interval counts):

- Samples read from the ROM window (`$8A`+) take 6 T-states more per write
  that reads a nibble and 3 more per zero-nibble repeat in the reference
  (`$8A`: 213/257 against the model's 207/251; repeats 235 against 232).
  Samples in Z80 RAM match exactly (`$81`: 246/290 both).
- Whole plays last 3.3–8.0% longer (median 4.5%) in the reference than the
  model's nominal time, local or banked, from the Z80 stopping while the
  68000 holds its bus (about ten holds a frame for the music driver).

A first fix without these two ended `$8A` 0.72 frame early, so `$FFA52D`
first differed at frame 2,126 instead.

## Change

- `src/mdrt/md_dac.[ch]`: the DAC model keeps the driver's `$1FF6` on a
  timeline of its own (`md_dac_flag`), set at a request's pick-up to the
  index when it is 5 or more and cleared 101 + 13 × delay T-states after the
  last write of such a sample (`$0174`–`$018F`); a zero-length entry keeps
  it, `$80` keeps it, a Z80 reset hands the byte back to Z80 RAM
  (`md_dac_flag_reset`). The timeline follows only the plays that set the
  byte, counts the ROM window's waits (`window_waits`) and stops while the
  68000 holds the Z80 bus (`md_dac_bus`: reads and requests then happen at
  the time the bus was taken; later events move on by the hold). It does not
  depend on whether `md_dac_run` is called, so `--dac-log` runs and the
  Saturn (which never runs it) see the same flag.
- `src/mdrt/md_bus.[ch]`: 68000 reads of Z80 RAM `$1FF6` take the model's
  byte once a request has reached the driver (`md_system_zram_read`); bus
  request writes go through `md_system_set_busreq[_at]`; Z80 reset calls
  `md_dac_flag_reset`.
- `src/native/sor2/sor2_snd.h`: the native driver's bus hold and release
  write `$A11100` through the bus (no poll; the same 48 and 20 cycles), and
  its `$1FF6` read goes through the bus.
- `tools/m68k/kernels/ym_driver.h.inc`, `tools/m68k/aot_kernels.py`: the
  first game's translated YM2612 kernel passes its bus request writes to the
  model with their time (settled time in the relaxed timings).
- Tail of a cut sample (step 4): `md_dac_run` queues requests
  (`MD_DAC_QUEUE`) and emits the writes due before a request before it
  switches, so a cut sample keeps its last frame (before, writes from the
  frame's start to the request were lost, up to a frame); the next play
  still starts after the write in progress. On the Saturn,
  `ym_scsp_dac_play` first releases the ring up to the request (16.16 time),
  so the sound CPU's player plays the old sample up to it.
- `tools/mdrt/native_parity.sh`: new pre-hook totals (below).
- Tests: `test_md_dac.c` (the flag at pick-up, end, bus hold, drum, stop,
  zero length, reset, ROM window waits), `test_md_bus.c` (the read through
  the bus, the hold, the reset), `test_ym_scsp.c` (plays now compared with
  their tails: a write within the two clocks' rounding of a request may be in
  one and not the other, so the next play may start one write period later).

## Results after the change (Confirmed, Source emulator and Host)

| Frames 1–5,237 | Reference | mdrt |
| --- | ---: | ---: |
| Drum requests | 114 | 114 |
| Voice requests | 45 | 45 |
| Frames whose requests differ | — | 0 |
| Frames whose `$FFA52D` differs | — | 0 |
| `$1FF6` spans (voices) matched | 45 | 45 |
| Span length, worst difference | — | 0.130 frame |
| Span end, worst difference | — | 0.147 frame |

`$FFA52D` and the requests now first differ at frame 5,781, after the game
itself has diverged. `$FFA514`–`$FFA533` are equal on every frame before
5,238.

Host gates (all **Confirmed, Host**):

- `./invenv.sh python -m pytest -q`: 278 passed.
- `NATIVES=1 tools/mdrt/sor2_parity.sh` exact: `PARITY OK`, `NATIVE PARITY
  OK` (35 excused frames, 5 settling, the same frames as the parent, run
  from an export of `1f1037a`);
  transfer and bulk: `PARITY OK`. The plain run's totals change from
  102,791,254 instructions, 1,190,347,262 cycles, `zram_w=8636` to
  102,791,946, 1,190,347,266, `zram_w=8581` (55 fewer drum requests on the
  9,300-frame route), `vdp=F52AC1BE` unchanged; `native_parity.sh`'s
  `EXPECT_PLAIN` is updated.
- `NATIVES=1 tools/saturn/sor2_bench_check.sh`: the table changes in 137 of
  900 checks (from frame 2,110 to 8,500: `$FFA52D` and the music's sample
  channel during voices); the final work RAM at frame 9,000 is `E464F3F1`
  before and after. **Saturn benchmark images built with this change need
  the new `bench_check_sor2_transfer_natives.inc`**; the old one would fail
  at check 211. The plain table (`tools/saturn/sor2_bench_check.sh`,
  `bench_check_sor2_transfer.inc`) changes in 50 of its lines of six checks and was
  regenerated (final work RAM `936015E5`); plain `TIMING=transfer
  sor2_parity.sh`: `PARITY OK`.
- First game: `$1FF6` matters there too (`$8F`, index 14, sets it). The
  1,920-frame route is unchanged; the combat route (2,580 frames) has two
  Z80 RAM writes fewer and +2 instructions, the heavy route (5,400) four
  fewer and +6, cycles and pictures unchanged. `tools/mdrt/route_parity.sh`
  `--combat` exact, transfer, bulk and `--heavy` exact, transfer: all
  `PARITY OK` (the heavy route first showed `MISMATCH` until the translated
  YM2612 kernel passed its bus requests to the model). The five check
  tables made from these routes (`bench_check.inc`, `_transfer`, `_bulk`,
  `_heavy`, `_heavy_transfer`) were regenerated from the translated runners'
  traces: two to four lines of six checks change in each, from about frame
  2,350. **First-game benchmark images also need the new tables.**

## Remaining uncertainty

- **Audio timeline.** `md_dac_run`'s writes (host `--dac-log`, `--sound-log`)
  and the Saturn's sound-CPU player keep the nominal rate: banked samples
  play about 2.6% fast and no sample pauses for the 68000's bus holds (about
  4.5% of the time), so plays are 3–9% shorter than the reference's. The
  game no longer depends on this; whether it is audible is not checked.
- The pick-up of a request during a drum counts as immediate on the `$1FF6`
  timeline (at most one write period early); the driver checks for a new
  request only after each byte, which the model approximates with the next
  write.
- An entry the model cannot read is treated as not setting `$1FF6`; on this
  route there are none.
- The game's divergence from the reference at frame 5,238 is unexplained.
- Cost on the Saturn is not measured: the master SH-2 now decodes the voice
  being played (about 250 writes a frame, only while a voice plays) and the
  native driver's ten bus holds a frame go through the bus dispatch; the
  sound CPU gets one more release entry per request.
