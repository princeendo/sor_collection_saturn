# EXP-0034 — First console run of the port

PORT-001, 2026-11-26. Route benchmark and playable run on the console by
Colin (Satiator).

## Images

Built from commit `65eb246` and packaged in the ignored folder
`build/hardware-port-65eb246/`. Both carry the cartridge image, so they stay
out of version control.

| Image | Folder | CUE SHA-256 | BIN SHA-256 |
| --- | --- | --- | --- |
| Playable | `sor1-play/` | `4a097f6e…3d6712` | `3d3d704e7d8ed895d13034a5ca0a00c5c25202ddec6b58e693c82a324323c27a` |
| Route benchmark | `sor1-bench/` | `93e3a277…0694b9f` | `ebbb003aace4014d9a7e8370634b98e10bcb60bac0ded4afa4fe8e70fc3cda67` |

- **Playable.** This is the same build as EXP-0033's: its BIN hash matches.
- **Route benchmark.** It is built with `PORT_BENCH=1 BENCH_PACED=1
  BENCH_COMBAT=1` and **without `BENCH_DUMP`**, because the dump writes over
  the console's internal backup RAM.
  - In Mednafen (raw `local/mdrt/hw1/raw/nodump.84S8qX`) it finished with
    the reference digests (`20D29C91`, `61F5428E`, 0 bad tiles).
  - Every window had as many VBlanks as frames, with the same step times as
    EXP-0033.
  - Backup RAM was untouched: only the BIOS format header was present.

## What to record

Besides the [hardware acceptance](../../../docs/hardware_acceptance.md)
fields (model, region, Satiator firmware, cartridge):

**Route benchmark.** It runs by itself, about 45 s after boot. Photograph
the final table.
- Did it reach the table?
  - **WRAM `20D29C91`, VDP2 `61F5428E`, tiles bad 0:** the emulated game
    ran identically on the console.
  - **The VB column against FRAMES (360, 740, 820, 660):** equal means 100%
    speed. A higher VB count means slowdown.
  - **STEP/F and MAX:** the console's emulation cost, against Mednafen's
    1,354 / 1,475 / 1,500 / 1,655.
- Listen during the run:
  - Music present?
  - Drums present and in time?
  - Any crackles, stutters or dropouts, above all in the final combat
    section?

**Playable.**
- **Opening narration:** music starts about 18 s after power-on in Mednafen.
- **Title, then Stage 1, played for a minute or two with port 1:**
  - Does movement feel smooth or slow?
  - Is the picture right?
- **Sound:**
  - music tempo and pitch;
  - drums in time with the bass;
  - effects (punches, pickups);
  - any noise, hanging notes or silence.

## What it tests

- The emulation and frame pacing on real SH-2 timing.
- The sound CPU's sequencer:
  - its clock (slot 29 at OCT 7 with LEA `0xFFFF`, read from the slot
    monitor);
  - its load: up to 40% of the 68000 on mdrt's core, with no wait states.
- Sound RAM traffic from both processors over the B-bus.
- Silence or a wrong tempo would point to the clock or the sound CPU
  start-up. Crackling drums under load would point to the 68000 falling
  behind.

## Result: route benchmark on the console

Colin's photo of the final table (untracked copy:
`local/mdrt/exp34/photos/bench-console.jpg`), against Mednafen:

| Window | Step/F console | Step/F Mednafen | Max | Conv/F | VB / frames |
| --- | ---: | ---: | ---: | ---: | --- |
| boot | 1,836 | 1,354 | 9,630 | 93 | 359 / 360 |
| title | 2,237 | 1,475 | 8,540 | 124 | **747 / 740** |
| stage1 | 2,185 | 1,500 | 11,479 | 103 | 820 / 820 |
| combat | 2,526 | 1,655 | 5,926 | 161 | 660 / 660 |

| Total | Console | Mednafen and host |
| --- | --- | --- |
| Instructions | **30,183,287** | 29,947,588 |
| Cycles | 330,144,578 | 330,144,588 |
| Work RAM digest | **`36489A04`** | `20D29C91` |
| VDP2 map digest | `61F5428E` | `61F5428E` |
| Tile store mismatches | 0 | 0 |

- **It ran to the end.** Boot, Stage 1 and combat kept one refresh per
  frame. Title took 747 refreshes for 740 frames (99%).
- **The master SH-2 is slower than Mednafen's model:** 36–53% more ticks per
  frame. Combat still fits the 3,507-tick budget.
