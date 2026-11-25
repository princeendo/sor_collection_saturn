# EXP-0021 — Runtime model of the Z80 DAC driver

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 13
- **Evidence** Confirmed, Host and Source emulator; Saturn emulator (build and boot only)
- **Host** Apple M4 Pro, macOS 26.7.3 (25G342), Apple clang 21.0.0, Python 3.13.13
- **Inputs** World cartridge (SHA-256 `dd44f120…a95c0`); the
  [EXP-0020](../EXP-0020/README.md) reference DAC log, mailbox log and Z80
  RAM image

## Question and prediction

Can the runtime produce the Z80 driver's DAC output without a Z80, using the
model verified in EXP-0020? Predict identical DAC values per play and start
times within a few T-states of the reference, with play lengths differing
only where a new request cuts a sample short at a slightly different time.

## Implementation

[`src/mdrt/md_dac.c`](../../../src/mdrt/md_dac.c) is a portable C11 version
of the EXP-0020 model with no heap or stdio. A 68000 write with bit 7 set to
Z80 RAM `$1FFF`, while the Z80 is out of reset, starts a request. Playback
begins 1,060 Z80 T-states after the request, or after the write in
progress if a sample is playing; this matches the idle start latency
measured in the reference (1,048–1,075 T-states, varying with the driver's
24-T-state poll loop). `md_dac_run` then emits each write's value and
master-clock time using the EXP-0020 period table. Zero-length entries
stop playback. Requests `$8A`+ (banked ROM table) are counted as
unsupported and stop playback. The model does not change Z80 RAM, so the
68000 still reads back its own request at `$1FFF` and never sees the busy
flag at `$1FFD`.

`run_mdrt --dac-log FILE` writes the modelled writes as `FRAME MCLK VALUE`,
adding the request byte on each play's first write.

## Method

```sh
rom="$PWD/local/inputs/streets-of-rage-world.gen"
ev=research/experiments/EXP-0020/raw
route=(360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- \
       12:S 420:- 60:R 60:- 90:R 60:-)
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt tools/mdrt/run_mdrt.c \
  src/mdrt/m68k.c src/mdrt/md_vdp.c src/mdrt/md_bus.c src/mdrt/md_render.c \
  src/mdrt/md_dac.c -o local/mdrt/run_mdrt
./local/mdrt/run_mdrt --dac-log research/experiments/EXP-0021/raw/dac.log \
  ntsc-u "$rom" research/experiments/EXP-0021/raw/run "${route[@]}"
./invenv.sh python research/experiments/EXP-0021/compare_dac_logs.py \
  "$ev/zram-665.bin" "$ev/dac.log" research/experiments/EXP-0021/raw/dac.log \
  "$ev/mailbox.log"
```

## Results

| Measure | Reference | mdrt model |
| --- | ---: | ---: |
| Plays | 71 | 71 |
| DAC writes | 118,519 | 119,547 |
| Plays with a value error | | 0 |
| Start offset, median | | −56 master clocks (≈ −4 T-states) |
| Start offset, range | | −55,961 to +181 master clocks |
| Plays with the same length | | 31 |
| Length difference, range | | −74 to +106 writes |

Every modelled play reproduced the reference's values. The one large start
offset is a play the reference delayed while the 68000 held the Z80 bus.
The model writes 1,028 more values in total because, without bus stalls,
its plays run slightly ahead and new requests cut them later.

The model did not change 68000 behavior: the work RAM trace was identical
to EXP-0019 with and without it, and all 83 host tests passed (including a
new C test of the model and AOT parity). The Saturn image built with the
model linked (High WRAM end `0x060F6060`, ISO SHA-256
`d0b54fbbce75efb85a7ac7a5ad0292d13dd743d282d90e95da0989e4056e65a7`) and
booted through the Opening in muted Mednafen 1.32.1. It does not yet play
the DAC output.

## Remaining uncertainty

- The runtime does not answer the 68000's reads of `$1FFD`/`$1FF6`/`$1FFF`
  as the Z80 would.
- Bus-request pauses are not modelled, so plays end at slightly different
  points than in the reference.
- The Saturn port renders no audio yet; real-time playback also needs the
  port to run at full speed (EXP-0014 measured 3–4 Saturn refreshes per
  guest frame on a synthetic workload).
