# EXP-0065 — The sound register queue stalled when the sound CPU's clock passed 2^31

2026-11-28, parent revision `8091193`, code commit `5018b9b`. Part D of the
[speed and quality plan](../../../docs/superpowers/specs/2026-11-28-sor2-speed-and-quality-plan.md).
On the console, `SOR2-S1-BRAWL` (EXP-0064 milestone 1) nearly froze after
the Stage 1 boss: its last window took 5,341 step ticks a frame against
3,376 in Mednafen, and the report showed `RQ 2C7/2C6` (the sound CPU's
register queue full). Mednafen showed the same once, on the parent `air`
image (`RQ 0E5/0E4`, 24,926 ticks a frame).

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0
  (clang-2100.3.34.2), Python 3.13.13 (`./invenv.sh`)
- **Saturn SDK** Yaul image as pinned in `saturn/port/build.sh` (builds are
  reproducible: `8091193`'s `brawl` image rebuilt here has BIN SHA-256
  `db446cd5…`, the console image's)
- **Emulator** Mednafen 1.32.1, quiet profile, NA NTSC, `-ss.cart extram4
  -ss.dbg_cem full`, master only (`PORT_SSHOFF=1`), `FAST=1 FAST_DIV=2`
  (no audio captured)
- **Input** `streets-of-rage-2-usa.md`, SHA-256 `4a314edb…b1369b1`; routes
  [`route-brawl.txt`](../EXP-0062/route-brawl.txt),
  [`route-air.txt`](../EXP-0062/route-air.txt),
  [`route-grapple.txt`](../EXP-0062/route-grapple.txt) and the default
  9,000-frame route; host work RAM traces as in EXP-0064 (`451830f0…`,
  `84e497bc…`, `32843080…`)

## The mechanism (Confirmed, code reading)

The sound CPU's sequencer (`tools/audio/scsp_seq68k.py`) keeps time in
`d5`, in wave samples of its clock slot: 128 per SCSP sample, 32 bits. An
entry's time (SCSP samples, 32 bits) is shifted left by 7 and compared:

```
move.l (a3),d3 ; lsl.l #7,d3 ; sub.l d5,d3 ; bgt.s dac   ; not due yet
```

`bgt` after `sub` is a **signed comparison of the two values**, not the sign
of their difference. It agrees with the difference everywhere except where
the clock passes 2^31 wave samples: 16,777,216 SCSP samples, **380.4 s after
the sound CPU starts**. `d5` moves in steps of 4,096 (one monitored clock
step, 32 samples), so the last value before the crossing is at most
`0x7FFFF000`. An entry timed in the last 32 samples before the crossing is
still queued then; at the next poll `d5` is negative as a signed number, the
entry (positive) compares greater, and it is never due again until `d5`
comes round to it, another 2^32 wave samples later (761 s). The queue is
FIFO, so every later entry waits behind it. The SH-2 then found the queue
full and waited up to 4,096 samples (93 ms, about 19,500 ticks) per frame
before dropping the frame's writes (`seq_room` in `src/audio/ym_scsp.c`):
the near-freeze. The DAC player (a separate queue, modular comparisons)
kept running.

Whether a run stalls depends on timing: the route must run past 380 s of
sound CPU time (wall time, slowdown included), and a frame's register
writes (all timed at one point per frame) must fall in the 32-sample step
that crosses (more if the sound CPU is busy between polls). That explains
why most images did not stall: `brawl` ends just before 380 s in Mednafen
(`CLK 00FFDEE0`), 1–2% slower frames carried the console past it; `air`
runs to 400+ s and stalled in the parent image but not in EXP-0064's.

## Hypothesis and tests

**Hypothesis:** the queue stalls at the clock's 2^31 crossing because of
the signed comparison. **Prediction:** a host run of the real sequencer
with an entry timed just before the crossing stalls; one just after does
not; the comparison taken as the sign of the difference never stalls; the
parent `air` image stalls in Mednafen at the crossing and the same image
with only the sequencer changed does not.

### Host (Confirmed)

`tests/c/test_ym_scsp.c` `test_queue_drains_across_clock_sign_change` runs
the generated 68000 program on the mdrt 68000 core with `ym_scsp.c` as the
producer. The clock and the producer's timeline are moved on together by
255 turns of 65,536 samples (so the published time, DAC times and ring
positions are unchanged); 120 frames each write a pitch change, and the
frame whose writes can be placed in the last 8 samples before 2^24 SCSP
samples is timed there (frame 87).

| Program | Entry timed | Result |
| --- | --- | --- |
| `8091193` (`bgt.s`) | 8 samples before the crossing | **stall**: queue `178/200` at the end, clock `0x80322000` |
| `8091193` (`bgt.s`) | 40–48 samples after (control) | drains, `200/200` |
| EXP-0065 (`neg.l` + `bmi.s`) | 8 samples before | drains, `200/200`, registers equal the SH-2's copies |

### Saturn emulator (Confirmed)

The parent `air` image (`bc4771a`, route and checks from the current
`sor2_route_prep`, the same guest code) rebuilt and run as in EXP-0064,
then the same tree with only `tools/audio/scsp_seq68k.py` and its
include changed:

| Window frames | `bc4771a` | `bc4771a` + sequencer fix |
| ---: | ---: | ---: |
| 1,860 (boot) | 2,198 | 2,198 |
| 3,540 | 3,623 | 3,623 |
| 1,800 | 3,441 | 3,441 |
| 6,780 | 3,163 | 3,163 |
| 3,060 | 3,506 | 3,506 |
| 3,240 | 3,698 | 3,698 |
| 3,480 | **24,926** (24,932 refreshes) | 3,327 (3,748) |
| 60 | **32,004** | 1,494 |
| end | `RQ 0E5/0E4` | `RQ 156/156` |

The unchanged image reproduces EXP-0064's figures exactly (it is
deterministic); the fix removes the stall and changes nothing before it.
**Timing (Supported):** EXP-0065's `air` image ends with `CLK 0121E7E0`
(18,999,264 samples) after 25,773 refreshes: 737.2 samples a refresh from
an origin near zero. The parent reached window 7 after 21,841 refreshes;
the crossing (2^24 samples) falls at refresh 22,758, about 845 frames into
the window. With the remaining 2,635 frames stalled, the window's mean
gives 31,850 ticks a stalled frame, the same as window 8's 32,004 (stalled
throughout). So the stall began at the crossing.

