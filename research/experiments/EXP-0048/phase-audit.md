# SoR2 performance audit and alternative port plan

November 27, 2026. Proposal for consideration. The runtime under review is main at `66eaaef`. The target is one guest refresh per NTSC Saturn refresh with responsive controls, faithful gameplay, video and audio. The first decision concerns the USA release of SoR2 and one-player Stage 1.

## What the current approach has bought

The first five native sprite routines were worth keeping. In the crowded street they removed about 41% of host non-idle guest instructions and saved 1,165 Saturn-emulator step ticks per frame. The next 17 entries reversed that gain. A native caller can send a whole callee back through the interpreter. Those instructions can be counted inside the translated-code profiler slot. The most recent committed image fixes translated indirect calls and bus charging, but still uses this interpreter path. An active worktree is addressing it. Its performance needs its own image. [Frame measurements](README.md) · [Native-to-guest call implementation](../../../src/mdrt/m68k.c) · [Host counter definitions](../EXP-0047/README.md)

| SoR2 USA, full-cache Mednafen | Plain step + conversion | Five natives | 22 after translator fixes | Five-native speed | Savings still needed with five |
| --- | ---: | ---: | ---: | ---: | ---: |
| Street, frames 2401–3000 | 8,224 | 7,061 | 8,740 | 48.6% | 3,554 ticks/frame |
| Quieter fight, 6001–6600 | 5,158 | 4,430 | 5,860 | 76.8% | 923 |
| Alley, 8401–9000 | 7,927 | 6,784 | 8,357 | 50.6% | 3,277 |

**Confirmed, Saturn emulator.** These are unprofiled EXP-0048 figures. Speed is guest frames divided by elapsed VBlanks. The last column subtracts the 3,507-tick refresh budget. It is a minimum average saving. The pacing code can drop presentation, a dropped frame contributes zero to the conversion mean, and waiting or crossing a deadline can cost another refresh. The six-row report omits the count of dropped presentations. The 900 work-RAM checks compare each Saturn build with its own host configuration. They do not establish fidelity to the retail game. [Benchmark and pacing code](../../../saturn/port/main.c) · [EXP-0048](README.md)

**Modelled.** Holding measured conversion fixed leaves 2,808 ticks for the 6,362-tick street step and 3,002 for the 6,279-tick alley step. That requires 2.27× and 2.09× faster steps. If selected code becomes four times as fast, it must account for at least 74.5% and 69.6% of existing step time, respectively. The calculation is `(step + conversion − 3507) / (step × 0.75)`. Even free conversion leaves the street step 2,855 ticks over budget. These figures explain why a faster renderer, additional coverage, or a successful isolated function benchmark alone makes a poor investment test. [Five-routine microbenchmark](../EXP-0044/README.md) · [Route timing](README.md)

## What a fight costs on the SH-2

**Confirmed, Saturn emulator.** I rebuilt the five-native configuration and added start/stop readings of the Saturn free-running timer around four guest-code spans. The two cold boots of the instrumented image produced identical final screens and passed all 900 checks. Numbers below are FRT/128 ticks per guest frame, averaged over 600 frames. The object group is inside the gameplay update. The music interval includes its guest-side sound writes. Adding the four columns would double-count work.

| Window | Gameplay update | Of which, six-object group | Guest music driver | Animation and sprite pass | Whole step | Video conversion |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Crowded street | 3,273 | 1,691 | 1,192 | 456 | 6,413 | 699 |
| Quieter fight | 1,362 | 500 | 1,124 | 377 | 4,305 | 143 |
| Alley | 3,156 | 1,496 | 1,228 | 464 | 6,320 | 504 |

The gameplay span starts at `$007666`, after the display and wait routine returns, and ends at `$0076B0`, after the call at `$0076AC`. It includes both player-slot passes, the six-object dispatcher and several other callees. The six-object group accounts for roughly half its busy-scene cost. The sprite pass runs from `$020BDC` to its caller at `$001A20`. It already benefits from the five native routines. Even deleting the measured sprite work and all 699 conversion ticks would save only about 1,155 in the street. This makes another sprite-only rewrite a weak first bet.

The music span starts at `$040000` and ends at `$0007A0`, after the second driver call. It costs roughly the same across enemy counts. It includes sequencing work inside the guest CPU step that the separate end-of-frame Saturn SOUND timer misses. The first game's sound-driver census and the second game's sound-port counts alone could not have put a Saturn cost on that boundary. [SoR2 sound-driver identification](../EXP-0042/README.md) · [Benchmark timing boundaries](../../../saturn/port/main.c)

## Alternative to test

