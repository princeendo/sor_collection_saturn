# EXP-0070 — How heavy is the third game? A host-side intensity study

2026-11-28, parent revision `d70d029`. Colin asked whether *Streets of Rage 3*
asks more of the 68000 and the VDP than *Streets of Rage 2*, whose Saturn
image now runs every stage at 82–100% speed (EXP-0068). Nothing of the
third game is ported yet (`PORT-004`). This experiment measures both games
on the host runtime and applies EXP-0068's cost model. It ports nothing.

## Hypothesis

The third game does more 68000 and VDP work a frame than the second, enough
that the second game's approach (translation profile plus dozens of natives)
would need more natives to carry it.

Prediction: busy 68000 work a frame at least 20% above the second game's in
comparable gameplay.

## Setup

- Inputs: `streets-of-rage-3-usa.md` (3,145,728 bytes, SHA-256
  `c29f54a1…aed7b`, header `GM MK-1539 -00`, 1994.APR) and
  `streets-of-rage-2-usa.md` (2,097,152 bytes, `4a314edb…69b1`).
- Runtime: `tools/mdrt/run_mdrt.c` with `src/mdrt/*` at `d70d029`, Apple
  clang 21.0.0, `-O2 -DMDRT_PROFILE`, interpreter only (no translated code),
  `--timing transfer` as in the Saturn images, `ntsc-u`, reset at power-on,
  frame counting from 1, one pad sample a frame.
- New, flag-gated instrumentation in `run_mdrt.c` (default runs unchanged):
  - `--hold-byte OFFSET FILL`: after each frame, a work RAM byte that is
    1 to FILL−1 goes back to FILL. Used as `--hold-byte DF6C 52` to hold the
    third game's player 1 life (as `--hold-life` does for the second game).
  - `--frame-extra FILE OFFSETS`: per frame, the 24 VDP registers, that
    frame's YM2612, PSG and Z80 RAM writes by the 68000, and the listed work
    RAM bytes (used to label gameplay frames).
- [measure.sh](measure.sh) runs six cases at once (24 s on the 12-core Mac);
  [analyze.py](analyze.py) prints the tables;
  [coverage.sh](coverage.sh) streams instruction traces through
  [pc_count.c](pc_count.c) to count distinct instructions.

Runs:

| Run | Input |
| --- | --- |
| `attract2`, `attract3` | 60,000 frames, no input |
| `play2`, `play3` | Start presses through the menus, then the same 300-frame cycle of walking right and punching with a short leftward sweep ([play-sor2.txt](play-sor2.txt), [play-sor3.txt](play-sor3.txt)); life held |
| `route2nat` | EXP-0068's whole-game `brawl` route with the 54 natives, life held |

Gameplay frames: the second game's player 1 object in use (`$FFEF00` word
non-zero); the third game's player 1 maximum life (`$FFDF6D`) non-zero.
"Steady" leaves out each gameplay segment's first 300 frames, where both
games load the stage. Busy 68000 work = all instructions minus the
instructions the idle fast-forward covers in the frame wait; busy cycles =
frame cycles − 11 × idle instructions (both waits are `TST.B abs.w` 12 +
`BNE.S` taken 10).

## 1. The third game runs on the host runtime (Confirmed, Host)

It boots and plays the Sega logo, title, story, character bios, high scores
and nine attract demos over 60,000 frames, and the scripted start plays
Stage 1 for 49,500 frames, with `faulted=0` in exact and transfer timing.
Without life held, the script reaches the game over and continue screen
around frame 12,500 and returns to the attract mode.

The scripted player clears Stage 1's first street and then stays in one
fight with a gunman for the rest of the run (with and without jump attacks
and specials). The second game's identical script plays all of Stage 1 and
reaches Stage 2. So the scripted comparison uses each game's first 10,000
gameplay frames, which are crowd fights in both.

The attract mode of the third game cycles through six different stages
(demos 7–9 repeat 1–3): 1 neon waterfront, 2 construction site,
3 red-lantern interior, 4 disco, 5 underground street, 6 the Stage 1
warehouse street. The second game's attract mode always plays its Stage 1
demo.