### Console (Supported)

`SOR2-S1-BRAWL` showed `NOW E920` (low 16 bits only) and no 32-bit clock.
In Mednafen that route ends 8,480 samples (11 refreshes) short of the
crossing; the console's frames were 1.7–2.0% slower in every window, which
puts the crossing inside the last window. From the last window's mean
(5,568 ticks with conversion against 3,443 expected) about 200 frames
stalled at about 32,000 ticks, starting near frame 20,980: the boss's
defeat and the stage end, as seen. The new report shows the 32-bit clock
(`CLK`), so the next console run shows whether it passed the crossing.

That run (`SOR2-S1-BRAWL2`, the merged image with EXP-0066, `1640842`,
2026-11-28) did not reach the crossing. It ended with `CLK 00FC32A0`
(Mednafen `00F9DEC0`), 250,208 samples (5.7 s) short, because
EXP-0066 made the route faster. It still shows `QUEUE WAIT 0 DROP 0`,
`RQ 321/321`, and a last window of 3,389 ticks (milestone 1: 5,568).
The fix is therefore not yet tested on the console. The `air` route
crosses the clock's 2^31 point in Mednafen (`CLK 0121E7E0`, about 50 s
past it) and is the next console check. Its image from the same revision
is `build/hardware-sor2-1640842/SOR2-AIR` (route and checks from
`local/exp66/prep-air`, otherwise built like `brawl`), BIN SHA-256
`75d7837da84468688ab89f2b5cf3b3ae894d57ed1cd85b0347d79d7bcdebf535`. In
Mednafen it reads `23820 FRAMES`, `INSNS 132132264 CYC 3048997352`,
`WRAM 555C0CCF DONE`, `VDP2 MAPS 3BA211DE`, `TILES BAD 0  VFIN F9568030`,
`QUEUE WAIT 0 DROP 0`, `RQ 156/156`, `CLK 01185CC0` (36 s past the
crossing) and `REGION A0 CHECKS 2382 ALL OK`. Step + conversion after
boot: 3,360/3,285/3,133/3,312/3,346/3,318. The DAC counts on the console
were `+1433 -93 UNDER 211` (Mednafen, same BIN: `+1202 -91 UNDER 203`).

## Change

1. **Sequencer** (`tools/audio/scsp_seq68k.py`, regenerated
   `src/audio/scsp_seq68k.inc`): `sub.l d5,d3; neg.l d3; bmi.s dac`, the
   sign of the difference modulo 2^32 (one word longer). The other time
   tests already used the difference's sign (`bmi`/`bpl`).
2. **Bounded wait** (`src/audio/ym_scsp.c`): a frame waits at most
   `SEQ_WAIT_SAMPLES` = 64 samples (1.45 ms, about 450 ticks) in all for
   room in either queue (was 4,096 once per frame), then drops what does
   not fit. After a drop, once the register queue has room for them all,
   every slot's registers (slots 0–28, then a key execute) are queued again
   from the SH-2's copies (`seq_resend`, cold path), so the SCSP catches up
   with what was dropped. Host test `test_full_queue_wait_is_bounded`: with
   a sound CPU that never drains, 80 busy frames wait at most 64 samples
   each (50 waits, 1,473 entries dropped), and after the queue drains the
   registers equal those of a run that never dropped (fails without the
   resend).
