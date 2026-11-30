# Can the slave SH-2 improve SoR2 frame pacing?

**Status:** the sprite-list split is measured and closed in
[EXP-0081](experiments/EXP-0081/README.md), which also records the
handoff costs and the next candidate.

## Assignment

Test a real two-CPU work split in Streets of Rage 2 (USA). Deliver a measured verdict on each split tested, a reproducible build, and the evidence needed to select the next experiment. Start with the VDP1 sprite command list. If that job is too small, use what it teaches about handoff cost to investigate a larger job. Keep the existing game path selectable until the timing and correctness comparisons are complete.

Read the [operating contract](../AGENTS.md), [task ledger](../TASKS.md) and [research protocol](../docs/research_protocol.md). Use a separate worktree if another agent is optimizing the port. Give the worktree access to the locally supplied inputs and quiet emulator profile. Keep generated outputs separate. Record the starting revision and allocate an unused experiment number when the work begins. Land verified checkpoints according to the project contract.

## What is already measured

- **Confirmed, Saturn emulator.** In EXP-0055's street window, Mednafen 1.32.1 full-cache measured 2,624 game-step ticks with the slave off and 2,914 with it asleep. Serial conversion with the slave off took 296 ticks. EXP-0074 found that master cache hits cost the same across modes, while several external accesses cost more. Neither experiment ran the game's sprite builder on the slave. **Unknown** how much a real split earns back, and what enabling the slave costs the console. [EXP-0055](experiments/EXP-0055/README.md) · [EXP-0074](experiments/EXP-0074/README.md)
- **Confirmed, Saturn emulator.** At the planning baseline, `680fd01` (EXP-0080), the whole-game routes lost 8,630 / 8,557 / 7,171 refreshes in slowdown episodes for brawl / air / grapple. On the earlier build profiled in EXP-0080, presentation accounted for 9.2% of busy samples in one Stage 7 window and the sprite column loop about 1.5%. The latter covers part of the builder, in one scene. It makes the sprite split a modest first experiment with a convenient correctness check. [EXP-0080](experiments/EXP-0080/README.md)
- **Hypothesis.** Once tile upload has selected the sprite tile store, the master can publish the sprite job, prepare VDP2 planes and scroll, then consume the finished VDP1 list for the same frame. The outcome depends on how much concurrent work actually fits before the VDP1 submission deadline. [Presentation code](../saturn/port/saturn_video.c) · [Pacing and VBlank handlers](../saturn/port/main.c)

## 1. Establish the control

Cold-boot the current stopped-slave image twice. Pin the SoR2 USA ROM, route and check includes, BIOS, SDK image, emulator binary and settings. Record hashes, build switches and exact commands. Use the current build as the comparison if main has advanced.

Start with the short Stage 1 route for correctness and the whole-game air route for timing. In EXP-0080's local air report, frames 103,081–105,862 lost 464 refreshes, while frames 152,348–153,248 lost 105. At frame 104,140 the game step alone took 6,835 ticks. At frame 152,706 the step and conversion took 3,058 and 429 ticks, yet total elapsed time reached 7,064. Use both ranges and a quiet range. Re-rank episodes on the fresh baseline and record the exact guest-frame intervals before comparing modes. Guest frame 1 is the first frame of the benchmark route. Preserve the lead-in from cold boot so that pacing debt, tile stores and sound state agree. [Frame records](../tools/saturn/frame_records.py) · [How slow frames cost refreshes](experiments/EXP-0071/README.md)

The following is the existing stopped-slave **air** control, run from the checkout root. Set `build_dir` to the new build directory printed by the builder, then `state` to the single completed run's reported `mcs/*.mca`. Use fresh output labels for repeats. The historical local timing and verification wrappers hard-code the original checkout and output paths. Reuse their options in the new worktree. If the prepared input pair is absent, use the [route preparation recipe](experiments/EXP-0067/README.md) and [air checkpoint details](experiments/EXP-0071/README.md).

```sh
prep=local/mdrt/exp71/prep-air
GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 BENCH_FRAMES=1 \
  TIMING=transfer PORT_SSHOFF=1 NATIVES=1 \
  BENCH_ROUTE_INC="$prep/route.inc" BENCH_CHECK_INC="$prep/check.inc" \
  saturn/port/build.sh

NO_CAPTURE=1 FAST=1 FAST_DIV=2 \
  MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh "$build_dir" local/slave-sh2/raw air-off-1 3600

./invenv.sh python -m tools.saturn.frame_records summary "$state" \
  --ends 23820,36360,56820,81060,108960,125040,151440,174180
```

