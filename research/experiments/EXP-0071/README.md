# EXP-0071 — Slow frames, and translating the interrupt code's SR writes

2026-11-28, parent revision `fe99bc9` (EXP-0069). After EXP-0069, 22 of 24
whole-game windows met the gate's 3,400-tick mean, but no window ran one
refresh a frame (94.7–100%). This experiment looks at the frames that cost
refreshes, finds that the interrupt code's DMA uploads still run in the
interpreter, and translates them.

## How refreshes are lost (Confirmed, Saturn emulator)

EXP-0069's whole-game runs, frame by frame (frames after 2,000):

- A frame's whole time (`total`: step plus presentation) is not tied to
  one refresh. The presentation queues its changes for the next VBlank and
  returns, so the game can run up to one frame ahead: a frame of 4,000–
  5,300 ticks next to frames of 2,900 often costs no refresh (`air` frames
  50,001–50,059). A refresh is lost when slow frames come close together.
- On `air`, 14,488 of 172,180 frames counted two or more VBlanks. In 98% of
  slowdown episodes only one frame is slow. Frames of 3,800–4,200 step plus
  conversion ticks lose a refresh 11–21% of the time.
- After subtracting a 61-frame running mean, the step time shows no strong
  period (autocorrelation at most 0.15, weak peaks at 7, 12, 14 and 24
  frames). The spikes are irregular game work.

## Where the slow frames go (Confirmed, Saturn emulator and host)

`BENCH_SAMPLE_SPIKE=N` (new, below) keeps the sampler's samples only for
frames slower than N ticks. On `air`, from Stage 2 to the end, with N =
3,700: 48,685 slow frames, 114 samples a frame. Their profile has the same
shape as a plain sample of Stage 7 (frames 135,000–145,000). The share of
each layer moves by at most 0.6 points (`saturn_video_present` 8.0% / 8.1%,
`md_vdp_ctrl_write16` 4.6% / 4.6%, `md_run_to` 4.5% / 4.6%,
`m68k_aot_run` 4.2% / 3.8%, `exec_one` 2.6% / 2.7%). Slow frames have no
single cause. They do more of everything, so the steady per-frame cost is
what to cut. Cold translated code is 3.3% of the slow frames' samples.

A least-squares fit of `air`'s per-frame step ticks to the host's counts
from the same build (`host.stats`, R² 0.82) prices an interpreted
instruction at 11.6 ticks (about 1,480 SH-2 cycles), a run slice at 54
ticks and a VDP control port write (with the DMA it starts) at 8.6 ticks.
In the slow frames the idle loop runs about 1,650 fewer instructions, so
the extra work is mostly inside native routines, not in more calls to them.

A host count of interpreted instruction starts by PC (`MDRT_STEP_HIST`,
new) over Stages 7 and 8 of `air` (49,140 frames) found 26.6 a frame:
18.7 where the run loop found no block, 5.8 held to the next test point,
and 2.1 inside native routines' calls into 68000 code. Nearly all of the
first two are in the interrupt code's DMA uploads (`$0640`–`$06B6`,
`$0A10`–`$0A76`, `$04C0`–`$0530`), its return (`RTE` at `$0007C6`) and
the frame wait (`$1A3C`–`$1A52`). Three gaps put them there:

1. `MOVE SR,-(A7); ORI #$0700,SR` before an upload and `MOVE (A7)+,SR`
   after it were never translated (SR writes are test points the block
   structure did not handle), nor was `RTE`.
2. A static test point inside a translated block is where a run that has
   used its budget stops (`$0690` and `$06AA` in the `$0670` block). The
   stop is at a test point, but no block started there, so the interpreter
   went on to the next block entry.
3. The upload's second command word (`MOVE.W (A7)+,(A4)` at `$0698`)
   starts a DMA, which ends the run. Stepping from `$0690`, the interpreter
   then held one instruction at a time until the next test point.

## Change