3. **Report** (`saturn/port/main.c`, `saturn_sound.c`): the SoR2 benchmark
   report's sound rows are now

   ```
   SOUND 5351/1 NOW 0500 CLK 00FFDEE0      running word/tries, published time, SH-2's 32-bit count
   RQ 321/321 DQ F2/F2 CACHE 0             queues; banked sample cache (AT shown when bad)
   QUEUE WAIT 0 DROP 0                     full queues waited for, entries dropped
   DAC JUMP +1841 -101 UNDER 230           DAC timeline jumps forward/back, underruns
   REGION A0 CHECKS 2118 ALL OK            one row when all pass
   ```

   Still 27 rows.

### Tried first and rejected

On a drop, `reg_write` restored the slot copy's previous value (so the
setting would be sent again when next due) and the next frame converted
every channel again. It needed `seq_push`/`reg_out` to return whether the
entry was queued, on the path every register write takes: in Mednafen it
cost 4–18 ticks a frame on `brawl` (3,262/3,724/3,491/3,327/3,558/3,473/
3,394), 8–23 on `air`, 9–20 on `grapple`. **Confirmed, Saturn emulator:**
`8091193` with only the sequencer change gives exactly `8091193`'s figures
on `brawl`, so that cost was the SH-2 side; the resend design (no change
to the write path) is what was kept. Moving `seq_resend` next to
`ym_scsp_flush` changed nothing (identical reports).

## Results (Confirmed, Saturn emulator)

All four images (`5018b9b`): every work RAM check passed with EXP-0064's
final work RAM (`09530CF6`, `555C0CCF`, `DDD6DE92`, `E464F3F1`) and `VDP2
MAPS` (`71299693`, `3BA211DE`, `FE533B8D`, `9C7EB20B`), `VFIN 0FE16BAD` on
`brawl` as in EXP-0064 (`air` `F9568030`, `grapple` `93D49113`, default
`7B6CAB4D`; EXP-0064 listed only `brawl`'s), `TILES BAD 0`, `CACHE 0`, `WAIT 0`,
`LATE 0`, `SPILL 0`, register and DAC queues empty at the end, `QUEUE WAIT 0
DROP 0`. High WRAM end unchanged (`0x060F6A70` brawl and air, `0x060F6270`
grapple, `0x060F4270` default). `air` passed the crossing (`CLK 0121E7E0`)
without stalling.

Step + conversion ticks a frame, EXP-0064 → EXP-0065 (refreshes):

| `brawl` frames | EXP-0064 | EXP-0065 | refreshes |
| ---: | ---: | ---: | ---: |
| 1,440 | 3,257 | 3,245 | 1,484 |
| 1,920 | 3,717 | 3,700 | 2,155 |
| 1,380 | 3,487 | 3,473 | 1,459 |
| 5,340 | 3,317 | 3,312 | 5,455 |
| 2,220 | 3,545 | 3,539 | 2,401 |
| 4,380 | 3,456 | 3,454 | 4,717 |
| 2,640 | 3,376 | 3,375 | 2,968 |

| `air` frames | EXP-0064 | EXP-0065 | refreshes |
| ---: | ---: | ---: | ---: |
| 3,540 | 3,657 | 3,647 | 3,929 |
| 1,800 | 3,473 | 3,463 | 1,911 |
| 6,780 | 3,202 | 3,200 | 6,911 |
| 3,060 | 3,553 | 3,554 | 3,425 |
| 3,240 | 3,724 | 3,725 | 3,646 |
| 3,480 | 3,362 | 3,365 | 3,782 |
| 60 | 1,498 | 1,497 | 60 |

| `grapple` frames | EXP-0064 | EXP-0065 | refreshes |
| ---: | ---: | ---: | ---: |
| 1,260 | 3,216 | 3,213 | 1,276 |
| 1,740 | 3,717 | 3,712 | 1,930 |
| 1,560 | 3,563 | 3,555 | 1,655 |
| 3,600 | 3,360 | 3,355 | 3,722 |
| 2,880 | 3,366 | 3,358 | 3,069 |
| 2,880 | 3,550 | 3,547 | 3,181 |
| 2,880 | 3,225 | 3,228 | 3,119 |

Default route (windows 2,400/600/3,000/600/1,800/600): 2,338/3,211/2,666/
2,271/2,764/2,988 → 2,335/3,202/2,653/2,261/2,756/2,979 ticks; refreshes
2,649/609/2,994/600/1,800/600.

So 17 of the 21 bot-route windows are 1–17 ticks faster and four are 1–3
ticks slower (`air` windows 4, 5, 6 and `grapple` window 7; at most 0.09%). The
sequencer change alone costs nothing (above); what the remaining ±3 ticks
come from (code placement under full cache emulation is the likely
candidate) was not isolated.

Pacing counts:

| Image | `CLK` | QUEUE WAIT/DROP | DAC JUMP + / − | UNDER |
| --- | --- | --- | --- | ---: |
| `brawl` | `00FFDEE0` | 0/0 | 1,841 / 101 | 230 |
| `air` | `0121E7E0` | 0/0 | 2,260 / 95 | 240 |
| `grapple` | `00E1A860` | 0/0 | 1,585 / 83 | 253 |
| default | `006815C0` | 0/0 | 199 / 19 | 159 |

## Tearing during slowdown: a different cause (Observed)

The counts show the audio timeline jumping forward about once every 10
frames on the bot routes (and 230–253 times from an underrun, the ring
having played what was not yet filled), and back about 100 times; even
the default route, mostly at full speed, has 199 forward jumps and 159
underruns. These are the lead steering's jumps (`dac_pace`: below 400
samples it jumps to 900, above 3,300 back to 1,800), not the queue: the
queue never waited. So the tearing has its own cause (plan D3: resume
targets sized to the catch-up debt, the drain loop watching the clock, the
fill position read back), and this experiment leaves it. Where in the
routes the jumps fall is not recorded yet (the counts are totals).