- **The emulation diverged.** It ran the same emulated cycles, but 235,699
  more 68000 instructions (+0.8%) and ended with a different work RAM
  digest. The final frame's VDP2 maps and the tile store matched.
  - The game took a different path somewhere, perhaps more idle-loop
    iterations.
  - Something on the console fed the emulation an input that Mednafen's
    run did not.
- **Ruled out so far:**
  - **Uninitialized RAM.** Yaul's crt0 zeroes `.bss`; `md_system_init`
    clears work RAM, the system state and the VRAM copy in Low WRAM.
  - **A damaged cartridge image.** The 16-bit ROM checksum passed, or the
    port would have stopped at a magenta screen.
- **Still open:**
  - The region the port read from pad 1's L button at boot (Japanese mode
    changes the region register).
  - Cache or DMA behaviour that Mednafen does not reproduce.

## Diagnostic images

`BENCH_CHECK=1` adds a checksum of the work RAM every 10 frames (258
checks), compared with the host route's (`tools/saturn/bench_check.py` on
`run_mdrt --wram-trace`; the host's last frame gives `20D29C91`). The final
screen adds the region register, the number of checks, and either `ALL OK`
or the count of bad checks with the first bad frame and both checksums.

Packaged in `build/hardware-check/`:

| Folder | Build | BIN SHA-256 | Mednafen |
| --- | --- | --- | --- |
| `SOR1-CHECK` | paced, as the route benchmark | `b28d12201963156d0f758b941073567559e73c326aa38546fa073af68e316342` | region A0, 258 checks, all OK |
| `SOR1-CHECK-FREE` | unpaced: frames run back to back | `4e2f596369112b0524d313d85e4e9be7f43096265685fcdc21fb3ea2322a7acd` | region A0, 258 checks, all OK (before the screen layout change) |

- **Bad at frame 10:** the divergence starts at boot, for example from the
  region.
- **First bad check later:** it brackets the divergence to 10 frames.
- **Paced bad, unpaced good:** the divergence depends on timing.

## Result: playable on the console

Colin's report:
- **No sound at all**, in the game or in the menu's sound test.
- **Slowdown** when the police car's bazooka special attack fires (button
  A), and at other points of play.

**Sound.** In this build every SCSP register change after start-up goes
through the sound CPU's queue (EXP-0031), applied when the sequencer's clock
reaches its time. That includes the FM slots, the PSG levels and the DAC
slot's send level. If the 68000 never starts, or its clock (the slot monitor
of the OCT 7 clock slot, only checked in Mednafen) does not advance,
everything stays silent. The SCSP's output itself worked on this console in
SYS-001.

**Speed.** This matches the route benchmark: the master SH-2 needs 36–53%
more time per frame than in Mednafen, so heavy frames run over.

## Sound check images

Added to `build/hardware-check/`:

| Folder | Image | BIN SHA-256 |
| --- | --- | --- |
| `SOUND-CHK` | the standalone player (EXP-0029 window) as a sound check | `fb91328ccc2a4f413ff1f4eee78e378d5ae5129c1ed553ce390796e02069728a` |
| `SOR1-EXP30` | the EXP-0030 playable (commit `27d412d`): register writes from the SH-2, no sound CPU | `008242d4085bcbc4de8ded10b8a0bdc45ab9f1b3ca8411ad12db33c6865422e9` (as recorded in EXP-0030) |

**`SOUND-CHK`** first plays a one-second 440 Hz tone, written by the SH-2
straight to slot 0. It then starts the sound CPU and plays 13 s of combat
music, showing every half second:
- `RUNNING`: `5351` once the 68000 runs;
- `NOW`: its published clock, which should keep changing;
- `REG Q` and `DAC Q`: queue read/write positions, equal when drained;
- `MONITOR`: the raw slot monitor word;
- `DROPPED`: writes given up on a full queue.

In Mednafen it played the tone and the music. At frame 240 it showed
`RUNNING 5351`, `NOW EC40`, `REG Q 01B/01B`, `DAC Q BA/B9` and
`MONITOR 0100`.

What the results would mean:
- **Tone heard, music silent and `RUNNING` not `5351`:** the 68000 does
  not start.
- **`RUNNING 5351` but `NOW` stuck:** the clock (the slot monitor) does not
  work on hardware.
- **`NOW` advancing and `REG Q` drained but silence:** the writes land and
  the problem is elsewhere.
- **`SOR1-EXP30` with sound:** the translation works on the console and the
  sound CPU path is at fault.