## 2. The frame wait (Confirmed, Host)

`$0011B8`: `ST $FFF501.w; ANDI #$F8FF,SR; TST.B $FFF501.w; BNE.S *-4; RTS`.
The VBlank handler clears `$FFF501`. This is the same form as the second
game's `$001A4E/$001A52` and `$001A6C/$001A70` loops (`TST.B $FC10.w`),
and the runtime's idle fast-forward already covers it: in a still frame
11,137 of 11,397 instructions are fast-forwarded. A trace of frames
3,855–3,856 and 3,852–5,148 found no other polling loop.

## 3. Per-frame work (Confirmed, Host)

Mean / 95th percentile / maximum per gameplay frame:

| Window | Frames | Busy 68000 instructions | Busy 68000 cycles | VDP data writes | VDP control writes | DMA bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SoR2 attract, Stage 1 demo, steady | 11,200 | 5,928 / 7,725 / 11,345 | 72,653 / 91,887 / 127,904 | 27 / 101 / 171 | 31 / 46 / 77 | 986 / 2,144 / 15,612 |
| SoR3 attract, six demo stages, steady | 8,976 | 6,851 / 8,109 / 13,791 | 84,807 / 100,132 / 128,032 | 69 / 88 / 2,497 | 34 / 53 / 245 | 2,099 / 3,520 / 5,568 |
| SoR2 scripted play, first 10,000 gameplay frames | 10,000 | 5,968 / 7,857 / 12,585 | 72,724 / 92,981 / 128,062 | 36 / 116 / 3,764 | 33 / 48 / 245 | 1,058 / 2,176 / 13,056 |
| SoR3 scripted play, first 10,000 gameplay frames | 10,000 | 4,734 / 6,497 / 15,148 | 61,273 / 80,370 / 128,108 | 65 / 137 / 1,927 | 31 / 43 / 220 | 1,975 / 3,104 / 3,584 |

SoR3's demo stages, steady part:

| Demo | Busy instructions | Busy cycles | VDP data | DMA bytes |
| --- | ---: | ---: | ---: | ---: |
| 1 waterfront | 7,527 / 8,330 / 9,434 | 93,400 / 103,745 / 113,117 | 76 / 88 / 112 | 2,287 / 4,128 / 5,568 |
| 2 construction | 6,745 / 7,756 / 8,898 | 82,752 / 95,251 / 106,948 | 76 / 88 / 142 | 2,404 / 4,160 / 5,472 |
| 3 red lanterns | 6,412 / 7,584 / 8,340 | 78,394 / 92,780 / 100,748 | 62 / 80 / 181 | 1,875 / 3,008 / 3,840 |
| 4 disco | 6,712 / 7,673 / 13,791 | 84,491 / 96,230 / 128,032 | 68 / 80 / 2,497 | 2,039 / 2,848 / 3,936 |
| 5 underground | 6,798 / 7,680 / 9,185 | 85,982 / 96,619 / 110,459 | 63 / 81 / 151 | 1,833 / 2,880 / 3,360 |
| 6 Stage 1 street | 6,785 / 7,918 / 9,025 | 83,680 / 96,677 / 113,393 | 62 / 80 / 165 | 1,908 / 3,424 / 4,096 |

For the second game's later stages, only the native build follows the
whole-game route (without natives the frame timing changes and the recorded
inputs drift out of step after Stage 2: Stage 3 starts at frame 61,206
instead of 34,974). Busy cycles still compare, because the natives charge
the original code's cycles (Supported: Stage 1 gives 77,142 with natives
against 72,724 for the scripted Stage 1 without):