**Hypothesis.** Give the master SH-2 one native C function for the Stage 1 gameplay update and give the guest music driver an independently scheduled job. Keep the measured five-native drawing path and the existing VDP and SCSP output for the first comparison. Boot, menus and unported scenes can still use the current runtime. A scene transition must hand back live RAM and device state at a verified boundary. The unit of work becomes a playable update from input and prior state to new state and output requests.

**The investment limit is measurable.** On the instrumented street row, replacing the gameplay and music spans leaves `6413 + 699 − 3273 − 1192 = 2647` ticks of other work. The two replacements together may spend **860 master ticks/frame** before reaching the 3,507 average. The alley allowance is **1,067**. These are optimistic budgets, before any new synchronization, cache contention, presentation misses or audio-fidelity work. A fourfold gameplay speedup would cost about 818 ticks on the street, leaving only about 42 for master-side audio handoff and other added costs. Making *both* spans four times faster on the master still misses the street deadline by about 256 ticks. This arithmetic assumes the measured phases remain disjoint and other work keeps its cost. A separate host trace observed no overlap between gameplay and music in the three windows. The paired route benchmark decides the result.

1. **Give the running fix one fair comparison.** Time the repaired 22-entry build against a five-entry control built from the same revision, with identical ROM, route, compiler, transfer timing, cart, sound workload, pacing and full cache mode. Rank by whole-frame cost and elapsed VBlanks. Record interpreted time reached from native callers separately from translated execution. A repair that restores the earlier loss is valuable. Promote it as the main performance path only if measured savings plus a credible budget for the remaining work close the busy-scene gap.

2. **Prototype the native gameplay update on the crowded street.** Capture entry and exit at `$007666` and `$0076B0`, including the live register contract, touched work RAM, RNG, ordered device writes and audio requests. Start with a captured state and run fresh pad input through the candidate for 600 consecutive frames without reloading state. Keep the game's object layout, update order and collision arithmetic. Use ordinary C calls, local variables and per-object handlers inside the update. Materialize guest registers, flags and clocks only where a live caller or device observes them. Retain the validated native math where it applies. Instrument every fallback. For the measured slice, cover every reached handler, including indirect targets. Unsupported scenes may stay on the legacy path. Frame snapshots and pre-recorded outputs are development fixtures. Live input, hits, spawns, camera motion and changed inputs must work before the prototype counts as playable.

3. **Test the audio boundary independently.** Use the access-census harness on *SoR2's* two calls to identify shared RAM, status reads, Z80 handshakes and the order in which gameplay observes them. First compare the original driver running from a private state copy against the same requests on the host. If its observable interface can be represented by commands and replies, run it on the slave SH-2 with a bounded queue feeding the existing SCSP path. Preserve register timestamps, music/SFX priority and DAC requests. Include the cost of enabling the slave, cache visibility, bus contention, queue waits and any same-frame replies in the comparison. If gameplay needs synchronous answers and the handoff consumes the saving, keep the driver on the master for now and budget a native implementation from measured live events. Simply silencing the driver would invalidate this test. [Census implementation](../../../tools/mdrt/access_census.py) · [SCSP sequencer](../EXP-0031/README.md)

4. **Integrate before expanding.** Replay the 9,000-frame route on an uninstrumented build with both changes. Require at least 600 guest refreshes per 600 Saturn VBlanks in each sustained fight, accounting for the phase of the window boundaries. Record frames presented, extra dropped/repeated presentations versus the source, p95/p99 and worst frame cost, and the longest run of missed deadlines. Verify order and state of hits, health, RNG, spawns and camera, plus source-emulator pictures and audio events. Treat original lag as an observed property of a named frame. Compare a different input sequence as a guard against replay-specific behavior. Then take a single integrated A/B to the console with the same RAM cart. If the native update plus audio cannot fit the budget, measure the shortfall before widening the rewrite. A remaining few hundred ticks would justify a direct VDP1 sprite or VDP2 update experiment. A gap of thousands calls for locating more CPU work.