## Results: diagnostics on the console

**`SOR1-EXP30` has sound** (Colin). The YM2612-to-SCSP translation works on
the console when the SH-2 writes the registers itself. The fault is in the
sound CPU path (EXP-0031 on).

**`SOUND-CHK`** (photo `local/mdrt/exp34/photos/sound-chk-console.webp`) at
frame 540 showed:
- `RUNNING 5351`: the 68000 starts.
- `NOW 3A60`.
- `REG Q 1D0/1DD`: 13 entries waiting.
- `DAC Q 7B/79`: 254 entries waiting, the queue nearly full. Mednafen had 1
  waiting at frame 240.
- `MONITOR 0180`, `DROPPED 0`.

The 68000 runs, but far slower than in Mednafen. A 68000 that polls its
clock less than every 512 samples misses wraps, and its timed register writes
then come late or not at all.

**`SOR1-CHECK`, paced** (photo `check-paced-console.webp`):
- Exactly the reference: `INSNS 29947588`, `CYCLES 330144588`,
  `WRAM 20D29C91`, `REGION A0`, all 258 checks OK.
- Speed: VB 360, 751, 826 and 660 for 360, 740, 820 and 660 frames.
- Step/F: 1,820, 2,229, 2,270 and 2,657.

The first console bench's different work RAM did not repeat. Either
something read as pad 1's L button at that boot (Japanese mode), or the
divergence depends on timing; the unpaced run may tell.

**`SOUND-CHK` sound** (Colin): the direct tone played, and the music played
but sounded off, which fits a 68000 running behind.

**`SOR1-CHECK-FREE`, unpaced** (photo `check-free-console.webp`):
- Also exactly the reference: `INSNS 29947588`, `WRAM 20D29C91`,
  `REGION A0`, all 258 checks OK.
- VB 377, 881, 953 and 769 for 360, 740, 820 and 660 frames: unpaced,
  every frame waits for its display.
- Step/F 1,833, 2,235, 2,276 and 2,656, as when paced.

Both checks matched. The first bench's divergence has not repeated, paced or
not. The likeliest cause is pad 1's L button read as held at that boot
(Japanese mode); a rare timing race is not ruled out.

## Sound CPU measurements

`SOUND-CHK2` (`build/hardware-check/SOUND-CHK2`, BIN SHA-256 below) adds a
loop-pass counter to the 68000 program and, after the music, measures:
- main loop passes and the published clock over 60 VBlanks while idle;
- the same while decoding a synthetic delay-1 sample, timed by the FRT,
  giving 68000 cycles per decoded write and the clock against true time.

In Mednafen:
- **Idle:** 21,045 passes; clock 44,224 (true 44,225).
- **Decoding:** 4,164 writes in 15,604 ticks, 201 cycles per write; 70
  passes; clock 3,264 against 3,279 true.

BIN SHA-256 `150665982b002297e06e088c79fbb94590a74921f98277caaeea9449705fb5f2`.

## Result: sound CPU measured on the console

Frames from Colin's video of `SOUND-CHK2`
(`local/mdrt/exp34/video/`, from `PXL_20261126_173159508.mp4`):

| Measure | Console | Mednafen |
| --- | ---: | ---: |
| Idle loop passes in 60 VBlanks | 19,456 | 21,045 |
| Clock, idle (true 44,225) | 44,224 | 44,224 |
| Decoded writes | 4,164 | 4,164 |
| FRT ticks for them | 18,431 | 15,604 |
| 68000 cycles per write | **238** | 201 |
| Clock while decoding (true) | 3,872 (3,873) | 3,264 (3,279) |

- **The sound CPU is fit for the work.** It is only 8–18% slower than in
  Mednafen, and its clock keeps true time while idle and while decoding.
  The game's busiest sample (about 288 writes a frame) would take about 36%
  of it.
- **The `DAC Q` reading was misread.** A read index one past the write
  index (a full queue) also appears in Mednafen: the standalone player
  queues every DAC sample as a value entry, and the queue stays full. The
  game queues one release a frame instead.
- The phone's audio is too faint to compare with Mednafen's recording.

## Suspected cause of the silent game

SNDOFF and SNDON are SMPC commands. Yaul's `smpc_smc_call` waits for the
SMPC to be free, then writes the command register, with a window between the
two.

In the port, the VBlank-out handler issues the peripheral INTBACK every
frame. `user_init` installs it before `saturn_sound_init` sends
SNDOFF/SNDON. The sound player has no INTBACK.