Confirm the header reports 174,180 frames and the expected air work-RAM digest (`A26E02BF` on EXP-0080). The no-capture runner uses a wall-time allowance. Extend a short run if its completion header is missing. Timing-only runs use the runner's silent fast mode. For any audio capture use the project quiet profile with sound enabled and volume zero.

## 2. Measure the work available to overlap

In a diagnostic build, tag each presented guest frame. Count rebuilds, reused lists, store retargets, commands emitted and skipped presentations. Time the full sprite builder and the independent plane/scroll work between the earliest safe publish and the latest safe join. Record time spent waiting for the previous commit or VDP1 separately. Keep counters in memory and extract them after the route. Compare instrumented and uninstrumented controls to price the probes.

For each frame, the smaller of the serial builder time and independent master work is an optimistic overlap estimate, assuming equal worker speed and free publication. Report its distribution for all frames and for the fixed slow episodes. Use this estimate to explain the prototype result. It cannot establish what an active worker costs on the bus.

## 3. Run one real job in three modes

Prefer a single benchmark BIN per route and verification configuration. Choose mode at cold boot before the timed route, independently of its pad stream. Report selected mode and slave executor signature on screen or in the result. A stopped slave stays stopped for that boot. If separate builds are necessary, retain link maps and measure the effect of layout changes. Keep an unmodified serial build as an external control.

| Mode | Master | Slave | What the comparison measures |
| --- | --- | --- | --- |
| A | Builds the list locally | Stopped with SSHOFF | Baseline including the new selector |
| B | Same serial path as A | Cache enabled, parked in SLEEP | B minus A measures the cost of enabling an idle slave |
| C | Publishes list work, prepares planes/scroll, joins before VDP1 submission | Builds the actual list, then parks | C versus B measures work recovered with both CPUs enabled. C versus A gives the net result |

Share the existing sprite builder and command format. After tile upload, capture the selected store, the stale decision and frame generation before plane processing can update the previous-register snapshot. Keep the guest sprite table and its referenced VRAM words stable through the join, or measure the cost of copying the needed input. Give the worker exclusive ownership of its scratch and writable output during the job. Preserve fixed list entries, end command, command limits, reuse, store retargeting, display-off and reset behavior. The master owns dirty-flag updates, DMA submission, VDP register writes and the VBlank commit.