| SoR2 route, natives | Busy cycles | VDP data | DMA bytes |
| --- | ---: | ---: | ---: |
| Stage 1 | 77,142 / 99,211 / 147,456 | 44 / 116 / 3,866 | 1,065 / 2,464 / 14,944 |
| Stage 2 | 83,841 / 109,503 / 163,547 | 38 / 116 / 4,097 | 1,301 / 2,784 / 16,800 |
| Stage 3 | 79,527 / 112,984 / 167,394 | 41 / 116 / 4,167 | 1,591 / 3,200 / 17,248 |
| Stage 4 | 71,775 / 98,698 / 152,818 | 39 / 116 / 4,057 | 1,330 / 2,976 / 15,296 |
| Stage 5 | 77,500 / 100,970 / 164,775 | 34 / 115 / 4,167 | 1,770 / 3,200 / 16,800 |
| Stage 6 | 80,591 / 106,358 / 167,136 | 48 / 116 / 4,097 | 1,304 / 2,880 / 17,696 |
| Stage 7 | 79,748 / 104,541 / 165,872 | 40 / 116 / 2,648 | 1,386 / 2,976 / 15,776 |
| Stage 8 | 69,259 / 92,276 / 142,936 | 37 / 116 / 3,987 | 1,259 / 2,880 / 14,272 |
| whole game | 76,911 / 103,720 / 167,394 | 40 / 116 / 4,167 | 1,398 / 3,104 / 17,696 |

(Busy cycles above 127,840 are frames where a native's charged time runs
past the frame.)