A lost SNDON would leave the 68000 stopped. Every SCSP change after start-up
would then wait in its queue forever, which is silence. Mednafen's SMPC
timing may hide the collision.

## Change: start the sound CPU before the INTBACK, and confirm it runs

- `saturn_sound_start` sends SNDOFF, sets up the SCSP and the sequencer,
  sends SNDON, then waits up to about 0.1 s for the sequencer's running word
  (`5351`). It retries up to four times and returns the tries it took, or 0.
- `main` calls it before installing the VBlank-out handler, and connects the
  emulated system with `saturn_sound_connect` after `md_system_init`.
- The playable shows one second of red at boot if the sound CPU never
  started.
- The route benchmark's final screen adds:
  - `SOUND` (running word) and `TRIES`;
  - `NOW`;
  - the register queue (`RQ`) and DAC queue (`DQ`) read/write positions.

In Mednafen the benchmark (`build/hardware-check/SOR1-BENCH2`, paced, with
checks) showed `SOUND 5351 TRIES 1`, with both queues drained. All 258
checks were OK, at the same speed, and sound ran through the route.

| Folder | Image | BIN SHA-256 |
| --- | --- | --- |
| `SOR1-BENCH2` | route benchmark with checks and sound status | `a9b691694b6dbab3ddecca36d641e1c5450e8b5f4c6975c3e8c669f4cf36bedf` |
| `SOR1-PLAY2` | playable | `1221b05e802ebe887c576d1e791e8e63f95fc0e3df3a33612ea788018117c7ad` |

## Results: `SOR1-BENCH2` and `SOR1-PLAY2` on the console

**`SOR1-BENCH2`** (photo `local/mdrt/exp34/photos/bench2-console.webp`):
- **Sound played.** The final screen showed `SOUND 5351 TRIES 2`: the
  first SNDON did not bring the sequencer up within 0.1 s, and the second
  did.
- **Queues drained:** `RQ 35F/35F`, `DQ BB/BB`.
- **At the end it looped a short fragment.** Nothing refills the DAC ring
  once the route stops, so the SCSP replays its last 93 ms (Mednafen does
  the same).
- Speed: VB 360, 751, 820 and 660; Colin noticed slowdown in the level.
- **The emulation diverged again:**
  - `INSNS 30202147`, `CYCLES 330144578`, `WRAM 100830FF`, `REGION A0`;
  - first bad check at frame **1230**, 130 bad;
  - `CHECKS 259`, one more than there are checkpoints. The bench's own
    `frame / 10` and `frame % 10` arithmetic came out wrong once.

**`SOR1-PLAY2`** (video `PXL_20261126_175115969.mp4`, frames and audio in
`local/mdrt/exp34/video-play2/`):
- No red screen at boot: the sound CPU started.
- The video's audio rises from about 37–40 dB (room) to 48–54 dB from the
  opening narration on, through the title, character select and Stage 1.
- **The game has sound.** Starting the sound CPU before the INTBACK, with
  retries, fixed the silence.

## Cause of the divergence: MACH/MACL across SCU interrupts

Yaul registers its SCU interrupt handlers (VBlank-in, VBlank-out, SMPC,
DMA) through the BIOS `SYS_SETSINT` service at `0x06000300`.

The BIOS dispatcher for vectors `0x40`–`0x5F` (`sega_101.bin`
`0x0EF4`–`0x0F4A`) saves r0–r7, PR and GBR, calls the handler from its table
at `0x06000900` as a subroutine, and returns with `rte`. **It does not save
MACH/MACL.**

GCC treats MACH/MACL as call-clobbered, and Yaul's handlers multiply:
- `__vblank_in_handler`;
- the VDP1 sync-mode VBlank handlers;
- `peripheral_alloc`.

An interrupt between a multiply (`mul.l`, `dmulu.l`) and the `sts` that
reads its result hands the interrupted code a wrong value. The emulated
68000's multiplies, address arithmetic and the bench's counters are all
exposed. That fits a divergence that strikes at random on the console (two
runs in five) but never under Mednafen's timing.

**Fix (main.c).** `scu_ihr_guard` replaces each entry of the BIOS table
with a wrapper that saves MACH/MACL (in r8 and r9), calls the original
handler and restores them. It checks the table at the start of `main`,
after the VBlank handlers are installed, and every route span or game frame,
so handlers registered later are wrapped too.

