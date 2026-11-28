# SoR2 on the Saturn: speed and quality plan

2026-11-28. Goal: the second game runs at full speed, with a correct picture
and sound, everywhere in the game, before any more console playtesting.
Problems are found by automated whole-game coverage on the host and in
Mednafen, not by play.

**Amended 2026-11-28 after console milestone 1 and the B1 batch:** no more
console runs or play sessions until the Mednafen measurements below show
full speed. Colin's words: "I refuse to test on hardware until you are
convinced the image will play at full speed." Console milestone 2 is
dropped. The next hardware build is the playtest build, and it waits for
the gate in Part E. Mednafen with full cache emulation predicts the console
to within about 2% (EXP-0064's route frames, D-059's HW-COST rows), so the
gate is measured there. Checks that only the console can make, such as the
sound clock's 2^31 crossing (EXP-0065), ride along with that build.

Sources: the surveys of 2026-11-28 (video path, sound path, memory layout)
and EXP-0053 to EXP-0060. Labels follow the
[research protocol](../../research_protocol.md): what is marked Hypothesis
below is a lead from reading the code, not yet measured.

## Where things stand

- Speed is decided by two things, and both were trained on short scripted
  routes: the translation profile (68000 code outside it runs on the
  interpreter, 5–10 times slower) and the native routines (each covers the
  cases the routes reached and hands the rest back). Every new area found
  by play so far (Jack, the lounge, the boss) was slow for that reason, and
  two hand-back paths hid hangs (EXP-0059, EXP-0060).
- On the routes measured, Mednafen full-cache emulation is within 2% of the
  console for game logic; the console's video conversion takes 1.3–1.6
  times Mednafen's (EXP-0053, EXP-0058, EXP-0059). With EXP-0060's profile
  every measured Stage 1 window runs at 97–100% speed in Mednafen.
- High WRAM has 10 KiB left in the benchmark image (32 KiB in free play).
  More translated code or natives need room first.

## Part A. Whole-game coverage bot (first)

The route search of EXP-0057 already plays Stage 1 unaided. Extend it into a
coverage harness:

1. **Reach everywhere quickly.** Host-only runs may hold the player's life
   (`$FFEF80`) and lives (`$FFEF82`) every frame, so the bot is not stopped
   by difficulty; scoring follows the spawn script (`$FFFCD2`), the stage
   (`$FFFC42`) and section (`$FFFC44`), and enemy life including bosses'
   extra bars (`+$82`). Stages 1–8 with Axel first, then the other three
   characters and two players.
2. **Vary the play.** Each stage is played several times with different
   input mixes: walking in all directions, combos, jump attacks, specials,
   grabs and throws, weapons, getting hit, dying and continuing.
3. **Check every run automatically.**
   - Guest CPU faults, including 68000 code inside a native call that waits
     for a frame (the instrumented core of EXP-0060 names the native).
   - Native against plain interpreter, every frame (native_parity.sh).
   - The host against Genesis Plus GX (tools/genesis/step_core.c) on work
     RAM and pictures, where the runs can be kept in step.
   Every failure becomes a saved reproducer route, then a fix.
4. **Outputs.** A whole-game set of traces (for the profile, Part B2), a
   ranking of 68000 routines by executed instructions across the game (for
   natives, B4), and benchmark routes per stage for Mednafen and the
   console (Part F).

## Part B. Runtime efficiency

In order of expected value; each step is measured in Mednafen on the
per-stage routes and kept only if it helps.

- **B1. Room in High WRAM.** Translated code is emitted hottest first and
  called through one pointer table, so the cold tail can move to Low WRAM
  (about 960 KiB free at run time in the second game), loaded from a disc
  file at boot like the cartridge image. Mednafen puts cold-fetch code there
  at about 8 SH-2 cycles an instruction against 1.9 in High WRAM, and hot
  cached code at 1.0 anywhere (EXP-0035), so only rarely run code goes
  there. Measure the console's fetch cost with the existing HW-COST image
  first. The 4 MiB cartridge's free 2 MiB is a second option once measured.