- `tools/m68k/aot_recomp.py`, transfer timing only:
  - `sr_write_insn` translates `ORI`/`ANDI`/`EORI #,SR`, `MOVE <ea>,SR` and
    `RTE` inside `build_blocks(sr_writes=True)`, after `decode_insn` declines
    them, so the test point table and the other timings do not change. Each
    ends its block like a branch to the next instruction (or, for `RTE`, to
    the popped PC). It clears the budget so that the test after it leaves
    the region, and writes SR through `aot_sr_write`. Outside supervisor
    mode it leaves the instruction to the interpreter, which raises the
    privilege exception.
  - `split_at_points` splits every block at the static test points inside
    it. A run that stops at one for its budget now resumes there in
    translated code. Self-loops and kernel entries stay whole.
  - `_ccr_rw` says SR writes and `RTE` read and write every flag.
- `src/mdrt/m68k_aot.h`: `aot_sr_write`, as the interpreter's `set_sr`
  (valid bits, stack swap on a change of S) and `sr_written` (an interrupt
  check when interrupts are sampled at runs).
- Tools: `BENCH_SAMPLE_SPIKE=N` (`saturn/port/sampler.[ch]`, `main.c`,
  `Makefile`, `build.sh`). The sampler's interrupt records each PC in a
  256-entry frame buffer. After a frame slower than N ticks (step plus
  presentation), the benchmark adds the frame's samples to the histogram and
  to a 1 KiB-bucket histogram of the cold code's Low WRAM
  (`0x00229000`–`0x00300000`). `tools/saturn/sample_profile.py --spike`
  reads both. `MDRT_STEP_HIST` (host builds of `m68k.c` and `run_mdrt.c`)
  counts interpreted instruction starts by PC and kind, from the frame in
  `MDRT_STEP_HIST_FROM`, into the file named by `MDRT_STEP_HIST`.

Exact and bulk timing code are byte-identical to before, and so is the
test point table. The transfer code has 3,193 blocks (2,834 before) and 29
translated SR writes and `RTE`s, with the same 9,000 instructions.

## Correctness (Confirmed, Host)

- `NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh`:
  `PARITY OK` on EXP-0042's route and on each whole-game route
  (`ROUTE_FILE`, `HOLD_LIFE=1`, `PPM_EVERY=600`). The interpreter and
  translated code give the same CPU trace, work RAM trace and pictures.
  Their summaries match in instructions, cycles, DMA bytes, sound writes and
  VDP digest (`air`: 903,709,179 instructions, `vdp=BAE9685D`). The largest
  run lateness falls from 102 cycles to 78.
- Host counts over `air` Stages 7–8: 26.6 → 7.3 interpreted instruction
  starts a frame (no block 18.7 → 4.2, held 5.8 → 1.1, inside natives
  2.1 → 2.1). Most of what remains is the frame wait's idle poll
  (`$1A4E`/`$1A52`), which the idle skip handles.
- pytest: new tests for `sr_write_insn` (decode, block ends, cycles,
  guard, flags) and `split_at_points` (pieces, targets, self-loops), and for
  the spike histogram reader.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, `-ss.dbg_cem full -ss.cart extram4`, `BENCH_FRAMES=1`,
default layout (`VRAM_HIGH=1`, 3,000 hot). Every route ends with the host's
final work RAM (`09530CF6`, `9D3173AD`, `A26E02BF`, `168EDD63`).

Stage 1 `brawl` route, mean step + conversion ticks (EXP-0069 → this):

| Frames | EXP-0069 | This | Speed |
| --- | ---: | ---: | ---: |
| 1,861–3,300 | 2,941 | 2,759 | 99.6% |
| 3,301–5,220 | 3,178 | 2,999 | 99.8% |
| 5,221–6,600 | 3,119 | 2,939 | 100.1% |
| 6,601–11,940 | 2,956 | 2,774 | 100.0% |
| 11,941–14,160 | 3,061 | 2,881 | 99.8% |
| 14,161–18,540 | 2,919 | 2,731 | 100.0% |
| 18,541–21,180 | 2,954 | 2,777 | 99.0% |

Refreshes lost in slowdown episodes: 1,842 → 1,707, of which 266 are the
boot logo's first frames.

