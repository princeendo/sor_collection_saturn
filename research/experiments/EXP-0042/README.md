# EXP-0042 — How heavy are the second and third games?

PORT-003 and PORT-004 sizing, 2026-11-26. **Supported, Host** for the
measured loads; **Hypothesis** for every Saturn figure derived from them.

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13.
- **Inputs** (from the user's archives, checked against
  `references/source_inventory.json`, copied to `local/inputs/`, originals
  untouched):
  - `Streets of Rage 2 (USA).md`, 2,097,152 bytes, SHA-256
    `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`
  - `Streets of Rage 3 (USA).md`, 3,145,728 bytes, SHA-256
    `c29f54a1f4aa65e5d2494b9e0b7da66a298fdc35e09e604acac315b5e9aaed7b`
  - the first game's World cartridge, SHA-256
    `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`,
    for comparison.
- **Runtime** `src/mdrt` and `tools/mdrt/run_mdrt.c` at commit `eccb90c`,
  unchanged. `run_mdrt ntsc-u`, cold start, exact timing, interpreter only.

## Question

Every speed figure so far comes from the first game. Do the second and
third games run in the host runtime at all, and how much 68000 work do they
ask for per frame, how much code do they execute, and what else do they need
that the first game did not?

## Method

Two host builds of `tools/mdrt/run_mdrt.c` with the `src/mdrt` sources
(`clang -std=c11 -O2 -Isrc/mdrt`): one with `-DMDRT_PROFILE` for
`--frame-stats`, one with `-DMDRT_TRACE_HOOK` for the instruction trace.

Route for both later games, 9,300 frames. Boot and menus (1,860 frames):

```text
300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S 200:- 12:S 300:- 12:S
```

then twelve copies of this 620-frame block (walk right, punch):

```text
200:R 20:RB 20:R 20:RB 20:R 20:RB 20:R 20:B 20:B 20:RB 20:R 20:RB 20:B
20:RB 20:R 20:B 20:RB 20:B 20:RB 20:B 40:R
```

The first game was played over the 5,400-frame heavy route
([EXP-0038](../EXP-0038/README.md), `tools/mdrt/route_parity.sh --heavy`).

- Load: `interp --frame-stats STATS ntsc-u ROM RUN ROUTE`, then
  `python -m tools.mdrt.route_load STATS --window 660 --from 1861`.
  Non-idle instructions per frame are `insns - idle_insns`. The runtime's
  idle detector (a `TST` of work RAM with a short branch to itself) matched
  the wait loop of both later games (`0x001A4E` and `0x0011C0`).
- Code: `MDRT_TRACE_FILE=/dev/stdout MDRT_TRACE_FIRST=1
  MDRT_TRACE_LAST=999999 trace ntsc-u ROM RUN ROUTE | awk` counting
  executions per instruction address. The two wait-loop addresses are left
  out of the hot-set figures.
- Video: a throwaway probe (not kept) stepped the same routes with
  `md_system_step_frame` and recorded `vdp.reg[]` after every frame.
- The run folders, traces and probe binaries are deleted. The per-frame
  CSVs, address counts and contact sheets of the checkpoint frames are in
  `local/mdrt/sizing/` (not tracked).

## Results

### Both games run

Neither game faulted in 9,300 frames. The checkpoint frames show the Sega
logo, title, menu, player select and Stage 1 with correct-looking play in
both. The second game's Axel fights through the first street section into
the alley (Galsia, Y. Signal, R. Signal, Donovan, Joseph on screen). The
third game's Axel fights four to six enemies at once on the dock, loses his
lives around frame 7,000 and the game ends at the continue screen.

The host runtime has no Z80. Both games upload a Z80 program (8,636 and
8,249 bytes written to Z80 RAM over the route) and play without it.

### Load per frame

Non-idle 68000 instructions per frame. A full frame is about 11,000
instructions.