The benchmark also silences the SCSP when it finishes
(`saturn_sound_stop`).

In Mednafen, `SOR1-BENCH3`:
- the reference result (`WRAM 20D29C91`, all 258 checks OK);
- `SOUND 5351 TRIES 1`;
- silence after the route.

| Folder | Image | BIN SHA-256 |
| --- | --- | --- |
| `SOR1-BENCH3` | route benchmark: checks, sound status, MACH/MACL guard | `2e9fd8dcc45a52bde60b53c5ae7a2a6fde7263ceaf11e71f7811ba8eb79cb74d` |
| `SOR1-PLAY3` | playable with the guard | `82077db91d07ffa955f68338a5222860fac48412265d89dcfbc7c9368834309a` |

Since the divergence struck in two of five console runs, `SOR1-BENCH3`
needs several runs before the fix counts as confirmed.

## Results: `SOR1-BENCH3` and `SOR1-PLAY3` on the console

Three cold boots of `SOR1-BENCH3` (photos
`local/mdrt/exp34/photos/bench3-console-{1,2,3}.webp`):

| Run | INSNS | CYCLES | WRAM | Checks | Sound | VB (360/740/820/660) | Step/F combat |
| --- | --- | --- | --- | --- | --- | --- | ---: |
| 1 | 29,947,588 | 330,144,588 | `20D29C91` | 258, all OK | `5351`, tries 2 | 360/752/826/660 | 2,664 |
| 2 | 29,947,588 | 330,144,588 | `20D29C91` | 258, all OK | `5351`, tries 2 | 360/752/826/661 | 2,665 |
| 3 | 29,947,588 | 330,144,588 | `20D29C91` | 258, all OK | `5351`, tries 2 | 360/752/826/661 | 2,664 |

- **The emulation matched the reference in all three runs.** Before the
  guard, two of five console runs diverged. The MACH/MACL guard is
  confirmed as far as three runs can show.
- **The sound CPU started on the second try every time.** The first try
  does not report the sequencer running within 0.1 s; it may only need
  longer.
- **Speed:**
  - combat averages 2,664 ticks per frame on the console, against 1,651 in
    Mednafen;
  - the heaviest frames take 6,380–11,777 ticks, against a 3,507-tick
    budget;
  - the title runs 12 refreshes behind, and Stage 1 6.

**`SOR1-PLAY3`** (Colin): it started well. As the level went on, the sound
drifted off and the slowdown became very noticeable.
- On a Mega Drive the sound driver keeps time while the game lags; here the
  whole emulated console slows, so the music slows with it and the DAC
  pacing jumps.
- The remaining problem is master SH-2 speed on the console: Mednafen
  underestimates its cost per frame by about 60%.

## Profiling bench

`SOR1-PROF` (`build/hardware-check/SOR1-PROF`, BIN SHA-256
`adc07fa972060d207f58d7e3d31d77b3cbdf19faa5402a0420f4a565b87d6aba`) is
the route benchmark built with `MDRT_PROFILE=1`. Two slots are new:
- `SOUND`: the port's per-frame sound flush;
- `SNDW`: its sound write callback, inside `RUN`.

The final screen shows ticks per frame for the combat window.

In Mednafen (raw `local/mdrt/exp34/raw/prof.V3P8XY`):

| Slot | Ticks per combat frame |
| --- | ---: |
| FRAME (`md_system_step_frame`) | 1,635 |
| RUN (`m68k_run`) | 1,621 |
| AOT (translated code, VDP and sound writes included) | 1,493 |
| VDPW (VDP port writes) | 122 |
| STEP (interpreted) | 56 |
| IDLE | 36 |
| IRQ | 5 |
| SOUND | 68 |
| SNDW | 30 |

About 90% of a combat frame is the game's own code, translated to SH-2.
That code is 736 KiB of `.text`, against the SH-2's 4 KiB cache. The first
suspect for the console's extra 60% is instruction cache misses, which
Mednafen may undercount.

The EXP-0012 WRAM timing diagnostic no longer builds: `aot_w16` gained a
cycle argument. It is left for later.

## Result: `SOR1-PROF` on the console

**Saturn hardware.** Colin's photo of the final screen (untracked copy:
`local/mdrt/exp34/photos/prof-console.jpg`), against Mednafen's
(`local/mdrt/exp34/raw/prof.V3P8XY/report.png`). One cold boot.

- **Emulation exact:** `WRAM 20D29C91`, `INSNS 29947588`. This is the
  fourth exact console run in four since the MACH/MACL guard.