Whole game, mean ticks (EXP-0069 → this) and this image's speed:

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 2,947 → 2,778 (98.7%) | 2,935 → 2,766 (98.9%) | 2,901 → 2,731 (98.6%) |
| Stage 2 | 3,395 → 3,208 (97.1%) | 3,032 → 2,858 (99.8%) | 3,300 → 3,114 (97.6%) |
| Stage 3 | 3,286 → 3,057 (96.9%) | 3,424 → 3,236 (98.1%) | 3,230 → 3,006 (97.6%) |
| Stage 4 | 3,070 → 2,872 (99.4%) | 3,123 → 2,950 (100.0%) | 3,346 → 3,024 (99.9%) |
| Stage 5 | 3,254 → 3,039 (98.4%) | 2,914 → 2,722 (97.0%) | 3,167 → 2,957 (99.8%) |
| Stage 6 | 3,328 → 3,133 (97.7%) | 3,331 → 3,124 (98.6%) | 3,223 → 2,992 (99.4%) |
| Stage 7 | 3,332 → 3,127 (97.6%) | 3,512 → 3,241 (98.6%) | 2,910 → 2,727 (100.0%) |
| Stage 8 + ending | 3,101 → 2,900 (98.8%) | 3,177 → 2,948 (100.0%) | 2,872 → 2,687 (100.0%) |

Refreshes for the routes: `brawl` 171,701 → 169,032 (165,960 frames,
98.2%), `air` 178,662 → 176,316 (174,180, 98.8%), `grapple` 174,204 →
172,709 (171,180, 99.1%). Refreshes lost in slowdown: 15,195 / 14,979 /
13,701 → 12,065 / 12,325 / 10,845.

**Every one of the 24 whole-game windows now meets the gate's 3,400-tick
mean.** The worst is `air` Stage 7 at 3,241. Each window fell 170–320
ticks. The gate's second condition is still open: the routes lose 0.9–1.8%
of their refreshes to slow frames, and six windows run at 100%.

High WRAM end: Stage 1 `0x060D5440`, whole-game images `0x060E1C40`–
`0x060E3C40` (limit `0x060F8000`). Cold code `0x00229000`–`0x002B0000`.

## Reproduction

```sh
e=local/mdrt/exp71
NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh "$e/p-transfer"
for r in brawl air grapple; do
    NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 HOLD_LIFE=1 PPM_EVERY=600 \
        ROUTE_FILE=research/experiments/EXP-0068/route-all-$r.txt tools/mdrt/sor2_parity.sh "$e/p-all-$r"
done
# slow-frame sample (air, Stage 2 to the end, frames over 3,700 ticks)
GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer PORT_SSHOFF=1 NATIVES=1 \
    BENCH_SAMPLE=1 BENCH_SAMPLE_FROM=23820 BENCH_SAMPLE_TO=174180 BENCH_SAMPLE_SPIKE=3700 \
    BENCH_ROUTE_INC="$e/prep-air/route.inc" BENCH_CHECK_INC="$e/prep-air/check.inc" saturn/port/build.sh
./invenv.sh python -m tools.saturn.sample_profile RUN/mcs/*.mca BUILD/sampler.nm --spike
# interpreted instruction starts by PC: build the prep's host (tools/saturn/sor2_route_prep.py)
# with -DMDRT_STEP_HIST and run it with MDRT_STEP_HIST=FILE MDRT_STEP_HIST_FROM=125041
# images and runs as EXP-0067's Reproduction (prep folders: local/exp66/prep-brawl,
# local/mdrt/exp68/prep-all-{brawl,grapple}, $e/prep-air)
```

## Remaining uncertainty

- The fit's per-event prices are correlated estimates (`irqs` and the
  constant share one column), so they rank costs but do not add up exactly.
- The spike sampler adds 100–150 ticks a frame of its own, so only its
  proportions are used.
- The sound driver natives and their YM2612 and Z80 bus writes are about
  10% of Stage 7's samples (`snd_*`, `ym_write`, `sound_write`,
  `md_system_set_busreq`), and dispatch glue about 15%. They are the
  next candidates. Natives' calls into 68000 code (2.1 interpreted
  instructions a frame, the sound driver's hand-overs at `$0406xx`) were
  not touched.
