# EXP-0081 — The VDP1 sprite list on the slave SH-2 (A/B/C)

2026-11-29, parent revision `a4e070c` (the [investigation plan](../../slave-sh2-investigation.md)
on EXP-0080's tree). Worktree `local/worktrees/slave-sh2`, branch
`exp-0081-slave-sprites`.

**Result: the split works and loses. In Mednafen (full cache) an idle
slave costs the master 11.7% of its 68000 step time on the air route, the
sprite list could hide at most 43 ticks a frame, and the slave builds it
1.83 times slower: C − A is +1.45% refreshes on the air route. Emir, which
charges nothing for a running slave, saves 16 conversion ticks a frame and
2 refreshes. Picture and gameplay are identical in every mode. Closed for
the sprite list; no larger offload can pay under the Mednafen gate, and the
console's cost for a running slave decides whether to try pipelining the
whole conversion.** Evidence tier: Saturn emulator (Mednafen 1.32.1, Emir
0.4.0).

## Design (`saturn/port/saturn_video.c`, `main.c`)

`SLAVE_SPRITES=1` builds one executable that runs in three modes. The mode
is read at boot from `MODE.BIN` on the disc (one sector, `SLVMODE=` and a
mode byte; grey screen if missing). `build.sh` writes mode A;
`tools/saturn/slave_mode.py BUILD MODE OUT` copies the ISO with the byte
changed and makes its BIN/CUE. The three discs differ in that byte only,
so the code and its link map are identical.

| Mode | Master | Slave |
| --- | --- | --- |
| A | builds the list (`build_vdp1_sprites`) as before | stopped by `SSHOFF` at the point `PORT_SSHOFF` used |
| B | as A | started: `cpu_dual_slave_set(saturn_video_slave_entry)` and one notify; the entry turns its cache on, sets its FRT to /128 and signs `0x51A7E001`, then returns to Yaul's polling loop |
| C | after `upload_tiles` and the stale decision, publishes the job, converts planes and scroll, then waits for the result before the VDP1 hand-over | runs the job from the same entry on each notify, then returns to the loop |

- **Mode E** (diagnostic, Stage 1 image only): as B, but each rebuild
  first publishes an empty job and waits for it at once; every other job
  spins 256 slave FRT ticks, which calibrates the slave's timer against
  the master's.
- **Default builds unchanged.** Without `SLAVE_SPRITES` the image is byte
  for byte the EXP-0080 one (`PORT_SSHOFF=1` air BIN `2c4b6b5a…`, rebuilt
  and compared; builds are deterministic). The committed source rebuilds
  the Stage 1 A/B/C/E image exactly (`fd879b24…`). The air image was built
  before mode E was added.
- **Report.** The added rows push the report's last rows (`JOIN`,
  `REGION … CHECKS`) below the screen; Mednafen's results are read from
  the save state. Fold them into one row before the next on-screen use.
- **Idle slave.** B and C idle in Yaul's polling loop (an on-chip FRT
  register, code in the slave's cache), not in `SLEEP` as the plan
  proposed. Waking a sleeping SH-2 needs an accepted interrupt, so a
  `SLEEP` worker would need its own slave vector and interrupt priority
  and a lost-wakeup-safe `LDC`/`SLEEP` pair; the polling loop takes the
  master's `MINIT` write as a latched flag with no interrupt. EXP-0055
  measured both idles at the same cost in Mednafen (street 2,906 cache-on
  polling vs 2,914 `SLEEP` ticks).