- **Sound CPU:** `SOUND 5351 TRIES 2`, as in every console run.

| Window | Step/F console | Mednafen | Ratio | Max console | Mednafen | Conv/F console | Mednafen | VB / frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| boot | 1,965 | 1,438 | 1.37 | 10,151 | 6,750 | 93 | 73 | 359 / 360 |
| title | 2,357 | 1,555 | 1.52 | 9,006 | 6,248 | 127 | 73 | 750 / 740 |
| stage1 | 2,393 | 1,568 | 1.53 | 11,939 | 7,249 | 103 | 62 | 828 / 820 |
| combat | 2,746 | 1,704 | 1.61 | 6,562 | 4,172 | 160 | 102 | 661 / 660 |

Mednafen kept one VBlank per frame in the three later windows (359, 740,
820, 660). The profiled build's step time is 82 ticks above `SOR1-BENCH3`'s
on the console (2,664) and 53 above it in Mednafen (1,651).

Profile slots, ticks per combat frame:

| Slot | Console | Mednafen | Ratio | Extra ticks |
| --- | ---: | ---: | ---: | ---: |
| FRAME | 2,653 | 1,635 | 1.62 | 1,018 |
| RUN | 2,628 | 1,621 | 1.62 | 1,007 |
| AOT, VDP and sound writes included | 2,419 | 1,493 | 1.62 | 926 |
| AOT less VDPW and SNDW | 2,234 | 1,341 | 1.67 | 893 |
| STEP (interpreted) | 93 | 56 | 1.66 | 37 |
| IDLE | 59 | 36 | 1.64 | 23 |
| IRQ | 11 | 5 | 2.2 | 6 |
| VDPW | 147 | 122 | 1.20 | 25 |
| SOUND (per-frame flush) | 90 | 68 | 1.32 | 22 |
| SNDW | 38 | 30 | 1.27 | 8 |

"AOT less VDPW and SNDW" assumes both run inside translated code; the few
made from interpreted instructions are not separated.

- **The translated game code carries the loss.** 893 of the 1,018 extra
  ticks per combat frame (88%) are in the translated code itself, about
  114,000 SH-2 cycles per frame.
- **The console's penalty depends on the kind of code.**
  - Large code that runs once per frame or per object is 1.6–1.7 times
    slower than in Mednafen: the translated regions (736 KiB of `.text`),
    the interpreter (`exec_one` is 8 KiB) and the video conversion
    (`saturn_video_present` is 5 KiB).
  - Small routines called many times per frame are 1.2–1.3 times slower:
    the VDP port writes and the sound callbacks.
  - The boot window, which is mostly the batch kernels' tight loops, is
    1.37 times slower.
- **Supported, not confirmed:** Mednafen undercounts the cost of fetching
  code that does not stay in the SH-2's 4 KiB cache. The cache is shared by
  code and data, so the same result would follow if long code runs evict
  the CPU state and work RAM lines; this run cannot tell the two apart.
  A uniform bus or clock factor is ruled out by the spread of ratios.
- **`OVER` is not usable in a paced build.** It counts frames whose step
  and wait together exceed 3,507 ticks, and a frame shown on time measures
  3,506–3,508. Mednafen shows more of them (124–266) than the console
  (14–145).
- **Headroom.** Step and conversion together take 2,906 of 3,507 ticks in
  this window (83%), against 1,806 (51%) in Mednafen. The route's combat is
  light; Colin's play in `SOR1-PLAY3` was heavier and slowed down.

## Next steps (agreed with Colin, 2026-11-26)

1. **Console profile.** `SOR1-PROF` is on the Satiator card. Photograph its
   final screen and compare it with Mednafen's table above.
2. **Slave SH-2.**
   - Move the video conversion and the YM2612/PSG translation off the
     master.
   - Expected relief: about 250–400 ticks per combat frame on the console,
     about 10–15%. The translated game code, about 90% of the frame, is
     sequential and stays on the master.
3. **Translated code.**
   - Whole-function translation.
   - 68000 registers held in SH-2 registers.
   - Cycle and flag work dropped where the game cannot observe it.
   - Smaller code for the 4 KiB cache.
   - Guided by the console profile, with the work RAM checks proving each
     change.
4. **A rewrite stays an option.** That means decompiling and re-expressing
   the game natively, as Sonic Jam reportedly was. AI assistance may make
   it far cheaper than a manual effort; decide with the profile in hand.