Use an aligned request/completion mailbox with generation numbers. Specify who writes each field and when each buffer becomes reusable, including completion of any earlier SCU DMA that reads it. Use cache-through reads or targeted invalidation when one CPU consumes data written by the other. Order publication of the descriptor and result before their respective ready signals. Verify that a job runs on the slave, that it can wake again after sleeping, and that every submitted job completes exactly once. Exercise a deliberately delayed worker in a verification build. A late or stale result must never be submitted as the current frame. [Sega Dual CPU User’s Guide](https://antime.kapsi.fi/sega/files/ST-202-R1-120994.pdf) · [Existing slave park and executor check](experiments/EXP-0055/README.md)

Record request and join on the master's timer, plus worker-local elapsed time, bytes published/copied, command count and jobs completed. Each SH-2 has its own timer. Cross-CPU timestamp subtraction requires a measured common time reference. If C loses and the cause is ambiguous, add **one** diagnostic control, such as an empty job with the same wake and join while the master still builds the list. Keep the release-timing comparison free of per-command logging.

## 4. Prove picture and gameplay, then measure pacing

1. **Correctness.** In a verification build, compare command count and every submitted command word with a serial build for the same guest frame and tile store. Record the first divergent frame and word. Include a stage transition, crowded scene, tile-store flip, reuse and display-off. Exercise any missing edge case separately. Run the unpaced Stage 1 route with `BENCH_VERIFY=1`, omitting `BENCH_PACED`, using `local/exp66/prep-brawl` for the route/check pair. Run to 21,180 frames, then use `./invenv.sh python -m tools.saturn.bench_vseq "$state" 21180 09530CF6`. The EXP-0080 control gives `D3B6AC3D`. The digest covers the WRAM command list. Verify the submitted VDP1 table or rendered frames at selected transitions to catch stale DMA input. Check all route checkpoints and final work RAM. [EXP-0079](experiments/EXP-0079/README.md) · [EXP-0080](experiments/EXP-0080/README.md)
2. **Timing.** Use paced builds without verify-only hashing, shadow builders or delay injections. Repeat A/B/C from cold boot on the fixed air intervals and across the air route. If C improves on A, run the Stage 1, brawl and grapple routes before proposing adoption. Record total VBlanks, guest frames shown/dropped, episode refreshes lost, step and conversion ticks, master join time and per-stage means. Include p95/p99 frame costs in the target ranges. Episode losses sum excess VBlanks on individual slow frames, so also report elapsed route VBlanks, which include subsequent catch-up. [Window boundaries](experiments/EXP-0073/README.md) · [Metric definitions](../tools/saturn/frame_records.py)
3. **Responsiveness.** For tagged input changes on the same route, associate the sampled guest frame with the actual field that first shows its matching output. Report the distribution and any extra field of delay, stale list, or increased frame dropping. The same guest digest can survive a one-frame video lag.
4. **Decision.** Call the split beneficial for a named route and emulator when C repeatedly improves on A beyond control-to-control variation with equivalent gameplay, correct presentation and no added input lag. Report absolute counts and deltas. A gain confined to one scene or gained at the expense of another route belongs in the verdict. If only B improves when replaced with C, report the recovered time and the remaining gap to A. Keep an inconclusive result open and identify the single observation that would resolve it.

## 5. If sprites cannot pay for the handoff

Carry the measured wake, publication, join and master slowdown costs into the next candidate. Select one based on the trace and run the same A/B/C comparison. A sprite-only loss closes that particular design.

| Candidate | First discriminating experiment | Correctness condition |
| --- | --- | --- |
| Prepare video data earlier from immutable ROM DMA sources | Trace the source, destination, first overwrite/read, tile-store selection and presentation deadline for one frequent transfer class. Count bytes whose prepared output survives to display and measure master work that would disappear from both game step and conversion. Prototype the class with the largest credible overlap. | Preserve guest DMA completion, stalls and reads. Use generation-tagged results for Saturn presentation and discard invalidated work. Compare guest VRAM and visible output. [VDP DMA implementation](../src/mdrt/md_vdp.c) · [EXP-0077](experiments/EXP-0077/README.md) |
| Batch object-overlap queries in crowded combat | Trace one object scan on a slow combat route. Record when positions, flags and eligibility change between candidate generation and use. Estimate serial work avoided per valid batch and its handoff bytes before implementing it. | The master resolves hits and side effects in original object order. Compare each decision, RNG state and frame-end work RAM. [Object scan](../src/native/sor2/sor2_0052b4.c) · [Depth test](../src/native/sor2/sor2_0053ea.c) |

If the baseline traces show both alternatives have too little overlap, deliver those bounds, the dominant dependency, and the next candidate that the profile supports. An independent second emulator can help identify model-sensitive results.

## Second emulator and eventual hardware check

Use **Ymir through the pinned Emir 0.4.0 libretro core**. The [existing frame-step frontend and BIOS sequence](experiments/EXP-0015/README.md) cold-booted deterministically and discards audio. Start with EXP-0074's same-BIN HW-COST diagnostic in both emulators, then run the exact same A/B/C gameplay BIN/CUEs as Mednafen. Use the in-game report for Emir. The Mednafen state reader expects a Mednafen-specific file format.

- Verify the core SHA-256 against EXP-0015 (`7ca077227249bad3d456341b4b5755e4b7cdf3103a7be486d94fe347abeda644`). Use North American BIOS, cache enabled, 100% SH-2 clock and unthreaded VDP1/VDP2/SCSP. The historical frontend explicitly sets `ymir_cartridge=none`. Preserve that default for the synthetic check and add a selectable `dram_32mbit` for the gameplay frame recorder. Verify cartridge detection, route completion, slave signature and completed job counts before comparing outcomes. [Pinned core cartridge implementation](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/apps/ymir-libretro/src/libretro.cpp#L728-L742) · [Core options](https://docs.libretro.com/library/ymir/)
- Report A/B/C deltas **within each emulator**. Emir is particularly useful for catching handshake hangs, stale data, wrong sprite order and dependence on one emulator's scheduling. On the project's stopped-slave hardware diagnostic, all 24 console rows were within 0–10% of full-cache Mednafen. The pinned Emir missed instruction-fetch costs and charged too little for several data accesses. Mednafen remains the interim performance gate. A disagreement on dual-CPU timing identifies a hardware question. [Console measurements](experiments/EXP-0035/hwcost.md#console-confirmed-console) · [Emulator source audit](experiments/EXP-0039/README.md)
- Keep the current full-speed milestone for the next physical run. Retain the small reports and build recipe needed to recreate the same-mode BIN. At that milestone, compare stopped, sleeping and working modes on the same console, BIOS, cart, route and image hash. Collect the executor signature, correctness result, VBlanks and join times. Label the physical result unknown until measured.

## Handoff deliverables

Commit the experiment record, minimal reproduction commands and any verified reusable code. Include one table per emulator with the A/B/C results and repeat range, one table for parity and presentation, and a verdict that names the workload and evidence tier. For a loss, identify the measured cost that outweighed the work removed. For a win, report the route-wide benefit and any regressions. Update the ledger, research log and relevant discovery or open question, push the completed task, and clean up large build/capture outputs per the operating contract.