| Game, window | Mean | Median | 95th pct | Max |
| --- | ---: | ---: | ---: | ---: |
| 1, combat (1921–2580) | 2,524 | 2,486 | 3,376 | 5,383 |
| 1, fight at the bar (3246–3905) | 3,169 | 3,231 | 5,228 | 6,462 |
| 1, police special (4741–5400) | 4,070 | 3,476 | 7,989 | 9,870 |
| 2, three or four enemies (2401–3000) | 7,179 | 7,123 | 8,737 | 11,303 |
| 2, one or two enemies (6001–6600) | 4,605 | 4,415 | 5,794 | 7,417 |
| 2, alley (8401–9000) | 7,131 | 7,256 | 8,487 | 11,373 |
| 2, busiest 660 frames (8640–9299) | 7,621 | | | 11,373 |
| 3, four to six enemies (2401–3000) | 6,991 | 7,071 | 7,689 | 8,476 |
| 3, fewer enemies (4201–4800) | 5,726 | 5,814 | 6,651 | 7,300 |
| 3, last life (6001–6600) | 6,029 | 6,026 | 6,767 | 7,305 |

Ordinary Stage 1 fighting in the later games costs 4,600–7,600
instructions per frame. The first game's ordinary fighting costs
2,500–3,200, and its heaviest scripted stretch 4,070. The later games ask
for about 1.5 to 3 times the first game's work, and their quietest fights
are heavier than the first game's special.

### Code executed

| | Game 1 (5,400 frames) | Game 2 (9,300) | Game 3 (9,300) |
| --- | ---: | ---: | ---: |
| Distinct instruction addresses | 8,362 | 8,632 | 9,308 |
| Covering 95% of non-idle executions | 1,287 | 1,726 | 1,906 |
| Covering 99% | 2,525 | 3,096 | 2,862 |
| Covering 99.9% | 4,194 | 4,906 | 4,644 |
| First seen after frame 5,400 | | 653 | 503 |
| Addresses in work RAM | 0 | 0 | 0 |

For one stage the later games execute about as much distinct code as the
first game. The translator's 6,000-instruction limit would cover more than
99.9% of this route in each. New code keeps appearing as play goes on, so
this says nothing about a whole game.

### Where the work is

`python -m tools.m68k.hot_routines ROM COUNTS --skip WAIT ...` groups the
executed addresses by call entry (the wait-loop instructions skipped).
Share of all executed instructions on the route, boot and menus included:

| Second game | Share | Size | | Third game | Share | Size |
| --- | ---: | ---: | --- | --- | ---: | ---: |
| `0x020D0E` (builds one object's sprites) | 22.8% | 68 | | `0x001A98` | 18.9% | 111 |
| `0x021F6A` | 7.1% | 35 | | start-up code below the first entry | 10.5% | 111 |
| `0x040E46` | 6.7% | 512 | | `0x00149C` | 7.2% | 59 |
| `0x020BDC` | 6.0% | 74 | | `0x010A34` | 5.0% | 59 |
| `0x00EDDC` | 5.6% | 85 | | `0x001FBA` | 3.0% | 26 |
| Top 12 routines | 70.1% | 1,845 | | Top 12 routines | 60.0% | 855 |

Size is distinct executed instructions. The work is concentrated in a few
short routines in both games. Only `0x020D0E` has been read; the purposes
of the others are not known yet.

### Video registers

Both later games stay in the 320-pixel mode (`reg 12 = 0x81`) with 64×32
planes, as the first game does. Neither enables the horizontal interrupt
or shadow/highlight on this route. The second game uses the window plane
(`reg 18 = 0x05`, 7,676 of 9,300 frames); the first game's route does not.
The third game scrolls by 8-line strips (`reg 11 = 0x02`); the first game
uses per-line scrolling in places (`0x03`). Later stages are not covered.

## What this means for the Saturn (Hypothesis)

On the heavy route in Mednafen's full cache mode
([EXP-0035 heavy record](../EXP-0035/heavy.md)), the first game's step time
divided by its non-idle instructions is 0.87–1.05 ticks per instruction for
the candidate image (`SOR1-T2S-HEAVY`) across the five gameplay windows,
and 1.07–1.19 for the exact image. One tick is 128 SH-2 clock cycles, so
the candidate spends about 111–134 cycles per 68000 instruction. A frame
has 3,507 ticks, of which about 150 go to video conversion.

Scaling the later games' instruction counts by the candidate's range:

| Window | Instructions | Share of one frame | Speed |
| --- | ---: | ---: | ---: |
| Game 1, combat | 2,524 | 67–80% (measured 66%) | 100% |
| Game 1, special | 4,070 | 105–126% (measured 120%) | about 80% |
| Game 2, one or two enemies | 4,605 | 119–142% | 70–84% |
| Game 2, three or four enemies | 7,179 | 182–219% | 46–55% |
| Game 2, busiest 660 frames | 7,621 | 193–232% | 43–52% |
| Game 3, fewer enemies | 5,726 | 146–176% | 57–68% |
| Game 3, four to six enemies | 6,991 | 178–214% | 47–56% |

With the engine as it stands, the later games would run at about half
speed in ordinary Stage 1 fights. Full speed at the second game's busiest
window needs at most (3,507 − 150) / 7,621 = 0.44 ticks, 56 SH-2 cycles,
per 68000 instruction on average, and about 47 at the 95th percentile.
That is 2.0 to 2.9 times faster than the candidate, before any margin and
before the console's extra 2% over Mednafen.

Why this is only a hypothesis:

- The scaling assumes the later games' instruction mix costs what the
  first game's does. Nothing of theirs has been translated or run on the
  Saturn.
- The host runtime is verified against a reference emulator for the first
  game only. For the later games the evidence is that they boot, draw and
  play plausibly; no frame has been compared with a reference.
- Without a Z80 the games' sound requests go unanswered. The measured load
  is the 68000's alone, and it may differ where the game waits on the
  driver.
- One scripted route through part of Stage 1, one player. Later stages and
  two players are not measured and are likely heavier.

## Other things the later games need

- **Cartridge size.** The port keeps the first game's 512 KiB cartridge in
  Low work RAM from `0x00280000` (`saturn/port/main.c`). The second game
  is 2 MiB and the third 3 MiB; the Saturn has 2 MiB of main work RAM in
  all, half of it holding the program. The later cartridges cannot be held
  in memory whole without the 4 MiB extended RAM cartridge, or else must
  be loaded from disc in parts. **Confirmed** as arithmetic; which way to
  go is open.
- **Sound.** Corrected on 2026-11-26: the second game's sound driver is
  68000 code, as the first game's is. The module at `0x040000` is called
  twice per frame from the VBlank handler (`JSR $40000`, `JSR $40004` at
  `0x000794`), writes the YM2612 at `$A04000` and the PSG at `$C00011`
  itself, and takes the Z80 bus to pass requests at `$A01FF6`/`$A01FFD`.
  That explains the 193,470 YM2612 and 48,384 PSG writes counted on the
  route. Its routines are about 15% of the executed instructions
  (`0x040E46` alone 6.7%). The Z80 program (8,636 bytes uploaded) was not
  examined; in the first game it plays DAC samples only
  ([EXP-0020](../EXP-0020/README.md)). The third game wrote the YM2612 4
  times and the PSG 78 times on its route, so its driver is arranged
  differently. **Supported** for the second game; **Unknown** for the
  third. An earlier version of this record said the later games' driver
  runs on the Z80; that was an assumption, not a measurement.

## Remaining uncertainty

See the hypothesis list above. The figures that hold without it: both
later games run in the host runtime without a Z80, and on this route they
execute 1.5 to 3 times the non-idle 68000 instructions per frame that the
first game does on its heavy route.