- **Mailbox.** One 32-byte line (`sv_job_t`), read and written by both
  CPUs only through the cache-through alias. The master writes the
  descriptor (guest VDP pointer, VDP1 character base of the chosen tile
  store, verification delay) then `req_gen`, then `MINIT`. The slave reads
  `req_gen`; if it differs from `done_gen` it purges its own cache (so the
  master's guest VRAM, sprite table and register writes are read fresh),
  builds into `s_cmdts`, writes count, its own FRT/128 ticks and job count,
  then `done_gen`. SH-2 stores leave in program order; the master reads
  `done_gen` before the count.
- **Ownership.** `s_cmdts[2..]` belongs to the slave from publication to
  completion; the master does not touch it. The guest state the build
  reads (sprite table cache, VRAM words, registers 5 and 12) does not
  change during `saturn_video_present`: the 68000 runs between presents.
  The master's plane conversion only reads it. The master owns the dirty
  flags (`sat_dirty`), `s_list_store`, retargeting, DMA submission, VDP
  registers and the VBlank commit. Fixed entries 0–1 are written once at
  init; display-off writes entry 2 on the master with no job outstanding.
- **Coherence.** In C the master reads `s_cmdts` (retarget, digests)
  through the cache-through alias: a line it cached before a slave rebuild
  would be stale. Both caches are write-through; the SCU DMA reads memory.
- **Reuse of the buffer.** `vdp1_sync_cmdt_put` starts an SCU DMA from
  `s_cmdts`. Before publishing, the master checks SCU `DSTA` (levels 0–2
  moving) and waits if a transfer is active (`dma_busy`).
- **Late results.** The join waits for `done_gen == req_gen`; a result for
  another generation is never handed over. A job that does not finish in
  300 VBlanks marks `join_max = 0xFFFFFFFF` and keeps waiting.
  `SLAVE_DELAY=N` holds every seventh job N ticks before it builds
  (verification only).
- **Probes** (all modes): four master FRT reads per shown frame (stale
  decision, after publish, after planes and scroll, list ready). A/B: build
  and plane times and their minimum (the overlap estimate); C: publish,
  join wait and the slave's own build time. Totals in
  `saturn_video_slave_stats`, one word a frame after the frame records
  (`tools/saturn/slave_records.py`), and a report line `MODE`, `SLAVE`,
  `JOBS`, `JOIN` (and `V1SEQ` in verify builds: the VDP1 table read back
  from VDP1 VRAM after each transfer, as an independent check on what the
  DMA delivered).

## Setup

| Item | Identity |
| --- | --- |
| ROM | `streets-of-rage-2-usa.md` SHA-256 `4a314edb…69b1` |
| BIOS | `mpr-17933.bin` `96e106f7…266f`, Mednafen quiet profile |
| SDK | `ijacquez/yaul@sha256:68f7dc6f…9104` |
| Mednafen | 1.32.1 (`/opt/homebrew/bin/mednafen` `bd425e50…d73e`), `-ss.cart extram4 -ss.dbg_cem full`, `FAST=1 FAST_DIV=2 NO_CAPTURE=1` |
| Emir | 0.4.0 `ymir_libretro.dylib` `7ca07722…a644` (EXP-0015), `step_emir.c` here with `EMIR_CART=dram_32mbit` |
| Air route | `local/mdrt/exp71/prep-air` (`route.inc` `4accccdc…`, `check.inc` `4e248edd…`), 174,180 frames |
| Stage 1 route | `local/exp66/prep-brawl` (`route.inc` `0be35500…`, `check.inc` `0aae0749…`), 21,180 frames |

## Picture and gameplay (Confirmed, Saturn emulator)

Unpaced `BENCH_VERIFY=1` Stage 1 route, one executable, Mednafen:

| Image | `VSEQ` | `V1SEQ` | Checks | Work RAM | Jobs (done/rebuilds) | Join max |
| --- | --- | --- | --- | --- | --- | --- |
| External control (`PORT_SSHOFF=1`, no selector) | `D3B6AC3D` | — | 2,118 OK | `09530CF6` | — | — |
| A | `D3B6AC3D` | `2C0E04C7` | 2,118 OK | `09530CF6` | — | — |
| B | `D3B6AC3D` | `2C0E04C7` | 2,118 OK | `09530CF6` | 0 (slave `51A7E001`) | — |
| C | `D3B6AC3D` | `2C0E04C7` | 2,118 OK | `09530CF6` | 15,861 / 15,861 | 961 |
| C, `SLAVE_DELAY=4000` | `D3B6AC3D` | `2C0E04C7` | 2,118 OK | `09530CF6` | 15,861 / 15,861 | 4,873 |

`VSEQ` digests every frame's command list (all words, all commands), maps,
line scroll and colors; `V1SEQ` the command table read back from VDP1 VRAM
after each transfer. Equal sequences mean no frame's submitted list
differed from the serial build's, so there is no first divergent frame. The route covers
20,911 shown presents, 269 display-off presents, 15,861 rebuilds, 561
tile-store retargets and 4,489 reuses, and stage transitions. No publish
found an SCU DMA still active (`dma_busy` 0). With every seventh job held
4,000 ticks (more than a frame) the master waited and handed over the
right list. The paced Stage 1 images (A, B, C, E) all ended with work RAM
`09530CF6` and 2,118 checks OK.

**Responsiveness.** C publishes and joins inside the same
`saturn_video_present`, before the same VDP1 hand-over and VBlank commit,
so a field shows the list of the same guest frame as in A. Any added lag
would appear as later hand-overs or extra refreshes, which the timing
tables count.

## Stage 1 timing (Confirmed, Saturn emulator)

Paced Stage 1 image with the four modes (`saturn-sor2-bench.FDq1Vx`, the
air image's source plus mode E), one cold boot each (the external air
control's two cold boots were identical to the tick).

| Mode | Refreshes | Lost | Step/frame | Conversion/frame | p95 | p99 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| A | 21,443 | 1,373 | 2,359.2 | 201.1 | 3,791 | 5,906 |
| B | 21,552 | 1,842 | 2,631.1 | 220.7 | 4,092 | 7,025 |
| C | 21,626 | 2,305 | 2,631.6 | 297.5 | 4,258 | 5,946 |
| E | 21,663 | 2,508 | 2,635.7 | 344.9 | 4,372 | 7,117 |

Per rebuilt list (master FRT/128 ticks unless noted):

| Mode | Rebuilds | Build | Planes and scroll | Publish | Join wait | min(build, planes) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| A | 14,475 | 131.5 | 52.7 | — | — | 42.1 |
| B | 14,323 | 144.3 | 56.5 | — | — | 45.9 |
| C | 14,445 | 264.6 (slave) | 67.6 | 2.4 | 238.3 | — |

Mode E (an empty job published and waited for before the planes, then the
master's own build): round trip **32.9 ticks** for an empty job (7,210
jobs); 302.3 ticks for a job spinning 256 slave ticks, so one slave tick
is 1.05 master ticks (the slave's FRT runs at the master's rate within
5%; slave-local times below are comparable to the master's).

- **Enabling the slave (B − A): +271.9 step and +19.6 conversion ticks a
  frame (+11.5%, +9.7%), 469 more refreshes lost.** The same 11% as
  EXP-0055, with the slave idle in the polling loop.
- **Work recovered with both CPUs on (C − B): none; conversion +76.8 ticks
  a frame.** The slave builds the list in 264.6 ticks, 1.83 times the
  master's 144.3 in B: its cache starts cold after the purge and every
  access shares the bus with the master. The master's own planes slow
  from 56.5 to 67.6 while it runs. Publication to completion takes 308
  ticks against B's 201 for planes plus build.
- **Net (C − A): +272.4 step and +96.4 conversion ticks a frame; 932 more
  refreshes lost (2,305 against 1,373).**
- **Upper bound.** Even with a free handoff and a slave as fast as the
  master, the most the split can hide is min(build, planes): 42.1 ticks
  a rebuild in A, 28.8 a frame. The empty round trip (32.9) alone
  takes most of it.

## Air route timing (Confirmed, Saturn emulator)

Mednafen, the air route image (`saturn-sor2-bench.vJyPXx`, BIN
`f2144afc…`, built before mode E was added; the B and C discs are its ISO
with the mode byte changed) and the external control (`PORT_SSHOFF=1`,
`nTRjbJ`, BIN `2c4b6b5a…`, the EXP-0080 source). Two cold boots of each;
**the two boots of every mode agreed to the tick**, so the repeat range
is zero. Guest frame 1 is the route's first frame.

The first B and C runs stopped at frames 168,578–170,077 within the 1,800
wall seconds allowed (a running slave also slows Mednafen itself); the
reruns with 5,400 completed and gave the same values for every range they
share, to the tick.

| Whole route (174,180 frames) | Control | A | B | C |
| --- | ---: | ---: | ---: | ---: |
| Refreshes | 175,175 | 175,101 | 176,919 | 177,634 |
| Lost in slow frames | 8,557 | 8,377 | 13,984 | 15,539 |
| Step / conversion per frame | 2,520.3 / 226.6 | 2,507.6 / 225.3 | 2,801.2 / 245.4 | 2,800.4 / 302.7 |
| Frames not shown | 10,215 | 10,207 | 13,439 | 11,598 |
| p95 / p99 frame ticks | 3,918 / 4,623 | 3,905 / 4,604 | 4,289 / 5,121 | 4,408 / 5,274 |
| Work RAM, checks | `A26E02BF`, 2,903 OK | same | same | same |
| `VFIN` (last frame's output) | `24E1E509` | `24E1E509` | `04E1E509` | `04E1E509` |

| Range | Measure | Control | A | B | C |
| --- | --- | ---: | ---: | ---: | ---: |
| 1–168,578 | refreshes | 169,576 | 169,503 | 171,313 | 171,980 |
| | lost in slow frames | 8,351 | 8,184 | 13,676 | 15,093 |
| | step / conversion per frame | 2,519.7 / 227.4 | 2,507.0 / 226.1 | 2,800.5 / 246.2 | 2,799.7 / 302.1 |
| | frames not shown / p95 / p99 | 9,932 / 3,925 / 4,637 | 9,923 / 3,911 / 4,620 | 13,023 / 4,299 / 5,136 | 11,242 / 4,415 / 5,288 |
| 103,081–105,862 (worst episode) | refreshes / lost | 3,139 / 464 | 3,120 / 450 | 3,438 / 693 | 3,490 / 728 |
| | step / conversion | 3,522.0 / 401.1 | 3,501.7 / 396.4 | 3,857.5 / 427.1 | 3,855.3 / 495.4 |
| | p95 / p99 | 4,820 / 5,392 | 4,788 / 5,391 | 5,253 / 5,916 | 5,400 / 5,993 |
| 152,348–153,248 (step and conversion both high) | refreshes / lost | 900 / 105 | 899 / 93 | 900 / 94 | 902 / 62 |
| | step / conversion | 2,772.2 / 343.1 | 2,755.7 / 341.1 | 3,095.9 / 367.4 | 3,093.3 / 369.5 |
| | p95 / p99 | 4,035 / 4,405 | 3,999 / 4,352 | 4,306 / 4,798 | 4,385 / 4,859 |
| 95,521–96,520 (quiet: no slow frame in the control) | refreshes / lost | 1,000 / 0 | 1,000 / 1 | 1,000 / 16 | 1,000 / 25 |
| | step / conversion | 2,039.0 / 125.2 | 2,032.6 / 126.9 | 2,292.8 / 136.1 | 2,292.3 / 161.3 |

In 152,348–153,248 C counts fewer refreshes lost than A (62 against 93)
but uses more refreshes (902 against 899): it drops more frames whole
(62 not shown against 115), which the lost count does not see.

- **Selector and probes (A − control), whole route:** −12.7 step and −1.3
  conversion ticks a frame, 74 fewer refreshes, 180 fewer lost. The new BIN's layout is
  slightly faster; the four FRT probes and the mode check cost nothing
  measurable.
- **B − A, whole route: +293.6 step, +20.1 conversion ticks a frame
  (+11.7%, +8.9%); +1,818 refreshes, +5,607 lost.**
- **C − B: −0.8 step, +57.3 conversion; +715 refreshes, +1,555 lost.**
- **C − A: +292.8 step, +77.4 conversion; +2,533 refreshes (+1.45%),
  +7,162 lost.** Per rebuild in C: slave build 250.6 ticks against the
  master's 137.0 in B (×1.83), master planes 81.8 against 72.5, join wait
  197.9, publish 1.8; 128,644 jobs, all completed.
- **`VFIN`.** The digest of the last frame's output after the route is
  `24E1E509` for the control, A, and all three modes in Emir, and
  `04E1E509` for B and C in Mednafen. B runs A's serial conversion with
  no slave job, only slower, so the last frame's state depends on timing
  in this case, not on the split; the unpaced per-frame checks above
  (`VSEQ`, `V1SEQ`) are identical in all modes. Open (known unknowns).

The range table compares frames 1–168,578 and the fixed ranges.

Mode A's per-rebuild split over the whole air route (`slave_records`):
build 125.0 ticks, planes and scroll 65.5, min(build, planes) **57.7**
(p95 126, p99 148); in 103,081–105,862: build 174.2, planes 130.9, min
128.3 a rebuild (2,444 rebuilds in 2,782 frames). The overlap ceiling,
with a free handoff and an equally fast slave, is 57.7 × 128,934 / 174,180
= **42.7 ticks a frame**, a seventh of B − A.

## Air route in Emir (Confirmed, Saturn emulator)

The same three air discs in Emir 0.4.0 with `EMIR_CART=dram_32mbit`
(4 MiB detected: no cyan halt), 230,000 refreshes after EXP-0015's BIOS
sequence; the report is the last frame. One boot each (Emir was
deterministic in EXP-0015).

| Window (frames) | A step / conv / VBlanks | B | C |
| --- | --- | --- | --- |
| Boot + Stage 1 (23,820) | 1,476 / 160 / 24,023 | same as A | 1,476 / 159 / 24,023 |
| Stage 2 (12,540) | 1,491 / 152 / 12,540 | same | 1,491 / 156 / 12,539 |
| Stage 3 (20,460) | 1,702 / 204 / 20,461 | same | 1,702 / 183 / 20,460 |
| Stage 4 (24,240) | 1,532 / 170 / 24,240 | same | 1,532 / 168 / 24,240 |
| Stage 5 (27,900) | 1,437 / 138 / 27,898 | same | 1,437 / 127 / 27,898 |
| Stage 6 (16,080) | 1,600 / 191 / 16,080 | same | 1,600 / 181 / 16,080 |
| Stage 7 (26,400) | 1,646 / 248 / 26,400 | same | 1,646 / 194 / 26,400 |
| Stage 8 + ending (22,740) | 1,529 / 182 / 22,740 | same | 1,529 / 163 / 22,740 |
| Route | conv 181.5, 174,382 VBlanks | identical | conv 165.6 (−15.9), 174,380 |

All three: `WRAM A26E02BF DONE` (the host's digest), `VDP2 MAPS C82D94F3`,
`TILES BAD 0`, `VFIN 24E1E509`. B and C report `SLAVE 51A7E001`; C
`JOBS 136456/136456`. The report's added rows push its `JOIN` and
`REGION … CHECKS` rows below the 28-row screen, so Emir's check count is
not visible; the final work RAM digest shows the route completed as on the
host (Mednafen's checks are read from the state).

- **B − A is zero in Emir**, as its HW-COST rows predict.
- **C − A: conversion −15.9 ticks a frame (−8.8%), up to −54 in Stage 7;
  2 refreshes saved in 174,382.** This is the split's benefit with no bus
  penalty, inside the 42.7-tick ceiling the counters give.
- Emir's costs are flat and low (step 1,476–1,702 against Mednafen's
  2,500–3,000), so even this gain is an upper bound for Emir's model,
  not a console prediction.

## Verdict

**The VDP1 sprite-list split loses in Mednafen (full cache) on the Stage 1
and air routes, and gains less than 0.01% of refreshes in Emir. The design
is closed.** Evidence tier: Saturn emulator (Mednafen 1.32.1 and Emir
0.4.0); console Unknown.

- Net in Mednafen, whole air route: C − A +2,533 refreshes (+1.45%),
  +7,162 lost in slow frames, +292.8 step and +77.4 conversion ticks a
  frame; worse in all three fixed ranges. Stage 1: +183 refreshes, +932
  lost.
- The measured cost that outweighs the work removed: enabling the slave
  (B − A) costs the master **+293.6 step and +20.1 conversion ticks a
  frame** on the air route. The split could remove at most **42.7 ticks a
  frame** (min(build, planes)); with the slave's real speed it removes
  none (C − B conversion +57.3). Emir, which has no B − A cost, shows the
  same limit: −15.9 ticks a frame.
- Correct: identical command lists and VDP1 tables every frame, all route
  checks, exactly one completion per job, late results waited for, no
  added lag. Gameplay identical (work RAM digests) in both emulators.

## Handoff costs measured (Mednafen, full cache)

| Cost | Value | Source |
| --- | ---: | --- |
| Slave enabled and idle (B − A), air | +293.6 step, +20.1 conversion ticks a frame | air runs |
| Same, Stage 1 | +271.9 step, +19.6 conversion | Stage 1 runs |
| Publish (descriptor and `MINIT`) | 2.4 ticks a job | C counters |
| Empty job round trip (publish, wake, purge, done, seen) | 32.9 ticks | mode E |
| Slave's build time against the master's | ×1.83 (Stage 1 264.6 / 144.3; air 250.6 / 137.0) | C and B counters |
| Master's concurrent planes slowed by a working slave | ×1.20 Stage 1 (67.6 / 56.5), ×1.13 air (81.8 / 72.5) | C and B counters |

## Next workload (decision)

The plan's two follow-up candidates are smaller than the overlap ceiling
above, let alone the B − A cost (Supported, from earlier profiles):

- **ROM/work RAM DMA into guest VRAM:** EXP-0077's sample put the copy loop at 2.3% of
  busy samples (about 65 ticks a frame), most of it rewriting identical
  words, and it runs inside the 68000 step: guest DMA completion and reads
  sit on the step's critical path.
- **Object-overlap batching (`$0052B4` grab search):** EXP-0050 counted
  56 samples, a fraction of a percent.

A model from the measured costs (Modelled): moving W master ticks a frame
to the slave, overlapped with M ticks of independent master work, saves
about W − 33 per job − 0.2 × (overlapped master time) and adds the B − A
cost. With the slave 1.83× slower it needs M ≥ 1.83 W, and to repay
Mednafen's ~314-tick B − A it needs W ≳ 550 ticks a frame. Nothing in the
port's frame other than the 68000 step itself is that large: the whole
conversion is 226 ticks a frame on the air route.

- **Under the Mednafen gate, no larger offload can pay: do not start one.**
  The penalty is Mednafen's (EXP-0074) and absent in Emir; the deciding
  measurement is the console's B − A, using these A and B discs, at the
  next physical run (the full-speed milestone).
- **If the console's B − A is small,** the workload to investigate is the
  **whole presentation pipelined against the next frame's 68000 step**:
  conversion (226 ticks a frame, 401 in the worst episode) on the slave
  while the master runs the next step (about 2,500 ticks of independent
  work, so a 1.83× slower slave fits). Its dominant dependency is that
  the next step rewrites guest VRAM, CRAM, VSRAM and registers that the
  conversion reads: the first experiment is to measure, per frame, the
  guest state the conversion reads that the next step changes before the
  conversion would finish (bytes to snapshot), and whether the shown
  field can stay the same (no added lag).

## Other finding: Stage 8 floor not drawn (Emir, mode A)

The Emir sweep (a capture every 300 refreshes over the air route, mode A,
the serial path as on `main`) shows Stage 8 from its start card to the
ending with the playfield below the top band black: the sky band with the
castle and fireworks outside, the tan band indoors, and every sprite
draw; the floor and walls do not. Refreshes about 161,700–176,100 (guest
frames from 151,441, the route's Stage 8 window). Stages 1–7 draw
fully (every capture reviewed). Mednafen and the host's own render of
the same frames are not checked yet. Recorded in
[known unknowns](../../../docs/known_unknowns.md).

## Reproduction

```sh
# from the checkout root; outputs go to local/slave-sh2 (create it first)
e=research/experiments/EXP-0081
$e/build.sh ctl-air air paced PORT_SSHOFF=1          # external control
$e/build.sh sv-air air paced SLAVE_SPRITES=1         # A/B/C air image (mode A disc)
$e/build.sh se-s1 s1 paced SLAVE_SPRITES=1           # A/B/C/E Stage 1 image
$e/build.sh sv-v s1 verify SLAVE_SPRITES=1           # picture check
$e/build.sh sv-vd s1 verify SLAVE_SPRITES=1 SLAVE_DELAY=4000
./invenv.sh python -m tools.saturn.slave_mode BUILD_DIR C build/NAME-C   # B, C, E discs
$e/run.sh BUILD_DIR LABEL 5400                       # Mednafen, quiet fast profile
./invenv.sh python -m tools.saturn.frame_compare STATE... --ranges 103081-105862,152348-153248,95521-96520
./invenv.sh python -m tools.saturn.slave_records STATE --ranges 103081-105862
./invenv.sh python -m tools.saturn.bench_vseq STATE 21180 09530CF6
$e/emir.sh DISC_DIR LABEL 230000 300                 # Emir, capture every 300 refreshes
./invenv.sh python -m tools.saturn.ppm_tools dark research/experiments/EXP-0081/raw/emir-LABEL
```

`build.sh` wraps `saturn/port/build.sh`
with the switches above and the route's prepared pair; `run.sh` wraps
`tools/saturn/run_bench.sh` with `NO_CAPTURE=1 FAST=1 FAST_DIV=2
MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1'`; `emir.sh`
builds the BIOS sequence around `step_emir` as in EXP-0015 (build
`step_emir` with EXP-0015's `clang` line, this folder's `step_emir.c`,
output `raw/step_emir`). Logs and Mednafen runs go to `local/slave-sh2/`.

## HW-COST in Emir (Confirmed, Saturn emulator)

EXP-0074's same-BIN diagnostic (`HWCOST_SLAVE_MODES=1
saturn/hwcost/build.sh`, ISO `0baf5380…28de63e8`, as recorded there) in
Emir, no cartridge, EXP-0015's BIOS sequence, a frame saved every 150
refreshes (`EMIR_EVERY=150 step_emir … 4300:-`). Screen 4 reads `SLAVE
RAN 20903 57345` (the slave ran `slave_park`).

| Row | Idle loop | `SLEEP` | Off | Mednafen `SLEEP` − off (EXP-0074) |
| --- | ---: | ---: | ---: | ---: |
| `CAL LOOP` | 4.00 | 4.00 | 4.00 | 0 |
| `CODE HOT` / `HI` / `HI CT` / `LO` / `LO CT` | 1.00 | 1.00 | 1.00 | 0 / +0.14 / +0.70 / +0.22 / +0.87 |
| `RD HI SEQ` / `HOT` / `LO SEQ` / `LO HOT` | 1.25 / 1.00 / 1.75 / 1.00 | same | same | +0.27 / 0 / +0.59 / 0 |
| `RD HI CT` / `RD LO CT` | 2.00 / 4.00 | same | same | +0.85 / +1.72 |
| `WR32 HI` / `WR32 LO` (SEQ, HOT) | 2.00 / 4.00 | same | same | +0.49–1.14 / +1.53–2.12 |
| `WR8 HI SEQ` / `LO SEQ` | 2.00 / 2.00 | same | same | +0.84 / +1.32 |
| `WR VDP2` / `VDP1` / `SND` | 2.00 each | same | same | +0.47 / +0.27 / 0 |
| `MIX NORM` / `OD` / `ID` | 1.00 / 1.06 / 1.00 | same | same | +0.17 / +0.36 / +0.92 |

In Emir a running or sleeping slave costs the master nothing on any row.
Its costs are also flat and much lower than Mednafen's and the console's
(`CODE LO` 1.00 against 8.00 in Mednafen; EXP-0039 found the missing
instruction-fetch and data costs). Emir therefore cannot show a B − A
penalty; it can check that the split works and what it removes from the
master.

Build switches for every image: `GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1
BENCH_FRAMES=1 TIMING=transfer NATIVES=1`, plus `BENCH_PACED=1` (timing)
or `BENCH_VERIFY=1` (picture), plus `PORT_SSHOFF=1` (external control) or
`SLAVE_SPRITES=1`.