**68000.** In steady demo play the third game runs 16% more instructions
and 17% more busy cycles than the second game's Stage 1 demo. Against the
second game's whole game (76,911 cycles) it is 10% heavier. Its heaviest
stage (demo 1, 93,400) is 11% above the second game's heaviest stage (Stage 2,
83,841). The 95th percentiles are close: 100,132 against 91,887–112,984 by
stage. The heaviest steady 60-frame stretches are 8,174 busy instructions
a frame (SoR3, demo 6, frames 35,302–35,361) against 7,932 (SoR2 demo) and
8,232 (SoR2 scripted, frames 20,617–20,676). In the scripted Stage 1 fights
the third game is lighter (−21% instructions, −16% cycles). The prediction
of at least 20% more work fails: **the third game is about 10–17% heavier
in the 68000, not more** (Supported: six demo stages and part of Stage 1
were sampled, not the whole game, and the demos' enemy counts are the
game's own; Host).

**VDP.** The third game writes the data port 1.7–2.6 times as often (62–84
a frame against 27–48) and moves 1.5–2.1 times the DMA bytes (1,833–2,404
against 986–1,770). Its DMA has no large spikes: the maximum is 5,568 bytes
against the second game's 12,000–17,700.

**Stage loading.** Both games saturate the 68000 for some frames as a stage
starts. The third game's first 70 or so frames of each demo run 14,800
instructions a frame with no idle time, in a bit-stream decompressor
(`$00149E–$0014E6`); 597 of its 671 saturated gameplay frames fall in a
segment's first 300 frames. After that, its scripted play has no saturated
frame and its demos have three single frames (23,072, 23,329 and 23,555,
all in demo 4); the rest start a tenth demo that the run cut off.

**Where the time goes (demo 1, traced).** Of 10.3 million busy
instructions: `$001A00–$001CFF` 33%, with a per-object loop at
`$001A98–$001B34` (13 a frame) and an inner loop at `$001B48–$001B72`
(40 a frame), probably the sprite-table build (Hypothesis); the
decompressor 8.8%; a nested `DBRA` depth sort on object field `$44`
(`$001FC8–$001FF6`) 8.3%.

## 4. Translation coverage (Confirmed, Host)

Distinct instructions that cover each share of the executed busy
instructions (counted per instruction; the translator works in blocks, so
its budget for the same share is larger):

| Sample | Executed | Distinct | 95% | 98.6% | 99.5% | 99.9% |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SoR2 Stage 1 demo, steady (2 demos) | 18,960,722 | 5,435 | 1,671 | 2,454 | 3,043 | 3,818 |
| SoR3 six demo stages, steady | 40,950,500 | 10,773 | 2,315 | 3,676 | 4,757 | 6,617 |
| SoR2 scripted Stage 1 (frames 1,925–11,624) | 58,403,827 | 6,185 | 1,831 | 2,644 | 3,300 | 3,991 |
| SoR3 scripted Stage 1 (frames 2,502–12,201) | 44,871,782 | 6,326 | 1,952 | 2,583 | 3,147 | 4,073 |

In the same Stage 1 play the two games need the same code. Six stages of
the third game need 1.5 times the second game's Stage 1 demo for 98.6%.
The second game's whole game needed 9,000 block-level instructions for
98.6% (EXP-0068), so the third game's whole game is likely to need at
least as many (Hypothesis).

## 5. Hardware use the second game lacks (Confirmed, Host)

- **Music and sound effects run on the Z80.** The 68000 writes the YM2612
  4 times in 60,000 frames and the PSG under once in 100 frames. It loads
  about 8 KiB into Z80 RAM at boot (`zram_w=8,248`) and reads Z80 RAM about
  once a frame. The second game's 68000 writes the YM 23–31 times and the
  PSG 5–6 times a gameplay frame. So the third game's sound cannot come
  from the 68000 side the port runs; it needs the Z80 program run,
  translated or rewritten for the Saturn (Supported: `mdrt` has no Z80, so
  the Z80's own YM writes were not observed). The runtime plays the game
  silently, and the traced frames show no 68000 loop waiting on the Z80.
- **Line and cell scroll.** VDP register 11 is `$02` (horizontal scroll per
  8-line cell) in every scripted Stage 1 frame and `$02`/`$03` (per line)
  in 55%/45% of the demo frames. The second game always uses `$00` (whole
  screen). The Saturn video converter already fills VDP2 line-scroll tables
  for modes 2 and 3 (`saturn/port/saturn_video.c:1095`); their cost was not
  measured.
- **No window plane.** Register 18 is `$00`; the second game keeps a 5-cell
  window (`$05`) for its HUD.
- Same display mode otherwise: register 12 `$81` (H40, no shadow/highlight,
  no interlace) in both, register 16 `$01`.
- **ROM 3 MiB, no SRAM.** The header declares `$000000–$2FFFFF` and no
  backup RAM. It fits the 4 MiB RAM cartridge with 1 MiB left. The second
  game's per-frame records (EXP-0067) use the upper 2 MiB, 262,142 frames;
  1 MiB holds 131,071 frames, less than a whole-game route of the second
  game (166,000–174,000).
- The header lists six-button pad support (`J6`). The runtime's
  three-button pad was enough to play.

## 6. Saturn cost (Modelled)

EXP-0068's model per frame: 20 SH-2 cycles a translated instruction,
2,000 an interpreted one, 380 a VDP data write, 18.5 a DMA byte, 380 a
native call, 900 an instruction interpreted inside a native; 128 cycles a
tick; budget 3,507 ticks, target mean 3,400.

Modelled ticks, mean / 95th percentile / maximum (share of frames over
3,507):

| Window | VDP + DMA part | all translated | 98.6% translated | 95% translated |
| --- | ---: | ---: | ---: | ---: |
| SoR2 Stage 1 demo, steady, no natives | 222 | 1,148 / 1,597 / 3,066 (0.0%) | 2,432 / 3,249 / 4,713 (2.4%) | 5,733 / 7,517 / 11,031 (98.0%) |
| SoR3 six demo stages, steady | 507 | 1,578 / 1,934 / 9,970 (0.0%) | 3,062 / 3,646 / 12,957 (11.3%) | 6,877 / 8,144 / 20,637 (97.0%) |
| SoR3 demo 1 (heaviest) | 555 | 1,731 / 2,061 / 2,365 (0.0%) | 3,361 / 3,829 / 4,277 (34.6%) | 7,553 / 8,411 / 9,225 (97.0%) |
| SoR3 scripted Stage 1, first 10,000 | 480 | 1,219 / 1,545 / 8,088 (0.0%) | 2,245 / 2,923 / 11,368 (1.4%) | 4,881 / 6,519 / 19,804 (94.8%) |
| SoR2 whole game, 54 natives | 320 | 915 / 1,966 / 16,193 (0.2%) | 1,096 / 2,221 / 18,291 (0.6%) | 1,562 / 2,972 / 23,686 (2.2%) |

**What the model leaves out.** For the second game's `brawl` route the
model gives 857–1,506 ticks a stage (98.6% translated, gameplay frames),
while Mednafen measured 3,155–3,780 ticks of step + conversion (EXP-0068).
The difference, 2,240–2,614 ticks a frame (mean about 2,440), is the
frame's fixed work: video conversion, the sound driver, the main loop and
the dispatch around the counted events. Assume the third game pays about
the same.

**Estimates for the third game's steady demo play:**

| Case | Modelled + fixed (ticks) | Speed, at most about |
| --- | ---: | ---: |
| 98.6% translated, no natives (the second game's coverage) | 3,062 + 2,440 ≈ 5,500 | 64% |
| everything translated, no natives | 1,578 + 2,440 ≈ 4,020 | 87% |
| heaviest demo, everything translated, no natives | 1,731 + 2,440 ≈ 4,170 | 84% |
| needed for a 3,400 mean | ≤ 960 + 2,440 | 100% |

(Speed as budget ÷ mean; EXP-0068's stages ran slightly below it, e.g.
4,228 ticks → 82.1%, 3,746 → 88.6%.)

That leaves the third game's 68000 work about 450 ticks (960 − its
507-tick VDP and DMA part), or about 2,900 translated instructions a frame
against the 6,851 it runs. Natives would have to take about 60% of its
instructions; the second game's 54 natives take 91% of its Stage 1 work
(about 5,970 instructions a frame without natives, 537 outside them).
Each 1% of its instructions left to the interpreter costs about 1,060
ticks a frame (68 instructions × 1,980 extra cycles), so its coverage must
be above 99.5% unless the interpreter step gets cheaper (B5). Without its own Z80 sound
solution the estimate has no sound cost at all.

## Interpretation

- **Is it heavier?** Yes, moderately: 10–17% more 68000 work than the
  second game in steady play, about as heavy as the second game's
  heaviest stages, and 1.7–2.6 times the VDP data-port writes and 1.5–2.1
  times the DMA bytes. It is not heavier in the Stage 1 street fights.
- **Where?** Every sampled stage, most in the waterfront demo (+11% over
  the second game's heaviest stage). The VDP and DMA part costs about
  190 ticks a frame more than the second game's with natives (507 against
  320). Stage starts saturate the 68000 for about 70 frames in a
  decompressor.
- **What it implies for the port.** Today's approach (a whole-game
  translation profile plus natives) can carry it if the third game gets
  natives of the same weight as the second game's. Translation alone
  reaches about 84–87% speed at best. The first natives to consider are
  the code at `$001A00–$001CFF` (33%), the decompressor (9%, mostly stage
  loads) and the depth sort (8%). The larger new work items are not speed
  items: the Z80 sound program and a frame-record layout that fits in
  1 MiB.

## Reproduction

```sh
e=local/exp70
research/experiments/EXP-0070/measure.sh "$e/m"          # six runs, 24 s
./invenv.sh python research/experiments/EXP-0070/analyze.py "$e/m"
research/experiments/EXP-0070/coverage.sh "$e/cov"       # four traces, about 3 min
# Wait loop and hot code (trace build as in coverage.sh):
MDRT_TRACE_FILE="$e/t.trace" MDRT_TRACE_FIRST=3852 MDRT_TRACE_LAST=5148 "$e/cov/run_trace" \
    --no-ppm --timing transfer ntsc-u local/inputs/streets-of-rage-3-usa.md "$e/t" 5148:-
```

`analyze.py`'s output and the coverage reports are kept under the ignored
`raw/` folder. The CSV files (80 MB) and the traces were deleted.

## Remaining uncertainty

- Six demo stages and part of Stage 1 were sampled, not the third game's
  whole game, its bosses or two-player play. A bot route of the whole game
  would settle the later stages (the second game's later stages were its
  heaviest).
- The fixed per-frame part (about 2,440 ticks) is the second game's. The
  third game's line scroll, extra VDP writes and Z80 sound may change it.
- The cost model was fitted to the second game's code with natives; the
  third game's instruction mix may cost differently per instruction.
- The demo stages are named from their pictures, not from a stage variable.
- Natives were measured only for how many instructions they remove; which
  of the third game's routines would make good natives is a lead.