## Console image

`build/hardware-sor2-5018b9b/SOR2-S1-BRAWL` (in the main checkout's
`build/`): the same route and build as milestone 1 (`GAME=sor2 PORT_BENCH=1
BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer PORT_SSHOFF=1 NATIVES=1`, route
and checks from `sor2_route_prep … --ends 1860,3300,5220,6600,11940,14160,
18540,21180`). MODE1/2352 BIN SHA-256
`a7486451158dafaa775e29af11af20468c319a1b96660b1c6e2f46123021c4d3`, CUE
`f41d5b86…`, High WRAM end `0x060F6A70`. Needs the 4 MiB RAM cartridge.

Expected: `21180 FRAMES`, `INSNS 118256233 CYC 2711060901`, `WRAM 09530CF6
DONE`, `VDP2 MAPS 71299693`, `TILES BAD 0  VFIN 0FE16BAD`, `WAIT 0 LATE 0`,
`SPILL 0`, `SOUND 5351/n` (tries), `RQ` and `DQ` each equal, `CACHE 0`,
`QUEUE WAIT 0 DROP 0`, `REGION A0 CHECKS 2118 ALL OK`, and no near-freeze
after the boss. `CLK` should read above `01000000` (about `0102xxxx`: the
console runs the route 1–2% slower than Mednafen's `00FFDEE0`), which
shows the run passed the old stall point. The last window should be near
3,375 × 1.02 ≈ 3,440 ticks with conversion, like the others. The DAC jump
counts are what the console measures (Mednafen: +1,841 −101, 230 under).

## Reproduction

```sh
e=local/exp65
S=$(mktemp -d)
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -Isrc/audio tests/c/test_ym_scsp.c \
    src/audio/ym_scsp.c src/mdrt/m68k.c src/mdrt/md_dac.c -o $S/t && $S/t
# route preparation and images exactly as EXP-0064's Reproduction, into $e
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full' \
    tools/saturn/run_bench.sh BUILD $e/raw LABEL 460   # 520 air, 260 default
# parent A/B: git archive bc4771a into a folder with local/ links, build the
# air image there with $e/prep-air's route.inc/check.inc; copy this
# revision's tools/audio/scsp_seq68k.py and src/audio/scsp_seq68k.inc into a
# second copy and build again. The stalled parent needs 1,300 emulated s.
```

Report images are in `raw/` (ignored). Gates: `./invenv.sh python -m pytest
-q` 278 passed (the new host tests are inside `test_ym_scsp.c`). The guest
sees no change (sound CPU and SH-2 sound code only; every check table and
final work RAM unchanged), so the parity scripts were not rerun.

## Remaining uncertainty

- The console stall is attributed to the crossing based on the Mednafen
  reproduction, the matching timing and the code. The console's
  `SOR2-S1-BRAWL2` run ended 5.7 s before the crossing (`CLK 00FC32A0`),
  so a console run past `01000000` with `QUEUE WAIT 0` (the `air` route)
  is still needed to confirm it.
- A dropped key-on (only after a drop, which should not happen now) is
  resent with the key execute; the SCSP keys on only slots whose key bit
  changed, as MAME's model has it, not checked on the console.
- The old code would have recovered only after another 761 s; free play
  longer than about 6 minutes could hit the stall too (Hypothesis: part of
  EXP-0058's lounge "torn audio and a hang" may be this).
- Audio was not recorded; the sequencer change moves the applying of
  register writes by at most 4 cycles per entry (under a sample).