The renderer already emits VDP1 commands, but builds one normal sprite per source tile. If the integrated run needs it, test prepacking immutable multi-tile pieces at build or load time, preserving order, clipping, flips, palette and priority, with a separate path for dynamic art. A direct renderer must also preserve gameplay-visible side effects of the sprite routines. A second CPU or a different renderer earns only the *measured net* saving. [Current converter](../../../saturn/port/saturn_video.c) · [Sprite builder and side effects](../../../src/native/sor2/sor2_020d0e.c) · [Sega VDP1 manual](https://docs.exodusemulator.com/Archives/SSDDV1R1E/b/b01/hon/p003.htm)

**Scope and cost.** The collection's six retail payloads and planned hacks benefits from keeping the present runtime as a reference and compatibility path. A native scene must be bound to a known ROM revision and revalidated for patches that change behavior. SoR1's heavy special reached 829 VBlanks for 660 frames even though its ordinary route looked good. SoR3 has host sizing and a different sound profile, with no equivalent Saturn timing here. Reuse the method and hardware backends across titles and measure each game's update and audio boundaries separately. The 4 MiB cart holds the SoR2 ROM for this comparison. Stock-memory staging, cart wait states on hardware, two players, later stages and SoR2 DAC fidelity remain separate acceptance work. [SoR1 heavy route](../EXP-0035/heavy.md) · [SoR2 and SoR3 sizing](../EXP-0042/README.md) · [Collection architecture](../../../docs/architecture.md)

## Experiment record

**Prediction.** The whole Stage 1 gameplay update costs substantially more master time than the five-native sprite pass, and the guest music calls have a measurable cost beyond the end-of-frame sound slot. Qualification as a candidate for replacement depends on the combined route budget above.

**Setup.** Stock Mednafen 1.32.1, isolated quiet profile, full SH-2 cache emulation, 4 MiB extended RAM cartridge, NTSC-U, cold boots, host speaker output off. The sound CPU and guest sound workload run in the image. ROM SHA-256 `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`. Stock route, frames numbered from 1 after port reset. The build uses the port at `294f8ca` with `src/native` from `9ccf8f8`, the original five-entry check table, transfer timing, slave off and the Yaul image pinned in that build script. All generated files belong in a fresh ignored build directory. The reconstructed control is a different binary from the historical five-entry image. The paired control below measures that difference and instrumentation overhead.

From the project root, the following commands build the control, then apply only the measurement patch and build the timed image. Each build prints its own build directory. Supply that path as the first argument to the run command.

```sh
root=$PWD
audit=$(mktemp -d "$root/build/sor2-audit.XXXXXX")
git archive 294f8ca | tar -x -C "$audit"
mv "$audit/src/native" "$audit/native-before-selection"
git archive 9ccf8f8 src/native | tar -x -C "$audit"
mkdir "$audit/local"
ln -s "$root/local/inputs" "$audit/local/inputs"
ln -s "$root/.venv" "$audit/.venv"
cd "$audit"
export GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1
export TIMING=transfer PORT_SSHOFF=1 NATIVES=1
saturn/port/build.sh
patch -p1 < "$root/research/experiments/EXP-0048/phase-audit.patch"
saturn/port/build.sh
```

```sh
# From the original project root, once for the control and twice for the timed build
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full' \
  tools/saturn/run_bench.sh "$control_build" "$audit/measure" control 290
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -qtrecord.h_double_threshold 0 -qtrecord.w_double_threshold 0' \
  tools/saturn/run_bench.sh "$timed_build" "$audit/measure" timed 260
```

| Image | BIN SHA-256 | Street / quieter fight / alley step ticks | VBlanks per 600 frames |
| --- | --- | --- | --- |
| Paired five-native control | `b47241de9fc245a4bbb2dcab63af6b2c9344eb7a2d44feba2601d71ea001cc6c` | 6,370 / 4,287 / 6,286 | 1,235 / 782 / 1,187 |
| Four measured spans | `ffbb5233279c234b4bd692187bfa43a4b612b5c356c287b109720721f2ba581d` | 6,413 / 4,305 / 6,320 | 1,243 / 784 / 1,192 |

Both configurations finished at work RAM `6D9DCD9E`. Adding the timers changed whole-step means by 18–43 ticks per frame. The two timed report PNGs have identical SHA-256 `8743e6eabf05978deac09d52725d35772d7000f5e970e1976fef0016c1281a46`. A preliminary image timing just draw, group and music also repeated identically. Final screens and build logs are retained under `local/mdrt/exp48/phase-audit/`.

**Measurement limits.** The timer runs from translated block entry to the specified return or continuation, inclusive of callees and interruptions. The display shows starts and same-step completions. For gameplay and group, all 599 / 600 / 599 starts completed. For music, all 600 in every window completed. Draw completed 598 / 600 / 598 out of 599 / 600 / 599, omitting one cross-frame span in each busy window. Means use all 600 guest frames. They give a budget for design and include the effects of instrumentation and code placement. The full-cache configuration tracked one earlier SoR1 hardware build reasonably well for step time and underpriced video conversion. Physical SoR2, its cartridge access time and the net benefit of the proposed design are **Unknown**. [Instrumentation patch](phase-audit.patch) · [Hardware calibration](../EXP-0035/README.md)