- **B2. Whole-game translation profile.** Build the profile from the bot's
  play of every stage instead of single routes, and spend the budget by
  weight rather than instruction count. EXP-0060 showed what route-trained
  profiles miss: the code after a native hand-off ran interpreted until the
  profile included it (Jack's window 4,380 → 2,920 step ticks).
- **B3. Cheaper translated code.** About 55–60 bytes of SH-2 code per 68000
  instruction today. Candidates: one shared slow-path stub per region
  instead of one per memory access; flag liveness across blocks, not only
  within a run; keeping 68000 registers in SH-2 registers across helper
  calls; `-Os` for the cold tail only (whole-file `-Os` was 11% smaller but
  4.5–12% slower).
- **B4. Natives by measured cost.** Rewrite the routines that dominate the
  whole-game ranking in batches (enemy AI and attack handlers, player attack
  states, bosses), each proven against the original with the replay harness
  and whole-route parity. Add a static check to the build: no native path
  that runs 68000 code inside its call (`nat_call`, `nat_tail`, a C-called
  hand-back) can reach a frame wait (`$001A18`, `$001A5E`).
- **B5. The interpreter's step slot.** About 450 ticks a frame for about 60
  interpreted instructions in Jack's window (EXP-0058). Find the per-step
  overhead and cut it; whatever coverage misses lands here.
- **B6. Video conversion.** 1.3–1.6 times Mednafen's cost on the console.
  Options: fewer and wider VDP writes; the slave SH-2 (EXP-0055 found that
  a running slave costs the master 11% in Mednafen, so the console A/B of
  a stopped against a sleeping slave decides it). This work is shared with
  Part C, which changes when conversion writes.

## Part C. Picture faults

Both console symptoms fit one design fact (Hypothesis): each frame's
conversion writes Saturn video memory directly from the CPU while the
screen is being drawn (usually around lines 90–210), and only the VDP1
framebuffer and the VDP2 scroll registers are double-buffered. Late frames
make it start at any beam position, and the console converts more slowly.

- **Wrong sprite tiles for a frame.** VDP1 character RAM is rewritten
  before the new sprite list replaces the old one, so VDP1 can draw the old
  pose's layout with the new pose's pixels (saturn_video.c:326-332, 856,
  879-882). Fix: two VDP1 tile stores (VDP1 VRAM has room), the new list
  pointing at the store just written, flipped with the list.
- **Horizontal line distortion.** Line scroll tables are written mid-screen
  while the high-priority plane's scroll and all vertical scroll wait for
  VBlank, so for one refresh the lines below the beam disagree
  (saturn_video.c:645-689); maps and tiles also change mid-screen. Fix: two
  line scroll tables flipped by register at VBlank with the rest of the
  scroll state; plane maps double-buffered the same way; tile and CRAM
  changes queued and written in VBlank (SCU DMA at VBlank-in).
- **Checks.**
  - Deterministic conversion errors: per-frame comparison of host pictures
    (md_render.c) against Mednafen frames in lockstep, with colour
    normalisation and the known design differences masked.
  - Timing faults, which Mednafen does not reproduce: the benchmark report
    counts frames whose conversion crossed a VBlank or wrote during
    display, and the VDP2 line counter at tile upload and list hand-over,
    so a console run measures them.
  - `BENCH_VERIFY`'s per-frame video digest made part of the routine check
    (it has been printing its starting value).

## Part D. Sound faults

- **Voices and cries cut short.** The likely cause (Hypothesis, from the
  driver code): the real Z80 keeps `$A01FF6` nonzero while a sample of index
  5 or above plays (all banked voices and cries), and the game holds back
  music drum requests while it is set (`$FFA52D`, sor2_snd.c:139-150,
  sor2_snd_dac.c:351). The port never sets it, so the next drum note
  replaces the voice; how far into the voice depends on the beat, so the
  cut is intermittent. Fix: model `$A01FF6` from the DAC model's play
  timeline on the host and on the Saturn. Check against Genesis Plus GX
  states frame by frame: no drum request while the reference's flag is
  set, each sample's length within a frame, `$FFA52D` equal.
- **Preempted samples losing up to a frame of tail.** Run the DAC model up
  to the request time before switching samples (host and sound CPU).
- **Tearing during slowdown.** The audio timeline is steered to a lead of
  1,800 samples; below 400 it jumps forward (a held-value gap), above 3,300
  it jumps back (dropping decoded audio), and a six-refresh catch-up is
  more debt than the jumps allow for, so slowdown produces gaps and skips.
  Fixes: resume targets sized to the catch-up debt, the sound CPU's drain
  loop watching the clock, the SH-2 reading back the actual fill position,
  and the jump, drop and underrun counters in the benchmark report. The
  main cure is Part B: no slowdown, no jumps.
- **Banked samples play about 5% fast** (Z80 ROM-window waits, EXP-0054):
  adjust the playback rate.

## Part E. Order and milestones

1. Part A, Stage 1: bot with life held, fault and parity checks, Stage 1
   played many ways. Fix what it finds. In parallel the voice fix (D1), which
   is small and independent.
2. Part C fixes and checks for Stage 1 (sprite tile double-buffering, scroll
   and map commit at VBlank, the console timing counters). **Console
   milestone 1:** one Stage 1 benchmark image run on the console, photo of
   the report.
3. B1 memory, then B2 whole-game profile as the bot reaches each stage.
4. Bot stages 2–8; B4 native batches by the whole-game ranking; B3 and B5
   as the measurements direct.
5. D3 sound pacing, B6 conversion.
6. **The full-speed gate**, measured in Mednafen 1.32.1 with `-ss.dbg_cem
   full` on bot routes covering stages 1–8 in each play style:
   - every route passes its checks with no fault;
   - every window uses one refresh per frame (frames = refreshes) outside
     the stage-load and stage-end transitions the original also stalls in;
   - mean step + conversion at most 3,400 ticks a frame in every window
     (3% under the 3,507-tick budget, covering the console's 2%), and no
     frame in play over the budget by more than the pacing catch-up
     absorbs.
7. Only then a build for playtesting, for feel rather than fault finding.

Each step is an experiment with a record, committed and pushed, under the
usage limits (check before dispatching agents; stop before the limits).
